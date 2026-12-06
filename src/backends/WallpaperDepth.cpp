// SPDX-License-Identifier: GPL-3.0-or-later
#include "WallpaperDepth.h"
#include "settings/ShellSettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>
#include <QtConcurrentRun>

namespace klde {
namespace {
constexpr auto Background = "depth.background";
constexpr auto Foreground = "depth.foreground";

QString fileUrl(const QString &path) {
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

} // namespace

QString WallpaperDepth::prepareImage(const ImagePaths &paths, bool foreground) {
    QImageReader reader(paths.input);
    reader.setAutoTransform(true);
    const auto size = reader.size();
    if (!size.isValid() || qint64(size.width()) * size.height() > 64'000'000)
        return QStringLiteral("invalid-image");
    constexpr int maxDimension = 3840;
    if (size.width() > maxDimension || size.height() > maxDimension)
        reader.setScaledSize(size.scaled(maxDimension, maxDimension, Qt::KeepAspectRatio));
    auto image = reader.read();
    if (image.isNull())
        return QStringLiteral("invalid-image");
    if (foreground) {
        image = image.convertToFormat(QImage::Format_ARGB32);
        bool transparent = false;
        bool visible = false;
        for (int y = 0; y < image.height() && !(transparent && visible); ++y) {
            const auto *pixels = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                transparent |= qAlpha(pixels[x]) < 255;
                visible |= qAlpha(pixels[x]) > 0;
            }
        }
        if (!transparent || !visible)
            return QStringLiteral("needs-alpha");
    }
    QSaveFile file(paths.output);
    if (!file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
        return QStringLiteral("storage");
    return {};
}

WallpaperDepth::WallpaperDepth(ShellSettings *settings) : m_settings(settings) {
    m_deadline.setSingleShot(true);
    m_deadline.setInterval(180'000);
    connect(&m_deadline, &QTimer::timeout, this, [this] {
        m_status = QStringLiteral("timeout");
        m_worker.kill();
    });
    connect(&m_worker, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            finish(QStringLiteral("runtime"));
    });
    connect(&m_worker, &QProcess::readyReadStandardOutput, this, [this] {
        const auto update = m_worker.readAllStandardOutput();
        if (update.contains("inference") && m_status != "timeout") {
            m_status = QStringLiteral("inference");
            emit changed();
        }
    });
    connect(&m_worker, &QProcess::readyReadStandardError, this,
            [this] { m_worker.readAllStandardError(); });
    connect(&m_worker, &QProcess::finished, this, [this](int code, QProcess::ExitStatus exit) {
        if (m_status == "timeout") {
            finish(m_status);
        } else if (exit == QProcess::NormalExit && code == 0 && QFileInfo(m_pending).size() > 0) {
            storeLayer(true, {.file = m_pending, .source = m_source});
            m_pending.clear();
            finish({});
            emit foregroundPrepared();
        } else if (exit == QProcess::NormalExit && code == 2) {
            finish(QStringLiteral("runtime"));
        } else if (exit == QProcess::NormalExit && code == 3) {
            finish(QStringLiteral("download"));
        } else {
            finish(QStringLiteral("failed"));
        }
    });
}

WallpaperDepth::~WallpaperDepth() {
    // A worker or image encoder may still be writing its unpublished file.
    disconnect(&m_worker, nullptr, this, nullptr);
    if (m_worker.state() != QProcess::NotRunning) {
        m_worker.kill();
        m_worker.waitForFinished();
    }
    m_decode.waitForFinished();
    if (!m_pending.isEmpty())
        QFile::remove(m_pending);
    if (!m_workerInput.isEmpty())
        QFile::remove(m_workerInput);
}

QString WallpaperDepth::directory() {
    if (!m_settings->persistent()) {
        if (!m_previewDirectory)
            m_previewDirectory = std::make_unique<QTemporaryDir>();
        return m_previewDirectory->path();
    }
    const auto path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                      QStringLiteral("/owode/wallpaper-depth");
    return QDir().mkpath(path) ? path : QString();
}

QString WallpaperDepth::assetPath(const char *key) const {
    const auto name =
        m_settings->value(QString::fromLatin1(key)).toString().section(QLatin1Char('|'), 0, 0);
    if (QUuid::fromString(name.chopped(4)).isNull() || !name.endsWith(".png") ||
        QFileInfo(name).fileName() != name)
        return {};
    QString base;
    if (m_previewDirectory) {
        const auto inMemory = QDir(m_previewDirectory->path()).filePath(name);
        if (QFileInfo(inMemory).isFile())
            return inMemory;
    }
    if (m_settings->path().isEmpty())
        return {};
    base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
           QStringLiteral("/owode/wallpaper-depth");
    const auto path = QDir(base).filePath(name);
    return QFileInfo(path).isFile() ? path : QString();
}

QString WallpaperDepth::newAssetPath() {
    const auto base = directory();
    return base.isEmpty() ? QString()
                          : QDir(base).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) +
                                                QStringLiteral(".png"));
}

