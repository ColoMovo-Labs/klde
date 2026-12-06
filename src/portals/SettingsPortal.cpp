// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsPortal.h"
#include <QDBusMetaType>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <utility>

namespace klde {
namespace {
const auto appearanceNamespace = QStringLiteral("org.freedesktop.appearance");
const auto gnomeInterfaceNamespace = QStringLiteral("org.gnome.desktop.interface");

bool matchesNamespace(const QString &pattern, const QString &target) {
    if (pattern.isEmpty() || pattern == QLatin1StringView("*") || pattern == target)
        return true;
    return pattern.endsWith(QLatin1StringView(".*")) && target.startsWith(pattern.chopped(1));
}
} // namespace
void registerPortalTypes() { qDBusRegisterMetaType<PortalSettings>(); }
SettingsPortal::SettingsPortal(QString directory, QObject *parent)
    : QObject(parent), m_directory(std::move(directory)) {
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &SettingsPortal::reload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &SettingsPortal::reload);
    reload();
}
void SettingsPortal::reload() {
    // Watch both directories and settings files so atomic replacements AND
    // in-place writes immediately refresh portal state.
    for (const auto &path :
         {m_directory, m_directory + "/owode", QFileInfo(m_directory).dir().absolutePath()}) {
        if (QFileInfo(path).isDir() && !m_watcher.directories().contains(path))
            m_watcher.addPath(path);
    }
    for (const auto &file : {m_directory + "/kdeglobals", m_directory + "/owode/lockscreen.conf"}) {
        if (QFileInfo::exists(file) && !m_watcher.files().contains(file))
            m_watcher.addPath(file);
    }
    QSettings colors(m_directory + "/kdeglobals", QSettings::IniFormat);
    QSettings snapshot(m_directory + "/owode/lockscreen.conf", QSettings::IniFormat);
    const auto scheme = colors.value("ColorScheme").toString();
    const bool dark = scheme.isEmpty() ? snapshot.value("Appearance/darkMode", false).toBool()
                                       : scheme.contains("dark", Qt::CaseInsensitive);
    const bool reduced = colors.value("KDE/AnimationDurationFactor", 1.0).toDouble() == 0.0;
    const QVariantMap nextAppearance{
        {"color-scheme", dark ? 1u : 2u}, {"contrast", 0u}, {"reduced-motion", reduced ? 1u : 0u}};
    const QVariantMap nextGnome{
        {"color-scheme", dark ? QStringLiteral("prefer-dark") : QStringLiteral("prefer-light")},
        {"gtk-theme", QStringLiteral("Adwaita")},
        {"enable-animations", !reduced}};
    const auto previousAppearance = m_appearance;
    const auto previousGnome = m_gnomeInterface;
    m_appearance = nextAppearance;
    m_gnomeInterface = nextGnome;
    for (auto it = nextAppearance.cbegin(); it != nextAppearance.cend(); ++it) {
        if (previousAppearance.value(it.key()) != it.value())
            emit SettingChanged(appearanceNamespace, it.key(), QDBusVariant(it.value()));
    }
    for (auto it = nextGnome.cbegin(); it != nextGnome.cend(); ++it) {
        if (previousGnome.value(it.key()) != it.value())
            emit SettingChanged(gnomeInterfaceNamespace, it.key(), QDBusVariant(it.value()));
    }
}
PortalSettings SettingsPortal::ReadAll(const QStringList &namespaces) const {
    PortalSettings result;
    const auto check = [&](const QString &ns) {
        if (namespaces.isEmpty())
            return true;
        for (const auto &pattern : namespaces) {
            if (matchesNamespace(pattern, ns))
                return true;
        }
        return false;
    };
    if (check(appearanceNamespace))
        result.insert(appearanceNamespace, m_appearance);
    if (check(gnomeInterfaceNamespace))
        result.insert(gnomeInterfaceNamespace, m_gnomeInterface);
    return result;
}
QDBusVariant SettingsPortal::Read(const QString &nameSpace, const QString &key) {
    if (nameSpace == appearanceNamespace && m_appearance.contains(key))
        return QDBusVariant(m_appearance.value(key));
    if (nameSpace == gnomeInterfaceNamespace && m_gnomeInterface.contains(key))
        return QDBusVariant(m_gnomeInterface.value(key));
    if (calledFromDBus())
        sendErrorReply(QStringLiteral("org.freedesktop.portal.Error.NotFound"),
                       QStringLiteral("Unknown appearance setting"));
    return {};
}
} // namespace klde
