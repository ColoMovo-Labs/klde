// SPDX-License-Identifier: GPL-3.0-or-later
#include "WallpaperMatting.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImage>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <vector>

#if defined(OWODE_HAVE_ONNXRUNTIME)
#include <onnxruntime_cxx_api.h>
#endif

namespace klde {
namespace {

constexpr qint64 MaxImageBytes = 32 * 1024 * 1024;
constexpr qint64 MaxModelBytes = 512 * 1024 * 1024;

QSize svgRenderSize(const QSize &intrinsic) {
    if (!intrinsic.isValid() || intrinsic.isEmpty())
        return QSize(1920, 1080);
    // Keep high sharpness for crisp desktop/lockscreen edge masking while bounding memory.
    const QSize bounded = intrinsic.scaled(1920, 1080, Qt::KeepAspectRatioByExpanding);
    return QSize(std::clamp(bounded.width(), 1280, 2560), std::clamp(bounded.height(), 720, 1600));
}

QImage loadWallpaperImage(const QString &path, QByteArray &digestBytesOut, QString &errorOut) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() <= 0 || file.size() > MaxImageBytes) {
        errorOut = QStringLiteral("image-unavailable");
        return {};
    }
    digestBytesOut = file.read(MaxImageBytes + 1);
    if (digestBytesOut.isEmpty() || digestBytesOut.size() > MaxImageBytes) {
        errorOut = QStringLiteral("image-unavailable");
        return {};
    }
    QBuffer buffer(&digestBytesOut);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (!size.isValid()) {
        errorOut = QStringLiteral("image-unavailable");
        return {};
    }
    if (reader.format() == "svg") {
        reader.setScaledSize(svgRenderSize(size));
    } else if (size.width() > 3840 || size.height() > 2400) {
        reader.setScaledSize(size.scaled(2560, 1600, Qt::KeepAspectRatio));
    }
    QImage image = reader.read();
    if (image.isNull()) {
        errorOut = QStringLiteral("image-unavailable");
        return {};
    }
    if (image.format() != QImage::Format_RGBA8888)
        image = image.convertToFormat(QImage::Format_RGBA8888);
    return image;
}

bool readMetadata(const QString &metaPath, const QString &modelId,
                  WallpaperMatting::CutoutResult &out, const QString &pngPath) {
    if (!QFileInfo::exists(pngPath))
        return false;
    QFile file(metaPath);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const auto obj = QJsonDocument::fromJson(file.readAll()).object();
    if (obj.value("version").toInt() != 1 || obj.value("modelId").toString() != modelId)
        return false;
    out.status = obj.value("status").toString(QStringLiteral("ready"));
    out.coverage = obj.value("coverage").toDouble();
    out.subjectTopRatio = obj.value("subjectTopRatio").toDouble(1.0);
    out.subjectDetected = obj.value("subjectDetected").toBool();
    if (out.subjectDetected)
        out.foregroundAsset = QUrl::fromLocalFile(pngPath);
    return true;
}

bool writeMetadata(const QString &metaPath, const QString &modelId,
                   const WallpaperMatting::CutoutResult &result) {
    QSaveFile file(metaPath);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    const QJsonObject obj{{"version", 1},
                          {"modelId", modelId},
                          {"status", result.status},
                          {"coverage", result.coverage},
                          {"subjectTopRatio", result.subjectTopRatio},
                          {"subjectDetected", result.subjectDetected}};
    const auto bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    return file.write(bytes) == bytes.size() && file.commit();
}

void boxBlurGrayscale(QImage &gray) {
    if (gray.isNull() || gray.width() < 3 || gray.height() < 3)
        return;
    const int w = gray.width();
    const int h = gray.height();
    QImage tmp(w, h, QImage::Format_Grayscale8);
    for (int y = 0; y < h; ++y) {
        const uchar *src = gray.constScanLine(y);
        uchar *dst = tmp.scanLine(y);
        dst[0] = src[0];
        for (int x = 1; x < w - 1; ++x)
            dst[x] = static_cast<uchar>((src[x - 1] + 2 * src[x] + src[x + 1]) >> 2);
        dst[w - 1] = src[w - 1];
    }
    for (int y = 1; y < h - 1; ++y) {
        const uchar *prev = tmp.constScanLine(y - 1);
        const uchar *curr = tmp.constScanLine(y);
        const uchar *next = tmp.constScanLine(y + 1);
        uchar *dst = gray.scanLine(y);
        for (int x = 0; x < w; ++x)
            dst[x] = static_cast<uchar>((prev[x] + 2 * curr[x] + next[x]) >> 2);
    }
}

