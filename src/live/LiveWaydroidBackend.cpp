// SPDX-License-Identifier: GPL-3.0-or-later
#include "LiveWaydroidBackend.h"
#include "settings/ShellSettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>

namespace klde {
namespace {
QProcessEnvironment cleanLocaleEnvironment() {
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    return env;
}

bool hasWaydroidImages() {
    if (!QFileInfo::exists(QStringLiteral("/var/lib/waydroid/waydroid.cfg")))
        return false;
    const QDir dir(QStringLiteral("/var/lib/waydroid/images"));
    return dir.exists() && !dir.entryList({QStringLiteral("*.img")}, QDir::Files).isEmpty();
}
} // namespace

LiveWaydroidBackend::LiveWaydroidBackend(ShellSettings *settings, QObject *parent)
    : WaydroidBackend(parent), m_settings(settings) {
    m_installed = !QStandardPaths::findExecutable(QStringLiteral("waydroid")).isEmpty();
    m_initialized = hasWaydroidImages();
    if (m_settings) {
        if (!m_settings->contains(QStringLiteral("waydroid.indexApps")))
            m_settings->define(QStringLiteral("waydroid.indexApps"), QMetaType::fromType<bool>(),
                               true);
        m_indexApps = m_settings->value(QStringLiteral("waydroid.indexApps")).toBool();
        connect(m_settings, &ShellSettings::valueChanged, this, [this](const QString &key) {
            if (key == QStringLiteral("waydroid.indexApps")) {
                const bool next = m_settings->value(key).toBool();
                if (m_indexApps != next) {
                    m_indexApps = next;
                    emit indexAppsChanged(m_indexApps);
                    emit changed();
                }
            }
        });
    }
    readStaticConfigFallback();
    QTimer::singleShot(400, this, &LiveWaydroidBackend::refresh);
}

bool LiveWaydroidBackend::isValidPackageId(const QString &packageId) {
    static const QRegularExpression pattern(QStringLiteral("^[A-Za-z0-9_]+(\\.[A-Za-z0-9_-]+)*$"));
    return !packageId.isEmpty() && packageId.size() <= 192 && !packageId.startsWith('-') &&
           pattern.match(packageId).hasMatch();
}

QVariantMap LiveWaydroidBackend::parseStatusOutput(const QByteArray &output) {
    QVariantMap parsed;
    const auto text = QString::fromUtf8(output);
    const auto lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &rawLine : lines) {
        const auto line = rawLine.trimmed();
        const int colon = line.indexOf(QLatin1Char(':'));
        if (colon <= 0)
            continue;
        const auto key = line.left(colon).trimmed().toLower();
        const auto value = line.mid(colon + 1).trimmed();
        if (key == QStringLiteral("session"))
            parsed.insert(QStringLiteral("sessionStatus"), value.toUpper());
        else if (key == QStringLiteral("container"))
            parsed.insert(QStringLiteral("containerStatus"), value.toUpper());
        else if (key == QStringLiteral("vendor type"))
            parsed.insert(QStringLiteral("vendor"), value);
        else if (key == QStringLiteral("ip address"))
            parsed.insert(QStringLiteral("ipAddress"), value);
    }
    return parsed;
}

QVariantList LiveWaydroidBackend::parseAppListOutput(const QByteArray &output) {
    QVariantList apps;
    const auto lines = QString::fromUtf8(output).split(QLatin1Char('\n'));
    QString currentName;
    QString currentPkg;
    QString currentVersion;
    const auto flush = [&] {
        if (!currentPkg.isEmpty()) {
            apps.append(QVariantMap{
                {QStringLiteral("id"), currentPkg},
                {QStringLiteral("name"), currentName.isEmpty() ? currentPkg : currentName},
                {QStringLiteral("version"), currentVersion}});
        }
        currentName.clear();
        currentPkg.clear();
        currentVersion.clear();
    };
    for (const auto &raw : lines) {
        const auto line = raw.trimmed();
        if (line.isEmpty()) {
            flush();
            continue;
        }
        if (line.startsWith(QStringLiteral("Name:"), Qt::CaseInsensitive)) {
            if (!currentPkg.isEmpty())
                flush();
            currentName = line.mid(5).trimmed();
        } else if (line.startsWith(QStringLiteral("packageName:"), Qt::CaseInsensitive)) {
            currentPkg = line.mid(12).trimmed();
        } else if (line.startsWith(QStringLiteral("versionName:"), Qt::CaseInsensitive)) {
            currentVersion = line.mid(12).trimmed();
        }
    }
    flush();
    std::sort(apps.begin(), apps.end(), [](const QVariant &a, const QVariant &b) {
        return QString::localeAwareCompare(a.toMap().value(QStringLiteral("name")).toString(),
                                           b.toMap().value(QStringLiteral("name")).toString()) < 0;
    });
    return apps;
}

