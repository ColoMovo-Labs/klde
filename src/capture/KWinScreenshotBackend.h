// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QImage>
#include <QMutex>
#include <QObject>
#include <QQmlEngine>
#include <QQmlImageProviderBase>
#include <QQuickImageProvider>
#include <QtQmlIntegration/qqmlintegration.h>

namespace klde {

class KWinScreenshotBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by ShellServices")
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool hasFrozenFrame READ hasFrozenFrame NOTIFY frozenFrameChanged)
    Q_PROPERTY(QString frozenSource READ frozenSource NOTIFY frozenFrameChanged)
    Q_PROPERTY(int frozenWidth READ frozenWidth NOTIFY frozenFrameChanged)
    Q_PROPERTY(int frozenHeight READ frozenHeight NOTIFY frozenFrameChanged)
    Q_PROPERTY(QString targetScreen READ targetScreen NOTIFY frozenFrameChanged)
    Q_PROPERTY(QString lastSavedPath READ lastSavedPath NOTIFY lastSavedPathChanged)

  public:
    explicit KWinScreenshotBackend(QObject *parent = nullptr);
    ~KWinScreenshotBackend() override;

    bool busy() const { return m_busy; }
    bool hasFrozenFrame() const;
    QString frozenSource() const;
    int frozenWidth() const;
    int frozenHeight() const;
    QString targetScreen() const { return m_targetScreen; }
    QString lastSavedPath() const { return m_lastSavedPath; }

    QQuickImageProvider *createImageProvider();
    QImage frozenFrameCopy() const;

    Q_INVOKABLE bool requestCapture(const QString &screenName = {});
    Q_INVOKABLE QString savePath() const;
    Q_INVOKABLE bool commitFrozenCapture(qreal x, qreal y, qreal w, qreal h, qreal viewW,
                                         qreal viewH, bool regionMode, bool copyClipboard);
    Q_INVOKABLE bool cropAndSaveFile(const QString &sourcePath, const QString &destPath, qreal x,
                                     qreal y, qreal w, qreal h, qreal dpr) const;
    Q_INVOKABLE bool copyFileToClipboard(const QString &path) const;
    Q_INVOKABLE bool copyImageToClipboard(const QImage &image) const;
    Q_INVOKABLE void clearFrozenFrame();

    static bool isKWinScreenShot2Available();

  signals:
    void busyChanged();
    void frozenFrameChanged();
    void lastSavedPathChanged();
    void captured(const QString &screenName, bool hasFrozenFrame);

  private:
    void setFrozenFrame(const QImage &image, const QString &screenName);
    void setBusy(bool busy);

    mutable QMutex m_mutex;
    QImage m_frozenFrame;
    QString m_targetScreen;
    QString m_lastSavedPath;
    int m_revision = 0;
    bool m_busy = false;
};

} // namespace klde
