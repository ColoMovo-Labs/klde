// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusContext>
#include <QDBusVariant>
#include <QFileSystemWatcher>
#include <QObject>
#include <QVariantMap>

namespace klde {
using PortalSettings = QMap<QString, QVariantMap>;
// Read-only headless preferences; no display, GTK, input or authentication state.
class SettingsPortal : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Settings")
    Q_PROPERTY(uint version READ version CONSTANT)
  public:
    explicit SettingsPortal(QString directory, QObject *parent = nullptr);
    uint version() const { return 1; }
  public slots:
    klde::PortalSettings ReadAll(const QStringList &namespaces) const;
    QDBusVariant Read(const QString &nameSpace, const QString &key);
  signals:
    void SettingChanged(const QString &nameSpace, const QString &key, const QDBusVariant &value);

  private:
    void reload();
    QString m_directory;
    QFileSystemWatcher m_watcher;
    QVariantMap m_appearance;
    QVariantMap m_gnomeInterface;
};
void registerPortalTypes();
} // namespace klde
Q_DECLARE_METATYPE(klde::PortalSettings)