QVariantMap WallpaperDepth::state() const {
    const auto background = assetPath(Background);
    const auto foreground = assetPath(Foreground);
    const auto generatedFor = m_settings->value(Foreground).toString().section(QLatin1Char('|'), 1);
    // An automatically generated foreground belongs to a particular background.
    const bool matching = generatedFor.isEmpty() ||
                          (background.isEmpty() ? (generatedFor.startsWith("qrc:/") ||
                                                   generatedFor.startsWith("file:"))
                                                : generatedFor == QFileInfo(background).fileName());
    return {{QStringLiteral("customBackground"), fileUrl(background)},
            {QStringLiteral("customForeground"), matching ? fileUrl(foreground) : QString()},
            {QStringLiteral("hasStoredForeground"), !foreground.isEmpty()},
            {QStringLiteral("generatedFor"), generatedFor},
            {QStringLiteral("depthStatus"), m_status},
            {QStringLiteral("depthBusy"), !m_pending.isEmpty()}};
}

bool WallpaperDepth::foregroundObscuresClock(const QSizeF &viewport, const QRectF &clock) const {
    const auto foreground = assetPath(Foreground);
    if (foreground.isEmpty() || viewport.isEmpty() || clock.isEmpty())
        return false;

    if (m_sampledForeground != foreground) {
        m_sampledForeground = foreground;
        QImageReader reader(foreground);
        m_foregroundSize = reader.size();
        reader.setScaledSize(QSize(48, 48));
        m_foregroundSample = reader.read();
    }
    if (m_foregroundSample.isNull() || m_foregroundSize.isEmpty())
        return false;

    // Match the centered PreserveAspectCrop of WallpaperLayers. Sample only
    // the clock itself so a large subject elsewhere still produces depth.
    const auto scaled = QSizeF(m_foregroundSize).scaled(viewport, Qt::KeepAspectRatioByExpanding);
    const auto offset =
        QPointF((scaled.width() - viewport.width()) / 2, (scaled.height() - viewport.height()) / 2);
    constexpr int columns = 20;
    constexpr int rows = 8;
    int alpha = 0;
    for (int row = 0; row < rows; ++row) {
        const auto y = clock.y() + clock.height() * (row + 0.5) / rows + offset.y();
        const int sampleY = qBound(0, int(y / scaled.height() * m_foregroundSample.height()),
                                   m_foregroundSample.height() - 1);
        for (int column = 0; column < columns; ++column) {
            const auto x = clock.x() + clock.width() * (column + 0.5) / columns + offset.x();
            const int sampleX = qBound(0, int(x / scaled.width() * m_foregroundSample.width()),
                                       m_foregroundSample.width() - 1);
            alpha += qAlpha(m_foregroundSample.pixel(sampleX, sampleY));
        }
    }
    return alpha * 2 > 255 * columns * rows;
}

void WallpaperDepth::storeLayer(bool foreground, const LayerAsset &asset) {
    const auto key = foreground ? Foreground : Background;
    const auto previous = assetPath(key);
    auto entry = QFileInfo(asset.file).fileName();
    if (!asset.source.isEmpty())
        entry += QLatin1Char('|') + asset.source;
    m_settings->setValue(QString::fromLatin1(key), entry);
    if (!previous.isEmpty() &&
        (!m_settings->readOnly() ||
         (m_previewDirectory && QFileInfo(previous).absolutePath() == m_previewDirectory->path())))
        QFile::remove(previous);
}

