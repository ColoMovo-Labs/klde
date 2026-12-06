// SPDX-FileCopyrightText: 2026 KLDE contributors
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDir>
#include <QIcon>
#include <QSettings>
#include <QStandardPaths>

namespace owode {
// Defaults are process-local; an explicit user choice takes precedence. Never
// write another desktop's settings just to select owoDE's default icon pack.
inline void configureIconTheme() {
    // Some QPA backends expose only :/icons without a platform-theme plugin.
    // Retain custom paths and also search the freedesktop data locations.
    auto paths = QIcon::themeSearchPaths();
    const auto append = [&paths](const QString &path) {
        if (QDir(path).exists() && !paths.contains(path))
            paths.append(path);
    };
    append(QDir::homePath() + QStringLiteral("/.icons"));
    for (const auto &location :
         QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
        append(QDir(location).filePath(QStringLiteral("icons")));
    QIcon::setThemeSearchPaths(paths);
    auto selected = qEnvironmentVariable("OWODE_ICON_THEME");
    const auto config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (selected.isEmpty()) {
        for (const auto &entry :
             {qMakePair(QStringLiteral("kdeglobals"), QStringLiteral("Icons/Theme")),
              qMakePair(QStringLiteral("gtk-4.0/settings.ini"),
                        QStringLiteral("Settings/gtk-icon-theme-name")),
              qMakePair(QStringLiteral("gtk-3.0/settings.ini"),
                        QStringLiteral("Settings/gtk-icon-theme-name"))}) {
            QSettings settings(QDir(config).filePath(entry.first), QSettings::IniFormat);
            selected = settings.value(entry.second).toString();
            if (!selected.isEmpty())
                break;
        }
    }
    if (selected.isEmpty())
        selected = QStringLiteral("Papirus");
    const auto platform = QIcon::themeName();
    if (platform != selected && !platform.isEmpty())
        QIcon::setFallbackThemeName(platform);
    QIcon::setThemeName(selected);
}
} // namespace owode
