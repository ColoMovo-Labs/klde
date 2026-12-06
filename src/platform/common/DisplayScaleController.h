// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace klde {
// KScreen is invoked asynchronously with literal arguments, only in a native
// KWin session. Startup and refresh never change output configuration.
class DisplayScaleController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.displayScale")
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool pendingConfirmation READ pendingConfirmation NOTIFY changed)
    Q_PROPERTY(int secondsRemaining READ secondsRemaining NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
  public:
    explicit DisplayScaleController(QObject *parent = nullptr);
    // An explicit executable keeps tests on their own fixture process.
    DisplayScaleController(QString executable, QObject *parent, QString xrdbExecutable = {});
    ~DisplayScaleController() override;
    QVariantList outputs() const { return m_outputs; }
    bool available() const { return m_enabled && !m_outputs.isEmpty(); }
    bool busy() const { return m_phase != Phase::Idle; }
    bool pendingConfirmation() const { return m_pending; }
    int secondsRemaining() const { return m_seconds; }
    QString error() const { return m_error; }
    void setEnabled(bool enabled);
    void scheduleRefresh();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool apply(const QString &name, int percent);
    Q_INVOKABLE void keep();
    Q_INVOKABLE void revert();
    Q_INVOKABLE double scaleFor(const QString &name) const;
  signals:
    void changed();

  private:
    enum class Phase : quint8 {
        Idle,
        Inspect,
        Prepare,
        Apply,
        Verify,
        RevertInspect,
        RevertApply,
        RevertVerify
    };
    void run(Phase phase, const QStringList &arguments);
    void completed(int exitCode, QProcess::ExitStatus status);
    void failed(const QString &error);
    bool decode();
    QVariantMap output(const QString &name) const;
    void writeScale(Phase phase, double scale);
    void clearPending();
    void notifyIdle();
    void syncLegacyScale();
    void publishLegacyScale();
    QString m_executable;
    QProcess m_process;
    QString m_xrdbExecutable;
    QProcess m_xresources;
    QTimer m_xresourcesTimeout;
    double m_legacyScale = 0, m_publishedLegacyScale = 0;
    QTimer m_timeout;
    QTimer m_countdown;
    QTimer m_refreshDelay;
    QByteArray m_buffer;
    QVariantList m_outputs;
    QString m_target;
    QString m_error;
    Phase m_phase = Phase::Idle;
    double m_requested = 1;
    double m_previous = 1;
    int m_seconds = 0;
    bool m_enabled = false;
    bool m_pending = false;
    bool m_refreshQueued = false;
};
} // namespace klde
