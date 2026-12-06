// SPDX-License-Identifier: GPL-3.0-or-later
#include "StatusNotifierHost.h"
#include "DBusMenuTypes.h"
#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDateTime>
#include <QGuiApplication>
#include <QIcon>
#include <functional>
#include <memory>
#ifdef OWODE_HAVE_KWINDOWSYSTEM
#include <KWaylandExtras>
#endif
#include <QPainter>
#include <QRegularExpression>
#include <QUuid>
#include <QtEndian>
#include <algorithm>
#include <utility>

namespace {
constexpr auto watcherName = "org.kde.StatusNotifierWatcher";
constexpr auto watcherPath = "/StatusNotifierWatcher";
constexpr auto itemInterface = "org.kde.StatusNotifierItem";
QImage decodePixmap(const QVariant &value) {
    if (value.metaType() != QMetaType::fromType<QDBusArgument>())
        return {};
    const auto array = qvariant_cast<QDBusArgument>(value);
    if (array.currentSignature() != "a(iiay)")
        return {};
    QImage best;
    array.beginArray();
    while (!array.atEnd()) {
        int width = 0, height = 0;
        QByteArray bytes;
        array.beginStructure();
        array >> width >> height >> bytes;
        array.endStructure();
        if (width <= 0 || height <= 0 || width > 512 || height > 512 ||
            bytes.size() != static_cast<qint64>(width) * height * 4 ||
            (!best.isNull() && width <= best.width()))
            continue;
        QImage image(width, height, QImage::Format_ARGB32);
        for (int y = 0; y < height; ++y) {
            auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < width; ++x)
                line[x] =
                    qFromBigEndian<quint32>(bytes.constData() + (qsizetype{y} * width + x) * 4);
        }
        best = image.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    array.endArray();
    return best;
}
} // namespace
namespace klde {
StatusNotifierHost::StatusNotifierHost(QObject *parent)
    : QObject(parent), m_bus(QDBusConnection::sessionBus()), m_ownerWatcher(this) {
    qDBusRegisterMetaType<DBusMenuLayout>();
    m_menuRefresh.setSingleShot(true);
    m_menuRefresh.setInterval(80);
    connect(&m_menuRefresh, &QTimer::timeout, this, &StatusNotifierHost::loadMenu);
}
StatusNotifierHost::~StatusNotifierHost() {
    if (m_ownsWatcher) {
        m_bus.unregisterObject(watcherPath);
        m_bus.unregisterService(watcherName);
    }
    if (!m_hostService.isEmpty())
        m_bus.unregisterService(m_hostService);
}
void StatusNotifierHost::start() {
    if (m_started || !m_bus.isConnected())
        return;
    m_started = true;
    m_hostService = QStringLiteral("org.kde.StatusNotifierHost-owoDE-") +
                    QUuid::createUuid().toString(QUuid::Id128);
    if (!m_bus.registerService(m_hostService)) {
        m_hostService.clear();
        return;
    }
    m_ownerWatcher.setConnection(m_bus);
    m_ownerWatcher.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    m_ownerWatcher.addWatchedService(watcherName);
    connect(&m_ownerWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &name, const QString &oldOwner, const QString &newOwner) {
                if (name == watcherName && !m_ownsWatcher) {
                    connectWatcher();
                    return;
                }
                if (oldOwner.isEmpty() || oldOwner == newOwner)
                    return;
                const auto ids = m_order;
                for (const auto &id : ids)
                    if ((name == oldOwner && m_items.value(id).owner == oldOwner) ||
                        m_items.value(id).service == name)
                        removeItem(id);
            });
    connectWatcher();
}
void StatusNotifierHost::connectWatcher() {
    ++m_generation;
    const auto previous = m_order;
    for (const auto &id : previous)
        removeItem(id);
    const auto owner = m_bus.interface()->serviceOwner(watcherName);
    if (!owner.isValid() || owner.value().isEmpty()) {
        if (!m_protocol)
            m_protocol = new StatusNotifierWatcher(this);
        if (m_bus.registerService(watcherName)) {
            if (m_bus.registerObject(watcherPath, m_protocol,
                                     QDBusConnection::ExportScriptableSlots |
                                         QDBusConnection::ExportScriptableSignals |
                                         QDBusConnection::ExportAllProperties)) {
                m_ownsWatcher = true;
                m_available = true;
                emit changed();
                return;
            }
            m_bus.unregisterService(watcherName);
        }
    }
    if (m_ownsWatcher)
        return;
    m_available = false;
    emit changed();
    m_bus.disconnect(watcherName, watcherPath, watcherName, QString(), this, nullptr);
    m_bus.connect(watcherName, watcherPath, watcherName, "StatusNotifierItemRegistered", this,
                  SLOT(itemRegistered(QString)));
    m_bus.connect(watcherName, watcherPath, watcherName, "StatusNotifierItemUnregistered", this,
                  SLOT(itemUnregistered(QString)));
    auto request = QDBusMessage::createMethodCall(watcherName, watcherPath,
                                                  "org.freedesktop.DBus.Properties", "GetAll");
    request.setArguments({watcherName});
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(request, 2000), this);
    const auto generation = m_generation;
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, generation](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<QVariantMap> reply = *call;
                call->deleteLater();
                if (generation != m_generation || reply.isError())
                    return;
                m_available = true;
                const auto ids =
                    qdbus_cast<QStringList>(reply.value().value("RegisteredStatusNotifierItems"));
                for (const auto &id : ids.mid(0, 64))
                    itemRegistered(id);
                auto registration = QDBusMessage::createMethodCall(
                    watcherName, watcherPath, watcherName, "RegisterStatusNotifierHost");
                registration.setArguments({m_hostService});
                m_bus.asyncCall(registration, 2000);
                emit changed();
            });
}
void StatusNotifierWatcher::RegisterStatusNotifierItem(const QString &service) {
    if (calledFromDBus())
        m_host->registerItem(service, message().service());
}
void StatusNotifierWatcher::RegisterStatusNotifierHost(const QString &service) {
    if (!calledFromDBus() || service.isEmpty())
        return;
    const auto owner = connection().interface()->serviceOwner(service);
    if (owner.isValid() && owner.value() == message().service())
        emit StatusNotifierHostRegistered();
}
void StatusNotifierHost::registerItem(const QString &service, const QString &sender) {
    if (service.isEmpty() || service.size() > 512 || sender.isEmpty())
        return;
    if (service.startsWith('/')) {
        static const QRegularExpression path(
            QStringLiteral("^/(?:[A-Za-z0-9_]+(?:/[A-Za-z0-9_]+)*)?$"));
        if (path.match(service).hasMatch())
            addItem(sender, service, sender);
        return;
    }
    const auto owner = m_bus.interface()->serviceOwner(service);
    if (owner.isValid() && owner.value() == sender)
        addItem(service, QStringLiteral("/StatusNotifierItem"), sender);
}
void StatusNotifierHost::itemRegistered(const QString &id) {
    const auto slash = id.indexOf('/');
    if (slash <= 0 || id.size() > 1024)
        return;
    const auto service = id.left(slash);
    const auto owner = m_bus.interface()->serviceOwner(service);
    if (owner.isValid())
        addItem(service, id.mid(slash), owner.value());
}
void StatusNotifierHost::itemUnregistered(const QString &id) { removeItem(id); }
void StatusNotifierHost::addItem(const QString &service, const QString &path,
                                 const QString &owner) {
    const auto id = service + path;
    const bool duplicate =
        std::any_of(m_items.cbegin(), m_items.cend(), [&owner, &path](const auto &item) {
            return item.owner == owner && item.path == path;
        });
    if (duplicate || m_order.size() >= 64 || owner.isEmpty())
        return;
    Item item;
    item.id = id;
    item.service = service;
    item.path = path;
    item.owner = owner;
    m_items.insert(id, std::move(item));
    m_items[id].key = m_nextKey++;
    m_order.append(id);
    m_ownerWatcher.addWatchedService(owner);
    m_ownerWatcher.addWatchedService(service);
    for (const auto *signal :
         {"NewIcon", "NewAttentionIcon", "NewToolTip", "NewTitle", "NewStatus"})
        m_bus.connect(service, path, itemInterface, QString::fromLatin1(signal), this,
                      SLOT(itemSignal(QDBusMessage)));
    refreshItem(id);
    if (m_ownsWatcher)
        emit m_protocol->StatusNotifierItemRegistered(id);
}
void StatusNotifierHost::removeItem(const QString &id) {
    if (!m_items.contains(id))
        return;
    const auto item = m_items.take(id);
    if (m_menuItem == id)
        clearMenu();
    m_order.removeAll(id);
    m_bus.disconnect(item.service, item.path, itemInterface, QString(), this, nullptr);
    if (!item.menuPath.isEmpty())
        m_bus.disconnect(item.owner, item.menuPath, "com.canonical.dbusmenu", QString(), this,
                         nullptr);
    const bool ownerStillUsed =
        std::any_of(m_items.cbegin(), m_items.cend(),
                    [&item](const auto &other) { return other.owner == item.owner; });
    if (!ownerStillUsed)
        m_ownerWatcher.removeWatchedService(item.owner);
    const bool serviceStillUsed =
        std::any_of(m_items.cbegin(), m_items.cend(),
                    [&item](const auto &other) { return other.service == item.service; });
    if (!serviceStillUsed)
        m_ownerWatcher.removeWatchedService(item.service);
    if (m_ownsWatcher)
        emit m_protocol->StatusNotifierItemUnregistered(id);
    emit changed();
}
void StatusNotifierHost::itemSignal(const QDBusMessage &message) {
    for (const auto &id : m_order) {
        const auto &item = m_items[id];
        if (item.owner == message.service() && item.path == message.path()) {
            const auto applicationId = item.applicationId;
            refreshItem(id);
            emit itemStatusChanged(applicationId);
        }
    }
}
void StatusNotifierHost::refreshItem(const QString &id) {
    auto found = m_items.find(id);
    if (found == m_items.end())
        return;
    if (found->pending) {
        found->dirty = true;
        return;
    }
    found->pending = true;
    auto message = QDBusMessage::createMethodCall(found->owner, found->path,
                                                  "org.freedesktop.DBus.Properties", "GetAll");
    message.setArguments({itemInterface});
    const auto owner = found->owner;
    const auto key = found->key;
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, id, owner, key](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<QVariantMap> reply = *call;
                call->deleteLater();
                auto found = m_items.find(id);
                if (found == m_items.end() || found->owner != owner || found->key != key)
                    return;
                found->pending = false;
                if (std::exchange(found->dirty, false))
                    QTimer::singleShot(50, this, [this, id] { refreshItem(id); });
                if (reply.isError())
                    return;
                const auto fields = reply.value();
                found->applicationId = fields.value("Id").toString().left(128);
                found->title = fields.value("Title").toString().left(128);
                if (found->title.isEmpty())
                    found->title = fields.value("Id").toString().left(128);
                found->status = fields.value("Status").toString();
                found->menu = fields.value("ItemIsMenu").toBool();
                const auto menuPath = qvariant_cast<QDBusObjectPath>(fields.value("Menu")).path();
                if (found->menuPath != menuPath) {
                    if (!found->menuPath.isEmpty())
                        m_bus.disconnect(found->owner, found->menuPath, "com.canonical.dbusmenu",
                                         QString(), this, nullptr);
                    found->menuPath = menuPath == "/" ? QString() : menuPath;
                    if (!found->menuPath.isEmpty())
                        for (const auto *signal : {"LayoutUpdated", "ItemsPropertiesUpdated"})
                            m_bus.connect(found->owner, found->menuPath, "com.canonical.dbusmenu",
                                          signal, this, SLOT(menuSignal(QDBusMessage)));
                }
                const auto iconField =
                    found->status == "NeedsAttention" ? "AttentionIconName" : "IconName";
                const auto pixmapField =
                    found->status == "NeedsAttention" ? "AttentionIconPixmap" : "IconPixmap";
                const auto iconName = fields.value(iconField).toString().left(512);
                found->icon = QIcon::fromTheme(iconName).pixmap(32, 32).toImage();
                if (found->icon.isNull() && fields.contains(pixmapField))
                    found->icon = decodePixmap(fields.value(pixmapField));
                ++found->revision;
                emit changed();
            });
}
QStringList StatusNotifierHost::registeredItems() const { return m_order; }
QVariantList StatusNotifierHost::items() const {
    QVariantList result;
    for (const auto &id : m_order) {
        const auto item = m_items.value(id);
        if (item.status.isEmpty() || item.status == "Passive")
            continue;
        result.append(QVariantMap{{"id", id},
                                  {"title", item.title},
                                  {"isMenu", item.menu},
                                  {"hasMenu", !item.menuPath.isEmpty()},
                                  {"icon", "image://tray/" + QString::number(item.key) + "/" +
                                               QString::number(item.revision)},
                                  {"attention", item.status == "NeedsAttention"}});
    }
    return result;
}
QImage StatusNotifierHost::image(const QString &id) const {
    bool valid = false;
    const auto key = id.section('/', 0, 0).toULongLong(&valid);
    const auto found = std::find_if(m_items.cbegin(), m_items.cend(),
                                    [key](const auto &item) { return item.key == key; });
    if (!valid || found == m_items.cend())
        return {};
    const auto &item = *found;
    if (!item.icon.isNull())
        return item.icon;
    QImage fallback(32, 32, QImage::Format_ARGB32_Premultiplied);
    fallback.fill(Qt::transparent);
    QPainter painter(&fallback);
    painter.setPen(QColor("#28669c"));
    painter.drawText(fallback.rect(), Qt::AlignCenter, item.title.left(1));
    return fallback;
}
void StatusNotifierHost::invokeItem(const QString &id, const QVariantList &args,
                                    const QString &method) {
    if (!m_items.contains(id))
        return;
    const auto item = m_items.value(id);
    auto request = QDBusMessage::createMethodCall(item.owner, item.path, itemInterface, method);
    request.setArguments(args);
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(request, 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher *call) {
                const QDBusPendingReply<> reply = *call;
                if (reply.isError())
                    emit requestRejected(tr("The application could not open its tray action"));
                call->deleteLater();
            });
}
void StatusNotifierHost::activate(const QString &id, int x, int y, bool secondary) {
    if (!secondary && m_items.value(id).menu && openMenu(id))
        return;
    const auto method = secondary                ? "SecondaryActivate"
                        : m_items.value(id).menu ? "ContextMenu"
                                                 : "Activate";
    invokeItem(id, {x, y}, QString::fromLatin1(method));
}
void StatusNotifierHost::requestActivation(const QString &id, QWindow *window, int x, int y,
                                           bool secondary) {
    if (!m_items.contains(id))
        return;
#ifdef OWODE_HAVE_KWINDOWSYSTEM
    if (window && QGuiApplication::platformName() == "wayland") {
        const auto item = m_items.value(id);
        const int generation = ++m_activationGeneration;
        const auto serial = KWaylandExtras::lastInputSerial(window);
        auto connection = std::make_shared<QMetaObject::Connection>();
        auto deliver = std::make_shared<std::function<void(const QString &)>>();
        *deliver = [this, item, generation, connection, x, y, secondary](const QString &token) {
            if (generation != m_activationGeneration) {
                disconnect(*connection);
                return;
            }
            ++m_activationGeneration;
            disconnect(*connection);
            const auto ready = [this, item, generation, x, y, secondary] {
                if (m_activationGeneration == generation + 1 &&
                    m_items.value(item.id).key == item.key &&
                    m_items.value(item.id).owner == item.owner)
                    emit activationReady(item.id, x, y, secondary);
            };
            if (token.isEmpty()) {
                ready();
                return;
            }
            auto request = QDBusMessage::createMethodCall(item.owner, item.path, itemInterface,
                                                          "ProvideXdgActivationToken");
            request.setArguments({token});
            auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(request, 750), this);
            connect(pending, &QDBusPendingCallWatcher::finished, this,
                    [ready](QDBusPendingCallWatcher *call) {
                        call->deleteLater();
                        ready();
                    });
        };
        *connection = connect(KWaylandExtras::self(), &KWaylandExtras::xdgActivationTokenArrived,
                              this, [deliver, serial](int arrived, const QString &token) {
                                  if (quint32(arrived) == serial)
                                      (*deliver)(token);
                              });
        QTimer::singleShot(400, this, [deliver] { (*deliver)({}); });
        KWaylandExtras::requestXdgActivationToken(window, serial, item.applicationId);
        return;
    }