void WallpaperDepth::importLayer(bool foreground, const QUrl &file) {
    if (!m_pending.isEmpty())
        return;
    if (!file.isLocalFile()) {
        finish(QStringLiteral("invalid-image"));
        return;
    }
    const auto output = newAssetPath();
    if (output.isEmpty()) {
        finish(QStringLiteral("storage"));
        return;
    }
    prepare({.input = file.toLocalFile(), .output = output}, foreground);
}

void WallpaperDepth::clearLayer(bool foreground) {
    if (!m_pending.isEmpty())
        return;
    storeLayer(foreground, {});
    finish({});
}

void WallpaperDepth::generate(const QUrl &wallpaper, const QRectF &region) {
    if (!m_pending.isEmpty())
        return;
    if (!region.isNull() && (!QRectF(0, 0, 1, 1).contains(region) || region.width() < 0.025 ||
                             region.height() < 0.025)) {
        finish(QStringLiteral("invalid-region"));
        return;
    }
    m_region = region;
    m_model = m_settings->value("wallpaper.depthModel").toString();
    const auto output = newAssetPath();
    const auto background = assetPath(Background);
    if (output.isEmpty()) {
        finish(QStringLiteral("storage"));
    } else if (!background.isEmpty()) {
        m_pending = output;
        m_source = QFileInfo(background).fileName();
        startWorker(background);
    } else if (wallpaper.isLocalFile()) {
        prepare({.input = wallpaper.toLocalFile(), .output = output}, false,
                wallpaper.toString(QUrl::FullyEncoded));
    } else if (wallpaper.scheme() == "qrc" && wallpaper.path().startsWith("/assets/wallpapers/")) {
        prepare({.input = QStringLiteral(":") + wallpaper.path(), .output = output}, false,
                wallpaper.toString());
    } else {
        finish(QStringLiteral("invalid-image"));
    }
}

void WallpaperDepth::prepare(const ImagePaths &paths, bool foreground, const QString &source) {
    m_pending = paths.output;
    m_status = QStringLiteral("preparing");
    emit changed();
    connect(
        &m_decode, &QFutureWatcher<QString>::finished, this,
        [this, foreground, source] {
            const auto error = m_decode.result();
            if (!error.isEmpty()) {
                finish(error);
            } else if (!source.isEmpty()) {
                m_workerInput = m_pending;
                m_pending = newAssetPath();
                m_source = source;
                if (m_pending.isEmpty())
                    finish(QStringLiteral("storage"));
                else
                    startWorker(m_workerInput);
            } else {
                storeLayer(foreground, {.file = m_pending, .source = {}});
                m_pending.clear();
                finish({});
                if (foreground)
                    emit foregroundPrepared();
            }
        },
        Qt::SingleShotConnection);
    m_decode.setFuture(QtConcurrent::run(prepareImage, paths, foreground));
}

void WallpaperDepth::startWorker(const QString &input) {
    QFile script(QStringLiteral(":/owode/wallpaper-depth.py"));
    const auto systemPython = QStringLiteral("/usr/bin/python3");
    const auto interpreter = QFileInfo(systemPython).isExecutable()
                                 ? systemPython
                                 : QStandardPaths::findExecutable(QStringLiteral("python3"));
    if (interpreter.isEmpty() || !script.open(QIODevice::ReadOnly)) {
        finish(QStringLiteral("runtime"));
        return;
    }
    const auto cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) +
                       QStringLiteral("/owode/wallpaper-depth");
    m_status = QStringLiteral("model");
    emit changed();
    m_deadline.start();
    const auto models = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                        QStringLiteral("/owode/models");
    QStringList arguments{QStringLiteral("-I"),
                          QStringLiteral("-c"),
                          QString::fromUtf8(script.readAll()),
                          cache,
                          models,
                          m_model,
                          input,
                          m_pending};
    if (!m_region.isNull()) {
        for (const auto value :
             {m_region.left(), m_region.top(), m_region.right(), m_region.bottom()})
            arguments.append(QString::number(value));
    }
    m_worker.start(interpreter, arguments);
}

void WallpaperDepth::finish(const QString &status) {
    m_deadline.stop();
    if (!m_pending.isEmpty())
        QFile::remove(m_pending);
    if (!m_workerInput.isEmpty())
        QFile::remove(m_workerInput);
    m_pending.clear();
    m_workerInput.clear();
    m_source.clear();
    m_region = {};
    m_model.clear();
    m_status = status;
    emit changed();
}

} // namespace klde