void LiveWaydroidBackend::readStaticConfigFallback() {
    QFile cfg(QStringLiteral("/var/lib/waydroid/waydroid.cfg"));
    if (!cfg.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    bool inProperties = false;
    while (!cfg.atEnd()) {
        const auto line = QString::fromUtf8(cfg.readLine()).trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inProperties = (line == QStringLiteral("[properties]"));
            continue;
        }
        if (inProperties && line.startsWith(QStringLiteral("persist.waydroid.multi_windows"))) {
            const auto val = line.section(QLatin1Char('='), 1).trimmed().toLower();
            m_multiWindow = (val == QStringLiteral("true") || val == QStringLiteral("1"));
        }
    }
}

QVariantMap LiveWaydroidBackend::state() const {
    return {
        {QStringLiteral("mock"), false},
        {QStringLiteral("installed"), m_installed},
        {QStringLiteral("available"), m_installed},
        {QStringLiteral("initialized"), m_initialized},
        {QStringLiteral("containerRunning"), m_containerRunning},
        {QStringLiteral("running"), m_sessionRunning},
        {QStringLiteral("multiWindow"), m_multiWindow},
        {QStringLiteral("indexApps"), m_indexApps},
        {QStringLiteral("busy"), m_busy},
        {QStringLiteral("vendor"), m_vendor},
        {QStringLiteral("ipAddress"), m_ipAddress},
        {QStringLiteral("sessionStatus"), m_sessionStatus},
        {QStringLiteral("containerStatus"), m_containerStatus},
        {QStringLiteral("statusMessage"), m_statusMessage},
        {QStringLiteral("apps"), m_apps},
    };
}

void LiveWaydroidBackend::refresh() {
    m_installed = !QStandardPaths::findExecutable(QStringLiteral("waydroid")).isEmpty();
    m_initialized = hasWaydroidImages();
    if (!m_installed) {
        m_containerRunning = false;
        m_sessionRunning = false;
        m_sessionStatus = QStringLiteral("UNAVAILABLE");
        m_containerStatus = QStringLiteral("STOPPED");
        m_apps.clear();
        emit changed();
        return;
    }
    if (m_probing) {
        m_probeQueued = true;
        return;
    }
    m_probing = true;
    probeContainerAndStatus();
}

void LiveWaydroidBackend::handleFailedStart(QProcess *process, bool probe) {
    connect(process, &QProcess::errorOccurred, this, [this, process, probe](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        if (probe) {
            m_probing = false;
            m_probeQueued = false;
        } else {
            m_busy = false;
        }
        m_statusMessage = process->errorString();
        process->deleteLater();
        emit changed();
    });
}

void LiveWaydroidBackend::probeContainerAndStatus() {
    auto *containerProc = new QProcess(this);
    containerProc->setProcessEnvironment(cleanLocaleEnvironment());
    handleFailedStart(containerProc, true);
    connect(containerProc, &QProcess::finished, this,
            [this, containerProc](int exitCode, QProcess::ExitStatus) {
                const auto activeOut =
                    QString::fromUtf8(containerProc->readAllStandardOutput()).trimmed();
                containerProc->deleteLater();
                const bool systemdActive = (exitCode == 0 && activeOut == QStringLiteral("active"));

                auto *statusProc = new QProcess(this);
                statusProc->setProcessEnvironment(cleanLocaleEnvironment());
                handleFailedStart(statusProc, true);
                connect(statusProc, &QProcess::finished, this,
                        [this, statusProc, systemdActive](int, QProcess::ExitStatus) {
                            const auto out = statusProc->readAllStandardOutput();
                            statusProc->deleteLater();
                            const auto parsed = parseStatusOutput(out);
                            m_sessionStatus =
                                parsed
                                    .value(QStringLiteral("sessionStatus"),
                                           m_initialized ? QStringLiteral("STOPPED")
                                                         : QStringLiteral("UNINITIALIZED"))
                                    .toString();
                            m_sessionRunning = (m_sessionStatus == QStringLiteral("RUNNING"));
                            const auto containerFromStatus =
                                parsed.value(QStringLiteral("containerStatus")).toString();
                            m_containerStatus = containerFromStatus.isEmpty()
                                                    ? (systemdActive ? QStringLiteral("RUNNING")
                                                                     : QStringLiteral("STOPPED"))
                                                    : containerFromStatus;
                            m_containerRunning =
                                (m_containerStatus == QStringLiteral("RUNNING") || systemdActive);
                            m_vendor = parsed.value(QStringLiteral("vendor")).toString();
                            m_ipAddress = parsed.value(QStringLiteral("ipAddress")).toString();

                            if (m_sessionRunning) {
                                probeSessionDetails();
                            } else {
                                readStaticConfigFallback();
                                m_apps.clear();
                                m_probing = false;
                                emit changed();
                                if (m_probeQueued) {
                                    m_probeQueued = false;
                                    refresh();
                                }
                            }
                        });
                statusProc->start(QStringLiteral("waydroid"), {QStringLiteral("status")});
            });
    containerProc->start(
        QStringLiteral("systemctl"),
        {QStringLiteral("is-active"), QStringLiteral("waydroid-container.service")});
}

