// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QFutureWatcher>
#include <QImage>
#include <QObject>
#include <QProcess>
#include <QRectF>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <memory>

namespace klde {

class ShellSettings;

class WallpaperDepth final : public QObject {
    Q_OBJECT

  public:
    explicit WallpaperDepth(ShellSettings *settings);
    ~WallpaperDepth() override;

    QVariantMap state() const;
    bool foregroundObscuresClock(const QSizeF &viewport, const QRectF &clock) const;
    void importLayer(bool foreground, const QUrl &file);
    void clearLayer(bool foreground);
    void generate(const QUrl &wallpaper, const QRectF &region = {});

  signals:
    void changed();
    void foregroundPrepared();

  private:
    QString directory();
    QString assetPath(const char *key) const;
    QString newAssetPath();
    struct ImagePaths {
        QString input;
        QString output;
    };
    struct LayerAsset {
        QString file;
        QString source;
    };
    void storeLayer(bool foreground, const LayerAsset &asset);
    static QString prepareImage(const ImagePaths &paths, bool foreground);
    void prepare(const ImagePaths &paths, bool foreground, const QString &source = {});
    void startWorker(const QString &input);
    void finish(const QString &status);

    ShellSettings *m_settings;
    std::unique_ptr<QTemporaryDir> m_previewDirectory;
    QFutureWatcher<QString> m_decode;
    QProcess m_worker;
    QTimer m_deadline;
    QString m_status;
    QString m_pending;
    QString m_workerInput;
    QString m_source;
    QRectF m_region;
    QString m_model;
    mutable QString m_sampledForeground;
    mutable QSize m_foregroundSize;
    mutable QImage m_foregroundSample;
};

} // namespace klde
