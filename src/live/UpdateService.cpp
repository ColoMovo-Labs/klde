// SPDX-License-Identifier: GPL-3.0-or-later
#include "UpdateService.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QTimer>

namespace klde {
namespace {
const auto Query = QStringLiteral("/usr/bin/dpkg-query");
const auto Apt = QStringLiteral("/usr/bin/apt");
const auto AptGet = QStringLiteral("/usr/bin/apt-get");
const auto Pkexec = QStringLiteral("/usr/bin/pkexec");
bool canCheckUpdates() { return QFileInfo(Query).isExecutable() && QFileInfo(Apt).isExecutable(); }
bool canInstallUpdates() {
    return QFileInfo(Pkexec).isExecutable() && QFileInfo(AptGet).isExecutable();
}
QProcessEnvironment cLocaleEnvironment() {
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    env.insert(QStringLiteral("DEBIAN_FRONTEND"), QStringLiteral("noninteractive"));
    return env;
}

const QStringList &trackedPackages() {
    static const QStringList list{
        QStringLiteral("klde-shell-preview"),   QStringLiteral("owode-session"),
        QStringLiteral("owode-window-effects"), QStringLiteral("owode-files"),
        QStringLiteral("owode-calculator"),     QStringLiteral("owode-terminal"),
        QStringLiteral("owode-utilities"),      QStringLiteral("waydroid"),
    };
    return list;
}

bool isOwodePackage(const QString &name) {
    return name.startsWith(QStringLiteral("owode-")) || name.startsWith(QStringLiteral("klde-"));
}
} // namespace

UpdateService::UpdateService(QObject *parent) : QObject(parent) { populatePreviewState(); }

void UpdateService::setLiveEnabled(bool live) {
    if (m_live == live)
        return;
    m_live = live;
    if (m_live) {
        m_components.clear();
        m_updates.clear();
        m_owodeVersion = QCoreApplication::applicationVersion();
        m_lastChecked.clear();
        m_statusMessage.clear();
        if (canCheckUpdates())
            QTimer::singleShot(1200, this, &UpdateService::checkNow);
    } else {
        populatePreviewState();
    }
    emit changed();
}

void UpdateService::populatePreviewState() {
    m_checking = false;
    m_upgrading = false;
    m_owodeVersion = QStringLiteral("0.1.0");
    m_lastChecked = QStringLiteral("--:--");
    m_statusMessage.clear();
    m_updates.clear();
    m_components = {
        QVariantMap{{QStringLiteral("packageName"), QStringLiteral("klde-shell-preview")},
                    {QStringLiteral("version"), QStringLiteral("0.1.0")},
                    {QStringLiteral("installed"), true}},
        QVariantMap{{QStringLiteral("packageName"), QStringLiteral("owode-session")},
                    {QStringLiteral("version"), QStringLiteral("0.1.0")},
                    {QStringLiteral("installed"), true}},
        QVariantMap{{QStringLiteral("packageName"), QStringLiteral("owode-window-effects")},
                    {QStringLiteral("version"), QStringLiteral("0.7.2")},
                    {QStringLiteral("installed"), true}},
        QVariantMap{{QStringLiteral("packageName"), QStringLiteral("waydroid")},
                    {QStringLiteral("version"), QStringLiteral("1.6.3")},
                    {QStringLiteral("installed"), true}},
    };
}

bool UpdateService::isValidPackageName(const QString &name) {
    static const QRegularExpression re(QStringLiteral("^[a-z0-9][a-z0-9+.-]{0,127}$"));
    return re.match(name).hasMatch();
}

QVariantList UpdateService::parseDpkgVersions(const QByteArray &output,
                                              const QStringList &packages) {
    QHash<QString, QString> found;
    const auto lines = QString::fromUtf8(output).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &line : lines) {
        const auto parts = line.split(QLatin1Char('\t'));
        if (parts.size() >= 2 && !parts.at(0).trimmed().isEmpty())
            found.insert(parts.at(0).trimmed(), parts.at(1).trimmed());
    }
    QVariantList components;
    for (const auto &pkg : packages) {
        const auto ver = found.value(pkg);
        components.append(QVariantMap{{QStringLiteral("packageName"), pkg},
                                      {QStringLiteral("version"), ver},
                                      {QStringLiteral("installed"), !ver.isEmpty()}});
    }
    return components;
}