void LiveWaydroidBackend::probeSessionDetails() {
    auto *propProc = new QProcess(this);
    propProc->setProcessEnvironment(cleanLocaleEnvironment());
    handleFailedStart(propProc, true);
    connect(propProc, &QProcess::finished, this,
            [this, propProc](int exitCode, QProcess::ExitStatus) {
                const auto propOut = QString::fromUtf8(propProc->readAllStandardOutput()).trimmed();
                propProc->deleteLater();
                if (exitCode == 0) {
                    const auto lower = propOut.toLower();
                    if (lower.contains(QStringLiteral("true")))
                        m_multiWindow = true;
                    else if (lower.contains(QStringLiteral("false")))
                        m_multiWindow = false;
                }

                auto *appProc = new QProcess(this);
                appProc->setProcessEnvironment(cleanLocaleEnvironment());
                handleFailedStart(appProc, true);
                connect(appProc, &QProcess::finished, this,
                        [this, appProc](int appExit, QProcess::ExitStatus) {
                            const auto appOut = appProc->readAllStandardOutput();
                            appProc->deleteLater();
                            if (appExit == 0)
                                m_apps = parseAppListOutput(appOut);
                            m_probing = false;
                            emit changed();
                            if (m_probeQueued) {
                                m_probeQueued = false;
                                refresh();
                            }
                        });
                appProc->start(QStringLiteral("waydroid"),
                               {QStringLiteral("app"), QStringLiteral("list")});
            });
    propProc->start(QStringLiteral("waydroid"), {QStringLiteral("prop"), QStringLiteral("get"),
                                                 QStringLiteral("persist.waydroid.multi_windows")});
}

void LiveWaydroidBackend::scheduleRefreshBurst() {
    QTimer::singleShot(900, this, &LiveWaydroidBackend::refresh);
    QTimer::singleShot(2600, this, &LiveWaydroidBackend::refresh);
}

void LiveWaydroidBackend::runActionProcess(const QString &program, const QStringList &arguments,
                                           const QString &successMessage,
                                           const QString &failurePrefix, bool refreshAfter) {
    if (m_busy)
        return;
    m_busy = true;
    m_statusMessage.clear();
    emit changed();

    auto *proc = new QProcess(this);
    m_actionProcess = proc;
    proc->setProcessEnvironment(cleanLocaleEnvironment());
    handleFailedStart(proc, false);
    connect(proc, &QProcess::finished, this,
            [this, proc, successMessage, failurePrefix, refreshAfter](int exitCode,
                                                                      QProcess::ExitStatus status) {
                const auto err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                const auto out = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
                proc->deleteLater();
                m_busy = false;
                if (status == QProcess::NormalExit && exitCode == 0) {
                    m_statusMessage = successMessage;
                } else {
                    const auto detail = err.isEmpty() ? out : err;
                    m_statusMessage = detail.isEmpty()
                                          ? failurePrefix
                                          : QStringLiteral("%1: %2").arg(failurePrefix, detail);
                }
                emit changed();
                if (refreshAfter)
                    refresh();
            });
    proc->start(program, arguments);
}

bool LiveWaydroidBackend::setRunning(bool running) {
    if (!m_installed || m_busy)
        return false;
    if (!m_initialized) {
        m_statusMessage = tr("Waydroid images are not initialized yet.");
        emit changed();
        return false;
    }
    if (running) {
        if (!m_containerRunning) {
            const auto pkexec = QStandardPaths::findExecutable(QStringLiteral("pkexec"));
            if (pkexec.isEmpty())
                return false;
            m_busy = true;
            m_statusMessage.clear();
            emit changed();
            auto *proc = new QProcess(this);
            handleFailedStart(proc, false);
            connect(proc, &QProcess::finished, this,
                    [this, proc](int exitCode, QProcess::ExitStatus status) {
                        const auto err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                        proc->deleteLater();
                        m_busy = false;
                        if (status == QProcess::NormalExit && exitCode == 0) {
                            QProcess::startDetached(
                                QStringLiteral("waydroid"),
                                {QStringLiteral("session"), QStringLiteral("start")});
                            scheduleRefreshBurst();
                        } else {
                            m_statusMessage =
                                err.isEmpty() ? tr("Failed to start Waydroid container.") : err;
                            emit changed();
                        }
                    });
            proc->start(pkexec, {QStringLiteral("/usr/bin/systemctl"), QStringLiteral("start"),
                                 QStringLiteral("waydroid-container.service")});
            return true;
        }
        const bool ok = QProcess::startDetached(
            QStringLiteral("waydroid"), {QStringLiteral("session"), QStringLiteral("start")});
        if (ok)
            scheduleRefreshBurst();
        return ok;
    }
    runActionProcess(QStringLiteral("waydroid"),
                     {QStringLiteral("session"), QStringLiteral("stop")},
                     tr("Waydroid session stopped."), tr("Failed to stop Waydroid session"));
    return true;
}

