// SPDX-License-Identifier: GPL-3.0-or-later
#include "KWinScreenshotBackend.h"

#include <QClipboard>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QMutexLocker>
#include <QPointer>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

namespace klde {

namespace {

class ScreenshotImageProvider final : public QQuickImageProvider {
  public:
    explicit ScreenshotImageProvider(const KWinScreenshotBackend *backend)
        : QQuickImageProvider(QQmlImageProviderBase::Image), m_backend(backend) {}

    QImage requestImage(const QString &, QSize *size, const QSize &requestedSize) override {
        if (!m_backend)
            return {};
        QImage image = m_backend->frozenFrameCopy();
        if (image.isNull())
            return {};
        if (size)
            *size = image.size();
        if (requestedSize.isValid() && requestedSize != image.size())
            return image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return image;
    }

  private:
    QPointer<const KWinScreenshotBackend> m_backend;
};

QByteArray drainPipeFd(int readFd) {
    QByteArray buffer;
    char chunk[65536];
    struct pollfd pfd{};
    pfd.fd = readFd;
    pfd.events = POLLIN | POLLHUP;
    for (;;) {
        const int ready = ::poll(&pfd, 1, 4500);
        if (ready <= 0)
            break;
        const ssize_t count = ::read(readFd, chunk, sizeof(chunk));
        if (count > 0) {
            buffer.append(chunk, static_cast<qsizetype>(count));
        } else if (count == 0) {
            break;
        } else if (errno != EINTR) {
            break;
        }
    }
    ::close(readFd);
    return buffer;
}

qreal safeFactor(qreal value, qreal fallback = 1.0) {
    return std::isfinite(value) && value > 0.0 ? value : fallback;
}

} // namespace

KWinScreenshotBackend::KWinScreenshotBackend(QObject *parent) : QObject(parent) {}

KWinScreenshotBackend::~KWinScreenshotBackend() = default;

bool KWinScreenshotBackend::hasFrozenFrame() const {
    QMutexLocker locker(&m_mutex);
    return !m_frozenFrame.isNull();
}

QString KWinScreenshotBackend::frozenSource() const {
    QMutexLocker locker(&m_mutex);
    if (m_frozenFrame.isNull())
        return {};
    return QStringLiteral("image://screenshot/frozen/%1").arg(m_revision);
}

int KWinScreenshotBackend::frozenWidth() const {
    QMutexLocker locker(&m_mutex);
    return m_frozenFrame.width();
}

int KWinScreenshotBackend::frozenHeight() const {
    QMutexLocker locker(&m_mutex);
    return m_frozenFrame.height();
}

QImage KWinScreenshotBackend::frozenFrameCopy() const {
    QMutexLocker locker(&m_mutex);
    return m_frozenFrame;
}

QQuickImageProvider *KWinScreenshotBackend::createImageProvider() {
    return new ScreenshotImageProvider(this);
}

bool KWinScreenshotBackend::isKWinScreenShot2Available() {
    if (!QGuiApplication::platformName().startsWith(QStringLiteral("wayland")))
        return false;
    auto *iface = QDBusConnection::sessionBus().interface();
    return iface != nullptr && iface->isServiceRegistered(QStringLiteral("org.kde.KWin"));
}

void KWinScreenshotBackend::setBusy(bool busy) {
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void KWinScreenshotBackend::setFrozenFrame(const QImage &image, const QString &screenName) {
    {
        QMutexLocker locker(&m_mutex);
        m_frozenFrame = image;
        m_targetScreen = screenName;
        if (!image.isNull())
            ++m_revision;
    }
    emit frozenFrameChanged();
}

void KWinScreenshotBackend::clearFrozenFrame() {
    bool changed = false;
    {
        QMutexLocker locker(&m_mutex);
        if (!m_frozenFrame.isNull()) {
            m_frozenFrame = QImage();
            changed = true;
        }
    }
    if (changed)
        emit frozenFrameChanged();
}

bool KWinScreenshotBackend::requestCapture(const QString &screenName) {
    if (m_busy)
        return false;
    clearFrozenFrame();

    if (!isKWinScreenShot2Available()) {
        m_targetScreen = screenName;
        emit captured(screenName, false);
        return true;
    }

    int pipeFds[2]{-1, -1};
    if (::pipe2(pipeFds, O_CLOEXEC) != 0) {
        emit captured(screenName, false);
        return false;
    }

    setBusy(true);
    auto readFuture = QtConcurrent::run([readFd = pipeFds[0]] { return drainPipeFd(readFd); });

    const QVariantMap options{
        {QStringLiteral("include-cursor"), false},
        {QStringLiteral("include-decoration"), true},
        {QStringLiteral("native-resolution"), true},
    };

    const auto pending = [&] {
        QDBusUnixFileDescriptor writeFd;
        writeFd.giveFileDescriptor(pipeFds[1]);
        const bool byName = !screenName.isEmpty();
        QDBusMessage msg = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.KWin"), QStringLiteral("/org/kde/KWin/ScreenShot2"),
            QStringLiteral("org.kde.KWin.ScreenShot2"),
            byName ? QStringLiteral("CaptureScreen") : QStringLiteral("CaptureActiveScreen"));
        if (byName)
            msg << screenName << options << QVariant::fromValue(writeFd);
        else
            msg << options << QVariant::fromValue(writeFd);
        return QDBusConnection::sessionBus().asyncCall(msg, 4500);
    }();

    auto *dbusWatcher = new QDBusPendingCallWatcher(pending, this);
    connect(dbusWatcher, &QDBusPendingCallWatcher::finished, this,
            [this, dbusWatcher, readFuture, screenName]() mutable {
                dbusWatcher->deleteLater();
                const QDBusPendingReply<QVariantMap> reply = *dbusWatcher;
                if (reply.isError()) {
                    auto *futureWatcher = new QFutureWatcher<QByteArray>(this);
                    connect(futureWatcher, &QFutureWatcher<QByteArray>::finished, this,
                            [this, futureWatcher, screenName] {
                                futureWatcher->deleteLater();
                                setBusy(false);
                                emit captured(screenName, false);
                            });
                    futureWatcher->setFuture(readFuture);
                    return;
                }

                const QVariantMap results = reply.value();
                const int width = results.value(QStringLiteral("width")).toInt();
                const int height = results.value(QStringLiteral("height")).toInt();
                const int stride = results.value(QStringLiteral("stride")).toInt();
                const int rawFormat = results.value(QStringLiteral("format")).toInt();
                const qreal scale = safeFactor(results.value(QStringLiteral("scale")).toReal());

                auto *futureWatcher = new QFutureWatcher<QByteArray>(this);
                connect(futureWatcher, &QFutureWatcher<QByteArray>::finished, this,
                        [this, futureWatcher, screenName, width, height, stride, rawFormat, scale] {
                            futureWatcher->deleteLater();
                            const QByteArray raw = futureWatcher->result();
                            const auto format = static_cast<QImage::Format>(rawFormat);
                            QImage capturedImage;
                            if (width > 0 && height > 0 && stride > 0 &&
                                format > QImage::Format_Invalid && format < QImage::NImageFormats &&
                                raw.size() >= static_cast<qsizetype>(stride) * height) {
                                capturedImage =
                                    QImage(reinterpret_cast<const uchar *>(raw.constData()), width,
                                           height, stride, format)
                                        .copy();
                                if (!capturedImage.isNull())
                                    capturedImage.setDevicePixelRatio(scale);
                            }
                            setBusy(false);
                            if (capturedImage.isNull()) {
                                emit captured(screenName, false);
                                return;
                            }
                            setFrozenFrame(capturedImage, screenName);
                            emit captured(screenName, true);
                        });
                futureWatcher->setFuture(readFuture);
            });
    return true;
}

QString KWinScreenshotBackend::savePath() const {
    auto base = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (base.isEmpty())
        base = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString directory = base + QStringLiteral("/Screenshots");
    QDir().mkpath(directory);
    return directory + QStringLiteral("/owoDE-") +
           QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")) +
           QStringLiteral(".png");
}

bool KWinScreenshotBackend::commitFrozenCapture(qreal x, qreal y, qreal w, qreal h, qreal viewW,
                                                qreal viewH, bool regionMode, bool copyClipboard) {
    QImage source = frozenFrameCopy();
    if (source.isNull())
        return false;

    QImage output;
    if (!regionMode) {
        output = source;
    } else {
        const qreal vw = safeFactor(viewW, source.width());
        const qreal vh = safeFactor(viewH, source.height());
        const qreal scaleX = static_cast<qreal>(source.width()) / vw;
        const qreal scaleY = static_cast<qreal>(source.height()) / vh;
        const QRect rect = QRect(qRound(x * scaleX), qRound(y * scaleY),
                                 std::max(1, qRound(w * scaleX)), std::max(1, qRound(h * scaleY)))
                               .intersected(source.rect());
        if (rect.isEmpty())
            return false;
        output = source.copy(rect);
    }

    const QString dest = savePath();
    if (!output.save(dest, "PNG"))
        return false;

    m_lastSavedPath = dest;
    emit lastSavedPathChanged();

    if (copyClipboard)
        copyImageToClipboard(output);

    clearFrozenFrame();
    return true;
}

bool KWinScreenshotBackend::cropAndSaveFile(const QString &sourcePath, const QString &destPath,
                                            qreal x, qreal y, qreal w, qreal h, qreal dpr) const {
    const QImage full(sourcePath);
    QFile::remove(sourcePath);
    if (full.isNull())
        return false;
    const qreal scale = safeFactor(dpr);
    const QRect target = QRect(qRound(x * scale), qRound(y * scale), std::max(1, qRound(w * scale)),
                               std::max(1, qRound(h * scale)))
                             .intersected(full.rect());
    if (target.isEmpty())
        return false;
    return full.copy(target).save(destPath, "PNG");
}

bool KWinScreenshotBackend::copyFileToClipboard(const QString &path) const {
    const QImage image(path);
    return copyImageToClipboard(image);
}

bool KWinScreenshotBackend::copyImageToClipboard(const QImage &image) const {
    if (image.isNull())
        return false;
    if (auto *clipboard = QGuiApplication::clipboard()) {
        clipboard->setImage(image);
        return true;
    }
    return false;
}

void KWinScreenshotBackend::setBackdropDark(bool dark) {
    const qreal lum = dark ? 0.08 : 0.78;
    if (m_backdropDark == dark && qFuzzyCompare(m_backdropLuminance, lum))
        return;
    ++m_probeGeneration;
    m_backdropDark = dark;
    m_backdropLuminance = lum;
    emit backdropLuminanceChanged();
}

void KWinScreenshotBackend::resetBackdropProbe() {
    ++m_probeGeneration;
    if (!m_backdropDark && qFuzzyCompare(m_backdropLuminance, 0.78))
        return;
    m_backdropDark = false;
    m_backdropLuminance = 0.78;
    emit backdropLuminanceChanged();
}

qreal KWinScreenshotBackend::computeRegionLuminance(const QImage &image, const QRect &region) {
    if (image.isNull())
        return 0.78;
    const QRect rect = region.isEmpty() ? image.rect() : region.intersected(image.rect());
    if (rect.isEmpty())
        return 0.78;

    static const auto srgbChannel = [](int byteVal) -> double {
        const double c = std::clamp(byteVal, 0, 255) / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };

    const int cols = std::clamp(rect.width(), 1, 24);
    const int rows = std::clamp(rect.height(), 1, 24);
    double sum = 0.0;
    int count = 0;
    for (int ry = 0; ry < rows; ++ry) {
        const int py = rect.top() + (ry * rect.height() + rect.height() / 2) / rows;
        for (int rx = 0; rx < cols; ++rx) {
            const int px = rect.left() + (rx * rect.width() + rect.width() / 2) / cols;
            const QColor c = image.pixelColor(std::clamp(px, rect.left(), rect.right()),
                                              std::clamp(py, rect.top(), rect.bottom()));
            sum += 0.2126 * srgbChannel(c.red()) + 0.7152 * srgbChannel(c.green()) +
                   0.0722 * srgbChannel(c.blue());
            ++count;
        }
    }
    return count > 0 ? std::clamp(sum / count, 0.0, 1.0) : 0.78;
}

void KWinScreenshotBackend::probeBackdropRegion(const QString &screenName, qreal x, qreal y,
                                                qreal w, qreal h, qreal screenW, qreal screenH) {
    if (!isKWinScreenShot2Available() || w <= 1.0 || h <= 1.0)
        return;

    int pipeFds[2]{-1, -1};
    if (::pipe2(pipeFds, O_CLOEXEC) != 0)
        return;

    const quint64 generation = ++m_probeGeneration;
    auto readFuture = QtConcurrent::run([readFd = pipeFds[0]] { return drainPipeFd(readFd); });

    const QVariantMap options{
        {QStringLiteral("include-cursor"), false},
        {QStringLiteral("include-decoration"), true},
        {QStringLiteral("native-resolution"), false},
    };

    const auto pending = [&] {
        QDBusUnixFileDescriptor writeFd;
        writeFd.giveFileDescriptor(pipeFds[1]);
        const bool byName = !screenName.isEmpty();
        QDBusMessage msg = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.KWin"), QStringLiteral("/org/kde/KWin/ScreenShot2"),
            QStringLiteral("org.kde.KWin.ScreenShot2"),
            byName ? QStringLiteral("CaptureScreen") : QStringLiteral("CaptureActiveScreen"));
        if (byName)
            msg << screenName << options << QVariant::fromValue(writeFd);
        else
            msg << options << QVariant::fromValue(writeFd);
        return QDBusConnection::sessionBus().asyncCall(msg, 1500);
    }();

