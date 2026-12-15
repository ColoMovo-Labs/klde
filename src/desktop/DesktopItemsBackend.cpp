// SPDX-License-Identifier: GPL-3.0-or-later
#include "DesktopItemsBackend.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>

namespace klde {
namespace {

QString humanSize(qint64 bytes) {
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    if (bytes < 1024LL * 1024 * 1024)
        return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

struct DesktopFileMeta {
    QString name;
    QString icon;
    QString exec;
};

DesktopFileMeta parseDesktopFile(const QString &path) {
    DesktopFileMeta meta;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return meta;
    bool inDesktopEntry = false;
    const bool preferZh = QLocale::system().language() == QLocale::Chinese;
    QString nameZh;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        if (line.startsWith(QLatin1Char('['))) {
            inDesktopEntry = (line == QStringLiteral("[Desktop Entry]"));
            continue;
        }
        if (!inDesktopEntry)
            continue;
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0)
            continue;
        const QString k = line.left(eq).trimmed();
        const QString v = line.mid(eq + 1).trimmed();
        if (k == QStringLiteral("Name") && meta.name.isEmpty())
            meta.name = v;
        else if ((k == QStringLiteral("Name[zh_CN]") || k == QStringLiteral("Name[zh]")) &&
                 nameZh.isEmpty())
            nameZh = v;
        else if (k == QStringLiteral("Icon") && meta.icon.isEmpty())
            meta.icon = v;
        else if (k == QStringLiteral("Exec") && meta.exec.isEmpty())
            meta.exec = v;
    }
    if (preferZh && !nameZh.isEmpty())
        meta.name = nameZh;
    return meta;
}

QString glyphForFileInfo(const QFileInfo &info, bool &isImage) {
    isImage = false;
    if (info.isDir())
        return QStringLiteral("folder");
    const QString ext = info.suffix().toLower();
    if (QStringList{QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
                    QStringLiteral("webp"), QStringLiteral("svg"), QStringLiteral("bmp"),
                    QStringLiteral("gif")}
            .contains(ext)) {
        isImage = true;
        return QStringLiteral("palette");
    }
    if (ext == QStringLiteral("desktop"))
        return QStringLiteral("apps");
    if (QStringList{QStringLiteral("mp3"), QStringLiteral("flac"), QStringLiteral("wav"),
                    QStringLiteral("ogg"), QStringLiteral("m4a")}
            .contains(ext))
        return QStringLiteral("music");
    if (QStringList{QStringLiteral("sh"), QStringLiteral("py"), QStringLiteral("cpp"),
                    QStringLiteral("h"), QStringLiteral("qml"), QStringLiteral("js"),
                    QStringLiteral("ts"), QStringLiteral("json")}
            .contains(ext))
        return QStringLiteral("terminal");
    if (QStringList{QStringLiteral("zip"), QStringLiteral("tar"), QStringLiteral("gz"),
                    QStringLiteral("xz"), QStringLiteral("deb"), QStringLiteral("rpm")}
            .contains(ext))
        return QStringLiteral("save");
    return QStringLiteral("note");
}

QString sanitizeSingleName(const QString &raw) {
    QString s = raw.trimmed();
    s.replace(QLatin1Char('/'), QLatin1Char('_'));
    s.replace(QLatin1Char('\\'), QLatin1Char('_'));
    if (s == QStringLiteral(".") || s == QStringLiteral(".."))
        return {};
    return s;
}

} // namespace

DesktopItemsBackend::DesktopItemsBackend(QObject *parent) : QObject(parent) {
    m_desktopPath = resolveDesktopPath();
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &changed) {
        if (QDir::cleanPath(changed) == QDir::cleanPath(m_desktopPath))
            rebuildDesktopEntries();
        if (QDir::cleanPath(changed) == QDir::cleanPath(currentDrawerPath()))
            rebuildDrawerEntries();
    });
    updateWatches();
    rebuildDesktopEntries();
    rebuildDrawerEntries();
}

void DesktopItemsBackend::configure(const QString &configDirectory) {
    m_configDir = configDirectory;
    loadPositions();
    rebuildDesktopEntries();
}

