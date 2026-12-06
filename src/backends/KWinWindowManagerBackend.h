// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "WindowManagerBackend.h"
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

class QDBusMessage;
class QDBusPendingCallWatcher;

namespace klde {
// A session-scoped, event-driven adapter. No KWin private C++ ABI is linked.
class KWinWindowManagerBackend final : public WindowManagerBackend, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.owode.KWinBridge1")
  public:
    explicit KWinWindowManagerBackend(QObject *parent = nullptr);
    ~KWinWindowManagerBackend() override;
    void start(bool managedSession = false, const QVariantList &workspaceBindings = {});
    QVariantList workspaces() const override { return m_workspaces; }
    QVariantList windows() const override { return m_windows; }
    QString activeWorkspace() const override { return m_activeWorkspace; }
    QVariantMap capabilities() const override;
    int pendingRequests() const override { return static_cast<int>(m_commands.size()); }
    bool activateWorkspace(const QString &id) override;
    bool activateWindow(const QString &id) override;
    bool closeWindow(const QString &id) override;
    bool moveWindow(const QString &id, const QString &workspaceId) override;
    bool migrateWindowToLayout(const QString &id, LayoutMode mode) override;
    bool createWorkspaceAndMigrate(const QString &id, const QString &source,
                                   LayoutMode mode) override;
    bool createWorkspace(const QString &name = {}) override;
    bool renameWorkspace(const QString &id, const QString &name) override;
    bool removeWorkspace(const QString &id) override;
    bool setWorkspaceLayout(const QString &, LayoutMode) override;
    bool setWindowFloating(const QString &, bool) override;
    bool applyWindowRule(const WindowRule &) override;

  public slots:
    Q_SCRIPTABLE bool snapshot(const QString &token, const QString &json);
    Q_SCRIPTABLE void commandFinished(const QString &token, const QString &id, bool accepted);
    Q_SCRIPTABLE void shortcutActivated(const QString &token, const QString &action);
    Q_SCRIPTABLE QString layoutPolicy(const QString &token);
    Q_SCRIPTABLE bool migrationWorkspaceCreated(const QString &token, const QString &id,
                                                const QString &workspace);

  signals:
    void nativeShortcutActivated(const QString &action);

  private:
    void ownerChanged(const QString &owner);
    void clearState(const QString &diagnostic);
    QString scriptSource(const QString &file) const;
    void invoke(const QDBusMessage &message, std::function<void(const QDBusMessage &)> handler);
    void loadScript(const QString &name, bool reporter, const QByteArray &source);
    void unloadScript(const QString &owner, const QString &name);
    void startNextCommand();
    void finishCommand(const QString &id, bool accepted);
    bool trusted(const QString &token) const;
    bool request(const QString &operation, const QString &id, const QString &destination = {},
                 const QJsonObject &details = {});
    void confirmMigration();
    bool migrate(const QString &id, LayoutMode mode, const QString &confirmedSource);
    bool rejectUnavailable();
    bool contains(const QVariantList &items, const QString &id) const;
    bool saveLayoutPolicy();
    bool refreshLayoutPolicy();
    void publishApplicationLayouts();

    QDBusServiceWatcher m_watcher;
    QTemporaryDir m_scripts;
    QTimer m_deadline;
    QString m_owner;
    QString m_token;
    QString m_objectPath;
    QString m_reporter;
    QString m_version;
    QString m_diagnostic;
    QJsonArray m_workspaceBindings;
    QHash<QString, QString> m_commands;
    QStringList m_commandQueue;
    QString m_activeCommand;
    QVariantList m_workspaces;
    QVariantList m_windows;
    QJsonObject m_layoutModes;
    struct Migration {
        QString command;
        QString window;
        QString source;
        QString destination;
        LayoutMode mode;
        bool creatingWorkspace;
        bool accepted = false;
    };
    std::optional<Migration> m_migration;
    QString m_stateDirectory;
    QByteArray m_publishedLayouts;
    QString m_activeWorkspace;
    quint64 m_generation = 0;
    qint64 m_sequence = 0;
    bool m_started = false;
    bool m_managedSession = false;
    bool m_registered = false;
    bool m_ready = false;
    // Own asynchronous calls explicitly; finished watchers are released on the
    // next event turn, never while their finished signal is being dispatched.
    std::vector<std::unique_ptr<QDBusPendingCallWatcher>> m_pending;
};
} // namespace klde
