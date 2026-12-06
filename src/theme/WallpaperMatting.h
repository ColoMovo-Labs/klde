// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QNetworkAccessManager>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <atomic>
#include <memory>

class QImage;
class QNetworkReply;

namespace klde {

// Generates and caches transparent RGBA foreground cutout assets for desktop
// and lock-screen depth clocks using local ONNX Runtime saliency/matting models.
class WallpaperMatting : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.matting")
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString stage READ stage NOTIFY changed)
    Q_PROPERTY(qreal progress READ progress NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString activeModel READ activeModel NOTIFY changed)
    Q_PROPERTY(bool modelInstalled READ modelInstalled NOTIFY changed)
    Q_PROPERTY(QVariantList models READ models NOTIFY changed)
    Q_PROPERTY(QUrl foregroundAsset READ foregroundAsset NOTIFY changed)
    Q_PROPERTY(bool subjectDetected READ subjectDetected NOTIFY changed)
    Q_PROPERTY(qreal coverage READ coverage NOTIFY changed)
    Q_PROPERTY(qreal subjectTopRatio READ subjectTopRatio NOTIFY changed)

  public:
    struct ModelSpec {
        QString id;
        QString title;
        QString filename;
        int sizeMb = 0;
        int inputSize = 320;
        bool halfNorm = false;
        QString license;
        QString url;
    };

    struct CutoutResult {
        QString error;
        QString status;
        QUrl foregroundAsset;
        bool subjectDetected = false;
        qreal coverage = 0.0;
        qreal subjectTopRatio = 1.0;
    };

    explicit WallpaperMatting(QObject *parent = nullptr);
    ~WallpaperMatting() override;

    void configure(const QString &cacheDirectory, const QString &modelDirectory);

    bool available() const;
    bool enabled() const { return !m_cacheDirectory.isEmpty(); }
    bool busy() const { return !m_stage.isEmpty(); }
    QString stage() const { return m_stage; }
    qreal progress() const { return m_progress; }
    QString status() const { return m_status; }
    QString error() const { return m_error; }
    QString activeModel() const { return m_activeModel; }
    bool modelInstalled() const;
    QVariantList models() const;
    QUrl foregroundAsset() const { return m_foregroundAsset; }
    bool subjectDetected() const { return m_subjectDetected; }
    qreal coverage() const { return m_coverage; }
    qreal subjectTopRatio() const { return m_subjectTopRatio; }

    static QList<ModelSpec> catalog();
    static bool findModelSpec(const QString &modelId, ModelSpec &out);
    // Pure image post-processing helper (also covered directly by unit tests):
    // converts raw saliency scores [0..1] (or logits) into a feathered RGBA cutout.
    static QImage composeForegroundCutout(const QImage &source, const float *maskData, int maskW,
                                          int maskH, bool applySigmoid, qreal &coverageOut,
                                          qreal &topRatioOut);

    void selectSource(const QString &wallpaperChoice, const QString &sourcePath, bool depthEnabled,
                      bool force = false);
    void setActiveModel(const QString &modelId);
    void setCatalogDownloadOverride(const QString &modelId, const QUrl &url);

    Q_INVOKABLE bool selectModel(const QString &modelId);
    Q_INVOKABLE bool downloadModel(const QString &modelId = {});
    Q_INVOKABLE bool removeModel(const QString &modelId);
    Q_INVOKABLE bool regenerate();
    Q_INVOKABLE void clearCache();
    Q_INVOKABLE void cancel();

  signals:
    void changed();
    void modelSelected(const QString &modelId);

  private:
    QString resolvedModelPath(const QString &modelId) const;
    void cancelWorker();
    void cancelDownload();
    void startSegmentation(bool force);
    void finishCutout(const CutoutResult &result);

    QString m_cacheDirectory;
    QString m_modelDirectory;
    QString m_activeModel = QStringLiteral("silueta");
    QString m_wallpaperChoice;
    QString m_sourcePath;
    bool m_depthEnabled = true;
    QString m_selectionKey;

    QString m_stage;
    qreal m_progress = 0.0;
    QString m_status = QStringLiteral("empty");
    QString m_error;
    QUrl m_foregroundAsset;
    bool m_subjectDetected = false;
    qreal m_coverage = 0.0;
    qreal m_subjectTopRatio = 1.0;

    QHash<QString, QUrl> m_urlOverrides;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_download;
    std::shared_ptr<std::atomic_bool> m_cancel;
    quint64 m_generation = 0;
    quint64 m_downloadGeneration = 0;
};

} // namespace klde
