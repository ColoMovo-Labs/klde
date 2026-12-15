// SPDX-License-Identifier: GPL-3.0-or-later
#include "LocaleVoiceModel.h"
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLocale>
#include <QRegularExpression>
#include <QResource>
#include <QStandardPaths>
#include <algorithm>

// Resource initialization stays outside a C++ namespace, as required by Qt.
static void initializeCatalogs() { Q_INIT_RESOURCE(klde_translations); }
static void releaseCatalogs() { Q_CLEANUP_RESOURCE(klde_translations); }

namespace {
constexpr qint64 MaxCatalogBytes = 4 * 1024 * 1024;

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > MaxCatalogBytes)
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

bool validPackId(const QString &id) {
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9_-]{0,47}$"));
    return id != QStringLiteral("standard") && id != QStringLiteral("cute") &&
           pattern.match(id).hasMatch();
}

QString localizedValue(const QVariantMap &map, const QString &locale, const QString &fallback) {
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

QString safePackFile(const QDir &packDir, const QString &relativeName) {
    if (relativeName.isEmpty() || relativeName.contains(QLatin1Char('/')) ||
        relativeName.contains(QLatin1Char('\\')) || relativeName.contains(QStringLiteral("..")))
        return {};
    const QFileInfo info(packDir.filePath(relativeName));
    if (!info.isFile() || !info.isReadable() || info.size() > MaxCatalogBytes)
        return {};
    const auto canonicalDir = QFileInfo(packDir.absolutePath()).canonicalFilePath();
    const auto canonicalFile = info.canonicalFilePath();
    if (canonicalDir.isEmpty() || canonicalFile.isEmpty() ||
        !canonicalFile.startsWith(canonicalDir + QLatin1Char('/')))
        return {};
    return canonicalFile;
}
} // namespace

namespace klde {
LocaleVoiceModel::LocaleVoiceModel(QObject *parent) : QObject(parent) {
    initializeCatalogs();
    m_locale = QLocale::system().language() == QLocale::Chinese ? "zh_CN" : "en";
    m_english = readCatalog(QStringLiteral(":/translations/en.json"));
    m_chinese = readCatalog(QStringLiteral(":/translations/zh_CN.json"));
    m_cuteEnglish = readCatalog(QStringLiteral(":/translations/voices/cute/en.json"));
    m_cuteChinese = readCatalog(QStringLiteral(":/translations/voices/cute/zh_CN.json"));
    for (auto it = m_english.constBegin(); it != m_english.constEnd(); ++it)
        m_sourceIds.insert(it.value().toString(), it.key());
    reloadPacks();
}

LocaleVoiceModel::~LocaleVoiceModel() { releaseCatalogs(); }

QStringList LocaleVoiceModel::packSearchDirectories() {
    QStringList dirs;
    const auto appendIfUnique = [&dirs](const QString &candidate) {
        const auto cleaned = QDir::cleanPath(candidate);
        if (!cleaned.isEmpty() && !dirs.contains(cleaned))
            dirs.append(cleaned);
    };
    const auto envDirs = qEnvironmentVariable("OWODE_DATA_DIRS");
    if (!envDirs.isEmpty()) {
        for (const auto &raw : envDirs.split(QLatin1Char(':'), Qt::SkipEmptyParts)) {
            appendIfUnique(raw + QStringLiteral("/owode/languages"));
            appendIfUnique(raw + QStringLiteral("/languages"));
        }
    }
    for (const auto &base :
         QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        appendIfUnique(base + QStringLiteral("/owode/languages"));
    }
    return dirs;
}

QStringList LocaleVoiceModel::installedVoiceIds() {
    QStringList ids;
    for (const auto &rootPath : packSearchDirectories()) {
        const QDir root(rootPath);
        if (!root.exists())
            continue;
        const auto entries =
            root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::LocaleAware);
        for (const auto &entry : entries) {
            QFile manifestFile(QDir(entry.absoluteFilePath()).filePath("language-pack.json"));
            if (!manifestFile.open(QIODevice::ReadOnly) || manifestFile.size() > 262144)
                continue;
            const auto manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
            const auto id = manifest.value(QStringLiteral("id")).toString().trimmed();
            if (validPackId(id) && !ids.contains(id))
                ids.append(id);
        }
    }
    ids.sort();
    return ids;
}