#else
    Q_UNUSED(window)
#endif
    emit activationReady(id, x, y, secondary);
}
void StatusNotifierHost::contextMenu(const QString &id, int x, int y) {
    if (openMenu(id))
        return;
    invokeItem(id, {x, y}, "ContextMenu");
}
bool StatusNotifierHost::openMenu(const QString &id) {
    const auto found = m_items.constFind(id);
    if (found == m_items.cend() || found->menuPath.isEmpty())
        return false;
    m_menuItem = id;
    m_menuTrail = {0};
    loadMenu();
    return true;
}
void StatusNotifierHost::clearMenu() {
    ++m_menuGeneration;
    m_menuRefresh.stop();
    m_menuItem.clear();
    m_menuTrail.clear();
    m_menuItems.clear();
    m_menuBusy = false;
    emit menuChanged();
}
void StatusNotifierHost::menuBack() {
    if (m_menuTrail.size() <= 1)
        return;
    m_menuTrail.removeLast();
    loadMenu();
}
void StatusNotifierHost::menuSignal(const QDBusMessage &message) {
    const auto item = m_items.value(m_menuItem);
    if (menuOpen() && !m_menuBusy && item.owner == message.service() &&
        item.menuPath == message.path())
        m_menuRefresh.start();
}
void StatusNotifierHost::loadMenu() {
    if (m_menuTrail.isEmpty() || !m_items.contains(m_menuItem))
        return;
    const auto item = m_items.value(m_menuItem);
    const int parent = m_menuTrail.last();
    const int generation = ++m_menuGeneration;
    m_menuItems.clear();
    m_menuBusy = true;
    emit menuChanged();
    auto request = QDBusMessage::createMethodCall(item.owner, item.menuPath,
                                                  "com.canonical.dbusmenu", "AboutToShow");
    request.setArguments({parent});
    auto *about = new QDBusPendingCallWatcher(m_bus.asyncCall(request, 2000), this);
    connect(about, &QDBusPendingCallWatcher::finished, this,
            [this, item, parent, generation](QDBusPendingCallWatcher *call) {
                call->deleteLater();
                if (generation != m_menuGeneration)
                    return;
                auto request = QDBusMessage::createMethodCall(
                    item.owner, item.menuPath, "com.canonical.dbusmenu", "GetLayout");
                request.setArguments({parent, 1, QStringList{}});
                auto *layout = new QDBusPendingCallWatcher(m_bus.asyncCall(request, 2000), this);
                connect(layout, &QDBusPendingCallWatcher::finished, this,
                        [this, item, generation](QDBusPendingCallWatcher *call) {
                            const QDBusPendingReply<uint, DBusMenuLayout> reply = *call;
                            call->deleteLater();
                            if (generation != m_menuGeneration ||
                                (m_items.value(item.id).key != item.key ||
                                 m_items.value(item.id).owner != item.owner ||
                                 m_items.value(item.id).menuPath != item.menuPath))
                                return;
                            m_menuBusy = false;
                            if (reply.isError()) {
                                clearMenu();
                                emit requestRejected(
                                    tr("The application could not open its tray menu"));
                                return;
                            }
                            const auto children = reply.argumentAt<1>().children;
                            for (const auto &child : children.mid(0, 128)) {
                                const auto node = qdbus_cast<DBusMenuLayout>(child.variant());
                                const auto &p = node.properties;
                                if (!p.value("visible", true).toBool())
                                    continue;
                                auto label = p.value("label").toString().left(256);
                                // DBusMenu mnemonics use an underscore; doubled underscores are
                                // literal.
                                label.replace("__", QChar(0x1f));
                                label.remove('_');
                                label.replace(QChar(0x1f), '_');
                                m_menuItems.append(QVariantMap{
                                    {"id", node.id},
                                    {"label", label},
                                    {"enabled", p.value("enabled", true).toBool()},
                                    {"separator", p.value("type") == "separator"},
                                    {"submenu", p.value("children-display") == "submenu"},
                                    {"checkable", !p.value("toggle-type").toString().isEmpty()},
                                    {"checked", p.value("toggle-state", -1).toInt() == 1}});
                            }
                            emit menuChanged();
                        });
            });
}
void StatusNotifierHost::menuAction(int id) {
    if (m_menuBusy || !m_items.contains(m_menuItem))
        return;
    const auto found =
        std::find_if(m_menuItems.cbegin(), m_menuItems.cend(), [id](const QVariant &entry) {
            return entry.toMap().value("id").toInt() == id;
        });
    if (found == m_menuItems.cend())
        return;
    const auto entry = found->toMap();
    if (!entry.value("enabled").toBool() || entry.value("separator").toBool())
        return;
    if (entry.value("submenu").toBool()) {
        if (m_menuTrail.size() < 16) {
            m_menuTrail.append(id);
            loadMenu();
        }
        return;
    }
    const auto item = m_items.value(m_menuItem);
    auto request = QDBusMessage::createMethodCall(item.owner, item.menuPath,
                                                  "com.canonical.dbusmenu", "Event");
    request.setArguments({id, QStringLiteral("clicked"), QVariant::fromValue(QDBusVariant(0)),
                          quint32(QDateTime::currentMSecsSinceEpoch())});
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(request, 2000), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher *call) {
                if (call->isError())
                    emit requestRejected(tr("The application could not run its tray menu action"));
                call->deleteLater();
            });
    clearMenu();
}
QImage TrayIconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize) {
    auto image = m_host->image(id);
    if (size)
        *size = image.size();
    if (!requestedSize.isEmpty() && !image.isNull())
        image = image.scaled(requestedSize.boundedTo(QSize(128, 128)), Qt::KeepAspectRatio,
                             Qt::SmoothTransformation);
    return image;
}
} // namespace klde
