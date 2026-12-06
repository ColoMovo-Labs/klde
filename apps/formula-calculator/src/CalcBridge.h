// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QElapsedTimer>
#include <QFileSystemWatcher>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>

class CalcBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool serverReady READ serverReady NOTIFY statusChanged)
    Q_PROPERTY(bool evaluationReady READ evaluationReady NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString backendError READ backendError NOTIFY statusChanged)
    Q_PROPERTY(QString basicError READ basicError NOTIFY basicErrorChanged)
    Q_PROPERTY(QString exactDisplay READ exactDisplay NOTIFY resultChanged)
    Q_PROPERTY(double lastOcrMs READ lastOcrMs NOTIFY resultChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY appearanceChanged)
    Q_PROPERTY(bool chinese READ chinese NOTIFY appearanceChanged)
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY appearanceChanged)
  public:
    explicit CalcBridge(QObject *parent = nullptr);
    ~CalcBridge() override;
    bool serverReady() const { return m_ocrReady; }
    bool evaluationReady() const { return m_evalReady; }
    bool busy() const { return !m_active.isNull() || !m_pendingPath.isEmpty(); }
    QString backendError() const { return m_backendError; }
    QString basicError() const { return m_basicError; }
    QString exactDisplay() const { return m_exactDisplay; }
    double lastOcrMs() const { return m_ocrMs; }
    bool dark() const { return m_dark; }
    bool chinese() const { return m_chinese; }
    QString wallpaper() const { return m_wallpaper; }
    Q_INVOKABLE QString evalBasicExpression(const QString &expression);
    Q_INVOKABLE QString newCapturePath();
    Q_INVOKABLE void recognizeImage(const QString &imagePath);
    Q_INVOKABLE void evaluateLatex(const QString &latex);
    Q_INVOKABLE void invalidatePending();
    Q_INVOKABLE void restartBackend();
    Q_INVOKABLE void copyText(const QString &text);
  signals:
    void calculationFinished(bool ok, QString latex, QString exact, QString approx, QString error);
    void statusChanged();
    void busyChanged();
    void basicErrorChanged();
    void resultChanged();
    void appearanceChanged();

  private:
    void startBackend();
    void stopBackend();
    void pollHealth();
    void refreshAppearance();
    void enqueue(const QString &path, const QJsonObject &payload);
    void dispatch(const QString &path, const QJsonObject &payload, quint64 revision);
    QNetworkRequest request(const QString &path) const;
    void fail(const QString &message, const QString &latex = {});
    void discardImage(const QJsonObject &payload);
    QTemporaryDir m_images;
    QProcess m_process;
    QNetworkAccessManager m_network;
    QTimer m_poll;
    QElapsedTimer m_startup;
    QFileSystemWatcher m_preferences;
    QPointer<QNetworkReply> m_active, m_health;
    QString m_token, m_backendError, m_basicError, m_exactDisplay, m_pendingPath;
    QJsonObject m_pendingPayload;
    QByteArray m_processErrors;
    quint64 m_revision = 0;
    int m_port = 18492;
    double m_ocrMs = -1;
    bool m_ocrReady = false, m_evalReady = false, m_stopping = false;
    bool m_dark = false, m_chinese = true;
    QString m_wallpaper = QStringLiteral("snow");
};
