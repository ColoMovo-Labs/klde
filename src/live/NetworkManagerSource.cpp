// SPDX-License-Identifier: GPL-3.0-or-later
#include "NetworkManagerSource.h"
#include "mock/SystemStateModel.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <NetworkManagerQt/AccessPoint>
#include <NetworkManagerQt/ActiveConnection>
#include <NetworkManagerQt/Connection>
#include <NetworkManagerQt/Manager>
#include <NetworkManagerQt/Utils>
#include <NetworkManagerQt/WirelessDevice>
#include <NetworkManagerQt/WirelessSetting>
#include <QHash>
#include <algorithm>
#include <utility>

namespace klde {
namespace {
constexpr auto service = "org.freedesktop.NetworkManager";
constexpr auto path = "/org/freedesktop/NetworkManager";

NetworkManager::WirelessSecurityType securityFor(const NetworkManager::WirelessDevice &device,
                                                 const NetworkManager::AccessPoint &ap) {
    return NetworkManager::findBestWirelessSecurity(device.wirelessCapabilities(), true, false,
                                                    ap.capabilities(), ap.wpaFlags(), ap.rsnFlags());
}

QString networkId(const NetworkManager::AccessPoint &ap,
                  NetworkManager::WirelessSecurityType security) {
    return QString::fromLatin1(ap.rawSsid().toHex()) + QLatin1Char(':') + QString::number(security);
}

QString savedProfile(NetworkManager::WirelessDevice &device, const NetworkManager::AccessPoint &ap) {
    QString profile;
    int priority = 0;
    for (const auto &connection : device.availableConnections()) {
        const auto settings = connection->settings();
        if (!settings || settings->connectionType() != NetworkManager::ConnectionSettings::Wireless)
            continue;
        const auto wifi = settings->setting(NetworkManager::Setting::Wireless)
                              .staticCast<NetworkManager::WirelessSetting>();
        if (!wifi || wifi->ssid() != ap.rawSsid() ||
            wifi->mode() != NetworkManager::WirelessSetting::Infrastructure ||
            (!wifi->bssid().isEmpty() && wifi->bssid() !=
                                            NetworkManager::macAddressFromString(ap.hardwareAddress())))
            continue;
        const auto security = NetworkManager::securityTypeFromConnectionSetting(settings);
        if (!NetworkManager::securityIsValid(security, device.wirelessCapabilities(), true, false,
                                              ap.capabilities(), ap.wpaFlags(), ap.rsnFlags()))
            continue;
        if (profile.isEmpty() || settings->autoconnectPriority() > priority) {
            priority = settings->autoconnectPriority();
            profile = connection->path();
        }
    }
    return profile;
}
}

NetworkManagerSource::NetworkManagerSource(SystemStateModel *state, QObject *parent)
    : QObject(parent), m_state(state) {
    m_refresh.setSingleShot(true);
    m_refresh.setInterval(0);
    connect(&m_refresh, &QTimer::timeout, this, &NetworkManagerSource::refresh);
    m_scanDeadline.setSingleShot(true);
    m_scanDeadline.setInterval(10000);
    connect(&m_scanDeadline, &QTimer::timeout, this, [this] {
        m_scanningDevices.clear();
        emit scanningChanged();
        scheduleNetworks();
    });
    m_joinDeadline.setSingleShot(true);
    m_joinDeadline.setInterval(45000);
    connect(&m_joinDeadline, &QTimer::timeout, this, [this] { finishJoin(false); });
}

void NetworkManagerSource::start() {
    auto *notifier = NetworkManager::notifier();
    connect(notifier, &NetworkManager::Notifier::wirelessEnabledChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::wirelessHardwareEnabledChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::networkingEnabledChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::statusChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::connectivityChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::primaryConnectionChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::activeConnectionsChanged, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::deviceAdded, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::deviceRemoved, this,
            &NetworkManagerSource::schedule);
    connect(notifier, &NetworkManager::Notifier::serviceAppeared, this,
            &NetworkManagerSource::refreshPermissions);
    connect(notifier, &NetworkManager::Notifier::serviceDisappeared, this,
            &NetworkManagerSource::schedule);
    m_state->setLiveWriter(QStringLiteral("network.enabled"),
                           [this](const QVariant &value) { return setEnabled(value.toBool()); });
    QDBusConnection::systemBus().connect(
        QString::fromLatin1(service), QString::fromLatin1(path), QString::fromLatin1(service),
        QStringLiteral("CheckPermissions"), this, SLOT(refreshPermissions()));
    refreshPermissions();
    refresh();
}

QString NetworkManagerSource::displayName(const QString &raw) {
    QString result;
    for (const QChar c : raw) {
        if (c.isPrint())
            result.append(c);
        if (result.size() >= 64)
            break;
    }
    return result.trimmed();
}

bool NetworkManagerSource::setEnabled(bool enabled) {
    if (!m_radioAvailable || NetworkManager::status() == NetworkManager::Unknown)
        return false;
    auto message = QDBusMessage::createMethodCall(QString::fromLatin1(service),
                                                  QString::fromLatin1(path),
                                                  QStringLiteral("org.freedesktop.DBus.Properties"),
                                                  QStringLiteral("Set"));
    message << QString::fromLatin1(service) << QStringLiteral("WirelessEnabled")
            << QVariant::fromValue(QDBusVariant(enabled));
    auto *watcher =
        new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto *call) {
        const QDBusPendingReply<> reply = *call;
        call->deleteLater();
        if (reply.isError())
            emit requestRejected(tr("Could not change Wi-Fi. Check your network permissions."));
    });
    return true;
}

