// SPDX-License-Identifier: GPL-3.0-or-later
#include "SessionRuntimeBackend.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QFile>
#include <QLibraryInfo>
#include <QProcessEnvironment>
#include <QSysInfo>
#include <QThread>
#ifdef OWODE_HAVE_KCONFIG
#include <KConfig>
#include <KConfigGroup>
#include <cmath>
#include <limits>
#endif

namespace klde {

namespace {
bool hasLayerShellInterface() {
#if defined(OWODE_HAVE_LAYERSHELLQT)
    return true;
#else
    return false;
#endif
}
} // namespace

SessionRuntimeBackend::SessionRuntimeBackend(QObject *parent) : QObject(parent) { refresh(); }

bool SessionRuntimeBackend::enableManagedSession() {
    if (!refresh() || !m_layerShellAvailable ||
        qEnvironmentVariable("OWODE_MANAGED_SESSION") != "1")
        return false;
    m_managed = true;
    refreshAutoLock();
    emit changed();
    return true;
}

bool SessionRuntimeBackend::logout() {
    if (!m_managed)
        return false;
    emit logoutRequested();
    return true;
}

bool SessionRuntimeBackend::openHello() {
    if (!m_managed)
        return false;
    emit helloRequested();
    return true;
}

bool SessionRuntimeBackend::openWindowOverview() {
    if (!m_managed)
        return false;
    emit windowOverviewRequested();
    return true;
}

void SessionRuntimeBackend::refreshAutoLock() {
#ifdef OWODE_HAVE_KCONFIG
    if (!m_managed)
        return;
    KConfig config(QStringLiteral("kscreenlockerrc"), KConfig::NoGlobals);
    const auto daemon = config.group(QStringLiteral("Daemon"));
    const double timeout = daemon.readEntry("Timeout", 5.0);
    m_autoLockMinutes =
        !daemon.readEntry("Autolock", true) ? 0
        : std::isfinite(timeout) && timeout > 0 && timeout <= std::numeric_limits<int>::max()
            ? qRound(timeout)
            : -1;
    if (m_autoLockMinutes == 0 && daemon.readEntry("Autolock", true))
        m_autoLockMinutes = -1;
    const auto bus = QDBusConnection::sessionBus();
    auto *interface = bus.interface();
    const auto registered =
        interface ? interface->isServiceRegistered(QStringLiteral("org.kde.screensaver"))
                  : QDBusReply<bool>();
    m_autoLockWritable = registered.isValid() && registered.value() &&
                         !daemon.isEntryImmutable("Autolock") &&
                         !daemon.isEntryImmutable("Timeout");
    emit autoLockChanged();
#endif
}

bool SessionRuntimeBackend::setAutoLockMinutes(int minutes) {
#ifdef OWODE_HAVE_KCONFIG
    if (!m_managed || !autoLockWritable() || minutes < 0 || minutes > 120)
        return false;
    KConfig config(QStringLiteral("kscreenlockerrc"), KConfig::NoGlobals);
    auto daemon = config.group(QStringLiteral("Daemon"));
    if (daemon.isEntryImmutable("Autolock") || daemon.isEntryImmutable("Timeout")) {
        refreshAutoLock();
        return false;
    }
    daemon.writeEntry("Autolock", minutes > 0);
    if (minutes > 0)
        daemon.writeEntry("Timeout", static_cast<double>(minutes));
    if (!config.sync()) {
        emit autoLockWriteFailed();
        return false;
    }
    m_autoLockPending = true;
    refreshAutoLock();
    auto message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.screensaver"), QStringLiteral("/ScreenSaver"),
        QStringLiteral("org.kde.screensaver"), QStringLiteral("configure"));
    message.setAutoStartService(false);
    auto *call =
        new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, 2000), this);
    connect(call, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher *watcher) {
                const bool reloaded = !watcher->isError();
                watcher->deleteLater();
                m_autoLockPending = false;
                refreshAutoLock();
                if (!reloaded)
                    emit autoLockReloadFailed();
            });
    return true;
#else
    Q_UNUSED(minutes)
    return false;
#endif
}

