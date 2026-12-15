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
    Q_PROPERTY(qreal backdropLuminance READ backdropLuminance NOTIFY backdropLuminanceChanged)
    Q_PROPERTY(bool backdropDark READ backdropDark WRITE setBackdropDark NOTIFY backdropLuminanceChanged)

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
    qreal backdropLuminance() const { return m_backdropLuminance; }
    bool backdropDark() const { return m_backdropDark; }
    void setBackdropDark(bool dark);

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
    Q_INVOKABLE void probeBackdropRegion(const QString &screenName, qreal x, qreal y, qreal w,
                                         qreal h, qreal screenW, qreal screenH);
    Q_INVOKABLE void resetBackdropProbe();

    static bool isKWinScreenShot2Available();
    static qreal computeRegionLuminance(const QImage &image, const QRect &region);

  signals:
    void busyChanged();
    void frozenFrameChanged();
    void lastSavedPathChanged();
    void backdropLuminanceChanged();
    void captured(const QString &screenName, bool hasFrozenFrame);

  private:
    void setFrozenFrame(const QImage &image, const QString &screenName);
    void setBusy(bool busy);

    mutable QMutex m_mutex;
    QImage m_frozenFrame;
    QString m_targetScreen;
    QString m_lastSavedPath;
    int m_revision = 0;
    quint64 m_probeGeneration = 0;
    qreal m_backdropLuminance = 0.78;
    bool m_backdropDark = false;
    bool m_busy = false;
};

} // namespace klde