#if defined(OWODE_HAVE_ONNXRUNTIME)
Ort::Env &sharedOrtEnv() {
    static Ort::Env env(ORT_LOGGING_LEVEL_ERROR, "owode-matting");
    return env;
}

WallpaperMatting::CutoutResult runOnnxMatting(const QString &sourcePath, const QString &modelPath,
                                              const WallpaperMatting::ModelSpec &spec,
                                              const QString &cacheDir, bool force,
                                              const std::shared_ptr<std::atomic_bool> &cancel) {
    WallpaperMatting::CutoutResult out;
    if (cancel && cancel->load())
        return out;

    QByteArray rawBytes;
    QString loadError;
    const QImage source = loadWallpaperImage(sourcePath, rawBytes, loadError);
    if (source.isNull()) {
        out.status = QStringLiteral("failed");
        out.error = loadError;
        return out;
    }
    if (cancel && cancel->load())
        return out;

    const auto digest =
        QString::fromLatin1(QCryptographicHash::hash(rawBytes, QCryptographicHash::Sha256).toHex());
    const QString stem = cacheDir + QLatin1Char('/') + spec.id + QLatin1Char('-') + digest;
    const QString pngPath = stem + QStringLiteral(".png");
    const QString metaPath = stem + QStringLiteral(".json");
    if (!force && readMetadata(metaPath, spec.id, out, pngPath))
        return out;

    if (modelPath.isEmpty() || !QFileInfo::exists(modelPath)) {
        out.status = QStringLiteral("model-missing");
        out.error = QStringLiteral("model-missing");
        return out;
    }

    try {
        Ort::SessionOptions opts;
        const int threads = std::clamp(QThread::idealThreadCount() / 2, 1, 4);
        opts.SetIntraOpNumThreads(threads);
        opts.SetInterOpNumThreads(1);
        opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

        Ort::Session session(sharedOrtEnv(), modelPath.toUtf8().constData(), opts);
        Ort::AllocatorWithDefaultOptions allocator;
        auto inputName = session.GetInputNameAllocated(0, allocator);
        auto outputName = session.GetOutputNameAllocated(0, allocator);

        int targetW = spec.inputSize;
        int targetH = spec.inputSize;
        const auto typeInfo = session.GetInputTypeInfo(0);
        const auto tensorInfo = typeInfo.GetTensorTypeAndShapeInfo();
        const auto dims = tensorInfo.GetShape();
        if (dims.size() == 4) {
            if (dims[2] > 0)
                targetH = static_cast<int>(dims[2]);
            if (dims[3] > 0)
                targetW = static_cast<int>(dims[3]);
        }

        const QImage resized =
            source.convertToFormat(QImage::Format_RGB888)
                .scaled(targetW, targetH, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const size_t plane = static_cast<size_t>(targetW) * static_cast<size_t>(targetH);
        std::vector<float> inputData(3 * plane);

        const float mean[3] = {spec.halfNorm ? 0.5f : 0.485f, spec.halfNorm ? 0.5f : 0.456f,
                               spec.halfNorm ? 0.5f : 0.406f};
        const float stdv[3] = {spec.halfNorm ? 1.0f : 0.229f, spec.halfNorm ? 1.0f : 0.224f,
                               spec.halfNorm ? 1.0f : 0.225f};
        for (int y = 0; y < targetH; ++y) {
            const uchar *row = resized.constScanLine(y);
            for (int x = 0; x < targetW; ++x) {
                const size_t idx = static_cast<size_t>(y) * targetW + x;
                inputData[idx] = ((row[x * 3 + 0] / 255.0f) - mean[0]) / stdv[0];
                inputData[plane + idx] = ((row[x * 3 + 1] / 255.0f) - mean[1]) / stdv[1];
                inputData[2 * plane + idx] = ((row[x * 3 + 2] / 255.0f) - mean[2]) / stdv[2];
            }
        }
        if (cancel && cancel->load())
            return out;

        const std::array<int64_t, 4> inputShape{1, 3, targetH, targetW};
        const auto memInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
            memInfo, inputData.data(), inputData.size(), inputShape.data(), inputShape.size());

        const char *inputNames[] = {inputName.get()};
        const char *outputNames[] = {outputName.get()};
        auto outputs =
            session.Run(Ort::RunOptions{nullptr}, inputNames, &inputTensor, 1, outputNames, 1);
        if (cancel && cancel->load())
            return out;

        if (outputs.empty() || !outputs.front().IsTensor()) {
            out.status = QStringLiteral("failed");
            out.error = QStringLiteral("segmentation-failed");
            return out;
        }
        const auto outInfo = outputs.front().GetTensorTypeAndShapeInfo();
        const auto outShape = outInfo.GetShape();
        int maskH = targetH;
        int maskW = targetW;
        if (outShape.size() >= 2) {
            maskH = static_cast<int>(outShape[outShape.size() - 2]);
            maskW = static_cast<int>(outShape[outShape.size() - 1]);
        }
        const float *rawMask = outputs.front().GetTensorData<float>();
        const size_t total = static_cast<size_t>(maskW) * static_cast<size_t>(maskH);
        bool needsSigmoid = false;
        for (size_t i = 0; i < total; ++i) {
            if (rawMask[i] < -0.05f || rawMask[i] > 1.05f) {
                needsSigmoid = true;
                break;
            }
        }
        qreal coverage = 0.0;
        qreal topRatio = 1.0;
        const QImage cutout = WallpaperMatting::composeForegroundCutout(
            source, rawMask, maskW, maskH, needsSigmoid, coverage, topRatio);
        if (cutout.isNull()) {
            out.status = QStringLiteral("failed");
            out.error = QStringLiteral("segmentation-failed");
            return out;
        }
        out.coverage = coverage;
        out.subjectTopRatio = topRatio;
        out.subjectDetected = (coverage >= 0.015 && coverage <= 0.94);
        out.status = QStringLiteral("ready");
        if (!out.subjectDetected) {
            out.error = QStringLiteral("low-contrast-subject");
        }
        if (!QDir().mkpath(cacheDir)) {
            out.status = QStringLiteral("failed");
            out.error = QStringLiteral("save-failed");
            return out;
        }
        if (out.subjectDetected) {
            QSaveFile pngFile(pngPath);
            if (!pngFile.open(QIODevice::WriteOnly) ||
                !pngFile.setPermissions(QFile::ReadOwner | QFile::WriteOwner) ||
                !cutout.save(&pngFile, "PNG") || (cancel && cancel->load()) || !pngFile.commit()) {
                out.status = QStringLiteral("failed");
                out.error = QStringLiteral("save-failed");
                return out;
            }
            out.foregroundAsset = QUrl::fromLocalFile(pngPath);
        }
        writeMetadata(metaPath, spec.id, out);
        return out;
    } catch (const Ort::Exception &) {
        out.status = QStringLiteral("failed");
        out.error = QStringLiteral("segmentation-failed");
        return out;
    }
}
#endif

} // namespace

