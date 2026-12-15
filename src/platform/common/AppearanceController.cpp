// SPDX-License-Identifier: GPL-3.0-or-later
#include "AppearanceController.h"
#include <QColor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <utility>
#if defined(OWODE_HAVE_KCONFIG)
#include <KConfig>
#include <KConfigGroup>
#endif

namespace klde {
namespace {
QStringList colorComponents(const QColor &color) {
    return {QString::number(color.red()), QString::number(color.green()),
            QString::number(color.blue())};
}

bool writeUtf8File(const QString &path, const QByteArray &bytes,
                   QFileDevice::Permissions permissions = QFileDevice::ReadOwner |
                                                          QFileDevice::WriteOwner |
                                                          QFileDevice::ReadGroup |
                                                          QFileDevice::ReadOther) {
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath()))
        return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(permissions);
    return file.write(bytes) == bytes.size() && file.commit();
}

void updateIniSection(const QString &path, const QString &sectionName,
                      const QList<QPair<QString, QString>> &updates,
                      QFileDevice::Permissions permissions = QFileDevice::ReadOwner |
                                                             QFileDevice::WriteOwner |
                                                             QFileDevice::ReadGroup |
                                                             QFileDevice::ReadOther) {
    QStringList lines;
    QFile existing(path);
    if (existing.exists() && existing.size() < 262144 && existing.open(QIODevice::ReadOnly))
        lines = QString::fromUtf8(existing.readAll()).split(QLatin1Char('\n'));
    while (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();

    QMap<QString, QString> pending;
    for (const auto &pair : updates)
        pending.insert(pair.first, pair.second);

    const QString header = QStringLiteral("[") + sectionName + QStringLiteral("]");
    QStringList out;
    bool inSection = false;
    bool sawSection = false;
    auto flushPending = [&]() {
        for (const auto &pair : updates) {
            if (pending.contains(pair.first))
                out.append(pair.first + QLatin1Char('=') + pending.take(pair.first));
        }
    };

    for (const auto &rawLine : lines) {
        const auto trimmed = rawLine.trimmed();
        if (trimmed.startsWith(QLatin1Char('[')) && trimmed.endsWith(QLatin1Char(']'))) {
            if (inSection)
                flushPending();
            inSection = (trimmed == header);
            if (inSection)
                sawSection = true;
            out.append(rawLine);
            continue;
        }
        if (inSection && !trimmed.isEmpty() && !trimmed.startsWith(QLatin1Char('#')) &&
            !trimmed.startsWith(QLatin1Char(';'))) {
            const int eq = rawLine.indexOf(QLatin1Char('='));
            if (eq > 0) {
                const auto key = rawLine.left(eq).trimmed();
                if (pending.contains(key)) {
                    out.append(key + QLatin1Char('=') + pending.take(key));
                    continue;
                }
            }
        }
        out.append(rawLine);
    }
    if (inSection) {
        flushPending();
    } else if (!sawSection) {
        if (!out.isEmpty())
            out.append(QString());
        out.append(header);
        flushPending();
    }
    writeUtf8File(path, (out.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8(), permissions);
}

void neutralizeLingmoGtkCss(const QString &path, const QString &version) {
    QFile file(path);
    if (!file.exists() || file.size() > 4096 || !file.open(QIODevice::ReadOnly))
        return;
    const QString trimmed = QString::fromUtf8(file.readAll()).trimmed();
    const QString expected =
        QStringLiteral("@import url(\"file:///usr/share/lingmo-services/gtk/gtk-") + version +
        QStringLiteral(".css\");");
    if (trimmed == expected) {
        writeUtf8File(path, QByteArrayLiteral("/* Replaced Lingmo static light-mode import so "
                                              "owoDE dark/light theme applies. */\n"));
    }
}

void syncGtkPreferences(const QString &configDirectory, bool dark, bool reducedMotion) {
    const QList<QPair<QString, QString>> gtkIni{
        {QStringLiteral("gtk-application-prefer-dark-theme"),
         dark ? QStringLiteral("true") : QStringLiteral("false")},
        {QStringLiteral("gtk-theme-name"), QStringLiteral("Adwaita")},
        {QStringLiteral("gtk-enable-animations"),
         reducedMotion ? QStringLiteral("false") : QStringLiteral("true")}};
    for (const auto &version : {QStringLiteral("3.0"), QStringLiteral("4.0")}) {
        const auto dir = QDir(configDirectory).filePath(QStringLiteral("gtk-") + version);
        updateIniSection(QDir(dir).filePath(QStringLiteral("settings.ini")),
                         QStringLiteral("Settings"), gtkIni);
        neutralizeLingmoGtkCss(QDir(dir).filePath(QStringLiteral("gtk.css")), version);
    }
    const auto keyfilePath =
        QDir(configDirectory).filePath(QStringLiteral("glib-2.0/settings/keyfile"));
    if (QFileInfo::exists(keyfilePath)) {
        updateIniSection(keyfilePath, QStringLiteral("org/gnome/desktop/interface"),
                         {{QStringLiteral("color-scheme"), dark ? QStringLiteral("'prefer-dark'")
                                                                : QStringLiteral("'prefer-light'")},
                          {QStringLiteral("gtk-theme"), QStringLiteral("'Adwaita'")},
                          {QStringLiteral("enable-animations"),
                           reducedMotion ? QStringLiteral("false") : QStringLiteral("true")}},
                         QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }
}
} // namespace
AppearanceController::AppearanceController(QObject *parent)
    : AppearanceController(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation),
                           QStandardPaths::findExecutable(QStringLiteral("gsettings")), parent) {}
AppearanceController::AppearanceController(QString directory, QString executable, QObject *parent)
    : QObject(parent), m_directory(std::move(directory)),
      m_settingsExecutable(std::move(executable)) {
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(3000);
    connect(&m_timeout, &QTimer::timeout, &m_process, &QProcess::kill);
    connect(&m_process, &QProcess::readyReadStandardOutput, this,
            [this] { m_process.readAllStandardOutput(); });
    connect(&m_process, &QProcess::readyReadStandardError, this,
            [this] { m_process.readAllStandardError(); });
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_timeout.stop();
        m_failed = m_failed || code != 0 || status != QProcess::NormalExit;
        next();
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_timeout.stop();
            m_failed = true;
            next();
        }
    });
    m_kwinWatcher.setConnection(QDBusConnection::sessionBus());
    m_kwinWatcher.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    m_kwinWatcher.setWatchedServices({QStringLiteral("org.kde.KWin")});
    connect(&m_kwinWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &) {
                ++m_ownerGeneration;
                m_kwinOwner.clear();
                m_frameAvailable = m_frameActive = false;
                m_frameOptions.clear();
                if (m_enabled)
                    probeEffect();
                emit changed();
            });
}
AppearanceController::~AppearanceController() {
    disconnect(&m_process, nullptr, this, nullptr);
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}
void AppearanceController::setEnabled(bool enabled) {
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    ++m_ownerGeneration;
    m_ready = false;
    m_lastColors.clear();
    if (enabled) {
        probeEffect();
        emit syncRequested();
    } else {
        m_queue.clear();
        m_process.kill();
        m_kwinOwner.clear();
        m_frameAvailable = m_frameActive = false;
    }
    emit changed();
}
bool AppearanceController::scheduledDark(const QString &isoDate, int dayStart,
                                         int nightStart) const {
    const auto date = QDateTime::fromString(isoDate, Qt::ISODate);
    if (!date.isValid() || dayStart < 0 || dayStart >= 1440 || nightStart < 0 ||
        nightStart >= 1440 || dayStart == nightStart)
        return false;
    const int minute = date.time().hour() * 60 + date.time().minute();
    return dayStart < nightStart ? minute < dayStart || minute >= nightStart
                                 : minute >= nightStart && minute < dayStart;
}
bool hasOwoKdeStylePlugin() {
    static const QStringList candidates{
        QStringLiteral("/usr/lib/x86_64-linux-gnu/qt6/plugins/styles/libowode_kstyle.so"),
        QStringLiteral("/usr/lib64/qt6/plugins/styles/libowode_kstyle.so"),
        QStringLiteral("/usr/lib/qt6/plugins/styles/libowode_kstyle.so"),
        QStringLiteral("/usr/local/lib/qt6/plugins/styles/libowode_kstyle.so"),
    };
    for (const QString &p : candidates) {
        if (QFileInfo::exists(p))
            return true;
    }
    return false;
}

