// SPDX-License-Identifier: GPL-3.0-or-later
#include "RibbonWallpaperCache.h"
#include <QBuffer>
#include <QCache>
#include <QColor>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QElapsedTimer>
#include <QEvent>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImageReader>
#include <QJsonDocument>
#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QScreen>
#include <QTimer>
#include <QtConcurrentRun>
#include <QtMath>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace {
struct Result {
    QUrl source;
    QSize size;
    QString key, error;
    bool hit = false;
    qint64 decodedBytes = 0, pngBytes = 0, cacheCostKiB = 0;
    qsizetype cacheEntries = 0;
    double milliseconds = 0;
};
QMutex cacheMutex;
QCache<QString, Result> images(qsizetype{16} * 1024); // bounded decoded-size + PNG cost, in KiB

QString localPath(const QVariant &value) {
    const QUrl url(value.toString());
    if (url.scheme() == "qrc")
        return ":" + url.path();
    if (url.isLocalFile())
        return url.toLocalFile();
    if (url.scheme().isEmpty())
        return url.toString();
    return {}; // remote addresses go through the existing wallpaper importer
}
QImage readOwned(const QString &path) {
    if (path.isEmpty())
        return {};
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const auto size = reader.size();
    if (!size.isValid())
        return {};
    if (size.width() > 2048 || size.height() > 2048)
        reader.setScaledSize(size.scaled(QSize(2048, 2048), Qt::KeepAspectRatio));
    return reader.read();
}
void drawCrop(QPainter &painter, const QImage &image, const QSizeF &output, qreal scale) {
    if (image.isNull())
        return;
    const double factor =
        std::max(output.width() / image.width(), output.height() / image.height());
    const QSizeF drawn(image.width() * factor * scale, image.height() * factor * scale);
    const QPointF origin((output.width() * scale - drawn.width()) / 2,
                         (output.height() * scale - drawn.height()) / 2);
    painter.drawImage(QRectF(origin, drawn), image);
}
QImage gaussian(const QImage &input, double sigma) {
    if (sigma < 0.25)
        return input;
    const int radius = std::clamp(static_cast<int>(std::ceil(3 * sigma)), 1, 48);
    std::vector<double> kernel(static_cast<std::size_t>(radius) * 2 + 1);
    double sum = 0;
    for (std::size_t index = 0; index < kernel.size(); ++index) {
        const int k = static_cast<int>(index) - radius;
        const auto weight = std::exp(-static_cast<double>(k * k) / (2 * sigma * sigma));
        kernel[index] = weight;
        sum += weight;
    }
    for (auto &weight : kernel)
        weight /= sum;
    // Convolve in linear light so colorful wallpapers blur cleanly without sRGB grey darkening.
    static const auto srgbToLinear = [] {
        std::array<float, 256> lut{};
        for (int i = 0; i < 256; ++i) {
            const double c = i / 255.0;
            lut[static_cast<std::size_t>(i)] =
                static_cast<float>(c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4));
        }
        return lut;
    }();
    const auto linearToByte = [](double c) -> int {
        const double clamped = std::clamp(c, 0.0, 1.0);
        const double encoded =
            clamped <= 0.0031308 ? clamped * 12.92 : 1.055 * std::pow(clamped, 1.0 / 2.4) - 0.055;
        return std::clamp(qRound(encoded * 255.0), 0, 255);
    };
    const QImage rgb = input.convertToFormat(QImage::Format_RGB32);
    const int w = rgb.width();
    const int h = rgb.height();
    std::vector<float> bufA(static_cast<std::size_t>(w) * h * 3);
    std::vector<float> bufB(static_cast<std::size_t>(w) * h * 3);
    for (int y = 0; y < h; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            const std::size_t off = (static_cast<std::size_t>(y) * w + x) * 3;
            bufA[off + 0] = srgbToLinear[qRed(line[x])];
            bufA[off + 1] = srgbToLinear[qGreen(line[x])];
            bufA[off + 2] = srgbToLinear[qBlue(line[x])];
        }
    }
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            double r = 0, g = 0, b = 0;
            for (std::size_t index = 0; index < kernel.size(); ++index) {
                const int sx = std::clamp(x + static_cast<int>(index) - radius, 0, w - 1);
                const std::size_t off = (static_cast<std::size_t>(y) * w + sx) * 3;
                const double weight = kernel[index];
                r += bufA[off + 0] * weight;
                g += bufA[off + 1] * weight;
                b += bufA[off + 2] * weight;
            }
            const std::size_t dst = (static_cast<std::size_t>(y) * w + x) * 3;
            bufB[dst + 0] = static_cast<float>(r);
            bufB[dst + 1] = static_cast<float>(g);
            bufB[dst + 2] = static_cast<float>(b);
        }
    }
    QImage out(w, h, QImage::Format_RGB32);
    for (int y = 0; y < h; ++y) {
        auto *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < w; ++x) {
            double r = 0, g = 0, b = 0;
            for (std::size_t index = 0; index < kernel.size(); ++index) {
                const int sy = std::clamp(y + static_cast<int>(index) - radius, 0, h - 1);
                const std::size_t off = (static_cast<std::size_t>(sy) * w + x) * 3;
                const double weight = kernel[index];
                r += bufB[off + 0] * weight;
                g += bufB[off + 1] * weight;
                b += bufB[off + 2] * weight;
            }
            line[x] = qRgb(linearToByte(r), linearToByte(g), linearToByte(b));
        }
    }
    return out;
}
Result render(QVariantMap parameters) {
    QElapsedTimer timer;
    timer.start();
    Result result;
    const auto sourcePath = localPath(parameters.value("wallpaper"));
    const auto overlayPath = localPath(parameters.value("overlay"));
    if (sourcePath.isEmpty()) {
        result.error = "invalid-owned-source";
        return result;
    }
    const auto base = parameters.value("baseColor").value<QColor>();
    parameters["baseColor"] = base.name(QColor::HexArgb);
    QByteArray signature = QJsonDocument::fromVariant(parameters).toJson(QJsonDocument::Compact);
    for (const auto &path : {sourcePath, overlayPath}) {
        const QFileInfo file(path);
        signature += path.toUtf8() + QByteArray::number(file.size()) +
                     QByteArray::number(file.lastModified().toMSecsSinceEpoch());
    }
    result.key = QString::fromLatin1(
        QCryptographicHash::hash(signature, QCryptographicHash::Sha256).toHex());
    // Worker-only lock coalesces identical requests across outputs. No GUI work
    // waits for this lock: the QObject publishes a completed Result asynchronously.
    QMutexLocker lock(&cacheMutex);
    if (const auto *cached = images.object(result.key)) {
        result = *cached;
        result.hit = true;
        result.milliseconds = static_cast<double>(timer.nsecsElapsed()) / 1000000.0;
        result.cacheEntries = images.size();
        result.cacheCostKiB = images.totalCost();
        return result;
    }
    const QSizeF output(std::clamp(parameters.value("outputWidth").toDouble(), 1.0, 32768.0),
                        std::clamp(parameters.value("outputHeight").toDouble(), 1.0, 32768.0));
    const int quality = std::clamp(parameters.value("quality").toInt(), 1, 3);
    const double density = std::clamp(parameters.value("dpr").toDouble(), 0.5, 4.0);
    const double nominal = quality == 1 ? 0.25 : quality == 2 ? 0.4 : 0.55;
    const double limit = quality == 1 ? 768 : quality == 2 ? 1280 : 2048;
    const double scale = std::min(nominal * density, limit / output.width());
    const double band = std::clamp(parameters.value("bandHeight").toDouble(), 1.0, output.height());
    const double sigma = (quality == 1 ? 4.5 : quality == 2 ? 7.5 : 10.5) * scale;
    const int padding = qCeil(sigma * 3);
    const int width = std::max(1, qRound(output.width() * scale));
    const int height = std::max(1, qRound(band * scale));
    const QImage wallpaper = readOwned(sourcePath);
    if (wallpaper.isNull()) {
        result.error = "owned-source-decode-failed";
        return result;
    }
    QImage strip(width, height + padding, QImage::Format_RGB32);
    strip.fill(base.isValid() ? base : QColor(Qt::black));
    {
        QPainter painter(&strip);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        drawCrop(painter, wallpaper, output, scale);
        const double opacity = std::clamp(parameters.value("overlayOpacity").toDouble(), 0.0, 1.0);
        if (opacity > 0 && !overlayPath.isEmpty()) {
            painter.setOpacity(opacity);
            drawCrop(painter, readOwned(overlayPath), output, scale);
        }
    }
    const QImage blurred = gaussian(strip, sigma).copy(0, 0, width, height);
    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !blurred.save(&buffer, "PNG")) {
        result.error = "cache-encode-failed";
        return result;
    }
    result.source = QUrl("data:image/png;base64," + QString::fromLatin1(png.toBase64()));
    result.size = blurred.size();
    result.decodedBytes = blurred.sizeInBytes();
    result.pngBytes = png.size();
    result.milliseconds = static_cast<double>(timer.nsecsElapsed()) / 1000000.0;
    const auto cost = static_cast<int>((result.decodedBytes + result.pngBytes + 1023) / 1024);
    images.insert(result.key, new Result(result), cost);
    result.cacheEntries = images.size();
    result.cacheCostKiB = images.totalCost();
    return result;
}
} // namespace

