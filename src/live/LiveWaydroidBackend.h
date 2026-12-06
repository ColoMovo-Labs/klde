// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "backends/PresentationBackends.h"
#include <QPointer>
#include <QProcess>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

namespace klde {
class ShellSettings;

// Live Waydroid controller for real desktop sessions. All process calls run
// asynchronously with strict argument validation so the shell never blocks.
class LiveWaydroidBackend final : public WaydroidBackend {
    Q_OBJECT
  public:
    explicit LiveWaydroidBackend(ShellSettings *settings, QObject *parent = nullptr);

    QVariantMap state() const override;
    Q_INVOKABLE bool setRunning(bool running) override;
    Q_INVOKABLE void refresh() override;
    Q_INVOKABLE bool setMultiWindow(bool enabled) override;
    Q_INVOKABLE bool setIndexApps(bool enabled) override;
    Q_INVOKABLE bool showFullUi() override;
    Q_INVOKABLE bool launchApp(const QString &packageId) override;
    Q_INVOKABLE bool installApk(const QUrl &source) override;
    Q_INVOKABLE bool removeApp(const QString &packageId) override;
    Q_INVOKABLE bool startContainer() override;
    Q_INVOKABLE bool initialize(const QString &systemType = QStringLiteral("VANILLA")) override;

    static QVariantMap parseStatusOutput(const QByteArray &output);
    static QVariantList parseAppListOutput(const QByteArray &output);
    static bool isValidPackageId(const QString &packageId);

  private:
    void handleFailedStart(QProcess *process, bool probe);
    void probeContainerAndStatus();
    void probeSessionDetails();
    void runActionProcess(const QString &program, const QStringList &arguments,
                          const QString &successMessage, const QString &failurePrefix,
                          bool refreshAfter = true);
    void scheduleRefreshBurst();
    void readStaticConfigFallback();

    QPointer<ShellSettings> m_settings;
    QPointer<QProcess> m_actionProcess;
    bool m_installed = false;
    bool m_initialized = false;
    bool m_containerRunning = false;
    bool m_sessionRunning = false;
    bool m_multiWindow = false;
    bool m_indexApps = true;
    bool m_busy = false;
    bool m_probing = false;
    bool m_probeQueued = false;
    QString m_vendor;
    QString m_ipAddress;
    QString m_sessionStatus = QStringLiteral("STOPPED");
    QString m_containerStatus = QStringLiteral("STOPPED");
    QString m_statusMessage;
    QVariantList m_apps;
};

} // namespace klde