void NetworkManagerSource::setNetworkListVisible(bool visible) {
    if (m_networkListVisible == visible)
        return;
    m_networkListVisible = visible;
    refreshNetworks();
    if (visible)
        scanNetworks();
}

void NetworkManagerSource::scheduleNetworks() {
    if (m_networkListVisible)
        schedule();
}

void NetworkManagerSource::scanNetworks() {
    if (!m_networkListVisible || scanning() ||
        !m_state->value(QStringLiteral("network.enabled")).toBool())
        return;
    const auto request = ++m_scanRequest;
    for (const auto &device : NetworkManager::networkInterfaces()) {
        const auto wifi = device.objectCast<NetworkManager::WirelessDevice>();
        if (!wifi || !wifi->managed() || wifi->state() < NetworkManager::Device::Disconnected)
            continue;
        const auto uni = wifi->uni();
        m_scanningDevices.insert(uni);
        auto *watcher = new QDBusPendingCallWatcher(wifi->requestScan(), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, uni, request](auto *call) {
            const QDBusPendingReply<> reply = *call;
            call->deleteLater();
            if (request == m_scanRequest && reply.isError())
                finishScan(uni);
        });
    }
    if (scanning()) {
        m_scanDeadline.start();
        emit scanningChanged();
    }
}

void NetworkManagerSource::finishScan(const QString &device) {
    if (m_scanningDevices.remove(device) && !scanning()) {
        m_scanDeadline.stop();
        emit scanningChanged();
    }
    scheduleNetworks();
}