QString DesktopItemsBackend::resolveDesktopPath() const {
    const QString envOverride = qEnvironmentVariable("OWODE_DESKTOP_PATH").trimmed();
    if (!envOverride.isEmpty()) {
        QDir().mkpath(envOverride);
        return QDir::cleanPath(envOverride);
    }
    QString loc = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (loc.isEmpty())
        loc = QDir::homePath() + QStringLiteral("/Desktop");
    return QDir::cleanPath(loc);
}

QString DesktopItemsBackend::folderPathForKey(const QString &key) const {
    const QString k = key.trimmed().isEmpty() ? m_drawerFolder : key.trimmed();
    if (k == QStringLiteral("downloads")) {
        const auto p = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
        return p.isEmpty() ? QDir::homePath() + QStringLiteral("/Downloads") : QDir::cleanPath(p);
    }
    if (k == QStringLiteral("documents")) {
        const auto p = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        return p.isEmpty() ? QDir::homePath() + QStringLiteral("/Documents") : QDir::cleanPath(p);
    }
    if (k == QStringLiteral("pictures")) {
        const auto p = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        return p.isEmpty() ? QDir::homePath() + QStringLiteral("/Pictures") : QDir::cleanPath(p);
    }
    return m_desktopPath;
}

void DesktopItemsBackend::setDrawerFolder(const QString &folderKey) {
    const QString next = folderKey.trimmed().isEmpty() ? QStringLiteral("desktop") : folderKey.trimmed();
    if (m_drawerFolder == next)
        return;
    m_drawerFolder = next;
    updateWatches();
    rebuildDrawerEntries();
}

void DesktopItemsBackend::setDrawerFilter(const QString &filter) {
    if (m_drawerFilter == filter)
        return;
    m_drawerFilter = filter;
    rebuildDrawerEntries();
}

void DesktopItemsBackend::updateWatches() {
    const auto existing = m_watcher.directories();
    if (!existing.isEmpty())
        m_watcher.removePaths(existing);
    for (const QString &dirPath : {m_desktopPath, currentDrawerPath()}) {
        if (!dirPath.isEmpty() && QDir(dirPath).exists())
            m_watcher.addPath(dirPath);
    }
}

void DesktopItemsBackend::refresh() {
    m_desktopPath = resolveDesktopPath();
    updateWatches();
    rebuildDesktopEntries();
    rebuildDrawerEntries();
}

QVariantMap DesktopItemsBackend::describeEntry(const QString &filePath, int index) const {
    const QFileInfo info(filePath);
    bool isImg = false;
    const QString glyph = glyphForFileInfo(info, isImg);
    const bool isDesktop = !info.isDir() && info.suffix().compare(QStringLiteral("desktop"), Qt::CaseInsensitive) == 0;
    QString display = info.fileName();
    QString appIcon;
    if (isDesktop) {
        const auto meta = parseDesktopFile(info.absoluteFilePath());
        if (!meta.name.isEmpty())
            display = meta.name;
        else
            display = info.completeBaseName();
        appIcon = meta.icon;
    }

    const int gridRow = index % 6;
    const int gridCol = index / 6;
    const bool hasCustom = m_positions.contains(info.fileName());
    const QPointF pos = m_positions.value(info.fileName(), QPointF(-1.0, -1.0));

    return {
        {QStringLiteral("fileName"), info.fileName()},
        {QStringLiteral("displayName"), display},
        {QStringLiteral("path"), info.absoluteFilePath()},
        {QStringLiteral("fileUrl"), QUrl::fromLocalFile(info.absoluteFilePath()).toString()},
        {QStringLiteral("glyph"), glyph},
        {QStringLiteral("appIcon"), appIcon},
        {QStringLiteral("isDir"), info.isDir()},
        {QStringLiteral("isDesktopEntry"), isDesktop},
        {QStringLiteral("isImage"), isImg},
        {QStringLiteral("sizeText"), info.isDir() ? QString() : humanSize(info.size())},
        {QStringLiteral("modifiedText"),
         info.lastModified().toString(QStringLiteral("MM-dd HH:mm"))},
        {QStringLiteral("gridCol"), gridCol},
        {QStringLiteral("gridRow"), gridRow},
        {QStringLiteral("hasCustomPos"), hasCustom},
        {QStringLiteral("normX"), pos.x()},
        {QStringLiteral("normY"), pos.y()},
    };
}

