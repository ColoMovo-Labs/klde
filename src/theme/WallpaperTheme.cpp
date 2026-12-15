// SPDX-License-Identifier: GPL-3.0-or-later
#include "WallpaperTheme.h"
#include <QBuffer>
#include <QColor>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

namespace klde {
namespace {
constexpr qint64 MaxBytes = 32 * 1024 * 1024;

bool validThemePackId(const QString &id) {
    static const QStringList reserved{QStringLiteral("snow"), QStringLiteral("abstract"),
                                      QStringLiteral("quiet"), QStringLiteral("kemono"),
                                      QStringLiteral("custom")};
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9_-]{0,47}$"));
    return !reserved.contains(id) && pattern.match(id).hasMatch();
}

QString safeAssetPath(const QDir &packDir, const QString &relativeName) {
    if (relativeName.isEmpty() || relativeName.contains(QLatin1Char('\\')) ||
        relativeName.contains(QStringLiteral("..")))
        return {};
    const QFileInfo info(packDir.filePath(relativeName));
    if (!info.isFile() || !info.isReadable() || info.size() <= 0 || info.size() > MaxBytes)
        return {};
    const auto canonicalDir = QFileInfo(packDir.absolutePath()).canonicalFilePath();
    const auto canonicalFile = info.canonicalFilePath();
    if (canonicalDir.isEmpty() || canonicalFile.isEmpty() ||
        !canonicalFile.startsWith(canonicalDir + QLatin1Char('/')))
        return {};
    return canonicalFile;
}

QString localizedField(const QVariantMap &map, const QString &locale, const QString &fallback) {
    if (map.contains(locale) && !map.value(locale).toString().trimmed().isEmpty())
        return map.value(locale).toString().trimmed();
    if (map.contains(QStringLiteral("zh_CN")) &&
        !map.value(QStringLiteral("zh_CN")).toString().trimmed().isEmpty())
        return map.value(QStringLiteral("zh_CN")).toString().trimmed();
    if (map.contains(QStringLiteral("en")) &&
        !map.value(QStringLiteral("en")).toString().trimmed().isEmpty())
        return map.value(QStringLiteral("en")).toString().trimmed();
    return fallback;
}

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

WallpaperTheme::WallpaperTheme(QObject *parent) : QObject(parent) { reloadPacks(); }
WallpaperTheme::~WallpaperTheme() { cancel(); }

QStringList WallpaperTheme::packSearchDirectories() {
    QStringList dirs;
    const auto appendIfUnique = [&dirs](const QString &candidate) {
        const auto cleaned = QDir::cleanPath(candidate);
        if (!cleaned.isEmpty() && !dirs.contains(cleaned))
            dirs.append(cleaned);
    };
    const auto envDirs = qEnvironmentVariable("OWODE_DATA_DIRS");
    if (!envDirs.isEmpty()) {
        for (const auto &raw : envDirs.split(QLatin1Char(':'), Qt::SkipEmptyParts)) {
            appendIfUnique(raw + QStringLiteral("/owode/themes"));
            appendIfUnique(raw + QStringLiteral("/themes"));
        }
    }
    for (const auto &base :
         QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        appendIfUnique(base + QStringLiteral("/owode/themes"));
    }
    return dirs;
}

QStringList WallpaperTheme::installedThemeIds() {
    QStringList ids;
    for (const auto &rootPath : packSearchDirectories()) {
        const QDir root(rootPath);
        if (!root.exists())
            continue;
        const auto entries =
            root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::LocaleAware);
        for (const auto &entry : entries) {
            const QDir packDir(entry.absoluteFilePath());
            QFile manifestFile(packDir.filePath(QStringLiteral("theme-pack.json")));
            if (!manifestFile.open(QIODevice::ReadOnly) || manifestFile.size() > 262144)
                continue;
            const auto manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
            const auto id = manifest.value(QStringLiteral("id")).toString().trimmed();
            const auto dayPath =
                safeAssetPath(packDir, manifest.value(QStringLiteral("wallpaperDay")).toString());
            if (validThemePackId(id) && !dayPath.isEmpty() && !ids.contains(id))
                ids.append(id);
        }
    }
    ids.sort();
    return ids;
}

