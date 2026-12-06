// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "InputMethodBackend.h"
#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QTimer>

namespace klde {
class Fcitx5Backend final : public InputMethodBackend {
    Q_OBJECT
  public:
    explicit Fcitx5Backend(QObject *parent = nullptr);
    void start();
    bool configure() override;
    bool restart() override;
    bool engineAvailable() const override { return m_available; }
    bool simulated() const override { return !m_native; }
    bool switchingSupported() const override {
        return m_native && m_ready && !m_pending && !m_switching && !m_restartTimeout.isActive();
    }
    QString currentId() const override { return m_current; }
    QString indicator() const override;
    QVariantList methods() const override;
    QVariantMap capabilities() const override;
    bool openConfiguration(const QString &id) override;
    bool requestSwitch(const QString &id) override;
    bool selectPreview(const QString &id) override;
  public slots:
    void refresh() override;

  private:
    void setOwner(const QString &owner);
    void query();
    void queryCatalog(int generation);
    void queryLegacyGroup(int generation, const QVariantList &catalog);
    void queryCurrent(int generation, QVariantList methods);
    void finishQuery(int generation, bool success);
    void sendRestart(const QString &owner);
    bool restartSupported() const {
        return m_native && m_available && m_canRestart && !m_switching &&
               !m_restartTimeout.isActive();
    }
    QDBusConnection m_bus;
    QDBusServiceWatcher m_watcher;
    QTimer m_refresh;
    QTimer m_restartTimeout;
    QVariantList m_methods;
    QString m_owner;
    QString m_requested;
    QString m_restartingOwner;
    QString m_current = QStringLiteral("keyboard-us");
    int m_ownerGeneration = 0;
    bool m_native = false, m_available = false, m_ready = false;
    bool m_pending = false, m_refreshAgain = false, m_switching = false;
    bool m_wowTypePending = false, m_wowTypeAvailable = false, m_wowTypeKnown = false;
    bool m_legacyGroupApi = false;
    bool m_canRestart = false;
};
} // namespace klde