    auto *dbusWatcher = new QDBusPendingCallWatcher(pending, this);
    connect(dbusWatcher, &QDBusPendingCallWatcher::finished, this,
            [this, dbusWatcher, readFuture, generation, x, y, w, h, screenW, screenH]() mutable {
                dbusWatcher->deleteLater();
                const QDBusPendingReply<QVariantMap> reply = *dbusWatcher;
                if (reply.isError()) {
                    auto *drain = new QFutureWatcher<QByteArray>(this);
                    connect(drain, &QFutureWatcher<QByteArray>::finished, drain,
                            &QObject::deleteLater);
                    drain->setFuture(readFuture);
                    return;
                }
                const QVariantMap results = reply.value();
                const int imgW = results.value(QStringLiteral("width")).toInt();
                const int imgH = results.value(QStringLiteral("height")).toInt();
                const int stride = results.value(QStringLiteral("stride")).toInt();
                const int rawFormat = results.value(QStringLiteral("format")).toInt();

                auto *futureWatcher = new QFutureWatcher<QByteArray>(this);
                connect(futureWatcher, &QFutureWatcher<QByteArray>::finished, this,
                        [this, futureWatcher, generation, imgW, imgH, stride, rawFormat, x, y, w, h,
                         screenW, screenH] {
                            futureWatcher->deleteLater();
                            if (generation != m_probeGeneration)
                                return;
                            const QByteArray raw = futureWatcher->result();
                            const auto format = static_cast<QImage::Format>(rawFormat);
                            if (imgW <= 0 || imgH <= 0 || stride <= 0 ||
                                format <= QImage::Format_Invalid || format >= QImage::NImageFormats ||
                                raw.size() < static_cast<qsizetype>(stride) * imgH) {
                                return;
                            }
                            const QImage view(reinterpret_cast<const uchar *>(raw.constData()),
                                              imgW, imgH, stride, format);
                            const qreal sw = safeFactor(screenW, imgW);
                            const qreal sh = safeFactor(screenH, imgH);
                            const qreal sx = static_cast<qreal>(imgW) / sw;
                            const qreal sy = static_cast<qreal>(imgH) / sh;
                            const QRect subRect(qRound(x * sx), qRound(y * sy),
                                                std::max(1, qRound(w * sx)),
                                                std::max(1, qRound(h * sy)));
                            const qreal lum = computeRegionLuminance(view, subRect);
                            const bool isDark = lum < 0.36;
                            if (m_backdropDark != isDark ||
                                std::abs(m_backdropLuminance - lum) > 0.01) {
                                m_backdropLuminance = lum;
                                m_backdropDark = isDark;
                                emit backdropLuminanceChanged();
                            }
                        });
                futureWatcher->setFuture(readFuture);
            });
}

} // namespace klde
