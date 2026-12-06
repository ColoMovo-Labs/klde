// SPDX-License-Identifier: GPL-3.0-or-later
#include "WallpaperTheme.h"
#include <QBuffer>
#include <QColor>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFutureWatcher>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

namespace klde {
namespace {
constexpr qint64 MaxBytes = 32 * 1024 * 1024;
struct Result {
    QString error;
    QUrl owned;
    WallpaperPalette palette;
};
bool write(const QString &path, const QByteArray &bytes) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    return file.write(bytes) == bytes.size() && file.commit();
}
QJsonObject paletteJson(const WallpaperPalette &palette) {
    return {{"version", 1},
            {"seed", palette.seed},
            {"scheme", palette.scheme},
            {"light", QJsonObject::fromVariantMap(palette.light)},
            {"dark", QJsonObject::fromVariantMap(palette.dark)}};
}
WallpaperPalette readPalette(const QJsonObject &json) {
    if (json.value("version").toInt() != 1)
        return {};
    WallpaperPalette palette{json.value("seed").toString(), json.value("scheme").toString(),
                             json.value("light").toObject().toVariantMap(),
                             json.value("dark").toObject().toVariantMap()};
    if (!QColor(palette.seed).isValid())
        return {};
    const auto required = MaterialPalette::fromSeed(qRgb(23, 105, 168), "tonal-spot", false).keys();
    for (const auto &role : required)
        if (!QColor(palette.light.value(role).toString()).isValid() ||
            !QColor(palette.dark.value(role).toString()).isValid())
            return {};
    return palette;
}
Result analyze(QString path, QByteArray bytes, const QString &variant, bool importing,
               const QString &images, const QString &config,
               const std::shared_ptr<std::atomic_bool> &cancel) {
    if (bytes.isEmpty()) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > MaxBytes)
            return {"image-unavailable", {}, {}};
        bytes = file.read(MaxBytes + 1);
    }
    if (cancel->load())
        return {};
    if (bytes.isEmpty() || bytes.size() > MaxBytes)
        return {"image-too-large", {}, {}};
    const auto digest =
        QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
    const auto cacheDir = config + "/palette-cache";
    const auto cache = cacheDir + "/mcu-194144d7-v1-" + digest + "-" + variant + ".json";
    if (!importing) {
        QFile file(cache);
        if (file.size() < 65536 && file.open(QIODevice::ReadOnly)) {
            auto palette = readPalette(QJsonDocument::fromJson(file.readAll()).object());
            if (!palette.light.isEmpty())
                return {{}, {}, palette};
        }
    }
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    const auto size = reader.size();
    if (!size.isValid())
        return {"unsupported-image", {}, {}};
    if (qint64(size.width()) * size.height() > qint64{64} * 1024 * 1024)
        return {"image-too-large", {}, {}};
    // SVG is supported for packaged assets and local files. Network imports
    // accept self-contained raster formats, so remote markup cannot refer to
    // local files or a second network location through an image decoder.
    if (path.isEmpty() &&
        !QList<QByteArray>{"png", "jpeg", "webp", "bmp", "avif"}.contains(reader.format()))
        return {"unsupported-image", {}, {}};
    if (!importing)
        reader.setScaledSize(size.scaled(128, 128, Qt::KeepAspectRatio));
    const auto image = reader.read();
    if (image.isNull())
        return {"unsupported-image", {}, {}};
    if (cancel->load())
        return {};
    Result result;
    result.palette = MaterialPalette::fromImage(image, variant);
    if (cancel->load())
        return {};
    if (importing) {
        if (!QDir().mkpath(images))
            return {"save-failed", {}, {}};
        const auto target = images + "/" + digest + ".png";
        QSaveFile file(target);
        if (!file.open(QIODevice::WriteOnly))
            return {"save-failed", {}, {}};
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        if (!image.save(&file, "PNG") || cancel->load() || !file.commit())
            return {"save-failed", {}, {}};
        result.owned = QUrl::fromLocalFile(target);
    }
    if (QDir().mkpath(cacheDir))
        write(cache, QJsonDocument(paletteJson(result.palette)).toJson(QJsonDocument::Compact));
    return result;
}
} // namespace
WallpaperTheme::WallpaperTheme(QObject *parent) : QObject(parent) {}
WallpaperTheme::~WallpaperTheme() { cancel(); }
void WallpaperTheme::configure(const QString &configDirectory, const QString &imageDirectory) {
    if (configDirectory == m_configDirectory && imageDirectory == m_imageDirectory)
        return;
    cancel();
    m_configDirectory = configDirectory;
    m_imageDirectory = imageDirectory;
    emit changed();
}
void WallpaperTheme::cancel() {
    ++m_generation;
    m_selection.clear();
    if (m_cancel)
        m_cancel->store(true);
    if (m_download) {
        auto *reply = m_download.data();
        m_download.clear();
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    if (!m_stage.isEmpty()) {
        m_stage.clear();
        emit changed();
    }
}
void WallpaperTheme::fail(const QString &error) {
    m_stage.clear();
    m_error = error;
    m_selection.clear();
    emit changed();
}
void WallpaperTheme::select(const QString &choice, const QUrl &custom, const QString &variant) {
    if (!enabled())
        return;
    const auto source =
        choice == "custom" ? custom.toLocalFile()
        : choice == "snow"
            ? QString(":/assets/wallpapers/first-light.svg")
            : QString(":/assets/wallpapers/%1.svg")
                  .arg(QStringList{"abstract", "quiet", "kemono"}.contains(choice) ? choice
                                                                                   : "first-light");
    const auto selection = choice + "|" + source + "|" + variant;
    if (selection == m_selection)
        return;
    cancel();
    m_selection = selection;
    run(source, selection, variant, false);
}
bool WallpaperTheme::importImage(const QUrl &url, const QString &variant) {
    if (!enabled() || !MaterialPalette::schemes().contains(variant))
        return false;
    cancel();
    m_error.clear();
    if (url.isLocalFile()) {
        run(url.toLocalFile(), {}, variant, true);
        return true;
    }
    if (!QStringList{"https", "http"}.contains(url.scheme()) || url.host().isEmpty() ||
        !url.userInfo().isEmpty()) {
        fail("unsupported-address");
        return false;
    }
    m_stage = "downloading";
    emit changed();
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setMaximumRedirectsAllowed(5);
    request.setTransferTimeout(15000);
    auto *reply = m_network.get(request);
    QTimer::singleShot(30000, reply, &QNetworkReply::abort);
    m_download = reply;
    reply->setReadBufferSize(256 * 1024);
    const auto generation = m_generation;
    auto bytes = std::make_shared<QByteArray>();
    connect(reply, &QNetworkReply::readyRead, this, [reply, bytes] {
        bytes->append(reply->readAll());
        if (bytes->size() > MaxBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [reply](qint64 received, qint64 total) {
        if (received > MaxBytes || total > MaxBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, bytes, generation, variant] {
        reply->deleteLater();
        if (generation != m_generation)
            return;
        m_download.clear();
        bytes->append(reply->readAll());
        if (bytes->size() > MaxBytes) {
            fail("image-too-large");
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            fail("download-failed");
            return;
        }
        run({}, {}, variant, true, *bytes);
    });
    return true;
}
void WallpaperTheme::run(const QString &source, const QString &selection, const QString &variant,
                         bool importing, const QByteArray &download) {
    if (source.isEmpty() && download.isEmpty()) {
        fail("image-unavailable");
        return;
    }
    m_stage = "generating";
    m_error.clear();
    emit changed();
    m_cancel = std::make_shared<std::atomic_bool>(false);
    auto *watcher = new QFutureWatcher<Result>(this);
    const auto generation = m_generation;
    connect(watcher, &QFutureWatcher<Result>::finished, this,
            [this, watcher, generation, selection, variant, importing] {
                const auto result = watcher->result();
                watcher->deleteLater();
                if (generation != m_generation)
                    return;
                if (!result.error.isEmpty()) {
                    fail(result.error);
                    return;
                }
                if (result.palette.light.isEmpty()) {
                    fail("unsupported-image");
                    return;
                }
                auto json = paletteJson(result.palette);
                json.insert("requestedScheme", variant);
                const auto currentSelection =
                    importing ? "custom|" + result.owned.toLocalFile() + "|" + variant : selection;
                json.insert("selection", currentSelection);
                if (!QDir().mkpath(m_configDirectory) ||
                    !write(m_configDirectory + "/theme.json",
                           QJsonDocument(json).toJson(QJsonDocument::Compact))) {
                    fail("save-failed");
                    return;
                }
                m_selection = currentSelection;
                m_palette = result.palette;
                m_stage.clear();
                emit changed();
                if (importing)
                    emit imported(result.owned);
            });
    const auto images = m_imageDirectory, config = m_configDirectory;
    const auto cancelled = m_cancel;
    watcher->setFuture(
        QtConcurrent::run([source, download, variant, importing, images, config, cancelled] {
            return analyze(source, download, variant, importing, images, config, cancelled);
        }));
}
} // namespace klde