QVariantList UpdateService::parseAptUpgradable(const QByteArray &output) {
    QVariantList result;
    // Example with LC_ALL=C:
    // pkg/testing 3.20261118.1 amd64 [upgradable from: 3.20260923.1]
    static const QRegularExpression lineRe(QStringLiteral(
        "^([^/\\s]+)/\\S+\\s+(\\S+)\\s+(\\S+)\\s+\\[upgradable from:\\s*([^\\]]+)\\]"));
    const auto lines = QString::fromUtf8(output).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &rawLine : lines) {
        const auto match = lineRe.match(rawLine.trimmed());
        if (!match.hasMatch())
            continue;
        const auto pkg = match.captured(1).trimmed();
        result.append(QVariantMap{
            {QStringLiteral("packageName"), pkg},
            {QStringLiteral("candidateVersion"), match.captured(2).trimmed()},
            {QStringLiteral("arch"), match.captured(3).trimmed()},
            {QStringLiteral("currentVersion"), match.captured(4).trimmed()},
            {QStringLiteral("isOwode"), isOwodePackage(pkg)},
        });
    }
    return result;
}

QVariantMap UpdateService::state() const {
    int owodeCount = 0;
    for (const auto &entry : m_updates) {
        if (entry.toMap().value(QStringLiteral("isOwode")).toBool())
            ++owodeCount;
    }
    return {
        {QStringLiteral("mock"), !m_live},
        {QStringLiteral("available"), !m_live || canCheckUpdates()},
        {QStringLiteral("canManage"), m_live && canCheckUpdates() && canInstallUpdates()},
        {QStringLiteral("checking"), m_checking},
        {QStringLiteral("upgrading"), m_upgrading},
        {QStringLiteral("upToDate"), !m_checking && m_updates.isEmpty() &&
                                         !m_lastChecked.isEmpty() && m_statusMessage.isEmpty()},
        {QStringLiteral("upgradableCount"), static_cast<int>(m_updates.size())},
        {QStringLiteral("owodeUpgradableCount"), owodeCount},
        {QStringLiteral("owodeVersion"), m_owodeVersion},
        {QStringLiteral("lastChecked"), m_lastChecked},
        {QStringLiteral("statusMessage"), m_statusMessage},
        {QStringLiteral("components"), m_components},
        {QStringLiteral("updates"), m_updates},
    };
}

void UpdateService::checkNow() {
    if (!m_live) {
        m_lastChecked = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"));
        emit changed();
        return;
    }
    if (m_checking || m_upgrading || !canCheckUpdates())
        return;
    m_checking = true;
    m_statusMessage.clear();
    emit changed();
    runDpkgQuery();
}

void UpdateService::handleFailedStart(QProcess *process) {
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_checking = false;
        m_upgrading = false;
        m_statusMessage = process->errorString();
        process->deleteLater();
        emit changed();
    });
}

void UpdateService::runDpkgQuery() {
    auto *proc = new QProcess(this);
    proc->setProcessEnvironment(cLocaleEnvironment());
    handleFailedStart(proc);
    connect(proc, &QProcess::finished, this, [this, proc](int, QProcess::ExitStatus) {
        const auto out = proc->readAllStandardOutput();
        proc->deleteLater();
        m_components = parseDpkgVersions(out, trackedPackages());
        for (const auto &item : m_components) {
            const auto map = item.toMap();
            if (map.value(QStringLiteral("packageName")) == QStringLiteral("klde-shell-preview") &&
                !map.value(QStringLiteral("version")).toString().isEmpty()) {
                m_owodeVersion = map.value(QStringLiteral("version")).toString();
                break;
            }
        }
        runAptUpgradable();
    });
    QStringList args{QStringLiteral("-W"), QStringLiteral("-f=${Package}\t${Version}\n")};
    args.append(trackedPackages());
    proc->start(Query, args);
}