void LocaleVoiceModel::reloadPacks() {
    QMap<QString, VoicePack> discovered;
    for (const auto &rootPath : packSearchDirectories()) {
        const QDir root(rootPath);
        if (!root.exists())
            continue;
        const auto entries =
            root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::LocaleAware);
        for (const auto &entry : entries) {
            const QDir packDir(entry.absoluteFilePath());
            QFile manifestFile(packDir.filePath(QStringLiteral("language-pack.json")));
            if (!manifestFile.open(QIODevice::ReadOnly) || manifestFile.size() > 262144)
                continue;
            const auto manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
            const auto id = manifest.value(QStringLiteral("id")).toString().trimmed();
            // First search path wins so ~/.local/share/owode/languages overrides /usr/share.
            if (!validPackId(id) || discovered.contains(id))
                continue;
            const auto catalogs = manifest.value(QStringLiteral("catalogs")).toObject();
            const auto zhName = catalogs.contains(QStringLiteral("zh_CN"))
                                    ? catalogs.value(QStringLiteral("zh_CN")).toString()
                                    : QStringLiteral("zh_CN.json");
            const auto enName = catalogs.contains(QStringLiteral("en"))
                                    ? catalogs.value(QStringLiteral("en")).toString()
                                    : QStringLiteral("en.json");
            const auto zhPath = safePackFile(packDir, zhName);
            const auto enPath = safePackFile(packDir, enName);
            const auto zhCatalog = zhPath.isEmpty() ? QJsonObject{} : readCatalog(zhPath);
            const auto enCatalog = enPath.isEmpty() ? QJsonObject{} : readCatalog(enPath);
            if (zhCatalog.isEmpty() && enCatalog.isEmpty())
                continue;

            VoicePack pack;
            pack.id = id;
            pack.version = manifest.value(QStringLiteral("version")).toString(QStringLiteral("1.0"));
            pack.author = manifest.value(QStringLiteral("author")).toString();
            const auto pref = manifest.value(QStringLiteral("preferredLocale")).toString().trimmed();
            if (pref == QStringLiteral("zh_CN") || pref == QStringLiteral("en"))
                pack.preferredLocale = pref;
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
            pack.chinese = zhCatalog;
            pack.english = enCatalog;
            pack.directory = packDir.absolutePath();
            discovered.insert(id, pack);
        }
    }
    const bool packsDiffer = discovered.keys() != m_packs.keys() || !discovered.isEmpty();
    m_packs = discovered;
    if (m_voice != QStringLiteral("standard") && m_voice != QStringLiteral("cute") &&
        !m_packs.contains(m_voice)) {
        m_voice = QStringLiteral("standard");
    }
    if (packsDiffer && m_revision > 0) {
        ++m_revision;
        emit changed();
    } else if (packsDiffer) {
        ++m_revision;
        emit changed();
    }
}

bool LocaleVoiceModel::hasVoice(const QString &voice) const {
    return voice == QStringLiteral("standard") || voice == QStringLiteral("cute") ||
           m_packs.contains(voice);
}

QVariantList LocaleVoiceModel::availableVoices() const {
    QVariantList list;
    list.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("standard")},
                            {QStringLiteral("name"), text(QStringLiteral("language.standard"))},
                            {QStringLiteral("description"), QString()},
                            {QStringLiteral("preferredLocale"), QString()},
                            {QStringLiteral("version"), QString()},
                            {QStringLiteral("author"), QString()},
                            {QStringLiteral("builtin"), true}});
    list.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("cute")},
                            {QStringLiteral("name"), text(QStringLiteral("language.cute"))},
                            {QStringLiteral("description"), QString()},
                            {QStringLiteral("preferredLocale"), QString()},
                            {QStringLiteral("version"), QString()},
                            {QStringLiteral("author"), QString()},
                            {QStringLiteral("builtin"), true}});
    for (auto it = m_packs.cbegin(); it != m_packs.cend(); ++it) {
        const auto &pack = it.value();
        list.append(QVariantMap{
            {QStringLiteral("id"), pack.id},
            {QStringLiteral("name"), localizedValue(pack.names, m_locale, pack.id)},
            {QStringLiteral("description"),
             localizedValue(pack.descriptions, m_locale, QString())},
            {QStringLiteral("preferredLocale"), pack.preferredLocale},
            {QStringLiteral("version"), pack.version},
            {QStringLiteral("author"), pack.author},
            {QStringLiteral("builtin"), false}});
    }
    return list;
}

bool LocaleVoiceModel::setLocale(const QString &locale) {
    if (locale != "en" && locale != "zh_CN")
        return false;
    if (m_locale != locale) {
        m_locale = locale;
        ++m_revision;
        emit changed();
    }
    return true;
}

bool LocaleVoiceModel::setVoice(const QString &voice) {
    if (!hasVoice(voice))
        return false;
    if (m_voice != voice) {
        m_voice = voice;
        ++m_revision;
        emit changed();
    }
    return true;
}