bool SessionRuntimeBackend::refresh() {
    const auto env = QProcessEnvironment::systemEnvironment();
    const bool wayland =
        env.value(QStringLiteral("XDG_SESSION_TYPE")) == QStringLiteral("wayland") ||
        !env.value(QStringLiteral("WAYLAND_DISPLAY")).isEmpty();
    bool kwinService = false;
    const auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        if (auto *interface = bus.interface()) {
            const QDBusReply<bool> reply =
                interface->isServiceRegistered(QStringLiteral("org.kde.KWin"));
            kwinService = reply.isValid() && reply.value();
        }
    }
    const bool kwinHint = kwinService || !env.value(QStringLiteral("KWIN_VERSION")).isEmpty() ||
                          env.value(QStringLiteral("KDE_SESSION_VERSION")) == QStringLiteral("6");
    // Native surfaces use the linked C++ Interface, not a LayerShellQt QML
    // plugin. These are prerequisites; protocol roles still need verification.
    const bool layerShell = hasLayerShellInterface();
    const QString display = env.value(QStringLiteral("WAYLAND_DISPLAY"));
    QString compositor = env.value(QStringLiteral("XDG_CURRENT_DESKTOP"));
    if (compositor.isEmpty() && kwinService)
        compositor = QStringLiteral("KWin");
    QString diagnostic;
    if (!wayland) {
        diagnostic =
            QStringLiteral("No Wayland session detected; the current shell is a preview window.");
    } else if (!kwinService) {
        diagnostic = QStringLiteral(
            "Wayland is available, but the org.kde.KWin session service is not registered.");
    } else if (!layerShell) {
        diagnostic = QStringLiteral(
            "KWin is visible, but LayerShellQt is unavailable; shell surfaces remain gated.");
    } else {
        diagnostic = QStringLiteral("Wayland, KWin and the LayerShellQt probe are available.");
    }
    const bool changedState = m_waylandSession != wayland || m_kwinService != kwinService ||
                              m_kwinDetected != kwinHint || m_layerShellAvailable != layerShell ||
                              m_waylandDisplay != display || m_compositor != compositor ||
                              m_diagnostic != diagnostic;
    m_waylandSession = wayland;
    m_kwinService = kwinService;
    m_kwinDetected = kwinHint;
    m_layerShellAvailable = layerShell;
    m_waylandDisplay = display;
    m_compositor = compositor;
    m_diagnostic = diagnostic;
    if (changedState)
        emit changed();
    return m_waylandSession && m_kwinService;
}

QVariantMap SessionRuntimeBackend::capabilities() const {
    return {{QStringLiteral("wayland"), m_waylandSession},
            {QStringLiteral("kwinService"), m_kwinService},
            {QStringLiteral("kwinDetected"), m_kwinDetected},
            {QStringLiteral("layerShellQt"), m_layerShellAvailable},
            {QStringLiteral("realSessionReady"),
             m_waylandSession && m_kwinService && m_layerShellAvailable},
            {QStringLiteral("mock"), false},
            {QStringLiteral("diagnostic"), m_diagnostic}};
}

QVariantMap SessionRuntimeBackend::systemInfo() const {
    QString osName = QSysInfo::prettyProductName();
    QFile osRelease(QStringLiteral("/etc/os-release"));
    if (osRelease.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!osRelease.atEnd()) {
            const auto line = QString::fromUtf8(osRelease.readLine()).trimmed();
            if (line.startsWith(QStringLiteral("PRETTY_NAME="))) {
                auto val = line.mid(12).trimmed();
                if (val.startsWith(QLatin1Char('"')) && val.endsWith(QLatin1Char('"')) &&
                    val.size() >= 2)
                    val = val.mid(1, val.size() - 2);
                if (!val.isEmpty())
                    osName = val;
                break;
            }
        }
    }

    QString cpuModel = QSysInfo::currentCpuArchitecture();
    QFile cpuInfo(QStringLiteral("/proc/cpuinfo"));
    if (cpuInfo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!cpuInfo.atEnd()) {
            const auto line = QString::fromUtf8(cpuInfo.readLine());
            if (line.startsWith(QStringLiteral("model name")) ||
                line.startsWith(QStringLiteral("Hardware"))) {
                const auto val = line.section(QLatin1Char(':'), 1).trimmed();
                if (!val.isEmpty()) {
                    cpuModel = val;
                    break;
                }
            }
        }
    }

    QString memoryTotal;
    QFile memInfo(QStringLiteral("/proc/meminfo"));
    if (memInfo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!memInfo.atEnd()) {
            const auto line = QString::fromUtf8(memInfo.readLine());
            if (line.startsWith(QStringLiteral("MemTotal:"))) {
                const auto kbStr =
                    line.section(QLatin1Char(':'), 1).trimmed().split(QLatin1Char(' ')).value(0);
                bool ok = false;
                const double kb = kbStr.toDouble(&ok);
                if (ok && kb > 0) {
                    const double gib = kb / (1024.0 * 1024.0);
                    memoryTotal = QStringLiteral("%1 GiB").arg(gib, 0, 'f', 1);
                }
                break;
            }
        }
    }

    return {
        {QStringLiteral("osName"), osName},
        {QStringLiteral("kernel"),
         QStringLiteral("%1 %2").arg(QSysInfo::kernelType(), QSysInfo::kernelVersion())},
        {QStringLiteral("architecture"), QSysInfo::currentCpuArchitecture()},
        {QStringLiteral("cpuModel"), cpuModel},
        {QStringLiteral("cpuCores"), QThread::idealThreadCount()},
        {QStringLiteral("memoryTotal"), memoryTotal},
        {QStringLiteral("hostname"), QSysInfo::machineHostName()},
        {QStringLiteral("qtVersion"), QLibraryInfo::version().toString()},
    };
}

} // namespace klde