void UpdateService::runAptUpgradable() {
    auto *proc = new QProcess(this);
    proc->setProcessEnvironment(cLocaleEnvironment());
    handleFailedStart(proc);
    connect(proc, &QProcess::finished, this, [this, proc](int exitCode, QProcess::ExitStatus) {
        const auto out = proc->readAllStandardOutput();
        const auto err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        m_checking = false;
        if (exitCode == 0) {
            m_updates = parseAptUpgradable(out);
            m_lastChecked = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"));
        } else {
            m_statusMessage =
                err.isEmpty() ? tr("Could not check for package updates.") : err.left(2048);
        }
        emit changed();
    });
    proc->start(Apt, {QStringLiteral("list"), QStringLiteral("--upgradable")});
}

void UpdateService::checkRemote() {
    if (!m_live) {
        checkNow();
        return;
    }
    if (m_checking || m_upgrading || !canCheckUpdates() || !canInstallUpdates())
        return;
    m_checking = true;
    m_statusMessage.clear();
    emit changed();

    auto *proc = new QProcess(this);
    proc->setProcessEnvironment(cLocaleEnvironment());
    handleFailedStart(proc);
    connect(
        proc, &QProcess::finished, this, [this, proc](int exitCode, QProcess::ExitStatus status) {
            const auto err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
            proc->deleteLater();
            if (status != QProcess::NormalExit || exitCode != 0) {
                m_checking = false;
                m_statusMessage = err.isEmpty() ? tr("Repository refresh did not complete.") : err;
                emit changed();
                return;
            }
            runDpkgQuery();
        });
    proc->start(Pkexec,
                {QStringLiteral("/usr/bin/env"), QStringLiteral("DEBIAN_FRONTEND=noninteractive"),
                 AptGet, QStringLiteral("update")});
}

bool UpdateService::installPackages(const QStringList &packages) {
    if (!m_live || m_checking || m_upgrading || packages.isEmpty())
        return false;
    if (!canCheckUpdates() || !canInstallUpdates())
        return false;
    QStringList sanitized;
    sanitized.reserve(packages.size());
    for (const auto &pkg : packages) {
        if (!isValidPackageName(pkg))
            return false;
        sanitized.append(pkg);
    }
    m_upgrading = true;
    m_statusMessage.clear();
    emit changed();

    QStringList args{QStringLiteral("/usr/bin/env"),
                     QStringLiteral("DEBIAN_FRONTEND=noninteractive"),
                     AptGet,
                     QStringLiteral("install"),
                     QStringLiteral("-y"),
                     QStringLiteral("--only-upgrade"),
                     QStringLiteral("--")};
    args.append(sanitized);

    auto *proc = new QProcess(this);
    proc->setProcessEnvironment(cLocaleEnvironment());
    handleFailedStart(proc);
    connect(proc, &QProcess::finished, this,
            [this, proc](int exitCode, QProcess::ExitStatus status) {
                const auto err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                proc->deleteLater();
                m_upgrading = false;
                if (status == QProcess::NormalExit && exitCode == 0) {
                    m_statusMessage = tr("Packages updated.");
                    emit changed();
                    checkNow();
                } else {
                    m_statusMessage = err.isEmpty() ? tr("Package upgrade failed.") : err;
                    emit changed();
                }
            });
    proc->start(Pkexec, args);
    return true;
}

bool UpdateService::installAllUpdates() {
    QStringList pkgs;
    for (const auto &item : std::as_const(m_updates))
        pkgs.append(item.toMap().value(QStringLiteral("packageName")).toString());
    return installPackages(pkgs);
}

bool UpdateService::installOwodeUpdates() {
    QStringList pkgs;
    for (const auto &item : std::as_const(m_updates)) {
        const auto map = item.toMap();
        if (map.value(QStringLiteral("isOwode")).toBool())
            pkgs.append(map.value(QStringLiteral("packageName")).toString());
    }
    return installPackages(pkgs);
}

} // namespace klde