bool LocaleVoiceModel::toneOverrideAllowed(const QString &id) {
    if (id.contains(QStringLiteral(".error.")) || id.endsWith(QStringLiteral(".error")) ||
        id.endsWith(QStringLiteral("-failed"))) {
        return false;
    }
    static const QStringList kAllowedPrefixes = {
        QStringLiteral("shell."),
        QStringLiteral("friendly."),
        QStringLiteral("ambient."),
        QStringLiteral("clock.canvas."),
        QStringLiteral("yunshuang."),
        QStringLiteral("temporal."),
        QStringLiteral("island."),
        QStringLiteral("tray."),
        QStringLiteral("quick."),
        QStringLiteral("welcome."),
        QStringLiteral("language."),
        QStringLiteral("lab.desktop.hint"),
        QStringLiteral("lab.dashboard."),
        QStringLiteral("lab.center."),
        QStringLiteral("lab.dnd"),
        QStringLiteral("lab.scratchpad."),
        QStringLiteral("lab.quick."),
        QStringLiteral("lab.media."),
        QStringLiteral("lab.module."),
        QStringLiteral("lab.scene."),
        QStringLiteral("wallpaper.title"),
        QStringLiteral("wallpaper.depth.title"),
        QStringLiteral("wallpaper.builtin."),
        QStringLiteral("wallpaper.palette."),
        QStringLiteral("settings.title"),
        QStringLiteral("settings.open"),
        QStringLiteral("settings.close"),
        QStringLiteral("settings.page."),
        QStringLiteral("settings.appearance.personalize"),
        QStringLiteral("settings.appearance.feel"),
        QStringLiteral("settings.appearance.window-title"),
        QStringLiteral("settings.clock.title"),
        QStringLiteral("settings.dock."),
        QStringLiteral("settings.desktop."),
        QStringLiteral("settings.updates.checking"),
        QStringLiteral("settings.updates.upgrading"),
        QStringLiteral("settings.updates.uptodate"),
        QStringLiteral("settings.updates.not-checked"),
    };
    for (const QString &prefix : kAllowedPrefixes) {
        if (id.startsWith(prefix)) {
            return true;
        }
    }
    return false;
}

QString LocaleVoiceModel::text(const QString &id, int revision) const {
    Q_UNUSED(revision)
    const auto &base = m_locale == "zh_CN" ? m_chinese : m_english;
    if (toneOverrideAllowed(id)) {
        if (m_voice == "cute") {
            const auto &cute = m_locale == "zh_CN" ? m_cuteChinese : m_cuteEnglish;
            if (cute.contains(id))
                return cute.value(id).toString();
        } else if (const auto packIt = m_packs.constFind(m_voice); packIt != m_packs.cend()) {
            const auto &packCatalog =
                m_locale == "zh_CN" ? packIt->chinese : packIt->english;
            if (packCatalog.contains(id))
                return packCatalog.value(id).toString();
        }
    }
    if (base.contains(id))
        return base.value(id).toString();
    return m_english.contains(id) ? m_english.value(id).toString() : "[" + id + "]";
}

QString LocaleVoiceModel::sourceText(const QString &source, int revision) const {
    Q_UNUSED(revision)
    return resolveSource(source, 0);
}

QString LocaleVoiceModel::resolveSource(const QString &source, int depth) const {
    const auto exact = m_sourceIds.constFind(source);
    if (exact != m_sourceIds.constEnd())
        return text(exact.value());
    // Only the existing owned one-argument notices need this temporary bridge.
    if (depth < 2 && source.size() <= 4096) {
        for (auto it = m_sourceIds.constBegin(); it != m_sourceIds.constEnd(); ++it) {
            const auto position = it.key().indexOf("%1");
            if (position < 0 || it.key().contains("%2"))
                continue;
            const QString prefix = it.key().left(position);
            const QString suffix = it.key().mid(position + 2);
            if (source.size() >= prefix.size() + suffix.size() && source.startsWith(prefix) &&
                source.endsWith(suffix)) {
                const QString argument =
                    source.mid(prefix.size(), source.size() - prefix.size() - suffix.size());
                return text(it.value()).arg(resolveSource(argument, depth + 1));
            }
        }
    }
    return source;
}

QString LocaleVoiceModel::number(double value, int precision) const {
    return QLocale(m_locale).toString(value, 'f', std::clamp(precision, 0, 3));
}

QString LocaleVoiceModel::previewClock(int revision) const {
    Q_UNUSED(revision)
    return QLocale(m_locale).toString(QDate(2026, 10, 16), m_locale == "zh_CN"
                                                               ? QStringLiteral("M月d日 ddd")
                                                               : QStringLiteral("ddd, d MMM")) +
           QStringLiteral(" 09:41");
}
} // namespace klde
