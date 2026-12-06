// SPDX-License-Identifier: GPL-3.0-or-later
#include "TransferNotification.h"
#include <KJob>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace owode {
namespace {
const QString service = QStringLiteral("org.freedesktop.Notifications");
const QString path = QStringLiteral("/org/freedesktop/Notifications");
}

TransferNotification::TransferNotification(KJob *job, const QString &title,
                                           const QString &cancelLabel)
    : QObject(QCoreApplication::instance()), m_job(job),
      m_serviceWatcher(service, QDBusConnection::sessionBus()),
      m_title(title), m_cancelLabel(cancelLabel) {
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_started) {
            publish();
        } else {
            m_started = true;
            resolveOwner();
        }
    });
    connect(&m_serviceWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                if (!m_started)
                    return;
                m_ownerKnown = true;
                m_nextOwner = owner;
                publish();
            });
    connect(job, &KJob::percentChanged, this, [this](KJob *, unsigned long percent) {
        if (percent > 100)
            return;
        m_progress = static_cast<int>(percent);
        if (m_id && !m_pending && !m_timer.isActive() && m_progress != m_sent)
            m_timer.start(350);
    });
    connect(job, &KJob::result, this, &TransferNotification::finish);
    connect(job, &QObject::destroyed, this, &TransferNotification::finish);
    m_timer.start(700);
}

void TransferNotification::resolveOwner() {
    auto request = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
                                                  QStringLiteral("/org/freedesktop/DBus"),
                                                  QStringLiteral("org.freedesktop.DBus"),
                                                  QStringLiteral("GetNameOwner"));
    request.setArguments({service});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request, 3000),
                                                this);
    m_pending = true;
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<QString> reply = *watcher;
        watcher->deleteLater();
        m_pending = false;
        if (!m_job) {
            finish();
            return;
        }
        if (!m_ownerKnown && !reply.isError())
            m_nextOwner = reply.value();
        publish();
    });
}

void TransferNotification::publish() {
    if (!m_job || m_pending)
        return;
    if (m_owner != m_nextOwner) {
        closeNotification();
        auto bus = QDBusConnection::sessionBus();
        if (!m_owner.isEmpty()) {
            bus.disconnect(m_owner, path, service, QStringLiteral("ActionInvoked"),
                           this, SLOT(actionInvoked(uint,QString,QDBusMessage)));
            bus.disconnect(m_owner, path, service, QStringLiteral("NotificationClosed"),
                           this, SLOT(notificationClosed(uint,uint,QDBusMessage)));
        }
        m_owner = m_nextOwner;
        m_sent = -2;
        if (!m_owner.isEmpty()) {
            // Actions and notification IDs belong to this instance of the server.
            bus.connect(m_owner, path, service, QStringLiteral("ActionInvoked"),
                        this, SLOT(actionInvoked(uint,QString,QDBusMessage)));
            bus.connect(m_owner, path, service, QStringLiteral("NotificationClosed"),
                        this, SLOT(notificationClosed(uint,uint,QDBusMessage)));
        }
    }
    if (m_owner.isEmpty() || m_progress == m_sent)
        return;
    QVariantMap hints{{"desktop-entry", QStringLiteral("org.owode.Files")},
                      {"resident", true}, {"x-owode-close-on-sender-exit", true}};
    if (!m_id && m_everPublished)
        hints.insert(QStringLiteral("x-owode-restore-task"), true);
    if (m_progress >= 0)
        hints.insert(QStringLiteral("value"), m_progress);
    auto request = QDBusMessage::createMethodCall(m_owner, path, service, QStringLiteral("Notify"));
    request.setArguments({QStringLiteral("owoDE Files"), m_id, QStringLiteral("folder"),
                          m_title, QString{}, QStringList{QStringLiteral("cancel"), m_cancelLabel},
                          hints, 0});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request, 3000),
                                                 this);
    m_sent = m_progress;
    m_pending = true;
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<uint> reply = *watcher;
        watcher->deleteLater();
        m_pending = false;
        if (!reply.isError() && reply.value()) {
            m_id = reply.value();
            m_everPublished = true;
        }
        if (!m_job)
            finish();
        else if (m_owner != m_nextOwner)
            publish();
        else if (m_id && m_progress != m_sent)
            m_timer.start(350);
    });
}

void TransferNotification::finish() {
    m_job.clear();
    m_timer.stop();
    if (m_pending)
        return; // A late Notify reply may still contain an ID to close.
    closeNotification();
    deleteLater();
}

void TransferNotification::closeNotification() {
    if (!m_id)
        return;
    auto request = QDBusMessage::createMethodCall(m_owner, path, service,
                                                  QStringLiteral("CloseNotification"));
    request.setArguments({m_id});
    QDBusConnection::sessionBus().asyncCall(request);
    m_id = 0;
}

void TransferNotification::notificationClosed(uint id, uint reason, const QDBusMessage &message) {
    Q_UNUSED(reason)
    if (!m_id || id != m_id || message.service() != m_owner)
        return;
    m_id = 0;
    finish();
}

void TransferNotification::actionInvoked(uint id, const QString &key, const QDBusMessage &message) {
    if (m_job && m_id && id == m_id && m_owner == m_nextOwner &&
        message.service() == m_owner && key == QLatin1String("cancel"))
        m_job->kill(KJob::EmitResult);
}
} // namespace owode