void DesktopItemsBackend::rebuildDesktopEntries() {
    QVariantList list;
    const QDir dir(m_desktopPath);
    if (dir.exists()) {
        const auto infos = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                                             QDir::DirsFirst | QDir::Name | QDir::LocaleAware);
        int idx = 0;
        for (const auto &info : infos) {
            if (info.fileName().startsWith(QLatin1Char('.')))
                continue;
            list.append(describeEntry(info.absoluteFilePath(), idx++));
            if (idx >= 96)
                break;
        }
    }
    m_desktopEntries = list;
    emit desktopEntriesChanged();
    if (m_drawerFolder == QStringLiteral("desktop"))
        rebuildDrawerEntries();
}

void DesktopItemsBackend::rebuildDrawerEntries() {
    QVariantList list;
    const QDir dir(currentDrawerPath());
    const QString needle = m_drawerFilter.trimmed().toLower();
    if (dir.exists()) {
        const auto infos = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                                             QDir::DirsFirst | QDir::Time);
        int idx = 0;
        for (const auto &info : infos) {
            if (info.fileName().startsWith(QLatin1Char('.')))
                continue;
            auto item = describeEntry(info.absoluteFilePath(), idx);
            if (!needle.isEmpty() &&
                !item.value(QStringLiteral("displayName")).toString().toLower().contains(needle) &&
                !info.fileName().toLower().contains(needle)) {
                continue;
            }
            list.append(item);
            if (++idx >= 120)
                break;
        }
    }
    m_drawerEntries = list;
    emit drawerEntriesChanged();
}

bool DesktopItemsBackend::openItem(const QString &path) const {
    const QFileInfo info(path);
    if (!info.exists())
        return false;
    if (!info.isDir() && info.suffix().compare(QStringLiteral("desktop"), Qt::CaseInsensitive) == 0) {
        const auto meta = parseDesktopFile(info.absoluteFilePath());
        if (!meta.exec.isEmpty()) {
            QString cmd = meta.exec;
            static const QRegularExpression fieldCodes(QStringLiteral("\\s+%[fFuUdDnNickvm]"));
            cmd.remove(fieldCodes);
            QStringList args = QProcess::splitCommand(cmd);
            if (!args.isEmpty()) {
                const QString prog = args.takeFirst();
                return QProcess::startDetached(prog, args);
            }
        }
    }
    if (info.isDir()) {
        const QString owodeFiles = QStandardPaths::findExecutable(QStringLiteral("owode-files"));
        if (!owodeFiles.isEmpty())
            return QProcess::startDetached(owodeFiles, {info.absoluteFilePath()});
    }
    return QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
}

bool DesktopItemsBackend::openFolderKey(const QString &folderKey) const {
    const QString target = folderPathForKey(folderKey);
    QDir().mkpath(target);
    const QString owodeFiles = QStandardPaths::findExecutable(QStringLiteral("owode-files"));
    if (!owodeFiles.isEmpty())
        return QProcess::startDetached(owodeFiles, {target});
    return QDesktopServices::openUrl(QUrl::fromLocalFile(target));
}

QString DesktopItemsBackend::createFolder(const QString &baseName, const QString &inFolderKey) {
    const QString root = folderPathForKey(inFolderKey);
    if (!QDir().mkpath(root))
        return {};
    const QString stem = sanitizeSingleName(baseName.isEmpty() ? QStringLiteral("新建文件夹") : baseName);
    if (stem.isEmpty())
        return {};
    QDir dir(root);
    QString candidate = stem;
    int suffix = 2;
    while (dir.exists(candidate))
        candidate = QStringLiteral("%1 %2").arg(stem).arg(suffix++);
    if (!dir.mkdir(candidate))
        return {};
    const QString created = dir.filePath(candidate);
    refresh();
    return created;
}

QString DesktopItemsBackend::createTextFile(const QString &baseName, const QString &inFolderKey) {
    const QString root = folderPathForKey(inFolderKey);
    if (!QDir().mkpath(root))
        return {};
    QString stem = sanitizeSingleName(baseName.isEmpty() ? QStringLiteral("新建笔记") : baseName);
    if (stem.isEmpty())
        return {};
    if (stem.endsWith(QStringLiteral(".txt"), Qt::CaseInsensitive))
        stem.chop(4);
    QDir dir(root);
    QString candidate = stem + QStringLiteral(".txt");
    int suffix = 2;
    while (dir.exists(candidate))
        candidate = QStringLiteral("%1 %2.txt").arg(stem).arg(suffix++);
    QFile file(dir.filePath(candidate));
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.close();
    refresh();
    return file.fileName();
}