bool hasOwoPapirusIcons() {
    return QFileInfo::exists(QStringLiteral("/usr/share/icons/owode-papirus/index.theme"));
}

bool AppearanceController::writePalette(bool dark, const QVariantMap &colors, bool reducedMotion,
                                        bool kdeSuiteTheme) {
#if defined(OWODE_HAVE_KCONFIG)
    for (const auto *key :
         {"surface", "view", "text", "secondary", "accent", "onAccent", "error"}) {
        if (!colors.contains(QLatin1StringView(key)) ||
            !colors.value(QLatin1StringView(key)).value<QColor>().isValid())
            return false;
    }
    if (!QDir().mkpath(m_directory))
        return false;
    KConfig config(QDir(m_directory).filePath(QStringLiteral("kdeglobals")), KConfig::SimpleConfig);
    const auto color = [&colors](const char *key) {
        return colorComponents(colors.value(QLatin1StringView(key)).value<QColor>());
    };
    const QColor surfaceCol = colors.value(QStringLiteral("surface")).value<QColor>();
    const QColor viewCol = colors.value(QStringLiteral("view")).value<QColor>();
    const QColor accentCol = colors.value(QStringLiteral("accent")).value<QColor>();
    const auto blend = [](const QColor &a, const QColor &b, double t) {
        return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                                a.greenF() + (b.greenF() - a.greenF()) * t,
                                a.blueF() + (b.blueF() - a.blueF()) * t);
    };
    const QStringList viewAlt = colorComponents(blend(viewCol, accentCol, dark ? 0.045 : 0.03));
    const QStringList headerBg = colorComponents(blend(surfaceCol, accentCol, dark ? 0.05 : 0.035));

    for (const auto *name :
         {"Window", "View", "Button", "Selection", "Tooltip", "Complementary", "Header"}) {
        KConfigGroup group(&config, QStringLiteral("Colors:") + QLatin1StringView(name));
        const bool selection = QLatin1StringView(name) == "Selection";
        const bool isView = QLatin1StringView(name) == "View";
        const bool isHeader = QLatin1StringView(name) == "Header";
        group.writeEntry("BackgroundNormal",
                         selection ? color("accent")
                                   : (isView ? color("view")
                                             : (isHeader ? headerBg : color("surface"))),
                         KConfig::Notify);
        group.writeEntry("BackgroundAlternate",
                         selection ? color("accent") : (isView ? viewAlt : color("surface")),
                         KConfig::Notify);
        group.writeEntry("ForegroundNormal", color(selection ? "onAccent" : "text"),
                         KConfig::Notify);
        group.writeEntry("ForegroundInactive", color(selection ? "onAccent" : "secondary"),
                         KConfig::Notify);
        for (const auto *key :
             {"ForegroundActive", "ForegroundLink", "DecorationFocus", "DecorationHover"})
            group.writeEntry(key, color(selection ? "onAccent" : "accent"), KConfig::Notify);
        group.writeEntry("ForegroundNegative", color("error"), KConfig::Notify);
    }
    KConfigGroup general(&config, QStringLiteral("General"));
    general.writeEntry("ColorScheme", dark ? "owoDE-Dark" : "owoDE-Light", KConfig::Notify);
    general.writeEntry("AccentColor", color("accent"), KConfig::Notify);
    KConfigGroup kde(&config, QStringLiteral("KDE"));
    kde.writeEntry("AnimationDurationFactor", reducedMotion ? 0.0 : 1.0, KConfig::Notify);
    if (hasOwoKdeStylePlugin()) {
        kde.writeEntry("widgetStyle",
                       kdeSuiteTheme ? QStringLiteral("owode") : QStringLiteral("Breeze"),
                       KConfig::Notify);
        kde.writeEntry("ShowIconsOnPushButtons", !kdeSuiteTheme, KConfig::Notify);
        kde.writeEntry("ShowIconsInMenuItems", true, KConfig::Notify);
    }
    if (hasOwoPapirusIcons()) {
        KConfigGroup icons(&config, QStringLiteral("Icons"));
        icons.writeEntry("Theme",
                         kdeSuiteTheme
                             ? (dark ? QStringLiteral("owode-papirus-dark")
                                     : QStringLiteral("owode-papirus"))
                             : (dark ? QStringLiteral("Papirus-Dark") : QStringLiteral("Papirus")),
                         KConfig::Notify);
    }
    const QString markerPath =
        QDir(m_directory).filePath(QStringLiteral("owode/kde-suite-theme-disabled"));
    if (!kdeSuiteTheme) {
        writeUtf8File(markerPath, QByteArrayLiteral("1\n"));
    } else if (QFileInfo::exists(markerPath)) {
        QFile::remove(markerPath);
    }
    KConfigGroup wm(&config, QStringLiteral("WM"));
    wm.writeEntry("activeBackground", color("surface"), KConfig::Notify);
    wm.writeEntry("activeForeground", color("text"), KConfig::Notify);
    wm.writeEntry("inactiveBackground", color("surface"), KConfig::Notify);
    wm.writeEntry("inactiveForeground", color("secondary"), KConfig::Notify);
    if (!config.sync())
        return false;
    syncGtkPreferences(m_directory, dark, reducedMotion);
    for (const int changeType : {0, 2, 4}) {
        auto message = QDBusMessage::createSignal(QStringLiteral("/KGlobalSettings"),
                                                  QStringLiteral("org.kde.KGlobalSettings"),
                                                  QStringLiteral("notifyChange"));
        message.setArguments({changeType, 0});
        QDBusConnection::sessionBus().send(message);
    }
    auto reconfigure = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"),
        QStringLiteral("reconfigure"));
    reconfigure.setAutoStartService(false);
    QDBusConnection::sessionBus().asyncCall(reconfigure, 2000);
    return true;
