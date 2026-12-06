// SPDX-License-Identifier: GPL-3.0-or-later
#include "KWinWindowManagerBackend.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUuid>
#include <algorithm>
#include <cmath>
#include <utility>

static void initializeKWinScripts() { Q_INIT_RESOURCE(owode_kwin_scripts); }

namespace klde {
namespace {
QString jsonString(const QString &text) {
    const auto array = QJsonDocument(QJsonArray{text}).toJson(QJsonDocument::Compact);
    return QString::fromUtf8(array.mid(1, array.size() - 2));
}
QDBusMessage scriptingCall(const QString &owner, const QString &method) {
    return QDBusMessage::createMethodCall(owner, "/Scripting", "org.kde.kwin.Scripting", method);
}
bool validId(const QString &id) {
    static const QRegularExpression uuid(
        QStringLiteral(R"(^\{?[a-fA-F0-9]{8}(?:-[a-fA-F0-9]{4}){3}-[a-fA-F0-9]{12}\}?$)"));
    return uuid.match(id).hasMatch();
}
QVariantMap findById(const QVariantList &items, const QString &id) {
    for (const auto &item : items) {
        const auto data = item.toMap();
        if (data.value("id").toString() == id)
            return data;
    }
    return {};
}
} // namespace

KWinWindowManagerBackend::KWinWindowManagerBackend(QObject *parent)
    : WindowManagerBackend(parent), m_watcher("org.kde.KWin", QDBusConnection::sessionBus(),
                                              QDBusServiceWatcher::WatchForOwnerChange, this) {
    initializeKWinScripts();
    m_stateDirectory = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/owode";
    constexpr int legacyScrollingLayout = 3;
    bool migrated = false;
    {
        QFile policy(m_stateDirectory + "/layouts.json");
        if (policy.size() <= 131072 && policy.open(QIODevice::ReadOnly)) {
            const auto layouts = QJsonDocument::fromJson(policy.readAll()).object();
            for (auto it = layouts.begin(); it != layouts.end(); ++it) {
                if (!validId(it.key()))
                    continue;
                const auto mode = it.value().toInt(-1);
                if (mode == legacyScrollingLayout) {
                    m_layoutModes.insert(it.key(), ClassicTiling);
                    migrated = true;
                } else if (mode == Floating || mode == ClassicTiling) {
                    m_layoutModes.insert(it.key(), mode);
                }
            }
        }
    }
    if (migrated)
        saveLayoutPolicy();
    m_objectPath = "/org/owode/KWinBridge/i" + QUuid::createUuid().toString(QUuid::Id128);
    m_deadline.setSingleShot(true);
    m_deadline.setInterval(10000);
    connect(&m_deadline, &QTimer::timeout, this, [this] {
        unloadScript(m_owner, m_reporter);
        m_reporter.clear();
        clearState(QStringLiteral("KWin scripting handshake timed out"));
    });
    connect(
        &m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
        [this](const QString &, const QString &, const QString &owner) { ownerChanged(owner); });
}
KWinWindowManagerBackend::~KWinWindowManagerBackend() {
    if (m_registered)
        QFile::remove(m_stateDirectory + "/window-state.json");
    unloadScript(m_owner, m_reporter);
    for (const auto &name : m_commands.keys())
        unloadScript(m_owner, name);
    if (m_registered)
        QDBusConnection::sessionBus().unregisterObject(m_objectPath);
}
void KWinWindowManagerBackend::invoke(const QDBusMessage &message,
                                      std::function<void(const QDBusMessage &)> handler) {
    auto pending = std::make_unique<QDBusPendingCallWatcher>(
        QDBusConnection::sessionBus().asyncCall(message, 3000));
    auto *watcher = pending.get();
    m_pending.push_back(std::move(pending));
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, handler = std::move(handler)](QDBusPendingCallWatcher *finished) {
                const auto result = finished->reply();
                QTimer::singleShot(0, this, [this, finished] {
                    std::erase_if(m_pending, [finished](const auto &entry) {
                        return entry.get() == finished;
                    });
                });
                handler(result);
            });
}
QString KWinWindowManagerBackend::scriptSource(const QString &file) const {
    QFile source(QStringLiteral(":/owode/") + file);
    if (!source.open(QIODevice::ReadOnly))
        return {};
    const auto workspaceShortcuts =
        QJsonDocument(m_workspaceBindings).toJson(QJsonDocument::Compact);
    return QString::fromUtf8(source.readAll())
        .replace("@DESTINATION@", jsonString(QDBusConnection::sessionBus().baseService()))
        .replace("@OBJECT_PATH@", jsonString(m_objectPath))
        .replace("@TOKEN@", jsonString(m_token))
        .replace("@WORKSPACE_SHORTCUTS@", QString::fromUtf8(workspaceShortcuts));
}
void KWinWindowManagerBackend::start(bool managedSession, const QVariantList &workspaceBindings) {
    if (m_started)
        return;
    m_started = true;
    m_managedSession = managedSession;
    if (m_managedSession)
        m_workspaceBindings = QJsonArray::fromVariantList(workspaceBindings);
    auto bus = QDBusConnection::sessionBus();
    if (QGuiApplication::platformName() != "wayland" || !m_scripts.isValid() ||
        !bus.registerObject(m_objectPath, this, QDBusConnection::ExportScriptableSlots)) {
        clearState(QStringLiteral("Wayland and a private scripting callback are required"));
        return;
    }
    m_registered = true;
    auto message = QDBusMessage::createMethodCall("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                                  "org.freedesktop.DBus", "GetNameOwner");
    message << QStringLiteral("org.kde.KWin");
    const auto generation = m_generation;
    invoke(message, [this, generation](const QDBusMessage &response) {
        const QDBusPendingReply<QString> reply = response;
        if (generation == m_generation)
            ownerChanged(reply.isError() ? QString{} : reply.value());
    });
}
void KWinWindowManagerBackend::ownerChanged(const QString &owner) {
    if (!m_registered)
        return;
    m_ready = false;
    ++m_generation;
    m_deadline.stop();
    unloadScript(m_owner, m_reporter);
    for (const auto &name : m_commands.keys())
        unloadScript(m_owner, name);
    const bool hadCommands = !m_commands.isEmpty();
    m_commands.clear();
    m_commandQueue.clear();
    m_activeCommand.clear();
    if (hadCommands)
        emit pendingRequestsChanged();
    m_reporter.clear();
    m_owner = owner;
    m_version.clear();
    m_sequence = 0;
    m_token = QUuid::createUuid().toString(QUuid::Id128);
    clearState(owner.isEmpty() ? QStringLiteral("KWin is unavailable")
                               : QStringLiteral("Probing KWin scripting capabilities"));
    if (owner.isEmpty())
        return;
    const auto generation = m_generation;
    const auto message =
        QDBusMessage::createMethodCall(owner, "/KWin", "org.kde.KWin", "supportInformation");
    invoke(message, [this, generation](const QDBusMessage &response) {
        const QDBusPendingReply<QString> reply = response;
        if (generation != m_generation)
            return;
        const QRegularExpression version(
            QStringLiteral(R"(^KWin version: (6\.(3|6|7|8)\.\d+)[^\r\n]*$)"),
            QRegularExpression::MultilineOption);
        const auto match = version.match(reply.isError() ? QString{} : reply.value());
        if (!match.hasMatch()) {
            clearState(QStringLiteral("Supported KWin scripting profiles are 6.3, 6.6, 6.7 and 6.8"));
            return;
        }
        m_version = match.captured(1);
        // The managed session supervisor can unload this reporter after a
        // crash. A fresh callback path and token still belong to each process.
        m_reporter =
            m_managedSession ? QStringLiteral("owode-managed-state") : "owode-state-" + m_token;
        m_deadline.start();
        loadScript(m_reporter, true, scriptSource("kwin-state.js").toUtf8());
    });
}
void KWinWindowManagerBackend::clearState(const QString &diagnostic) {
    m_ready = false;
    QFile::remove(m_stateDirectory + "/window-state.json");
    m_publishedLayouts.clear();
    const bool migrationInterrupted = m_migration.has_value();
    m_migration.reset();
    m_diagnostic = diagnostic;
    m_workspaces.clear();
    m_windows.clear();
    m_activeWorkspace.clear();
    emit workspacesChanged();
    emit windowsChanged();
    emit activeWorkspaceChanged();
    emit capabilitiesChanged();
    if (migrationInterrupted)
        emit requestRejected(tr("KWin went away before confirming the window move"));
}
QVariantMap KWinWindowManagerBackend::capabilities() const {
    return {{"mock", false},
            {"available", m_ready},
            {"engine", "upstream-kwin6-script"},
            {"engineVersion", m_version},
            {"diagnostic", m_diagnostic},
            {"workspaceActivation", m_ready},
            {"workspaceManagement", m_ready},
            {"windowActivation", m_ready},
            {"windowClose", m_ready},
            {"moveWindow", m_ready},
            {"workspaceLayouts", m_ready},
            {"perWindowFloating", false},
            {"layoutMigration", m_ready},
            {"windowRules", false},
            {"rememberGeometry", false}};
}
void KWinWindowManagerBackend::loadScript(const QString &name, bool reporter,
                                          const QByteArray &source) {
    const auto path = m_scripts.filePath(name + ".js");
    QFile file(path);
    if (source.isEmpty() || !file.open(QIODevice::WriteOnly) ||
        file.write(source) != source.size()) {
        if (reporter)
            clearState(QStringLiteral("Could not stage the owned KWin script"));
        else
            finishCommand(name, false);
        return;
    }
    file.close();
    const auto owner = m_owner;
    const auto generation = m_generation;
    auto message = scriptingCall(owner, "loadScript");
    message << path << name;
    invoke(message, [this, owner, generation, name, reporter](const QDBusMessage &response) {
        const QDBusPendingReply<int> reply = response;
        if (generation != m_generation) {
            unloadScript(owner, name);
            return;
        }
        if (reply.isError() || reply.value() < 0) {
            if (reporter)
                clearState(QStringLiteral("KWin refused the owned state script"));
            else
                finishCommand(name, false);
            return;
        }
        auto run = QDBusMessage::createMethodCall(
            owner, "/Scripting/Script" + QString::number(reply.value()), "org.kde.kwin.Script",
            "run");
        invoke(run, [this, generation, reporter, name](const QDBusMessage &response) {
            const QDBusPendingReply<> result = response;
            if (generation == m_generation && result.isError()) {
                unloadScript(m_owner, name);
                if (reporter)
                    clearState(QStringLiteral("KWin state script failed to start"));
                else
                    finishCommand(name, false);
            }
        });
    });
}
void KWinWindowManagerBackend::unloadScript(const QString &owner, const QString &name) {
    if (owner.isEmpty() || name.isEmpty())
        return;
    auto message = scriptingCall(owner, "unloadScript");
    message << name;
    QDBusConnection::sessionBus().asyncCall(message, 1000);
}
bool KWinWindowManagerBackend::trusted(const QString &token) const {
    return calledFromDBus() && message().service() == m_owner && !m_owner.isEmpty() &&
           !m_reporter.isEmpty() && token == m_token;
}
void KWinWindowManagerBackend::shortcutActivated(const QString &token, const QString &action) {
    if (!trusted(token))
        return;
    const bool registered =
        std::any_of(m_workspaceBindings.cbegin(), m_workspaceBindings.cend(),
                    [&action](const QJsonValue &binding) {
                        return binding.toObject().value("id").toString() == action;
                    });
    if (action == "launcher" || registered)
        emit nativeShortcutActivated(action);
}
QString KWinWindowManagerBackend::layoutPolicy(const QString &token) {
    if (!trusted(token))
        return {};
    return QString::fromUtf8(
        QJsonDocument(QJsonObject{{"layouts", m_layoutModes}}).toJson(QJsonDocument::Compact));
}
bool KWinWindowManagerBackend::snapshot(const QString &token, const QString &json) {
    if (!trusted(token) || json.toUtf8().size() > 1'048'576)
        return false;
    const auto data = QJsonDocument::fromJson(json.toUtf8()).object();
    const auto desktops = data.value("desktops").toArray();
    const auto windows = data.value("windows").toArray();
    const auto sequence = data.value("sequence").toInteger();
    const auto current = data.value("currentDesktop").toString();
    if (data.value("schema").toInt() != 1 || sequence <= m_sequence || desktops.isEmpty() ||
        desktops.size() > 128 || windows.size() > 2048)
        return false;
    QVariantList nextDesktops;
    QVariantList nextWindows;
    QSet<QString> ids;
    for (const auto &item : desktops) {
        const auto desktop = item.toObject();
        const auto id = desktop.value("id").toString();
        if (!validId(id) || ids.contains(id))
            return false;
        ids.insert(id);
        nextDesktops.append(QVariantMap{{"id", id},
                                        {"name", QString::number(nextDesktops.size() + 1)},
                                        {"displayName", desktop.value("name").toString().left(256)},
                                        {"layout", desktop.value("layout").toInt(Floating)},
                                        {"layoutKnown", true}});
    }
    if (!ids.contains(current))
        return false;
    QSet<QString> windowIds;
    for (const auto &item : windows) {
        const auto window = item.toObject();
        const auto id = window.value("id").toString();
        if (!validId(id) || windowIds.contains(id))
            return false;
        windowIds.insert(id);
        QStringList membership;
        for (const auto &desktop : window.value("desktops").toArray()) {
            if (!ids.contains(desktop.toString()))
                return false;
            membership.append(desktop.toString());
        }
        // Compositor-global logical coordinates; absent or invalid means unknown.
        const auto frame = window.value("geometry").toObject();
        const QRectF geometry(frame.value("x").toDouble(), frame.value("y").toDouble(),
                              frame.value("width").toDouble(), frame.value("height").toDouble());
        const bool geometryKnown = geometry.isValid() && geometry.width() <= 65536 &&
                                   geometry.height() <= 65536 && std::abs(geometry.x()) <= 65536 &&
                                   std::abs(geometry.y()) <= 65536;
        nextWindows.append(QVariantMap{
            {"id", id},
            {"applicationId", window.value("applicationId").toString().left(1024)},
            {"resourceClass", window.value("resourceClass").toString().left(512)},
            {"resourceName", window.value("resourceName").toString().left(512)},
            {"title", window.value("title").toString().left(2048)},
            {"active", window.value("active").toBool()},
            {"minimized", window.value("minimized").toBool()},
            {"pid", window.value("pid").toInteger()},
            {"floating", window.value("floating").toBool(true)},
            {"layout", window.value("layout").toInt(Floating)},
            {"closeable", window.value("closeable").toBool()},
            {"canMigrate", window.value("canMigrate").toBool() && membership.size() == 1},
            {"workspaceIds", membership},
            {"workspaceId", membership.value(0)},
            {"onAllWorkspaces", membership.isEmpty()},
            {"fullScreen", window.value("fullScreen").toBool()},
            {"output", window.value("output").toString().left(256)},
            {"geometry", geometryKnown ? QVariant(geometry) : QVariant()}});
    }
    m_sequence = sequence;
    m_deadline.stop();
    const bool newlyReady = !m_ready;
    m_ready = true;
    m_diagnostic.clear();
    if (m_workspaces != nextDesktops) {
        m_workspaces = nextDesktops;
        emit workspacesChanged();
    }
    if (m_windows != nextWindows) {
        m_windows = nextWindows;
        emit windowsChanged();
    }
    if (m_activeWorkspace != current) {
        m_activeWorkspace = current;
        emit activeWorkspaceChanged();
    }
    if (newlyReady)
        emit capabilitiesChanged();
    publishApplicationLayouts();
    confirmMigration();
    return true;
}
void KWinWindowManagerBackend::publishApplicationLayouts() {
    QJsonArray windows;
    for (const auto &entry : std::as_const(m_windows)) {
        const auto window = entry.toMap();
        windows.append(QJsonObject{{"pid", window.value("pid").toLongLong()},
                                   {"applicationId", window.value("applicationId").toString()},
                                   {"floating", window.value("floating").toBool()},
                                   {"layout", window.value("layout").toInt()}});
    }
    const auto data = QJsonDocument(QJsonObject{{"version", 1}, {"windows", windows}})
                          .toJson(QJsonDocument::Compact);
    if (data == m_publishedLayouts && QFile::exists(m_stateDirectory + "/window-state.json"))
        return;
    if (!QDir().mkpath(m_stateDirectory))
        return;
    QSaveFile file(m_stateDirectory + "/window-state.json");
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    if (file.write(data) == data.size() && file.commit())
        m_publishedLayouts = data;
}
bool KWinWindowManagerBackend::contains(const QVariantList &items, const QString &id) const {
    return std::any_of(items.cbegin(), items.cend(), [&id](const QVariant &item) {
        return item.toMap().value("id").toString() == id;
    });
}
bool KWinWindowManagerBackend::rejectUnavailable() {
    emit requestRejected(tr("The window manager could not perform that action"));
    return false;
}
bool KWinWindowManagerBackend::request(const QString &operation, const QString &id,
                                       const QString &destination, const QJsonObject &details) {
    if (!m_ready || m_commands.size() >= 8)
        return rejectUnavailable();
    const auto name = "owode-command-" + QUuid::createUuid().toString(QUuid::Id128);
    const bool desktopCommand = operation == "workspace" || operation == "rename-workspace" ||
                                operation == "remove-workspace" || operation == "create-workspace";
    QJsonObject command = details;
    command.insert("id", name);
    command.insert("operation", operation);
    command.insert("window", desktopCommand ? QString{} : id);
    command.insert("desktop", desktopCommand ? id : destination);
    command.insert("name", desktopCommand ? destination : QString{});
    const auto source =
        scriptSource("kwin-command.js")
            .replace("@COMMAND@",
                     QString::fromUtf8(QJsonDocument(command).toJson(QJsonDocument::Compact)));
    m_commands.insert(name, source);
    m_commandQueue.append(name);
    if (operation == "migrate" || operation == "migrate-new")
        m_migration = Migration{name,
                                id,
                                details.value("source").toString(),
                                destination,
                                static_cast<LayoutMode>(details.value("layout").toInt()),
                                operation == "migrate-new"};
    emit pendingRequestsChanged();
    startNextCommand();
    return true; // Acceptance is distinct from execution and confirmed state.
}
void KWinWindowManagerBackend::startNextCommand() {
    if (!m_ready || !m_activeCommand.isEmpty() || m_commandQueue.isEmpty())
        return;
    const auto name = m_commandQueue.takeFirst();
    m_activeCommand = name;
    const auto generation = m_generation;
    loadScript(name, false, m_commands.value(name).toUtf8());
    QTimer::singleShot(5000, this, [this, generation, name] {
        if (generation == m_generation && m_activeCommand == name)
            finishCommand(name, false);
    });
}
void KWinWindowManagerBackend::finishCommand(const QString &id, bool accepted) {
    if (!m_commands.remove(id))
        return;
    m_commandQueue.removeAll(id);
    if (m_activeCommand == id)
        m_activeCommand.clear();
    unloadScript(m_owner, id);
    QFile::remove(m_scripts.filePath(id + ".js"));
    if (m_migration && m_migration->command == id) {
        if (accepted) {
            m_migration->accepted = true;
            confirmMigration();
            QTimer::singleShot(2500, this, [this, id] {
                if (m_migration && m_migration->command == id) {
                    m_migration.reset();
                    emit requestRejected(tr("KWin did not confirm the window's new workspace"));
                }
            });
        } else {
            m_migration.reset();
        }
    }
    emit pendingRequestsChanged();
    if (!accepted)
        emit requestRejected(tr("The window manager could not perform that action"));
    startNextCommand();
}
void KWinWindowManagerBackend::confirmMigration() {
    if (!m_migration || !m_migration->accepted)
        return;
    const auto workspace = findById(m_workspaces, m_migration->destination);
    if (workspace.isEmpty() || workspace.value("layout").toInt() != m_migration->mode)
        return;
    if (m_migration->creatingWorkspace) {
        // The workspace was created, and the KWin reporter has now applied
        // its layout. Moving sooner would briefly treat the window as floating.
        const auto migration = *m_migration;
        m_migration.reset();
        request("migrate", migration.window, migration.destination,
                {{"source", migration.source}, {"layout", int(migration.mode)}});
        return;
    }
    const auto window = findById(m_windows, m_migration->window);
    if (window.value("workspaceIds").toStringList() == QStringList{m_migration->destination}) {
        m_migration.reset();
        emit windowMigrated(window, workspace);
    }
}
bool KWinWindowManagerBackend::migrationWorkspaceCreated(const QString &token, const QString &id,
                                                         const QString &workspace) {
    if (!trusted(token) || !m_migration || m_activeCommand != id || m_migration->command != id ||
        !m_migration->destination.isEmpty() || !validId(workspace))
        return false;
    if (m_migration->mode != Floating) {
        const auto previous = m_layoutModes;
        m_layoutModes.insert(workspace, int(m_migration->mode));
        if (!saveLayoutPolicy()) {
            m_layoutModes = previous;
            return false;
        }
        refreshLayoutPolicy();
    }
    m_migration->destination = workspace;
    return true;
}
void KWinWindowManagerBackend::commandFinished(const QString &token, const QString &id,
                                               bool accepted) {
    if (trusted(token) && m_activeCommand == id)
        finishCommand(id, accepted);
}
bool KWinWindowManagerBackend::activateWorkspace(const QString &id) {
    return contains(m_workspaces, id) ? request("workspace", id) : rejectUnavailable();
}
bool KWinWindowManagerBackend::activateWindow(const QString &id) {
    return contains(m_windows, id) ? request("activate", id) : rejectUnavailable();
}
bool KWinWindowManagerBackend::closeWindow(const QString &id) {
    return contains(m_windows, id) ? request("close", id) : rejectUnavailable();
}
bool KWinWindowManagerBackend::moveWindow(const QString &id, const QString &workspaceId) {
    return contains(m_windows, id) && contains(m_workspaces, workspaceId)
               ? request("move", id, workspaceId)
               : rejectUnavailable();
}
bool KWinWindowManagerBackend::migrateWindowToLayout(const QString &id, LayoutMode mode) {
    return migrate(id, mode, {});
}
bool KWinWindowManagerBackend::createWorkspaceAndMigrate(const QString &id, const QString &source,
                                                         LayoutMode mode) {
    return validId(source) ? migrate(id, mode, source) : rejectUnavailable();
}
bool KWinWindowManagerBackend::migrate(const QString &id, LayoutMode mode,
                                       const QString &confirmedSource) {
    const auto window = findById(m_windows, id);
    if (!m_ready || m_migration || !window.value("canMigrate").toBool() ||
        (mode != Floating && mode != ClassicTiling))
        return rejectUnavailable();

    const auto source = window.value("workspaceId").toString();
    if (!confirmedSource.isEmpty() && confirmedSource != source)
        return rejectUnavailable();
    if (m_layoutModes.value(source).toInt(Floating) == mode)
        return false; // No move and no success feedback.

    QStringList order;
    for (const auto &item : std::as_const(m_workspaces))
        order.append(item.toMap().value("id").toString());
    const auto origin = order.indexOf(source);
    if (origin < 0)
        return rejectUnavailable();
    for (qsizetype distance = 1; distance < order.size(); ++distance) {
        // At the same distance, try the right workspace first.
        for (const auto index : {origin + distance, origin - distance}) {
            if (index < 0 || index >= order.size())
                continue;
            const auto target = order.at(index);
            if (m_layoutModes.value(target).toInt(Floating) == mode)
                return request("migrate", id, target, {{"source", source}, {"layout", int(mode)}});
        }
    }
    if (order.size() >= 20) {
        emit requestRejected(
            tr("No workspace uses that layout and the workspace limit was reached"));
        return false;
    }
    if (!confirmedSource.isEmpty())
        return request("migrate-new", id, {}, {{"source", source}, {"layout", int(mode)}});
    emit migrationNeedsWorkspace(id, source, int(mode));
    return false;
}
bool KWinWindowManagerBackend::createWorkspace(const QString &name) {
    if (!m_ready || m_workspaces.size() >= 20 || name.trimmed().size() > 80 ||
        name.contains(QChar::Null))
        return rejectUnavailable();
    return request("create-workspace", {}, name.trimmed());
}
bool KWinWindowManagerBackend::renameWorkspace(const QString &id, const QString &name) {
    const auto text = name.trimmed();
    if (!m_ready || !contains(m_workspaces, id) || text.isEmpty() || text.size() > 80 ||
        text.contains(QChar::Null))
        return rejectUnavailable();
    return request("rename-workspace", id, text);
}
bool KWinWindowManagerBackend::removeWorkspace(const QString &id) {
    if (!m_ready || m_workspaces.size() <= 1 || !contains(m_workspaces, id))
        return rejectUnavailable();
    return request("remove-workspace", id);
}
bool KWinWindowManagerBackend::saveLayoutPolicy() {
    if (!QDir().mkpath(m_stateDirectory))
        return false;
    QSaveFile file(m_stateDirectory + "/layouts.json");
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    if (file.write(QJsonDocument(m_layoutModes).toJson(QJsonDocument::Compact)) < 0)
        return false;
    return file.commit();
}
bool KWinWindowManagerBackend::refreshLayoutPolicy() {
    auto message = QDBusMessage::createMethodCall(m_owner, "/KWin", "org.kde.KWin", "reconfigure");
    invoke(message, [this](const QDBusMessage &response) {
        if (response.type() == QDBusMessage::ErrorMessage)
            rejectUnavailable();
    });
    return true;
}
bool KWinWindowManagerBackend::setWorkspaceLayout(const QString &id, LayoutMode mode) {
    if (!m_ready || m_migration || !contains(m_workspaces, id) ||
        (mode != Floating && mode != ClassicTiling))
        return rejectUnavailable();
    const auto previous = m_layoutModes;
    m_layoutModes.insert(id, static_cast<int>(mode));
    if (!saveLayoutPolicy()) {
        m_layoutModes = previous;
        return rejectUnavailable();
    }
    return refreshLayoutPolicy();
}
bool KWinWindowManagerBackend::setWindowFloating(const QString &id, bool floating) {
    return floating ? migrateWindowToLayout(id, Floating) : rejectUnavailable();
}
bool KWinWindowManagerBackend::applyWindowRule(const WindowRule &) { return rejectUnavailable(); }
} // namespace klde