void WallpaperTheme::reloadPacks() {
    QMap<QString, ThemePack> discovered;
    for (const auto &rootPath : packSearchDirectories()) {
        const QDir root(rootPath);
        if (!root.exists())
            continue;
        const auto entries =
            root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::LocaleAware);
        for (const auto &entry : entries) {
            const QDir packDir(entry.absoluteFilePath());
            QFile manifestFile(packDir.filePath(QStringLiteral("theme-pack.json")));
            if (!manifestFile.open(QIODevice::ReadOnly) || manifestFile.size() > 262144)
                continue;
            const auto manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
            const auto id = manifest.value(QStringLiteral("id")).toString().trimmed();
            // User packs override system packs when both share the same id.
            if (!validThemePackId(id) || discovered.contains(id))
                continue;
            const auto dayPath =
                safeAssetPath(packDir, manifest.value(QStringLiteral("wallpaperDay")).toString());
            if (dayPath.isEmpty())
                continue;
            auto nightPath =
                safeAssetPath(packDir, manifest.value(QStringLiteral("wallpaperNight")).toString());
            if (nightPath.isEmpty())
                nightPath = dayPath;
            const auto fgDayPath =
                safeAssetPath(packDir, manifest.value(QStringLiteral("foregroundDay")).toString());
            auto fgNightPath = safeAssetPath(
                packDir, manifest.value(QStringLiteral("foregroundNight")).toString());
            if (fgNightPath.isEmpty())
                fgNightPath = fgDayPath;

            ThemePack pack;
            pack.id = id;
            pack.version = manifest.value(QStringLiteral("version")).toString(QStringLiteral("1.0"));
            pack.author = manifest.value(QStringLiteral("author")).toString();
            if (manifest.value(QStringLiteral("name")).isObject())
                pack.names = manifest.value(QStringLiteral("name")).toObject().toVariantMap();
            else if (manifest.value(QStringLiteral("name")).isString())
                pack.names.insert(QStringLiteral("zh_CN"),
                                  manifest.value(QStringLiteral("name")).toString());
            if (manifest.value(QStringLiteral("description")).isObject())
                pack.descriptions =
                    manifest.value(QStringLiteral("description")).toObject().toVariantMap();
            else if (manifest.value(QStringLiteral("description")).isString())
                pack.descriptions.insert(QStringLiteral("zh_CN"),
                                         manifest.value(QStringLiteral("description")).toString());
            pack.dayPath = dayPath;
            pack.nightPath = nightPath;
            pack.foregroundDayPath = fgDayPath;
            pack.foregroundNightPath = fgNightPath;
            const QColor seedColor(manifest.value(QStringLiteral("seed")).toString());
            if (seedColor.isValid())
                pack.seed = seedColor.name(QColor::HexRgb);
            const auto scheme = manifest.value(QStringLiteral("paletteScheme")).toString();
            if (MaterialPalette::schemes().contains(scheme))
                pack.paletteScheme = scheme;
            const QColor lightClock(manifest.value(QStringLiteral("clockColorLight")).toString());
            if (lightClock.isValid())
                pack.clockColorLight = lightClock.name(QColor::HexRgb);
            const QColor darkClock(manifest.value(QStringLiteral("clockColorDark")).toString());
            if (darkClock.isValid())
                pack.clockColorDark = darkClock.name(QColor::HexRgb);
            discovered.insert(id, pack);
        }
    }
    m_packs = discovered;
    ++m_packRevision;
    emit packsChanged();
}

bool WallpaperTheme::hasThemePack(const QString &id) const { return m_packs.contains(id); }

