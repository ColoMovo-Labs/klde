// SPDX-License-Identifier: GPL-3.0-or-later
#include "Fcitx5Backend.h"
#include <QDBusArgument>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QProcess>
#include <QStandardPaths>
#include <algorithm>
#include <utility>

namespace {
constexpr auto service = "org.fcitx.Fcitx5";
constexpr auto interface = "org.fcitx.Fcitx.Controller1";
constexpr auto wowType = "wowtype";
QDBusMessage request(const QString &owner, const char *method, const QVariantList &args = {}) {
    auto message = QDBusMessage::createMethodCall(owner, "/controller", interface, method);
    message.setAutoStartService(false);
    message.setArguments(args);
    return message;
}
QVariantList decodeMethods(const QVariant &value) {
    if (value.metaType() != QMetaType::fromType<QDBusArgument>())
        return {};
    const auto array = qvariant_cast<QDBusArgument>(value);
    if (array.currentSignature() != "a(sssssssbsa{sv})")
        return {};
    QVariantList result;
    array.beginArray();
    while (!array.atEnd()) {
        QString id, name, nativeName, icon, label, language, addon, layout;
        bool configurable = false;
        QVariantMap options;
        array.beginStructure();
        array >> id >> name >> nativeName >> icon >> label >> language >> addon >> configurable >>
            layout >> options;
        array.endStructure();
        if (result.size() >= 64 || id.isEmpty() || id.size() > 256 || id.contains(QChar::Null))
            continue;
        result.append(
            QVariantMap{{"id", id},
                        {"name", (nativeName.isEmpty() ? name : nativeName).left(128)},
                        {"indicator", (label.isEmpty() ? language : label).toUpper().left(6)}});
    }
    array.endArray();
    return result;
}
QVariantList decodeCatalog(const QDBusArgument &methods) {
    QVariantList catalog;
    methods.beginArray();
    while (!methods.atEnd()) {
        QString id, name, nativeName, icon, label, language;
        bool configurable = false;
        methods.beginStructure();
        methods >> id >> name >> nativeName >> icon >> label >> language >> configurable;
        methods.endStructure();
        if (!id.isEmpty() && id.size() <= 256 && catalog.size() < 4096) {
            catalog.append(
                QVariantMap{{"id", id},
                            {"name", (nativeName.isEmpty() ? name : nativeName).left(128)},
                            {"indicator", (label.isEmpty() ? language : label).toUpper().left(6)}});
        }
    }
    methods.endArray();
    return catalog;
}
bool includesMethod(const QVariantList &methods, const QString &id) {
    return std::any_of(methods.cbegin(), methods.cend(), [&id](const auto &entry) {
        return entry.toMap().value("id").toString() == id;
    });
}
} // namespace
namespace klde {
Fcitx5Backend::Fcitx5Backend(QObject *parent)
    : InputMethodBackend(parent), m_bus(QDBusConnection::sessionBus()), m_watcher(this) {
    m_refresh.setSingleShot(true);
    m_refresh.setInterval(50);
    connect(&m_refresh, &QTimer::timeout, this, &Fcitx5Backend::query);
    m_restartTimeout.setSingleShot(true);
    m_restartTimeout.setInterval(10000);
    connect(&m_restartTimeout, &QTimer::timeout, this, [this] {
        m_restartingOwner.clear();
        emit changed();
        emit restartFailed(QStringLiteral("input.restart.timeout"));
    });
}
void Fcitx5Backend::start() {
    if (m_native)
        return;
    m_native = true;
    m_current.clear();
    emit changed();
    if (!m_bus.isConnected())
        return;
    m_watcher.setConnection(m_bus);
    m_watcher.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    m_watcher.setWatchedServices({service});
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) { setOwner(owner); });
    m_bus.connect(service, "/controller", interface, "InputMethodGroupsChanged", this,
                  SLOT(refresh()));
    auto message = QDBusMessage::createMethodCall("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                                  "org.freedesktop.DBus", "GetNameOwner");
    message.setArguments({service});
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 2000), this);
    const int generation = m_ownerGeneration;
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<QString> reply = *call;
                if (generation == m_ownerGeneration)
                    setOwner(reply.isError() ? QString{} : reply.value());
                call->deleteLater();
            });
}
void Fcitx5Backend::setOwner(const QString &owner) {
    ++m_ownerGeneration;
    m_owner = owner;
    m_available = !owner.isEmpty();
    m_ready = m_pending = m_refreshAgain = m_switching = false;
    m_wowTypePending = m_wowTypeAvailable = m_wowTypeKnown = false;
    m_legacyGroupApi = false;
    m_canRestart = false;
    m_requested.clear();
    m_refresh.stop();
    m_methods.clear();
    m_current.clear();
    emit changed();
    refresh();
    if (owner.isEmpty())
        return;
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(owner, "CanRestart"), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation = m_ownerGeneration](QDBusPendingCallWatcher *call) {
                if (generation != m_ownerGeneration)
                    return;
                const QDBusPendingReply<bool> reply = *call;
                m_canRestart = !reply.isError() && reply.value();
                emit changed();
            });
}
void Fcitx5Backend::refresh() {
    if (!m_native || !m_available || m_switching)
        return;
    if (m_pending) {
        m_refreshAgain = true;
        return;
    }
    if (!m_refresh.isActive())
        m_refresh.start();
}
void Fcitx5Backend::finishQuery(int generation, bool success) {
    if (generation != m_ownerGeneration)
        return;
    m_pending = false;
    m_ready = success;
    if (success && m_restartTimeout.isActive() && m_owner != m_restartingOwner) {
        m_restartTimeout.stop();
        m_restartingOwner.clear();
        emit restarted();
    }
    if (!success) {
        m_methods.clear();
        m_current.clear();
    }
    const auto requested = std::exchange(m_requested, QString{});
    if (!requested.isEmpty() && (!success || m_current != requested))
        emit requestRejected(tr("The requested input method was not confirmed"));
    emit changed();
    if (std::exchange(m_refreshAgain, false))
        refresh();
}
void Fcitx5Backend::query() {
    if (!m_available || m_pending || m_switching)
        return;
    m_pending = true;
    emit changed();
    const auto generation = m_ownerGeneration;
    if (m_legacyGroupApi) {
        queryCatalog(generation);
        return;
    }
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(m_owner, "FullInputMethodGroupInfo", {QString{}}), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation](QDBusPendingCallWatcher *call) {
                const auto reply = call->reply();
                call->deleteLater();
                if (generation != m_ownerGeneration)
                    return;
                if (reply.errorName() == QDBusError::errorString(QDBusError::UnknownMethod)) {
                    m_legacyGroupApi = true;
                    queryCatalog(generation);
                    return;
                }
                if (reply.type() == QDBusMessage::ErrorMessage ||
                    reply.signature() != "sssa{sv}a(sssssssbsa{sv})") {
                    finishQuery(generation, false);
                    return;
                }
                queryCatalog(generation);
                queryCurrent(generation, decodeMethods(reply.arguments().at(4)));
            });
}
void Fcitx5Backend::queryCatalog(int generation) {
    if (m_wowTypePending)
        return;
    m_wowTypePending = true;
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(m_owner, "AvailableInputMethods"), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation](QDBusPendingCallWatcher *call) {
                const auto reply = call->reply();
                call->deleteLater();
                if (generation != m_ownerGeneration)
                    return;
                m_wowTypePending = false;
                const bool known = reply.signature() == "a(ssssssb)";
                const auto catalog =
                    known ? decodeCatalog(reply.arguments().at(0).value<QDBusArgument>())
                          : QVariantList{};
                const bool available = includesMethod(catalog, QStringLiteral("wowtype"));
                if (known != m_wowTypeKnown || available != m_wowTypeAvailable) {
                    m_wowTypeKnown = known;
                    m_wowTypeAvailable = available;
                    emit changed();
                }
                if (m_legacyGroupApi) {
                    if (known)
                        queryLegacyGroup(generation, catalog);
                    else
                        finishQuery(generation, false);
                }
            });
}
void Fcitx5Backend::queryLegacyGroup(int generation, const QVariantList &catalog) {
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(m_owner, "CurrentInputMethodGroup"), 2000), this);
    connect(
        pending, &QDBusPendingCallWatcher::finished, this,
        [this, generation, catalog](QDBusPendingCallWatcher *call) {
            const QDBusPendingReply<QString> group = *call;
            call->deleteLater();
            if (generation != m_ownerGeneration)
                return;
            if (group.isError()) {
                finishQuery(generation, false);
                return;
            }
            auto *info = new QDBusPendingCallWatcher(
                m_bus.asyncCall(request(m_owner, "InputMethodGroupInfo", {group.value()}), 2000),
                this);
            connect(info, &QDBusPendingCallWatcher::finished, this,
                    [this, generation, catalog](QDBusPendingCallWatcher *call) {
                        const auto reply = call->reply();
                        call->deleteLater();
                        if (generation != m_ownerGeneration)
                            return;
                        if (reply.signature() != "sa(ss)") {
                            finishQuery(generation, false);
                            return;
                        }
                        const auto group = reply.arguments().at(1).value<QDBusArgument>();
                        QVariantList methods;
                        group.beginArray();
                        while (!group.atEnd()) {
                            QString id, layout;
                            group.beginStructure();
                            group >> id >> layout;
                            group.endStructure();
                            const auto match = std::find_if(
                                catalog.cbegin(), catalog.cend(), [&id](const auto &entry) {
                                    return entry.toMap().value("id").toString() == id;
                                });
                            if (match != catalog.cend() && methods.size() < 64)
                                methods.append(*match);
                        }
                        group.endArray();
                        queryCurrent(generation, std::move(methods));
                    });
        });
}
void Fcitx5Backend::queryCurrent(int generation, QVariantList methods) {
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(m_owner, "CurrentInputMethod"), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation, methods = std::move(methods)](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<QString> reply = *call;
                if (generation != m_ownerGeneration)
                    return;
                if (!reply.isError()) {
                    m_methods = methods;
                    m_current = reply.value().left(256);
                }
                finishQuery(generation, !reply.isError() && !m_methods.isEmpty());
            });
}
QVariantList Fcitx5Backend::methods() const {
    if (m_native)
        return m_methods;
    return {QVariantMap{{"id", "pinyin"}, {"labelId", "input.pinyin"}},
            QVariantMap{{"id", "keyboard-us"}, {"labelId", "input.english"}}};
}
QString Fcitx5Backend::indicator() const {
    if (!m_native)
        return m_current == "pinyin" ? QStringLiteral("拼") : QStringLiteral("EN");
    if (!m_available || m_current.isEmpty())
        return QStringLiteral("—");
    if (m_current == wowType)
        return QStringLiteral("W");
    for (const auto &value : m_methods) {
        const auto method = value.toMap();
        if (method.value("id").toString() == m_current) {
            const auto label = method.value("indicator").toString();
            return label.isEmpty() ? m_current.left(6) : label;
        }
    }
    return m_current.left(6);
}
QVariantMap Fcitx5Backend::capabilities() const {
    const bool configured = includesMethod(m_methods, QStringLiteral("wowtype"));
    return {{"busy", m_pending || m_switching || m_restartTimeout.isActive()},
            {"canRestart", restartSupported()},
            {"restarting", m_restartTimeout.isActive()},
            {"controllerReady", m_ready},
            {"wowtypeKnown", m_wowTypeKnown},
            {"wowtypeAvailable", m_wowTypeAvailable},
            {"wowtypeConfigured", configured},
            {"wowtypeSettings",
             m_native && !QStandardPaths::findExecutable("wowtype-config").isEmpty()}};
}
bool Fcitx5Backend::openConfiguration(const QString &id) {
    if (!m_native || id != wowType)
        return false;
    const auto program = QStandardPaths::findExecutable("wowtype-config");
    if (program.isEmpty() || !QProcess::startDetached(program, {"--page", "general"})) {
        emit requestRejected(tr("WowType settings could not be opened"));
        return false;
    }
    return true;
}
bool Fcitx5Backend::requestSwitch(const QString &id) {
    if (!switchingSupported() || !includesMethod(m_methods, id))
        return false;
    m_switching = true;
    emit changed();
    const auto generation = m_ownerGeneration;
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(m_owner, "SetCurrentIM", {id}), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation, id](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<> reply = *call;
                if (generation != m_ownerGeneration)
                    return;
                m_switching = false;
                if (reply.isError())
                    emit requestRejected(tr("Input method could not be changed"));
                else
                    m_requested = id;
                query();
            });
    return true;
}
bool Fcitx5Backend::selectPreview(const QString &id) {
    if (m_native || (id != "pinyin" && id != "keyboard-us"))
        return false;
    if (m_current != id) {
        m_current = id;
        emit changed();
    }
    return true;
}
bool Fcitx5Backend::configure() {
    if (!m_native || !m_available)
        return false;
    if (QStandardPaths::findExecutable(QStringLiteral("fcitx5-configtool")).isEmpty()) {
        emit requestRejected(tr("Fcitx configuration tool is unavailable"));
        return false;
    }
    auto *pending =
        new QDBusPendingCallWatcher(m_bus.asyncCall(request(m_owner, "Configure"), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation = m_ownerGeneration](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<> reply = *call;
                if (generation == m_ownerGeneration && reply.isError())
                    emit requestRejected(tr("Fcitx configuration tool is unavailable"));
            });
    return true;
}
bool Fcitx5Backend::restart() {
    if (!restartSupported())
        return false;
    m_restartingOwner = m_owner;
    m_restartTimeout.start();
    emit changed();
    // The daemon can change this capability after the compositor attaches its
    // input socket. Check again at activation time, against the same owner.
    auto *pending = new QDBusPendingCallWatcher(
        m_bus.asyncCall(request(m_owner, "CanRestart"), 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, owner = m_owner](QDBusPendingCallWatcher *call) {
                if (owner != m_restartingOwner || owner != m_owner)
                    return;
                const QDBusPendingReply<bool> reply = *call;
                if (!reply.isError() && reply.value()) {
                    sendRestart(owner);
                } else {
                    m_canRestart = false;
                    m_restartTimeout.stop();
                    m_restartingOwner.clear();
                    emit changed();
                    emit restartFailed(QStringLiteral("input.restart.unavailable"));
                }
            });
    return true;
}
void Fcitx5Backend::sendRestart(const QString &owner) {
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(request(owner, "Restart"), 2000),
                                               this);
    connect(pending, &QDBusPendingCallWatcher::finished, pending, &QObject::deleteLater);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, owner](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<> reply = *call;
                if (owner != m_restartingOwner || !reply.isError() ||
                    reply.error().type() == QDBusError::NoReply)
                    return;
                m_restartTimeout.stop();
                m_restartingOwner.clear();
                emit changed();
                emit restartFailed(QStringLiteral("input.restart.unavailable"));
            });
}
} // namespace klde