void NetworkManagerSource::refreshNetworks() {
    QVariantList rows;
    if (m_networkListVisible && m_state->value(QStringLiteral("network.enabled")).toBool()) {
        QHash<QString, QVariantMap> best;
        for (const auto &device : NetworkManager::networkInterfaces()) {
            const auto wifi = device.objectCast<NetworkManager::WirelessDevice>();
            if (!wifi || !wifi->managed() || wifi->state() < NetworkManager::Device::Disconnected)
                continue;
            const auto active = wifi->activeAccessPoint();
            for (const auto &path : wifi->accessPoints()) {
                const auto ap = wifi->findAccessPoint(path);
                if (!ap || ap->mode() != NetworkManager::AccessPoint::Infra)
                    continue;
                const QString name = displayName(ap->ssid());
                if (name.isEmpty())
                    continue;
                const auto security = securityFor(*wifi, *ap);
                const auto profile = savedProfile(*wifi, *ap);
                const bool connected = active && active->uni() == path &&
                                       wifi->state() == NetworkManager::Device::Activated;
                const bool personal = security == NetworkManager::WpaPsk ||
                                      security == NetworkManager::Wpa2Psk ||
                                      security == NetworkManager::SAE;
                const bool open = security == NetworkManager::NoneSecurity &&
                                  !ap->capabilities().testFlag(NetworkManager::AccessPoint::Privacy);
                const QString key = networkId(*ap, security);
                const int strength = std::clamp(ap->signalStrength(), 0, 100);
                // Keep the active or saved candidate ahead of a stronger AP that needs setup.
                const int score = strength + (connected ? 400 : 0) + (profile.isEmpty() ? 0 : 200);
                if (best.contains(key) && best.value(key).value("score").toInt() >= score)
                    continue;
                best.insert(key, {{"id", key},
                                  {"name", name},
                                  {"device", wifi->uni()},
                                  {"ap", path},
                                  {"strength", strength},
                                  {"connected", connected},
                                  {"secured", !open},
                                  {"passwordRequired", personal && profile.isEmpty()},
                                  {"canJoin", !profile.isEmpty() || open || personal},
                                  {"score", score}});
            }
        }
        for (const auto &row : std::as_const(best))
            rows.append(row);
        std::sort(rows.begin(), rows.end(), [](const QVariant &left, const QVariant &right) {
            const auto a = left.toMap();
            const auto b = right.toMap();
            if (a.value("connected") != b.value("connected"))
                return a.value("connected").toBool();
            const int order = QString::localeAwareCompare(a.value("name").toString(),
                                                          b.value("name").toString());
            return order == 0 ? a.value("id").toString() < b.value("id").toString() : order < 0;
        });
    }
    if (m_networks != rows) {
        m_networks = rows;
        emit networksChanged();
    }
}

bool NetworkManagerSource::joinNetwork(const QString &id, const QString &password) {
    if (!m_networkListVisible || joining() ||
        !m_state->value(QStringLiteral("network.enabled")).toBool())
        return false;
    const auto row = std::find_if(m_networks.cbegin(), m_networks.cend(), [&](const QVariant &entry) {
        return entry.toMap().value("id").toString() == id;
    });
    if (row == m_networks.cend() || row->toMap().value("connected").toBool())
        return false;
    const auto target = row->toMap();
    const auto wifi = NetworkManager::findNetworkInterface(target.value("device").toString())
                          .objectCast<NetworkManager::WirelessDevice>();
    const auto ap = wifi ? wifi->findAccessPoint(target.value("ap").toString()) : nullptr;
    if (!ap || !wifi->managed() || wifi->state() < NetworkManager::Device::Disconnected)
        return false;
    const auto security = securityFor(*wifi, *ap);
    if (ap->mode() != NetworkManager::AccessPoint::Infra || networkId(*ap, security) != id)
        return false;

    const auto profile = savedProfile(*wifi, *ap);
    NMVariantMapMap settings;
    if (profile.isEmpty()) {
        const bool sae = security == NetworkManager::SAE;
        if (sae || security == NetworkManager::Wpa2Psk || security == NetworkManager::WpaPsk) {
            const bool valid = sae ? !password.isEmpty() && password.toUtf8().size() <= 63
                                   : NetworkManager::wpaPskIsValid(password);
            if (!valid) {
                emit requestRejected(tr("Enter a valid Wi-Fi password."));
                return false;
            }
            settings.insert(QStringLiteral("802-11-wireless-security"),
                            {{QStringLiteral("key-mgmt"), sae ? QStringLiteral("sae")
                                                            : QStringLiteral("wpa-psk")},
                             {QStringLiteral("psk"), password}});
        } else if (security != NetworkManager::NoneSecurity ||
                   ap->capabilities().testFlag(NetworkManager::AccessPoint::Privacy)) {
            return false;
        }
        settings.insert(QStringLiteral("802-11-wireless"),
                        {{QStringLiteral("ssid"), ap->rawSsid()},
                         {QStringLiteral("mode"), QStringLiteral("infrastructure")}});
    }
    const auto uni = wifi->uni();
    const QDBusPendingCall call = profile.isEmpty()
        ? QDBusPendingCall(NetworkManager::addAndActivateConnection(settings, uni, ap->uni()))
        : QDBusPendingCall(NetworkManager::activateConnection(profile, uni, ap->uni()));
    m_joinDevice = uni;
    m_joinNetworkId = id;
    const auto request = ++m_joinRequest;
    m_joinDeadline.start();
    emit joiningChanged();
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, request](auto *pending) {
        pending->deleteLater();
        if (request == m_joinRequest && pending->isError())
            finishJoin(false);
    });
    return true;
}