bool DesktopItemsBackend::renameItem(const QString &path, const QString &newName) {
    const QFileInfo info(path);
    const QString clean = sanitizeSingleName(newName);
    if (!info.exists() || clean.isEmpty())
        return false;
    const QString dest = info.dir().filePath(clean);
    if (dest == info.absoluteFilePath())
        return true;
    if (QFileInfo::exists(dest))
        return false;
    if (!QFile::rename(info.absoluteFilePath(), dest))
        return false;
    if (m_positions.contains(info.fileName())) {
        const QPointF p = m_positions.take(info.fileName());
        m_positions.insert(clean, p);
        savePositions();
    }
    refresh();
    return true;
}

bool DesktopItemsBackend::trashItem(const QString &path) {
    const QFileInfo info(path);
    if (!info.exists())
        return false;
    if (!QFile::moveToTrash(info.absoluteFilePath()))
        return false;
    if (m_positions.remove(info.fileName()) > 0)
        savePositions();
    refresh();
    return true;
}

bool DesktopItemsBackend::acceptDroppedUrls(const QList<QUrl> &urls) {
    if (urls.isEmpty() || !QDir().mkpath(m_desktopPath))
        return false;
    const QDir desktopDir(m_desktopPath);
    bool any = false;
    for (const QUrl &url : urls) {
        if (!url.isLocalFile())
            continue;
        const QFileInfo src(url.toLocalFile());
        if (!src.exists())
            continue;
        if (src.dir().canonicalPath() == desktopDir.canonicalPath())
            continue;
        QString targetName = src.fileName();
        int n = 2;
        while (desktopDir.exists(targetName)) {
            const QString base = src.completeBaseName();
            const QString ext = src.suffix();
            targetName = ext.isEmpty() ? QStringLiteral("%1 %2").arg(base).arg(n++)
                                       : QStringLiteral("%1 %2.%3").arg(base).arg(n++).arg(ext);
        }
        const QString dest = desktopDir.filePath(targetName);
        if (src.isFile() && src.size() <= 64LL * 1024 * 1024) {
            any = QFile::copy(src.absoluteFilePath(), dest) || any;
        } else {
            any = QFile::link(src.absoluteFilePath(), dest) || any;
        }
    }
    if (any)
        refresh();
    return any;
}

void DesktopItemsBackend::setItemPosition(const QString &fileName, qreal normX, qreal normY) {
    if (fileName.trimmed().isEmpty())
        return;
    const QPointF clamped(std::clamp(normX, 0.0, 0.94), std::clamp(normY, 0.0, 0.92));
    m_positions.insert(fileName, clamped);
    savePositions();
    rebuildDesktopEntries();
}

void DesktopItemsBackend::autoArrange() {
    m_positions.clear();
    savePositions();
    rebuildDesktopEntries();
}

void DesktopItemsBackend::loadPositions() {
    m_positions.clear();
    if (m_configDir.isEmpty())
        return;
    QFile file(m_configDir + QStringLiteral("/desktop-positions.json"));
    if (!file.open(QIODevice::ReadOnly) || file.size() > 524288)
        return;
    const QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        const QJsonObject pt = it.value().toObject();
        if (pt.contains(QStringLiteral("x")) && pt.contains(QStringLiteral("y")))
            m_positions.insert(it.key(),
                               QPointF(pt.value(QStringLiteral("x")).toDouble(),
                                       pt.value(QStringLiteral("y")).toDouble()));
    }
}

void DesktopItemsBackend::savePositions() const {
    if (m_configDir.isEmpty() || !QDir().mkpath(m_configDir))
        return;
    QJsonObject obj;
    for (auto it = m_positions.cbegin(); it != m_positions.cend(); ++it) {
        obj.insert(it.key(),
                   QJsonObject{{QStringLiteral("x"), it.value().x()},
                               {QStringLiteral("y"), it.value().y()}});
    }
    QSaveFile file(m_configDir + QStringLiteral("/desktop-positions.json"));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        file.commit();
    }
}

} // namespace klde