#else
    Q_UNUSED(dark)
    Q_UNUSED(colors)
    Q_UNUSED(reducedMotion)
    Q_UNUSED(kdeSuiteTheme)
    return false;
#endif
}
bool AppearanceController::publish(bool dark, const QVariantMap &colors, bool reducedMotion,
                                   bool kdeSuiteTheme) {
    if (!m_enabled)
        return false;
    if (m_dark == dark && m_lastColors == colors && m_reducedMotion == reducedMotion &&
        m_kdeSuiteTheme == kdeSuiteTheme)
        return true;
    const bool palette = writePalette(dark, colors, reducedMotion, kdeSuiteTheme);
    m_dark = dark;
    m_reducedMotion = reducedMotion;
    m_kdeSuiteTheme = kdeSuiteTheme;
    m_lastColors = colors;
    m_ready = false;
    m_failed = !palette || m_settingsExecutable.isEmpty();
    // Fixed keys and values only. This affects the user's application preference,
    // not input methods, portals' permissions or any running process environment.
    m_queue = {{"set", "org.gnome.desktop.interface", "color-scheme",
                dark ? "prefer-dark" : "prefer-light"},
               {"set", "org.gnome.desktop.interface", "gtk-theme", "Adwaita"},
               {"set", "org.gnome.desktop.interface", "enable-animations",
                reducedMotion ? "false" : "true"}};
    if (m_process.state() == QProcess::NotRunning)
        next();
    emit changed();
    return palette;
}
void AppearanceController::next() {
    if (!m_enabled)
        return;
    if (m_settingsExecutable.isEmpty())
        m_queue.clear();
    if (m_queue.isEmpty()) {
        m_ready = !m_failed;
        emit changed();
        return;
    }
    m_process.start(m_settingsExecutable, m_queue.takeFirst());
    m_timeout.start();
    emit changed();
}
void AppearanceController::retry() {
    m_lastColors.clear();
    m_frameOptions.clear();
    if (m_enabled)
        probeEffect();
    if (m_enabled)
        emit syncRequested();
}
void AppearanceController::effectCall(const QString &method, const QVariantList &arguments,
                                      std::function<void(const QDBusMessage &)> completed) {
    if (!m_enabled || m_kwinOwner.isEmpty())
        return;
    const auto owner = m_kwinOwner;
    const auto generation = m_ownerGeneration;
    auto request = QDBusMessage::createMethodCall(owner, QStringLiteral("/Effects"),
                                                  QStringLiteral("org.kde.kwin.Effects"), method);
    request.setAutoStartService(false);
    request.setArguments(arguments);
    auto *pending =
        new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request, 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(
        pending, &QDBusPendingCallWatcher::finished, this,
        [this, owner, generation, completed = std::move(completed)](QDBusPendingCallWatcher *call) {
            if (m_enabled && owner == m_kwinOwner && generation == m_ownerGeneration)
                completed(call->reply());
        });
}
void AppearanceController::probeEffect() {
    const auto generation = m_ownerGeneration;
    auto request = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetNameOwner"));
    request.setArguments({QStringLiteral("org.kde.KWin")});
    auto *pending =
        new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request, 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<QString> owner = *call;
                if (!m_enabled || owner.isError() || generation != m_ownerGeneration)
                    return;
                m_kwinOwner = owner.value();
                effectCall(QStringLiteral("isEffectSupported"),
                           {QStringLiteral("kwin4_effect_shapecorners")},
                           [this](const QDBusMessage &reply) {
                               m_frameAvailable = reply.type() != QDBusMessage::ErrorMessage &&
                                                  reply.arguments().value(0).toBool();
                               emit changed();
                               if (m_frameAvailable)
                                   emit syncRequested();
                           });
            });
}
bool AppearanceController::configureWindows(int radius, bool focusBorder, const QColor &accent,
                                            bool reducedMotion) {
    if (!m_enabled || !m_frameAvailable || radius < 0 || radius > 32 || !accent.isValid())
        return false;
    const QVariantMap options{
        {"radius", radius}, {"focus", focusBorder}, {"accent", accent}, {"reduced", reducedMotion}};
    if (options == m_frameOptions)
        return true;
#if defined(OWODE_HAVE_KCONFIG)
    KConfig config(QDir(m_directory).filePath(QStringLiteral("kwinrc")), KConfig::SimpleConfig);
    KConfigGroup group(&config, QStringLiteral("Round-Corners"));
    group.writeEntry("Size", radius);
    group.writeEntry("InactiveCornerRadius", radius);
    group.writeEntry("UseSquircleShape", false);
    group.writeEntry("IncludeNormalWindows", true);
    group.writeEntry("IncludeDialogs", true);
    for (const auto *key :
         {"DisableRoundTile", "DisableRoundMaximize", "DisableRoundFullScreen",
          "DisableOutlineTile", "DisableOutlineMaximize", "DisableOutlineFullScreen"})
        group.writeEntry(key, false);
    group.writeEntry("OutlineThickness", focusBorder ? 2.0 : 0.0);
    group.writeEntry("InactiveOutlineThickness", 0.0);
    group.writeEntry("OutlineColor", colorComponents(accent));
    group.writeEntry("ActiveOutlineUsePalette", false);
    group.writeEntry("ActiveOutlineUseCustom", true);
    group.writeEntry("ActiveOutlineAlpha", 255);
    group.writeEntry("OutlineIsGradient", false);
    for (const auto *key : {"SecondOutlineThickness", "InactiveSecondOutlineThickness",
                            "OuterOutlineThickness", "InactiveOuterOutlineThickness"})
        group.writeEntry(key, 0.0);
    group.writeEntry("AnimationDuration", reducedMotion ? 0 : 120);
    const bool wanted = radius > 0 || focusBorder;
    KConfigGroup plugins(&config, QStringLiteral("Plugins"));
    plugins.writeEntry("kwin4_effect_shapecornersEnabled", wanted);
    if (!config.sync())
        return false;
    m_frameOptions = options;
    const auto name = QStringLiteral("kwin4_effect_shapecorners");
    effectCall(wanted ? QStringLiteral("loadEffect") : QStringLiteral("unloadEffect"), {name},
               [this, name](const QDBusMessage &) {
                   effectCall(QStringLiteral("reconfigureEffect"), {name},
                              [this, name](const QDBusMessage &) {
                                  effectCall(QStringLiteral("isEffectLoaded"), {name},
                                             [this](const QDBusMessage &reply) {
                                                 m_frameActive =
                                                     reply.type() != QDBusMessage::ErrorMessage &&
                                                     reply.arguments().value(0).toBool();
                                                 emit changed();
                                             });
                              });
               });
    return true;
#else
    return false;
#endif
}
} // namespace klde
