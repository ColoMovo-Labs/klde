// SPDX-License-Identifier: GPL-3.0-or-later
#include "AppAppearance.h"
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleHints>

namespace owode {
AppAppearance::AppAppearance(QObject *parent, const QString &directory)
    : QObject(parent),
      m_directory(directory.isEmpty()
                      ? QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/owode"
                      : directory) {
    m_timer.setSingleShot(true);
    m_timer.setInterval(50);
    connect(&m_timer, &QTimer::timeout, this, &AppAppearance::reload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_timer.start(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_timer.start(); });
    if (qobject_cast<QGuiApplication *>(qApp))
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
                [this] { reload(); });
    reload();
}
void AppAppearance::reload() {
    QSettings shell(m_directory + "/shell.conf", QSettings::IniFormat);
    QSettings lock(m_directory + "/lockscreen.conf", QSettings::IniFormat);
    const auto darkOverride = qApp->property("owodeDark");
    const bool systemDark = qobject_cast<QGuiApplication *>(qApp) &&
                            QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    const bool dark = darkOverride.isValid()
                          ? darkOverride.toBool()
                          : lock.value("Appearance/darkMode", systemDark).toBool();
    const auto localeOverride = qApp->property("owodeLocale");
    const auto locale = localeOverride.isValid() ? localeOverride.toString()
                                                 : shell.value("language/locale").toString();
    const bool chinese =
        locale.isEmpty() ? QLocale::system().language() == QLocale::Chinese : locale == "zh_CN";
    const auto wallpaperOverride = qApp->property("owodeWallpaper");
    auto wallpaper = wallpaperOverride.isValid()
                         ? wallpaperOverride.toString()
                         : shell.value("appearance/wallpaper", "snow").toString();
    if (!QStringList{"snow", "abstract", "quiet", "kemono"}.contains(wallpaper))
        wallpaper = "snow";
    auto accent = shell.value("appearance/accent", "auto").toString();
    if (!QStringList{"auto", "teal", "lilac", "apricot"}.contains(accent))
        accent = "auto";
    bool floating = true;
    QFile state(m_directory + "/window-state.json");
    if (state.size() <= 1024 * 1024 && state.open(QIODevice::ReadOnly)) {
        const auto document = QJsonDocument::fromJson(state.readAll()).object();
        if (document.value("version").toInt() == 1) {
            for (const auto &entry : document.value("windows").toArray()) {
                const auto window = entry.toObject();
                if (window.value("pid").toInteger() == QCoreApplication::applicationPid()) {
                    floating = window.value("floating").toBool(true);
                    break;
                }
            }
        }
    }
    QVariantMap lightPalette, darkPalette;
    QFile theme(m_directory + "/theme.json");
    if (theme.size() < 131072 && theme.open(QIODevice::ReadOnly)) {
        const auto data = QJsonDocument::fromJson(theme.readAll()).object();
        auto light = data.value("light").toObject().toVariantMap();
        auto darkColors = data.value("dark").toObject().toVariantMap();
        bool valid = data.value("version").toInt() == 1;
        for (const auto *role :
             {"primary", "onPrimary", "primaryContainer", "secondary", "secondaryContainer",
              "tertiary", "background", "surface", "surfaceContainer", "surfaceElevated", "outline",
              "textPrimary", "textSecondary", "textDisabled", "shadow", "warning", "success"})
            valid = valid && QColor(light.value(role).toString()).isValid() &&
                    QColor(darkColors.value(role).toString()).isValid();
        if (valid) {
            lightPalette = light;
            darkPalette = darkColors;
        }
    }
    QSettings kde(QFileInfo(m_directory).dir().filePath("kdeglobals"), QSettings::IniFormat);
    const bool reducedMotion = kde.value("KDE/AnimationDurationFactor", 1.0).toDouble() == 0.0;
    // Follow the closest existing parent until owoDE first creates its config.
    QString parent = m_directory;
    while (!QFileInfo::exists(parent) && QDir(parent).cdUp())
        parent = QFileInfo(parent).dir().absolutePath();
    for (const auto &path :
         {parent, m_directory, m_directory + "/shell.conf", m_directory + "/lockscreen.conf",
          m_directory + "/window-state.json", m_directory + "/theme.json", kde.fileName()})
        if (QFileInfo::exists(path) && !m_watcher.files().contains(path) &&
            !m_watcher.directories().contains(path))
            m_watcher.addPath(path);
    if (m_dark != dark || m_chinese != chinese || m_wallpaper != wallpaper ||
        m_floating != floating || m_reducedMotion != reducedMotion ||
        m_lightPalette != lightPalette || m_darkPalette != darkPalette ||
        m_accentChoice != accent) {
        m_accentChoice = accent;
        m_lightPalette = lightPalette;
        m_darkPalette = darkPalette;
        m_dark = dark;
        m_chinese = chinese;
        m_wallpaper = wallpaper;
        m_floating = floating;
        m_reducedMotion = reducedMotion;
        emit changed();
    }
}
} // namespace owode