bool LiveWaydroidBackend::setMultiWindow(bool enabled) {
    if (!m_installed || !m_initialized || m_busy)
        return false;
    m_multiWindow = enabled;
    emit changed();
    if (!m_sessionRunning) {
        if (!m_containerRunning) {
            m_statusMessage = tr("Start Waydroid session to apply multi-window mode.");
            emit changed();
            return true;
        }
    }
    runActionProcess(QStringLiteral("waydroid"),
                     {QStringLiteral("prop"), QStringLiteral("set"),
                      QStringLiteral("persist.waydroid.multi_windows"),
                      enabled ? QStringLiteral("true") : QStringLiteral("false")},
                     enabled ? tr("Multi-window mode enabled.") : tr("Multi-window mode disabled."),
                     tr("Failed to update multi-window property"));
    return true;
}

bool LiveWaydroidBackend::setIndexApps(bool enabled) {
    if (!m_settings)
        return false;
    return m_settings->setValue(QStringLiteral("waydroid.indexApps"), enabled);
}

bool LiveWaydroidBackend::showFullUi() {
    if (!m_installed || !m_initialized || !m_containerRunning) {
        if (m_installed && m_initialized && !m_containerRunning)
            startContainer();
        return false;
    }
    const bool ok =
        QProcess::startDetached(QStringLiteral("waydroid"), {QStringLiteral("show-full-ui")});
    if (ok)
        scheduleRefreshBurst();
    return ok;
}

bool LiveWaydroidBackend::launchApp(const QString &packageId) {
    if (!m_installed || !m_initialized || !isValidPackageId(packageId))
        return false;
    const bool ok = QProcess::startDetached(
        QStringLiteral("waydroid"), {QStringLiteral("app"), QStringLiteral("launch"), packageId});
    if (ok)
        scheduleRefreshBurst();
    return ok;
}

bool LiveWaydroidBackend::installApk(const QUrl &source) {
    if (!m_installed || !m_initialized || m_busy || !source.isLocalFile())
        return false;
    const QFileInfo info(source.toLocalFile());
    if (!info.isFile() || info.suffix().compare(QStringLiteral("apk"), Qt::CaseInsensitive) != 0) {
        m_statusMessage = tr("Select a valid local .apk file.");
        emit changed();
        return false;
    }
    runActionProcess(QStringLiteral("waydroid"),
                     {QStringLiteral("app"), QStringLiteral("install"), info.absoluteFilePath()},
                     tr("Installed %1.").arg(info.fileName()), tr("APK installation failed"));
    return true;
}

bool LiveWaydroidBackend::removeApp(const QString &packageId) {
    if (!m_installed || !m_initialized || m_busy || !isValidPackageId(packageId))
        return false;
    runActionProcess(QStringLiteral("waydroid"),
                     {QStringLiteral("app"), QStringLiteral("remove"), packageId},
                     tr("Removed %1.").arg(packageId), tr("Failed to remove app"));
    return true;
}

bool LiveWaydroidBackend::startContainer() {
    if (!m_installed || m_busy)
        return false;
    const auto pkexec = QStandardPaths::findExecutable(QStringLiteral("pkexec"));
    if (pkexec.isEmpty())
        return false;
    runActionProcess(pkexec,
                     {QStringLiteral("/usr/bin/systemctl"), QStringLiteral("start"),
                      QStringLiteral("waydroid-container.service")},
                     tr("Waydroid container started."), tr("Failed to start container"));
    return true;
}

bool LiveWaydroidBackend::initialize(const QString &systemType) {
    if (!m_installed || m_busy)
        return false;
    const auto upper = systemType.trimmed().toUpper();
    if (upper != QStringLiteral("VANILLA") && upper != QStringLiteral("GAPPS"))
        return false;
    const auto pkexec = QStandardPaths::findExecutable(QStringLiteral("pkexec"));
    if (pkexec.isEmpty())
        return false;
    runActionProcess(
        pkexec, {QStringLiteral("/usr/bin/waydroid"), QStringLiteral("init"), QStringLiteral("-s"), upper},
        tr("Waydroid system image initialized."), tr("Waydroid initialization failed"));
    return true;
}

} // namespace klde
