// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QColor>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <functional>

namespace klde {
class AppearanceController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.appearance")
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool applicationThemeReady READ applicationThemeReady NOTIFY changed)
    Q_PROPERTY(bool frameAvailable READ frameAvailable NOTIFY changed)
    Q_PROPERTY(bool frameActive READ frameActive NOTIFY changed)
  public:
    explicit AppearanceController(QObject *parent = nullptr);
    AppearanceController(QString configDirectory, QString settingsExecutable, QObject *parent);
    ~AppearanceController() override;
    bool enabled() const { return m_enabled; }
    bool busy() const { return m_process.state() != QProcess::NotRunning || !m_queue.isEmpty(); }
    bool applicationThemeReady() const { return m_ready; }
    bool frameAvailable() const { return m_frameAvailable; }
    bool frameActive() const { return m_frameActive; }
    void setEnabled(bool enabled);
    Q_INVOKABLE bool scheduledDark(const QString &isoDate, int dayStart, int nightStart) const;
    Q_INVOKABLE bool publish(bool dark, const QVariantMap &colors, bool reducedMotion = false,
                             bool kdeSuiteTheme = true);
    Q_INVOKABLE void retry();
    Q_INVOKABLE bool configureWindows(int radius, bool focusBorder, const QColor &accent,
                                      bool reducedMotion);
  signals:
    void changed();
    void syncRequested();

  private:
    bool writePalette(bool dark, const QVariantMap &colors, bool reducedMotion, bool kdeSuiteTheme);
    void next();
    void probeEffect();
    void effectCall(const QString &method, const QVariantList &arguments,
                    std::function<void(const QDBusMessage &)> completed);
    QString m_directory;
    QString m_settingsExecutable;
    QVariantMap m_lastColors;
    QList<QStringList> m_queue;
    QProcess m_process;
    QTimer m_timeout;
    QDBusServiceWatcher m_kwinWatcher;
    QString m_kwinOwner;
    QVariantMap m_frameOptions;
    quint64 m_ownerGeneration = 0;
    bool m_frameAvailable = false;
    bool m_frameActive = false;
    bool m_dark = false;
    bool m_reducedMotion = false;
    bool m_kdeSuiteTheme = true;
    bool m_enabled = false;
    bool m_ready = false;
    bool m_failed = false;
};
} // namespace klde