void NetworkManagerSource::finishJoin(bool connected) {
    if (!joining())
        return;
    ++m_joinRequest;
    m_joinDeadline.stop();
    m_joinDevice.clear();
    m_joinNetworkId.clear();
    emit joiningChanged();
    if (!connected)
        emit requestRejected(tr("Could not connect to the Wi-Fi network. Check its settings and try again."));
}

void NetworkManagerSource::refreshPermissions() {
    const auto request = ++m_permissionRequest;
    schedule();
    if (NetworkManager::status() == NetworkManager::Unknown)
        return;
    const auto message = QDBusMessage::createMethodCall(
        QString::fromLatin1(service), QString::fromLatin1(path), QString::fromLatin1(service),
        QStringLiteral("GetPermissions"));
    auto *watcher =
        new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, request](auto *call) {
        const QDBusPendingReply<NMStringMap> reply = *call;
        call->deleteLater();
        if (request != m_permissionRequest || reply.isError())
            return;
        m_radioPermissionDenied =
            reply.value().value(QStringLiteral("org.freedesktop.NetworkManager.enable-disable-wifi")) ==
            QLatin1String("no");
        schedule();
    });
}

void NetworkManagerSource::refresh() {
    const auto status = NetworkManager::status();
    NetworkManager::WirelessDevice::Ptr wifi;
    QString wifiSsid;
    for (const auto &device : NetworkManager::networkInterfaces()) {
        if (device->type() != NetworkManager::Device::Wifi)
            continue;
        connect(device.data(), &NetworkManager::Device::managedChanged, this,
                &NetworkManagerSource::schedule, Qt::UniqueConnection);
        if (!device->managed())
            continue;
        const auto wireless = device.objectCast<NetworkManager::WirelessDevice>();
        if (!wireless)
            continue;
        // Roaming changes the access point without a new primary connection.
        connect(wireless.data(), &NetworkManager::WirelessDevice::activeAccessPointChanged, this,
                &NetworkManagerSource::schedule, Qt::UniqueConnection);
        connect(wireless.data(), &NetworkManager::Device::stateChanged, this,
                &NetworkManagerSource::schedule, Qt::UniqueConnection);
        connect(wireless.data(), &NetworkManager::WirelessDevice::accessPointAppeared, this,
                &NetworkManagerSource::scheduleNetworks, Qt::UniqueConnection);
        connect(wireless.data(), &NetworkManager::WirelessDevice::accessPointDisappeared, this,
                &NetworkManagerSource::scheduleNetworks, Qt::UniqueConnection);
        connect(wireless.data(), &NetworkManager::WirelessDevice::lastScanChanged, this,
                &NetworkManagerSource::wirelessScanFinished, Qt::UniqueConnection);
        if (!wifi)
            wifi = wireless;
        if (wifiSsid.isEmpty() && wireless->state() == NetworkManager::Device::Activated) {
            if (const auto ap = wireless->activeAccessPoint())
                wifiSsid = displayName(ap->ssid());
        }
    }
    const bool running = status != NetworkManager::Unknown;
    const bool radioPresent = running && wifi && NetworkManager::isWirelessHardwareEnabled();
    const bool enabled = radioPresent && NetworkManager::isWirelessEnabled();
    m_radioAvailable = radioPresent && NetworkManager::isNetworkingEnabled() &&
                       !m_radioPermissionDenied;
    const bool connected = status == NetworkManager::Connected ||
                           status == NetworkManager::ConnectedSiteOnly ||
                           status == NetworkManager::ConnectedLinkLocal;
    const auto connectivity = NetworkManager::connectivity();
    const bool internet = connectivity == NetworkManager::Full ||
                          (connectivity == NetworkManager::UnknownConnectivity &&
                           status == NetworkManager::Connected);

    QString name;
    int strength = 0;
    QString accessPoint;
    if (const auto primary = NetworkManager::primaryConnection(); primary && connected) {
        if (primary->type() == NetworkManager::ConnectionSettings::Wireless) {
            // The primary connection's specific object is its access point;
            // ActiveAccessPoint on the device is the fallback.
            NetworkManager::AccessPoint::Ptr ap;
            for (const auto &uni : primary->devices()) {
                const auto device = NetworkManager::findNetworkInterface(uni)
                                        .objectCast<NetworkManager::WirelessDevice>();
                if (!device)
                    continue;
                ap = device->findAccessPoint(primary->specificObject());
                if (!ap)
                    ap = device->activeAccessPoint();
                if (ap) {
                    wifi = device;
                    break;
                }
            }
            name = displayName(ap ? ap->ssid() : primary->id());
            if (ap) {
                strength = std::clamp(ap->signalStrength(), 0, 100);
                accessPoint = ap->uni();
            }
        } else {
            name = displayName(primary->id());
            strength = 100;
        }
    }
    if (accessPoint != m_accessPoint) {
        disconnect(m_strength);
        m_accessPoint = accessPoint;
        if (const auto ap = wifi ? wifi->findAccessPoint(accessPoint) : nullptr)
            m_strength = connect(ap.data(), &NetworkManager::AccessPoint::signalStrengthChanged,
                                 this, &NetworkManagerSource::schedule);
    }
    m_state->publishLive(QStringLiteral("network.enabled"), enabled);
    m_state->publishLive(QStringLiteral("capabilities.wifi"), m_radioAvailable);
    m_state->publishLive(QStringLiteral("network.wifiSsid"), enabled ? wifiSsid : QString{});
    m_state->publishLive(QStringLiteral("network.connected"), connected);
    m_state->publishLive(QStringLiteral("network.internet"), internet && connected);
    m_state->publishLive(QStringLiteral("network.ssid"), name);
    m_state->publishLive(QStringLiteral("network.strength"), strength);
    refreshNetworks();
    if (joining()) {
        const auto device = NetworkManager::findNetworkInterface(m_joinDevice)
                                .objectCast<NetworkManager::WirelessDevice>();
        if (!enabled || !device || device->state() == NetworkManager::Device::Failed) {
            finishJoin(false);
        } else if (device->state() == NetworkManager::Device::Activated) {
            const auto ap = device->activeAccessPoint();
            if (ap && networkId(*ap, securityFor(*device, *ap)) == m_joinNetworkId)
                finishJoin(true);
        }
    }
}

void NetworkManagerSource::wirelessScanFinished() {
    if (auto *device = qobject_cast<NetworkManager::WirelessDevice *>(sender()))
        finishScan(device->uni());
}
} // namespace klde
