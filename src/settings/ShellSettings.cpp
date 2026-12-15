// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellSettings.h"
#include "../i18n/LocaleVoiceModel.h"
#include "../theme/WallpaperTheme.h"

#include <QColor>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QSaveFile>
#include <QScopeGuard>
#include <QSettings>

namespace klde {

ShellSettings::ShellSettings(QObject *parent) : QObject(parent) {
    const auto string = QMetaType::fromType<QString>();
    const auto boolean = QMetaType::fromType<bool>();
    const auto integer = QMetaType::fromType<int>();
    define(QStringLiteral("appearance.accent"), string, QStringLiteral("auto"),
           {QStringLiteral("auto"), QStringLiteral("teal"), QStringLiteral("lilac"),
            QStringLiteral("apricot")});
    define(QStringLiteral("appearance.dayStart"), integer, 7 * 60, {}, 0, 1439);
    define(QStringLiteral("appearance.nightStart"), integer, 19 * 60, {}, 0, 1439);
    define(QStringLiteral("appearance.windowRadius"), integer, 12, {}, 0, 32);
    define(QStringLiteral("appearance.focusBorder"), boolean, true);
    define(QStringLiteral("appearance.adaptiveBlurContrast"), boolean, true);
    define(QStringLiteral("appearance.kdeSuiteTheme"), boolean, true);
    define(QStringLiteral("desktop.iconsEnabled"), boolean, true);
    define(QStringLiteral("desktop.drawerEnabled"), boolean, true);
    define(QStringLiteral("desktop.drawerFolder"), string, QStringLiteral("desktop"),
           {QStringLiteral("desktop"), QStringLiteral("downloads"),
            QStringLiteral("documents"), QStringLiteral("pictures")});
    define(QStringLiteral("lockscreen.clockStyle"), string, QStringLiteral("android"),
           {QStringLiteral("android"), QStringLiteral("condensed"), QStringLiteral("slender"),
            QStringLiteral("geometric"), QStringLiteral("rounded"), QStringLiteral("mono"),
            QStringLiteral("custom")});
    define(QStringLiteral("lockscreen.clockFontSource"), string, QString());
    define(QStringLiteral("lockscreen.clockFontFamily"), string, QString());
    define(QStringLiteral("lockscreen.clockEnabled"), boolean, true);
    define(QStringLiteral("desktop.clockEnabled"), boolean, true);
    define(QStringLiteral("lockscreen.clockLayout"), string, QStringLiteral("horizontal"),
           {QStringLiteral("horizontal"), QStringLiteral("stacked"), QStringLiteral("editorial"),
            QStringLiteral("free")});
    define(QStringLiteral("lockscreen.clockParts"), string, QStringLiteral("[]"));
    define(QStringLiteral("lockscreen.clockAlign"), string, QStringLiteral("center"),
           {QStringLiteral("left"), QStringLiteral("center"), QStringLiteral("right")});
    define(QStringLiteral("lockscreen.clockX"), integer, 500, {}, 100, 900);
    define(QStringLiteral("lockscreen.clockY"), integer, 225, {}, 80, 880);
    define(QStringLiteral("lockscreen.clockScale"), integer, 100, {}, 40, 220);
    define(QStringLiteral("lockscreen.clockWeight"), integer, 0, {}, 0, 900);
    define(QStringLiteral("lockscreen.clockTracking"), integer, 0, {}, -20, 40);
    define(QStringLiteral("lockscreen.clockOpacity"), integer, -1, {}, -1, 100);
    define(QStringLiteral("lockscreen.clockShowDate"), boolean, true);
    define(QStringLiteral("lockscreen.clockDatePosition"), string, QStringLiteral("above"),
           {QStringLiteral("above"), QStringLiteral("below")});
    define(QStringLiteral("lockscreen.clockColorMode"), string, QStringLiteral("auto"),
           {QStringLiteral("auto"), QStringLiteral("accent"), QStringLiteral("light"),
            QStringLiteral("dark"), QStringLiteral("custom")});
    define(QStringLiteral("lockscreen.clockCustomColor"), string, QString());
    define(QStringLiteral("wallpaper.depthEnabled"), boolean, true);
    define(QStringLiteral("wallpaper.depthStrength"), integer, 2, {}, 0, 3);
    define(QStringLiteral("wallpaper.depthModel"), string, QStringLiteral("silueta"),
           {QStringLiteral("silueta"), QStringLiteral("u2netp"),
            QStringLiteral("isnet-general-use"), QStringLiteral("rmbg-1.4-q")});
    define(QStringLiteral("appearance.paletteScheme"), string, QStringLiteral("auto"),
           {"auto", "tonal-spot", "expressive", "neutral", "vibrant", "monochrome", "fidelity",
            "content", "fruit-salad", "rainbow"});
    define(QStringLiteral("appearance.wallpaper"), string, QStringLiteral("snow"));
    define(QStringLiteral("appearance.wallpaperFile"), string, QString());
    define(QStringLiteral("onboarding.pending"), boolean, false);
    define(QStringLiteral("depth.background"), string, QString());
    define(QStringLiteral("depth.foreground"), string, QString());
    define(QStringLiteral("wallpaperEffects.mode"), string, QStringLiteral("normal"),
           {QStringLiteral("normal"), QStringLiteral("depth"), QStringLiteral("soft-blur")});
    define(QStringLiteral("appearance.ambient"), boolean, false);
    define(QStringLiteral("appearance.focus"), boolean, false);
    // Empty locale means "keep the session's language".
    define(QStringLiteral("language.locale"), string, QString(),
           {QString(), QStringLiteral("en"), QStringLiteral("zh_CN")});
    define(QStringLiteral("language.voice"), string, QStringLiteral("standard"));
    define(QStringLiteral("weather.city"), string, QString());
    define(QStringLiteral("weather.language"), string, QStringLiteral("en"),
           {QStringLiteral("en"), QStringLiteral("zh")});
    define(QStringLiteral("weather.onlineConsent"), boolean, false);
    // smart: hide while a window overlaps; reserve: keep an exclusive zone.
    define(QStringLiteral("dock.mode"), string, QStringLiteral("smart"),
           {QStringLiteral("smart"), QStringLiteral("reserve"), QStringLiteral("hidden")});
    // Top bar and dock appear on the primary output unless these are set.
    define(QStringLiteral("ribbon.allScreens"), boolean, false);
    define(QStringLiteral("dock.allScreens"), boolean, false);
    define(QStringLiteral("dock.logoSource"), string, QString());
    define(QStringLiteral("ribbon.enabled"), boolean, true);
    define(QStringLiteral("ribbon.layout"), string, QString());
    define(QStringLiteral("ribbon.compact"), boolean, false);
    define(QStringLiteral("ribbon.margin"), integer, 16, {}, 4, 40);
    define(QStringLiteral("ribbon.spacing"), integer, 6, {}, 2, 16);
    define(QStringLiteral("waydroid.indexApps"), boolean, true);
    // Power scenes own their defaults; stored values are explicit overrides.
    for (const auto *scene : {"performance", "balanced", "power-saver"}) {
        const auto prefix = QStringLiteral("scenes.%1.").arg(QLatin1StringView(scene));
        define(prefix + QStringLiteral("theme"), string, {},
               {QStringLiteral("auto"), QStringLiteral("light"), QStringLiteral("dark")});
        define(prefix + QStringLiteral("transparency"), boolean);
        define(prefix + QStringLiteral("shadows"), boolean);
        define(prefix + QStringLiteral("blurEnabled"), boolean);
        define(prefix + QStringLiteral("blurQuality"), integer, {}, {}, 1, 3);
        define(prefix + QStringLiteral("motion"), integer, {}, {}, 0, 3);
        define(prefix + QStringLiteral("density"), integer, {}, {}, 0, 2);
    }
}

void ShellSettings::define(const QString &key, QMetaType type, const QVariant &defaultValue,
                           const QStringList &choices, int minimum, int maximum) {
    m_schema.insert(key, {defaultValue, type, choices, minimum, maximum});
    if (defaultValue.isValid())
        m_values.insert(key, defaultValue);
    else
        m_values.remove(key);
    if (!m_path.isEmpty()) {
        QSettings file(m_path, QSettings::IniFormat);
        load(file, key);
    }
}

QString ShellSettings::storageKey(const QString &key) {
    return QString(key).replace(QLatin1Char('.'), QLatin1Char('/'));
}

QVariant ShellSettings::normalized(const QString &key, const QVariant &value,
                                   bool fromStorage) const {
    const auto entry = m_schema.constFind(key);
    if (entry == m_schema.constEnd() || !value.isValid())
        return {};
    const auto id = value.metaType().id();
    if (entry->type == QMetaType::fromType<bool>()) {
        if (id == QMetaType::Bool)
            return value;
        if (fromStorage && id == QMetaType::QString &&
            (value.toString() == QStringLiteral("true") ||
             value.toString() == QStringLiteral("false")))
            return value.toString() == QStringLiteral("true");
        return {};
    }
    if (entry->type == QMetaType::fromType<int>()) {
        bool converted = false;
        int number = 0;
        if (id == QMetaType::Int || id == QMetaType::LongLong) {
            number = value.toInt(&converted);
        } else if (id == QMetaType::Double) {
            number = value.toInt(&converted);
            converted = converted && value.toDouble() == number;
        } else if (fromStorage && id == QMetaType::QString) {
            number = value.toString().toInt(&converted);
        }
        if (!converted || (entry->minimum < entry->maximum &&
                           (number < entry->minimum || number > entry->maximum)))
            return {};
        return number;
    }
    if (id != QMetaType::QString)
        return {};
    const auto text = value.toString();
    if (!entry->choices.isEmpty() && !entry->choices.contains(text))
        return {};
    if (key == QStringLiteral("appearance.wallpaper")) {
        static const QStringList builtins{QStringLiteral("snow"), QStringLiteral("abstract"),
                                          QStringLiteral("quiet"), QStringLiteral("kemono"),
                                          QStringLiteral("custom")};
        return (builtins.contains(text) || WallpaperTheme::installedThemeIds().contains(text))
                   ? QVariant(text)
                   : QVariant();
    }
    if (key == QStringLiteral("language.voice")) {
        return (text == QStringLiteral("standard") || text == QStringLiteral("cute") ||
                LocaleVoiceModel::installedVoiceIds().contains(text))
                   ? QVariant(text)
                   : QVariant();
    }
    if (key == QStringLiteral("appearance.wallpaperFile"))
        return text.size() <= 4096 ? QVariant(text) : QVariant();
    if (key == QStringLiteral("lockscreen.clockFontSource") ||
        key == QStringLiteral("dock.logoSource"))
        return text.size() <= 4096 && (text.isEmpty() || QUrl(text).isLocalFile()) ? QVariant(text)
                                                                                   : QVariant();
    if (key == QStringLiteral("lockscreen.clockCustomColor")) {
        if (text.isEmpty())
            return QString();
        const QColor color(text);
        return color.isValid() ? QVariant(color.name(QColor::HexRgb)) : QVariant();
    }
    if (key == QStringLiteral("lockscreen.clockParts")) {
        if (text.size() > 512)
            return {};
        const auto document = QJsonDocument::fromJson(text.toUtf8());
        if (!document.isArray() || document.array().size() > 9)
            return {};
        for (const auto &part : document.array()) {
            if (part.isNull())
                continue;
            const auto position = part.toArray();
            if (position.size() != 3)
                return {};
            for (int index = 0; index < position.size(); ++index) {
                const auto coordinate = position.at(index).toInt(-1);
                if (coordinate < (index == 2 ? 40 : 0) || coordinate > (index == 2 ? 220 : 1000))
                    return {};
            }
        }
        return QString::fromUtf8(document.toJson(QJsonDocument::Compact));
    }
    if (key == QStringLiteral("ribbon.layout"))
        return text.size() <= 16384 ? QVariant(text) : QVariant();
    return text.left(256);
}

QVariant ShellSettings::value(const QString &key) const { return m_values.value(key); }

bool ShellSettings::setValue(const QString &key, const QVariant &value) {
    const auto next = normalized(key, value, false);
    if (!next.isValid())
        return false;
    if (m_values.value(key) == next)
        return true;
    m_values.insert(key, next);
    store(key);
    emit valueChanged(key);
    emit changed();
    return true;
}

void ShellSettings::reset(const QString &key) {
    const auto entry = m_schema.constFind(key);
    if (entry == m_schema.constEnd())
        return;
    if (m_values.value(key) == entry->defaultValue)
        return;
    if (entry->defaultValue.isValid())
        m_values.insert(key, entry->defaultValue);
    else
        m_values.remove(key);
    store(key);
    emit valueChanged(key);
    emit changed();
}

void ShellSettings::migrate(QSettings &file, int from) {
    // Version 0 is a missing or unversioned file. Version 1 is the first
    // schema, so there is nothing to rename; invalid values are dropped by
    // load(). Later schema changes add one step per version here, e.g.
    //   if (from < 2) { rename "dock/autohide" to "dock/mode"; }
    Q_UNUSED(from)
    file.setValue(QStringLiteral("meta/version"), CurrentVersion);
}

void ShellSettings::load(QSettings &file, const QString &key) {
    const auto stored = storageKey(key);
    if (!file.contains(stored))
        return;
    const auto next = normalized(key, file.value(stored), true);
    if (next.isValid())
        m_values.insert(key, next);
    else if (!m_readOnly)
        file.remove(stored);
}

bool ShellSettings::enablePersistence(const QString &directory) {
    if (!m_path.isEmpty() || directory.isEmpty() || !QDir().mkpath(directory))
        return false;
    const auto path = QDir(directory).filePath(QStringLiteral("shell.conf"));
    {
        QSettings probe(path, QSettings::IniFormat);
        if (probe.status() == QSettings::FormatError) {
            // Keep the unreadable file for the user instead of overwriting it.
            const auto backup =
                path + QStringLiteral(".broken-") +
                QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMddHHmmss"));
            if (!QFile::rename(path, backup))
                return false;
        }
    }
    QSettings file(path, QSettings::IniFormat);
    if (file.status() != QSettings::NoError)
        return false;
    const int version = file.value(QStringLiteral("meta/version"), 0).toInt();
    m_readOnly = version > CurrentVersion;
    if (version < CurrentVersion)
        migrate(file, version);
    m_path = path;
    for (auto key = m_schema.cbegin(); key != m_schema.cend(); ++key)
        load(file, key.key());
    if (!m_readOnly)
        file.sync();
    emit persistenceChanged();
    emit changed();
    return file.status() == QSettings::NoError;
}

void ShellSettings::store(const QString &key) const {
    if (!persistent())
        return;
    QSettings file(m_path, QSettings::IniFormat);
    if (m_values.contains(key))
        file.setValue(storageKey(key), m_values.value(key));
    else
        file.remove(storageKey(key));
    file.setValue(QStringLiteral("meta/version"), CurrentVersion);
    file.sync();
}

void ShellSettings::resetClockCanvas() {
    static constexpr const char *CanvasKeys[] = {
        "desktop.clockEnabled",      "lockscreen.clockEnabled",     "lockscreen.clockLayout",
        "lockscreen.clockAlign",     "lockscreen.clockX",           "lockscreen.clockY",
        "lockscreen.clockScale",     "lockscreen.clockWeight",      "lockscreen.clockTracking",
        "lockscreen.clockOpacity",   "lockscreen.clockShowDate",    "lockscreen.clockDatePosition",
        "lockscreen.clockColorMode", "lockscreen.clockCustomColor", "wallpaper.depthEnabled",
        "wallpaper.depthStrength",   "lockscreen.clockParts"};
    for (const auto *key : CanvasKeys)
        reset(QString::fromLatin1(key));
}

bool ShellSettings::publishLockAppearance(bool transparency, bool blurEnabled, int blurQuality,
                                          bool darkMode, const QVariantMap &palette,
                                          const QString &foregroundAsset,
                                          const QString &depthBackground) {
    if (!persistent() || blurQuality < 0 || blurQuality > 3)
        return false;
    QSettings file(QFileInfo(m_path).dir().filePath(QStringLiteral("lockscreen.conf")),
                   QSettings::IniFormat);
    file.setValue(QStringLiteral("Appearance/transparencyEnabled"), transparency);
    file.setValue(QStringLiteral("Appearance/blurEnabled"), blurEnabled);
    file.setValue(QStringLiteral("Appearance/blurQuality"), blurQuality);
    file.setValue(QStringLiteral("Appearance/darkMode"), darkMode);
    file.setValue(QStringLiteral("Appearance/clockStyle"), value("lockscreen.clockStyle"));
    file.setValue(QStringLiteral("Appearance/clockFontSource"),
                  value("lockscreen.clockFontSource"));
    file.setValue(QStringLiteral("Appearance/clockEnabled"), value("lockscreen.clockEnabled"));
    file.setValue(QStringLiteral("Appearance/clockLayout"), value("lockscreen.clockLayout"));
    file.setValue(QStringLiteral("Appearance/clockParts"), value("lockscreen.clockParts"));
    file.setValue(QStringLiteral("Appearance/clockAlign"), value("lockscreen.clockAlign"));
    file.setValue(QStringLiteral("Appearance/clockX"), value("lockscreen.clockX"));
    file.setValue(QStringLiteral("Appearance/clockY"), value("lockscreen.clockY"));
    file.setValue(QStringLiteral("Appearance/clockScale"), value("lockscreen.clockScale"));
    file.setValue(QStringLiteral("Appearance/clockWeight"), value("lockscreen.clockWeight"));
    file.setValue(QStringLiteral("Appearance/clockTracking"), value("lockscreen.clockTracking"));
    file.setValue(QStringLiteral("Appearance/clockOpacity"), value("lockscreen.clockOpacity"));
    file.setValue(QStringLiteral("Appearance/clockShowDate"), value("lockscreen.clockShowDate"));
    file.setValue(QStringLiteral("Appearance/clockDatePosition"),
                  value("lockscreen.clockDatePosition"));
    file.setValue(QStringLiteral("Appearance/clockColorMode"), value("lockscreen.clockColorMode"));
    file.setValue(QStringLiteral("Appearance/clockCustomColor"),
                  value("lockscreen.clockCustomColor"));
    file.setValue(QStringLiteral("Appearance/depthEnabled"), value("wallpaper.depthEnabled"));
    file.setValue(QStringLiteral("Appearance/depthStrength"), value("wallpaper.depthStrength"));
    file.setValue(QStringLiteral("Appearance/foregroundAsset"), foregroundAsset);
    file.setValue(QStringLiteral("Appearance/depthBackground"), depthBackground);
    file.setValue("Appearance/wallpaper", value("appearance.wallpaper"));
    file.setValue("Appearance/wallpaperFile", value("appearance.wallpaperFile"));
    const QMap<QString, QString> roles{{"accentColor", "primary"},
                                       {"textColor", "textPrimary"},
                                       {"surfaceColor", "surface"},
                                       {"backgroundColor", "background"}};
    for (auto role = roles.begin(); role != roles.end(); ++role) {
        const QColor color(palette.value(role.value()).toString());
        if (color.isValid())
            file.setValue("Appearance/" + role.key(), color.name());
        else
            file.remove("Appearance/" + role.key());
    }
    file.sync();
    return file.status() == QSettings::NoError;
}

bool ShellSettings::importDockLogo(const QUrl &source) {
    if (!persistent() || !source.isLocalFile())
        return false;
    const QFileInfo original(source.toLocalFile());
    if (!original.isFile() || original.size() <= 0 || original.size() > 20 * 1024 * 1024)
        return false;
    QImageReader reader(original.absoluteFilePath());
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (!size.isValid() || size.width() > 8192 || size.height() > 8192)
        return false;
    reader.setScaledSize(size.scaled(512, 512, Qt::KeepAspectRatio));
    const auto image = reader.read();
    if (image.isNull())
        return false;
    const auto directory = QFileInfo(m_path).dir().filePath(QStringLiteral("dock-logos"));
    if (!QDir().mkpath(directory))
        return false;
    const auto digest =
        QCryptographicHash::hash(
            QByteArrayView(reinterpret_cast<const char *>(image.constBits()), image.sizeInBytes()),
            QCryptographicHash::Sha256)
            .toHex();
    const auto path = directory + '/' + QString::fromLatin1(digest) + ".png";
    QSaveFile target(path);
    if (!target.open(QIODevice::WriteOnly) ||
        !target.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ||
        !image.save(&target, "PNG") || !target.commit())
        return false;
    return setValue("dock.logoSource", QUrl::fromLocalFile(path).toString());
}

bool ShellSettings::importClockFont(const QUrl &source) {
    if (!persistent() || !source.isLocalFile())
        return false;
    const auto suffix = QFileInfo(source.toLocalFile()).suffix().toLower();
    if (suffix != "ttf" && suffix != "otf")
        return false;
    QFile original(source.toLocalFile());
    constexpr qint64 maximumBytes = qint64{20} * 1024 * 1024;
    if (!original.open(QIODevice::ReadOnly) || original.size() <= 0 ||
        original.size() > maximumBytes)
        return false;
    const auto bytes = original.read(maximumBytes + 1);
    if (bytes.size() != original.size() || bytes.size() > maximumBytes)
        return false;
    const int fontId = QFontDatabase::addApplicationFontFromData(bytes);
    if (fontId < 0)
        return false;
    const auto release = qScopeGuard([fontId] { QFontDatabase::removeApplicationFont(fontId); });
    const auto families = QFontDatabase::applicationFontFamilies(fontId);
    if (families.isEmpty())
        return false;
    const auto directory = QFileInfo(m_path).dir().filePath(QStringLiteral("clock-fonts"));
    if (!QDir().mkpath(directory))
        return false;
    const auto digest = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
    const auto path = directory + '/' + QString::fromLatin1(digest) + '.' + suffix;
    QSaveFile target(path);
    if (!target.open(QIODevice::WriteOnly) ||
        !target.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ||
        target.write(bytes) != bytes.size() || !target.commit())
        return false;
    // Select custom last, so a live preview never sees an incomplete import.
    return setValue("lockscreen.clockFontFamily", families.first().left(128)) &&
           setValue("lockscreen.clockFontSource", QUrl::fromLocalFile(path).toString()) &&
           setValue("lockscreen.clockStyle", QStringLiteral("custom"));
}

} // namespace klde