QVariantMap WallpaperTheme::packInfo(const QString &id, int revision) const {
    Q_UNUSED(revision)
    const auto it = m_packs.constFind(id);
    if (it == m_packs.cend())
        return {};
    const auto &pack = it.value();
    return {{QStringLiteral("id"), pack.id},
            {QStringLiteral("version"), pack.version},
            {QStringLiteral("author"), pack.author},
            {QStringLiteral("dayUrl"), QUrl::fromLocalFile(pack.dayPath).toString()},
            {QStringLiteral("nightUrl"), QUrl::fromLocalFile(pack.nightPath).toString()},
            {QStringLiteral("foregroundDayUrl"),
             pack.foregroundDayPath.isEmpty()
                 ? QString()
                 : QUrl::fromLocalFile(pack.foregroundDayPath).toString()},
            {QStringLiteral("foregroundNightUrl"),
             pack.foregroundNightPath.isEmpty()
                 ? QString()
                 : QUrl::fromLocalFile(pack.foregroundNightPath).toString()},
            {QStringLiteral("seed"), pack.seed},
            {QStringLiteral("paletteScheme"), pack.paletteScheme},
            {QStringLiteral("clockColorLight"), pack.clockColorLight},
            {QStringLiteral("clockColorDark"), pack.clockColorDark}};
}

QVariantList WallpaperTheme::availableThemePacks(const QString &locale, int revision) const {
    Q_UNUSED(revision)
    QVariantList list;
    for (auto it = m_packs.cbegin(); it != m_packs.cend(); ++it) {
        const auto &pack = it.value();
        auto info = packInfo(pack.id);
        info.insert(QStringLiteral("name"), localizedField(pack.names, locale, pack.id));
        info.insert(QStringLiteral("description"),
                    localizedField(pack.descriptions, locale, QString()));
        list.append(info);
    }
    return list;
}

void WallpaperTheme::selectPreviewPack(const QString &choice, const QString &variant) {
    if (enabled())
        return;
    const auto it = m_packs.constFind(choice);
    if (it == m_packs.cend()) {
        if (!m_palette.light.isEmpty() || !m_palette.dark.isEmpty()) {
            m_palette = {};
            emit changed();
        }
        return;
    }
    const auto &pack = it.value();
    const QColor seedColor(pack.seed.isEmpty() ? QStringLiteral("#c6362c") : pack.seed);
    const auto effectiveScheme =
        (!variant.isEmpty() && variant != QStringLiteral("auto") &&
         MaterialPalette::schemes().contains(variant))
            ? variant
            : (!pack.paletteScheme.isEmpty() && pack.paletteScheme != QStringLiteral("auto")
                   ? pack.paletteScheme
                   : QStringLiteral("vibrant"));
    WallpaperPalette next;
    next.seed = seedColor.name(QColor::HexRgb);
    next.scheme = effectiveScheme;
    next.light = MaterialPalette::fromSeed(seedColor.rgb(), effectiveScheme, false);
    next.dark = MaterialPalette::fromSeed(seedColor.rgb(), effectiveScheme, true);
    if (m_palette.seed != next.seed || m_palette.scheme != next.scheme ||
        m_palette.light != next.light) {
        m_palette = next;
        emit changed();
    }
}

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
    QString source;
    QString effectiveVariant = variant;
    if (const auto packIt = m_packs.constFind(choice); packIt != m_packs.cend()) {
        source = packIt->dayPath;
        if ((effectiveVariant.isEmpty() || effectiveVariant == QStringLiteral("auto")) &&
            !packIt->paletteScheme.isEmpty()) {
            effectiveVariant = packIt->paletteScheme;
        }
        if (!packIt->seed.isEmpty()) {
            const QColor seedColor(packIt->seed);
            const auto seedScheme = effectiveVariant == QStringLiteral("auto")
                                        ? QStringLiteral("vibrant")
                                        : effectiveVariant;
            m_palette.seed = seedColor.name(QColor::HexRgb);
            m_palette.scheme = seedScheme;
            m_palette.light = MaterialPalette::fromSeed(seedColor.rgb(), seedScheme, false);
            m_palette.dark = MaterialPalette::fromSeed(seedColor.rgb(), seedScheme, true);
        }
    } else {
        source = choice == "custom" ? custom.toLocalFile()
                 : choice == "snow"
                     ? QString(":/assets/wallpapers/first-light.svg")
                     : QString(":/assets/wallpapers/%1.svg")
                           .arg(QStringList{"abstract", "quiet", "kemono"}.contains(choice)
                                    ? choice
                                    : "first-light");
    }
    const auto selection = choice + "|" + source + "|" + effectiveVariant;
    if (selection == m_selection)
        return;
    cancel();
    m_selection = selection;
    run(source, selection, effectiveVariant, false);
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