WallpaperMatting::WallpaperMatting(QObject *parent) : QObject(parent) {}

WallpaperMatting::~WallpaperMatting() { cancel(); }

bool WallpaperMatting::available() const {
#if defined(OWODE_HAVE_ONNXRUNTIME)
    return true;
#else
    return false;
#endif
}

QList<WallpaperMatting::ModelSpec> WallpaperMatting::catalog() {
    return {{QStringLiteral("silueta"), QStringLiteral("Silueta · Balanced (44 MB)"),
             QStringLiteral("silueta.onnx"), 44, 320, false, QStringLiteral("Apache-2.0"),
             QStringLiteral(
                 "https://github.com/danielgatis/rembg/releases/download/v0.0.0/silueta.onnx")},
            {QStringLiteral("u2netp"), QStringLiteral("U2Net-P · Fast (4.7 MB)"),
             QStringLiteral("u2netp.onnx"), 5, 320, false, QStringLiteral("Apache-2.0"),
             QStringLiteral(
                 "https://github.com/danielgatis/rembg/releases/download/v0.0.0/u2netp.onnx")},
            {QStringLiteral("isnet-general-use"), QStringLiteral("IS-Net · High Detail (176 MB)"),
             QStringLiteral("isnet-general-use.onnx"), 176, 1024, true,
             QStringLiteral("Apache-2.0"),
             QStringLiteral("https://github.com/danielgatis/rembg/releases/download/v0.0.0/"
                            "isnet-general-use.onnx")},
            {QStringLiteral("rmbg-1.4-q"), QStringLiteral("RMBG-1.4 Quantized · Fine Edge (44 MB)"),
             QStringLiteral("rmbg-1.4-quantized.onnx"), 44, 1024, true,
             QStringLiteral("bria-rmbg-1.4 (NC)"),
             QStringLiteral(
                 "https://huggingface.co/briaai/RMBG-1.4/resolve/main/onnx/model_quantized.onnx")}};
}

