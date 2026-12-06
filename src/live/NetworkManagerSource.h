// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QMetaObject>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QVariantList>

namespace klde {
class SystemStateModel;

// Projects NetworkManager into live network state and routes the Wi-Fi switch
// to it. Notifier signals are coalesced into one recomputation per event loop
// turn; the current access point is followed for signal strength.
class NetworkManagerSource final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList networks READ networks NOTIFY networksChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(bool joining READ joining NOTIFY joiningChanged)
  public:
    explicit NetworkManagerSource(SystemStateModel *state, QObject *parent = nullptr);
    void start();
    // Network-provided names are untrusted: keep printable text, bounded length.
    static QString displayName(const QString &raw);
    QVariantList networks() const { return m_networks; }
    bool scanning() const { return !m_scanningDevices.isEmpty(); }
    bool joining() const { return !m_joinDevice.isEmpty(); }
    Q_INVOKABLE void setNetworkListVisible(bool visible);
    Q_INVOKABLE void scanNetworks();
    Q_INVOKABLE bool joinNetwork(const QString &id, const QString &password = {});

  signals:
    void requestRejected(const QString &message);
    void networksChanged();
    void scanningChanged();
    void joiningChanged();

  private slots:
    void refreshPermissions();

  private:
    void schedule() { m_refresh.start(); }
    void refresh();
    void scheduleNetworks();
    void refreshNetworks();
    void wirelessScanFinished();
    void finishScan(const QString &device);
    void finishJoin(bool connected);
    bool setEnabled(bool enabled);
    SystemStateModel *m_state;
    QTimer m_refresh;
    QMetaObject::Connection m_strength;
    QString m_accessPoint;
    bool m_radioAvailable = false;
    bool m_radioPermissionDenied = false;
    unsigned m_permissionRequest = 0;
    bool m_networkListVisible = false;
    QVariantList m_networks;
    QSet<QString> m_scanningDevices;
    unsigned m_scanRequest = 0;
    QTimer m_scanDeadline;
    QString m_joinDevice;
    QString m_joinNetworkId;
    unsigned m_joinRequest = 0;
    QTimer m_joinDeadline;
};
} // namespace klde