namespace klde {
RibbonWallpaperCache::RibbonWallpaperCache(QObject *parent) : QObject(parent) {}
void RibbonWallpaperCache::setRenderWindow(QWindow *window) {
    if (m_window == window)
        return;
    if (m_window) {
        m_window->removeEventFilter(this);
        disconnect(m_window, nullptr, this, nullptr);
    }
    m_window = window;
    if (window) {
        window->installEventFilter(this);
        connect(window, &QWindow::screenChanged, this, &RibbonWallpaperCache::windowMetricsChanged);
        connect(window, &QObject::destroyed, this, [this] {
            m_window = nullptr;
            emit windowMetricsChanged();
        });
    }
    emit windowMetricsChanged();
}
bool RibbonWallpaperCache::eventFilter(QObject *watched, QEvent *event) {
    // Wayland fractional scale belongs to the window, not necessarily QScreen.
    // No polling or frame callback is needed to invalidate its texture density.
    if (watched == m_window && event->type() == QEvent::DevicePixelRatioChange)
        emit windowMetricsChanged();
    return QObject::eventFilter(watched, event);
}
void RibbonWallpaperCache::setParameters(const QVariantMap &parameters) {
    if (parameters == m_parameters)
        return;
    for (auto it = parameters.cbegin(); it != parameters.cend(); ++it)
        if (m_parameters.value(it.key()) != it.value() && !m_reasons.contains(it.key()))
            m_reasons.append(it.key());
    m_parameters = parameters;
    ++m_generation;
    emit parametersChanged();
    if (!m_queued) {
        m_queued = true;
        QTimer::singleShot(0, this, &RibbonWallpaperCache::rebuild);
    }
}
QVariantMap RibbonWallpaperCache::statistics() const {
    auto statistics = m_statistics;
    statistics["requests"] = m_requests;
    statistics["builds"] = m_builds;
    statistics["hits"] = m_hits;
    statistics["discardedResults"] = m_discarded;
    statistics["pixelWidth"] = m_size.width();
    statistics["pixelHeight"] = m_size.height();
    statistics["requestedRgba8Bytes"] =
        static_cast<qint64>(std::max(0, m_size.width())) * std::max(0, m_size.height()) * 4;
    return statistics;
}
void RibbonWallpaperCache::logDiagnostics() const {
    if (!qEnvironmentVariableIsSet("OWODE_RIBBON_DIAGNOSTICS"))
        return;
    auto record = statistics();
    record["cache"] = objectName();
    const auto *screen = m_window ? m_window->screen() : nullptr;
    record["output"] = screen ? screen->name() : QString();
    qInfo().noquote() << "OWODE_RIBBON_CACHE"
                      << QJsonDocument::fromVariant(record).toJson(QJsonDocument::Compact);
}
void RibbonWallpaperCache::rebuild() {
    m_queued = false;
    const auto reasons = std::exchange(m_reasons, {});
    if (!m_parameters.value("enabled").toBool()) {
        m_source = QUrl();
        m_size = {};
        m_busy = false;
        m_statistics["lastReasons"] = reasons;
        m_statistics["mode"] = "opaque";
        emit changed();
        logDiagnostics();
        return;
    }
    ++m_requests;
    m_busy = true;
    const auto generation = m_generation;
    auto *watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, generation, reasons] {
        const auto result = watcher->result();
        watcher->deleteLater();
        if (!result.source.isEmpty()) {
            if (result.hit)
                ++m_hits;
            else
                ++m_builds;
        }
        if (generation != m_generation) {
            ++m_discarded;
            emit changed();
            return;
        }
        m_busy = false;
        m_source = result.source;
        m_size = result.size;
        m_statistics = {{"mode", "wallpaper-glass"},
                        {"lastReasons", reasons},
                        {"key", result.key},
                        {"lastBuildMs", result.milliseconds},
                        {"cacheHit", result.hit},
                        {"error", result.error},
                        {"decodedImageBytes", result.decodedBytes},
                        {"encodedImageBytes", result.pngBytes},
                        {"cacheEntries", result.cacheEntries},
                        {"cacheBudgetCostKiB", result.cacheCostKiB}};
        emit changed();
        logDiagnostics();
    });
    auto parameters = m_parameters;
    parameters.remove("enabled");
    watcher->setFuture(QtConcurrent::run([parameters] { return render(parameters); }));
    emit changed();
}
} // namespace klde