bool WallpaperMatting::findModelSpec(const QString &modelId, ModelSpec &out) {
    for (const auto &entry : catalog()) {
        if (entry.id == modelId) {
            out = entry;
            return true;
        }
    }
    return false;
}

QImage WallpaperMatting::composeForegroundCutout(const QImage &source, const float *maskData,
                                                 int maskW, int maskH, bool applySigmoid,
                                                 qreal &coverageOut, qreal &topRatioOut) {
    coverageOut = 0.0;
    topRatioOut = 1.0;
    if (source.isNull() || maskData == nullptr || maskW <= 0 || maskH <= 0)
        return {};

    const size_t total = static_cast<size_t>(maskW) * static_cast<size_t>(maskH);
    std::vector<float> probs(total);
    float minVal = 1e9f;
    float maxVal = -1e9f;
    for (size_t i = 0; i < total; ++i) {
        const float v = applySigmoid
                            ? (1.0f / (1.0f + std::exp(-std::clamp(maskData[i], -30.0f, 30.0f))))
                            : maskData[i];
        probs[i] = v;
        minVal = std::min(minVal, v);
        maxVal = std::max(maxVal, v);
    }
    const float span = maxVal - minVal;
    QImage smallMask(maskW, maskH, QImage::Format_Grayscale8);
    if (span < 1e-4f) {
        smallMask.fill(0);
    } else {
        for (int y = 0; y < maskH; ++y) {
            uchar *dst = smallMask.scanLine(y);
            for (int x = 0; x < maskW; ++x) {
                const float norm = (probs[static_cast<size_t>(y) * maskW + x] - minVal) / span;
                // Gentle smoothstep cleans soft background haze behind the clock digits
                // while preserving semi-transparent edge anti-aliasing.
                const float t = std::clamp((norm - 0.15f) / 0.60f, 0.0f, 1.0f);
                const float smooth = t * t * (3.0f - 2.0f * t);
                dst[x] = static_cast<uchar>(std::lround(smooth * 255.0f));
            }
        }
    }
    boxBlurGrayscale(smallMask);
    const QImage fullMask =
        smallMask.scaled(source.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    QImage rgba = source.format() == QImage::Format_RGBA8888
                      ? source.copy()
                      : source.convertToFormat(QImage::Format_RGBA8888);
    quint64 opaqueCount = 0;
    int firstForegroundRow = -1;
    const int w = rgba.width();
    const int h = rgba.height();
    for (int y = 0; y < h; ++y) {
        uchar *px = rgba.scanLine(y);
        const uchar *alphaRow = fullMask.constScanLine(y);
        int rowOpaque = 0;
        for (int x = 0; x < w; ++x) {
            const uchar a = static_cast<uchar>((int(px[x * 4 + 3]) * int(alphaRow[x])) / 255);
            px[x * 4 + 3] = a;
            if (a >= 128)
                ++rowOpaque;
        }
        opaqueCount += rowOpaque;
        if (firstForegroundRow < 0 && rowOpaque > std::max(2, w / 64))
            firstForegroundRow = y;
    }
    const double totalPx = static_cast<double>(w) * static_cast<double>(h);
    coverageOut = totalPx > 0.0 ? static_cast<qreal>(opaqueCount) / totalPx : 0.0;
    topRatioOut =
        firstForegroundRow >= 0 && h > 0 ? static_cast<qreal>(firstForegroundRow) / h : 1.0;
    return rgba;
}

void WallpaperMatting::configure(const QString &cacheDirectory, const QString &modelDirectory) {
    if (cacheDirectory == m_cacheDirectory && modelDirectory == m_modelDirectory)
        return;
    cancel();
    m_cacheDirectory = cacheDirectory;
    m_modelDirectory = modelDirectory;
    emit changed();
}

QString WallpaperMatting::resolvedModelPath(const QString &modelId) const {
    ModelSpec spec;
    if (!findModelSpec(modelId, spec))
        return {};
    const QString envDir = qEnvironmentVariable("OWODE_MATTING_MODEL_DIR");
    QStringList searchDirs;
    if (!envDir.isEmpty())
        searchDirs.append(envDir);
    if (!m_modelDirectory.isEmpty()) {
        searchDirs.append(m_modelDirectory);
    } else {
        searchDirs.append(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                          QStringLiteral("/owode/models"));
    }
    searchDirs.append(QStringLiteral("/usr/share/owode/models"));
    for (const QString &dir : searchDirs) {
        const QString candidate = dir + QLatin1Char('/') + spec.filename;
        if (QFileInfo::exists(candidate) && QFileInfo(candidate).size() > 0)
            return candidate;
    }
    return {};
}

bool WallpaperMatting::modelInstalled() const {
    return !resolvedModelPath(m_activeModel).isEmpty();
}

QVariantList WallpaperMatting::models() const {
    QVariantList result;
    for (const auto &spec : catalog()) {
        const QString path = resolvedModelPath(spec.id);
        result.append(QVariantMap{{QStringLiteral("id"), spec.id},
                                  {QStringLiteral("title"), spec.title},
                                  {QStringLiteral("filename"), spec.filename},
                                  {QStringLiteral("sizeMb"), spec.sizeMb},
                                  {QStringLiteral("inputSize"), spec.inputSize},
                                  {QStringLiteral("license"), spec.license},
                                  {QStringLiteral("installed"), !path.isEmpty()},
                                  {QStringLiteral("path"), path},
                                  {QStringLiteral("active"), spec.id == m_activeModel}});
    }
    return result;
}

void WallpaperMatting::setActiveModel(const QString &modelId) {
    ModelSpec spec;
    if (!findModelSpec(modelId, spec) || m_activeModel == modelId)
        return;
    m_activeModel = modelId;
    m_selectionKey.clear();
    emit changed();
}

void WallpaperMatting::setCatalogDownloadOverride(const QString &modelId, const QUrl &url) {
    if (url.isValid())
        m_urlOverrides.insert(modelId, url);
    else
        m_urlOverrides.remove(modelId);
}

bool WallpaperMatting::selectModel(const QString &modelId) {
    ModelSpec spec;
    if (!findModelSpec(modelId, spec))
        return false;
    if (m_activeModel != modelId) {
        m_activeModel = modelId;
        m_selectionKey.clear();
        emit modelSelected(modelId);
        emit changed();
    }
    if (enabled() && m_depthEnabled && !m_sourcePath.isEmpty())
        startSegmentation(false);
    return true;
}

bool WallpaperMatting::removeModel(const QString &modelId) {
    ModelSpec spec;
    if (!findModelSpec(modelId, spec) || m_modelDirectory.isEmpty())
        return false;
    const QString path = m_modelDirectory + QLatin1Char('/') + spec.filename;
    if (!QFile::exists(path))
        return false;
    if (!QFile::remove(path))
        return false;
    if (modelId == m_activeModel) {
        m_foregroundAsset.clear();
        m_subjectDetected = false;
        m_status = modelInstalled() ? m_status : QStringLiteral("model-missing");
    }
    emit changed();
    return true;
}

void WallpaperMatting::selectSource(const QString &wallpaperChoice, const QString &sourcePath,
                                    bool depthEnabled, bool force) {
    m_wallpaperChoice = wallpaperChoice;
    m_sourcePath = sourcePath;
    m_depthEnabled = depthEnabled;
    if (!enabled())
        return;

    if (!depthEnabled) {
        cancelWorker();
        m_selectionKey.clear();
        m_foregroundAsset.clear();
        m_subjectDetected = false;
        m_status = QStringLiteral("empty");
        m_error.clear();
        emit changed();
        return;
    }

    // Built-in snow wallpaper ships crisp resolution-independent SVG cutouts by
    // default unless the user explicitly regenerates with an ONNX matting model.
    if (wallpaperChoice == QStringLiteral("snow") && !force) {
        cancelWorker();
        m_selectionKey = QStringLiteral("snow|vector");
        m_foregroundAsset.clear();
        m_subjectDetected = true;
        m_coverage = 0.25;
        m_subjectTopRatio = 0.62;
        m_status = QStringLiteral("ready");
        m_error.clear();
        emit changed();
        return;
    }

    const QString key =
        wallpaperChoice + QLatin1Char('|') + sourcePath + QLatin1Char('|') + m_activeModel;
    if (!force && key == m_selectionKey &&
        (m_status == QStringLiteral("ready") || m_stage == QStringLiteral("segmenting")))
        return;
    m_selectionKey = key;
    startSegmentation(force);
}

bool WallpaperMatting::regenerate() {
    if (!enabled() || m_sourcePath.isEmpty())
        return false;
    m_depthEnabled = true;
    m_selectionKey.clear();
    startSegmentation(true);
    return true;
}

void WallpaperMatting::clearCache() {
    cancelWorker();
    if (!m_cacheDirectory.isEmpty()) {
        QDir dir(m_cacheDirectory);
        if (dir.exists()) {
            const auto entries =
                dir.entryList({QStringLiteral("*.png"), QStringLiteral("*.json")}, QDir::Files);
            for (const auto &entry : entries)
                dir.remove(entry);
        }
    }
    m_selectionKey.clear();
    m_foregroundAsset.clear();
    m_subjectDetected = false;
    m_coverage = 0.0;
    m_subjectTopRatio = 1.0;
    m_status = QStringLiteral("empty");
    m_error.clear();
    emit changed();
}

void WallpaperMatting::cancelWorker() {
    ++m_generation;
    if (m_cancel)
        m_cancel->store(true);
    if (m_stage == QStringLiteral("segmenting")) {
        m_stage.clear();
        m_progress = 0.0;
        emit changed();
    }
}

void WallpaperMatting::cancelDownload() {
    ++m_downloadGeneration;
    if (m_download) {
        auto *reply = m_download.data();
        m_download.clear();
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    if (m_stage == QStringLiteral("downloading")) {
        m_stage.clear();
        m_progress = 0.0;
        emit changed();
    }
}

void WallpaperMatting::cancel() {
    cancelWorker();
    cancelDownload();
}

void WallpaperMatting::finishCutout(const CutoutResult &result) {
    m_stage.clear();
    m_progress = 0.0;
    m_status = result.status.isEmpty() ? QStringLiteral("failed") : result.status;
    m_error = result.error;
    m_foregroundAsset = result.foregroundAsset;
    m_subjectDetected = result.subjectDetected;
    m_coverage = result.coverage;
    m_subjectTopRatio = result.subjectTopRatio;
    emit changed();
}

void WallpaperMatting::startSegmentation(bool force) {
    if (!enabled() || m_sourcePath.isEmpty())
        return;
    if (!available()) {
        CutoutResult res;
        res.status = QStringLiteral("failed");
        res.error = QStringLiteral("onnxruntime-unavailable");
        finishCutout(res);
        return;
    }
    ModelSpec spec;
    if (!findModelSpec(m_activeModel, spec)) {
        CutoutResult res;
        res.status = QStringLiteral("failed");
        res.error = QStringLiteral("model-unknown");
        finishCutout(res);
        return;
    }
    const QString modelPath = resolvedModelPath(spec.id);
    if (modelPath.isEmpty()) {
        CutoutResult res;
        res.status = QStringLiteral("model-missing");
        res.error = QStringLiteral("model-missing");
        finishCutout(res);
        return;
    }

    cancelWorker();
    if (m_stage != QStringLiteral("downloading"))
        m_stage = QStringLiteral("segmenting");
    m_progress = 0.0;
    m_error.clear();
    emit changed();

#if defined(OWODE_HAVE_ONNXRUNTIME)
    m_cancel = std::make_shared<std::atomic_bool>(false);
    auto *watcher = new QFutureWatcher<CutoutResult>(this);
    const quint64 generation = m_generation;
    connect(watcher, &QFutureWatcher<CutoutResult>::finished, this, [this, watcher, generation] {
        const auto result = watcher->result();
        watcher->deleteLater();
        if (generation != m_generation)
            return;
        finishCutout(result);
    });
    const QString source = m_sourcePath;
    const QString cacheDir = m_cacheDirectory;
    const auto cancelled = m_cancel;
    watcher->setFuture(QtConcurrent::run([source, modelPath, spec, cacheDir, force, cancelled] {
        return runOnnxMatting(source, modelPath, spec, cacheDir, force, cancelled);
    }));
#endif
}

bool WallpaperMatting::downloadModel(const QString &modelId) {
    const QString targetId = modelId.isEmpty() ? m_activeModel : modelId;
    ModelSpec spec;
    if (!findModelSpec(targetId, spec) || m_modelDirectory.isEmpty())
        return false;
    const QUrl url =
        m_urlOverrides.contains(targetId) ? m_urlOverrides.value(targetId) : QUrl(spec.url);
    if (!url.isValid() || (!url.scheme().startsWith(QStringLiteral("http"))))
        return false;

    cancelDownload();
    if (!QDir().mkpath(m_modelDirectory)) {
        m_error = QStringLiteral("save-failed");
        emit changed();
        return false;
    }
    m_activeModel = targetId;
    m_stage = QStringLiteral("downloading");
    m_progress = 0.0;
    m_error.clear();
    emit modelSelected(targetId);
    emit changed();

    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setMaximumRedirectsAllowed(6);
    request.setTransferTimeout(60000);
    auto *reply = m_network.get(request);
    QTimer::singleShot(300000, reply, &QNetworkReply::abort);
    m_download = reply;
    const quint64 dlGen = m_downloadGeneration;
    const QString destPath = m_modelDirectory + QLatin1Char('/') + spec.filename;
    auto file = std::make_shared<QSaveFile>(destPath);
    if (!file->open(QIODevice::WriteOnly)) {
        reply->abort();
        reply->deleteLater();
        m_download.clear();
        m_stage.clear();
        m_error = QStringLiteral("save-failed");
        emit changed();
        return false;
    }
    file->setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    auto failed = std::make_shared<bool>(false);
    connect(reply, &QNetworkReply::readyRead, this, [reply, file, failed] {
        if (*failed)
            return;
        const QByteArray chunk = reply->readAll();
        if (file->pos() + chunk.size() > MaxModelBytes || file->write(chunk) != chunk.size()) {
            *failed = true;
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::downloadProgress, this,
            [this, dlGen](qint64 received, qint64 total) {
                if (dlGen != m_downloadGeneration || total <= 0)
                    return;
                m_progress = std::clamp(static_cast<qreal>(received) / total, 0.0, 1.0);
                emit changed();
            });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, failed, dlGen] {
        reply->deleteLater();
        if (dlGen != m_downloadGeneration) {
            file->cancelWriting();
            return;
        }
        m_download.clear();
        const QByteArray tail = reply->readAll();
        if (!*failed && !tail.isEmpty() && file->write(tail) != tail.size())
            *failed = true;
        if (*failed || reply->error() != QNetworkReply::NoError || !file->commit()) {
            file->cancelWriting();
            m_stage.clear();
            m_progress = 0.0;
            m_status = QStringLiteral("model-missing");
            m_error = QStringLiteral("download-failed");
            emit changed();
            return;
        }
        m_stage.clear();
        m_progress = 1.0;
        m_error.clear();
        m_selectionKey.clear();
        emit changed();
        if (enabled() && m_depthEnabled && !m_sourcePath.isEmpty())
            startSegmentation(true);
    });
    return true;
}

} // namespace klde
