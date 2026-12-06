// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QPointer>
#include <QTimer>

class KJob;

namespace owode {
// One notification for the lifetime of a real KIO transfer.
class TransferNotification final : public QObject {
    Q_OBJECT
  public:
    TransferNotification(KJob *job, const QString &title, const QString &cancelLabel);

  private slots:
    void notificationClosed(uint id, uint reason, const QDBusMessage &message);
    void actionInvoked(uint id, const QString &key, const QDBusMessage &message);

  private:
    void resolveOwner();
    void publish();
    void finish();
    void closeNotification();

    QPointer<KJob> m_job;
    QTimer m_timer;
    QDBusServiceWatcher m_serviceWatcher;
    QString m_title, m_cancelLabel, m_owner, m_nextOwner;
    uint m_id = 0;
    int m_progress = -1, m_sent = -2;
    bool m_started = false;
    bool m_ownerKnown = false;
    bool m_everPublished = false;
    bool m_pending = false;
};
} // namespace owode
