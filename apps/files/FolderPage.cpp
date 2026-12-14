// SPDX-License-Identifier: GPL-3.0-or-later
#include "FolderPage.h"
#include "TransferNotification.h"
#include <KDirLister>
#include <KIO/CopyJob>
#include <KIO/MkdirJob>
#include <KIO/RestoreJob>
#include <KIO/SimpleJob>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QMimeData>
#include <QMimeDatabase>
#include <cmath>

namespace owode {
FolderPage::FolderPage(const QUrl &url, QObject *parent) : QObject(parent) {
    auto *lister = m_entries.directoryModel()->dirLister();
    lister->setAutoErrorHandlingEnabled(false);
    connect(lister, &KCoreDirLister::started, this, [this] {
        m_loading = true;
        emit stateChanged();
    });
    connect(lister, &KCoreDirLister::completed, this, [this] {
        m_loading = false;
        m_listed = true;
        if (m_restore) {
            m_entries.restoreSelection(m_history.currentSelection());
            m_restore = false;
        }
        emit stateChanged();
        emit countChanged();
        emit ready();
    });
    connect(lister, &KCoreDirLister::jobError, this, [this](KIO::Job *job) {
        m_loading = false;
        m_listed = false;
        fail(job->errorString());
    });
    connect(lister, &KCoreDirLister::canceled, this, [this] {
        m_loading = false;
        emit stateChanged();
    });
    connect(&m_entries, &FolderEntries::selectionChanged, this, &FolderPage::selectionChanged);
    connect(&m_entries, &QAbstractItemModel::rowsInserted, this, &FolderPage::countChanged);
    connect(&m_entries, &QAbstractItemModel::rowsRemoved, this, &FolderPage::countChanged);
    connect(&m_entries, &QAbstractItemModel::modelReset, this, &FolderPage::countChanged);
    navigate(url.toString(QUrl::FullyEncoded));
}
FolderPage::~FolderPage() {
    if (m_job) {
        disconnect(m_job, nullptr, this, nullptr);
        m_job->kill();
    }
}
QString FolderPage::text(const char *en, const char *zh) const {
    const auto value = qApp->property("owodeLocale").toString();
    const auto effective = qApp->property("owodeEffectiveChinese");
    const bool chinese = effective.isValid() ? effective.toBool()
                         : value.isEmpty()   ? QLocale::system().language() == QLocale::Chinese
                                             : value == "zh_CN";
    return QString::fromUtf8(chinese ? zh : en);
}
QString FolderPage::location() const {
    return m_url.isLocalFile() ? m_url.toLocalFile() : m_url.toString();
}
QString FolderPage::title() const {
    if (isTrash())
        return text("Trash", "回收站");
    if (m_url.toLocalFile() == QDir::homePath())
        return text("Home", "主文件夹");
    return m_url.fileName().isEmpty() ? QStringLiteral("/") : m_url.fileName();
}
bool FolderPage::canGoUp() const { return !isTrash() && m_url.toLocalFile() != "/"; }
QString FolderPage::selectedName() const {
    const auto urls = m_entries.selectedUrls();
    return urls.size() == 1 ? urls.first().fileName() : QString();
}
QUrl FolderPage::resolve(const QString &input, const QUrl &current) {
    if (input.isEmpty() || input.contains(QChar::Null))
        return {};
    if (input == "trash:" || input == "trash:/")
        return QUrl(QStringLiteral("trash:/"));
    auto path = input;
    if (path == "~")
        path = QDir::homePath();
    else if (path.startsWith("~/"))
        path = QDir::homePath() + path.mid(1);
    // Absolute POSIX filenames can contain ':' and '%': do not URL-decode them.
    if (!QDir::isAbsolutePath(path)) {
        const QUrl parsed(path, QUrl::StrictMode);
        if (!parsed.scheme().isEmpty()) {
            if (!parsed.isValid() || !parsed.isLocalFile() ||
                (!parsed.host().isEmpty() && parsed.host() != "localhost") || parsed.hasQuery() ||
                parsed.hasFragment())
                return {};
            path = parsed.toLocalFile();
        } else if (current.isLocalFile()) {
            path = QDir(current.toLocalFile()).absoluteFilePath(path);
        } else {
            return {};
        }
    }
    if (path.contains(QChar::Null))
        return {};
    return QUrl::fromLocalFile(QDir::cleanPath(path));
}
bool FolderPage::navigate(const QString &path) {
    const auto destination = resolve(path, m_url);
    if (!destination.isValid() || destination.isEmpty()) {
        fail(text("Enter a local folder path or trash:/.", "请输入本地文件夹路径或 trash:/。"));
        return false;
    }
    if (destination == m_url)
        return true;
    remember();
    m_history.append(destination.toString(QUrl::FullyEncoded).toStdString());
    m_restore = false;
    open(destination);
    return true;
}
void FolderPage::open(const QUrl &url) {
    m_loading = true;
    m_listed = false;
    m_error.clear();
    m_url = url;
    m_query.clear();
    m_entries.setQuery({});
    m_entries.selection()->clear();
    emit queryChanged();
    emit locationChanged();
    emit presentationChanged();
    emit stateChanged();
    if (!m_entries.directoryModel()->dirLister()->openUrl(url)) {
        m_loading = false;
        fail(text("Unable to open this folder.", "无法打开此文件夹。"));
    }
}
void FolderPage::remember() {
    std::vector<std::string> selection;
    for (const auto &url : m_entries.selectedUrls())
        selection.push_back(url.toString(QUrl::FullyEncoded).toStdString());
    m_history.setCurrentSelection(std::move(selection));
}
void FolderPage::back() {
    if (!canGoBack())
        return;
    remember();
    m_restore = true;
    open(QUrl(QString::fromStdString(m_history.previousPath())));
}
void FolderPage::forward() {
    if (!canGoForward())
        return;
    remember();
    m_restore = true;
    open(QUrl(QString::fromStdString(m_history.posteriorPath())));
}
void FolderPage::up() {
    if (canGoUp())
        navigate(QDir(m_url.toLocalFile()).absoluteFilePath(".."));
}
void FolderPage::refresh() {
    m_error.clear();
    m_entries.directoryModel()->dirLister()->updateDirectory(m_url);
    emit stateChanged();
}
double FolderPage::viewPosition() const {
    const double position = m_history.currentPosition();
    return std::isfinite(position) ? qMax(0.0, position) : 0;
}
void FolderPage::setViewPosition(double value) {
    if (!m_loading && std::isfinite(value) && value >= 0)
        m_history.setCurrentPosition(value);
}
void FolderPage::retranslate() {
    m_entries.setChinese(qApp->property("owodeEffectiveChinese").toBool());
    emit presentationChanged();
}
void FolderPage::setQuery(const QString &value) {
    if (value == m_query)
        return;
    m_query = value;
    m_entries.setQuery(value);
    emit queryChanged();
    emit countChanged();
}
void FolderPage::setShowHidden(bool value) {
    if (value == m_hidden)
        return;
    m_hidden = value;
    auto *lister = m_entries.directoryModel()->dirLister();
    lister->setShowHiddenFiles(value);
    lister->emitChanges();
    emit showHiddenChanged();
}
void FolderPage::selectAll() {
    if (count())
        m_entries.selection()->select(
            QItemSelection(m_entries.index(0, 0), m_entries.index(count() - 1, 0)),
            QItemSelectionModel::Select | QItemSelectionModel::Rows);
}
void FolderPage::activate(int row) {
    const auto file = m_entries.item(row);
    if (file.isNull())
        return;
    if (file.isDir())
        navigate(file.url().toString(QUrl::FullyEncoded));
    else if (!QDesktopServices::openUrl(file.url()))
        fail(text("No application could open this file.", "没有可用于打开此文件的应用。"));
}
void FolderPage::openSelection() {
    const auto rows = m_entries.selection()->selectedRows();
    if (rows.size() == 1)
        activate(rows.first().row());
}
void FolderPage::copy(bool cut) {
    const auto urls = m_entries.selectedUrls();
    if (urls.isEmpty() || isTrash())
        return;
    auto *mime = new QMimeData;
    mime->setUrls(urls);
    mime->setData("application/x-kde-cutselection", cut ? "1" : "0");
    QByteArray gnome = cut ? "cut" : "copy";
    for (const auto &url : urls)
        gnome += '\n' + url.toEncoded();
    mime->setData("x-special/gnome-copied-files", gnome);
    QGuiApplication::clipboard()->setMimeData(mime);
}
bool FolderPage::paste() {
    if (busy() || !m_listed || isTrash())
        return false;
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    if (!mime || !mime->hasUrls())
        return false;
    const auto sources = mime->urls();
    if (sources.isEmpty())
        return false;
    for (const auto &url : sources) {
        if (!url.isValid() || !url.isLocalFile() || url.hasQuery() || url.hasFragment() ||
            url.toLocalFile().contains(QChar::Null) ||
            (!url.host().isEmpty() && url.host() != "localhost")) {
            fail(text("Only local clipboard files are supported.",
                      "目前支持粘贴剪贴板中的本地文件。"));
            return false;
        }
    }
    const bool cut = mime->data("application/x-kde-cutselection") == "1" ||
                     mime->data("x-special/gnome-copied-files").startsWith("cut\n");
    auto *job = cut ? KIO::move(sources, m_url, KIO::HideProgressInfo)
                    : KIO::copy(sources, m_url, KIO::HideProgressInfo);
    // Keep existing data: KIO chooses a new name for a conflicting destination.
    job->setAutoRename(true);
    if (cut) {
        connect(job, &KJob::result, this, [sources](KJob *finished) {
            auto *clipboard = QGuiApplication::clipboard();
            const auto *current = clipboard->mimeData();
            if (!finished->error() && current && current->urls() == sources &&
                (current->data("application/x-kde-cutselection") == "1" ||
                 current->data("x-special/gnome-copied-files").startsWith("cut\n")))
                clipboard->clear();
        });
    }
    const auto operation = cut ? text("Moving files", "正在移动文件")
                               : text("Copying files", "正在复制文件");
    new TransferNotification(job, operation, text("Cancel", "取消"));
    return start(job, operation);
}
bool FolderPage::validName(const QString &name) {
    if (name.isEmpty() || name == "." || name == ".." || name.contains('/') ||
        name.contains(QChar::Null)) {
        fail(text("Use a single file name without '/'.", "请输入不含“/”的单个名称。"));
        return false;
    }
    return true;
}
bool FolderPage::newFolder(const QString &name) {
    if (busy() || !m_listed || isTrash() || !validName(name))
        return false;
    const auto target = QUrl::fromLocalFile(QDir(m_url.toLocalFile()).filePath(name));
    return start(KIO::mkdir(target, -1), text("Creating folder", "正在新建文件夹"));
}
bool FolderPage::newTextFile(const QString &name) {
    if (busy() || !m_listed || isTrash() || !validName(name))
        return false;
    const QString path = QDir(m_url.toLocalFile()).filePath(name);
    if (QFileInfo::exists(path)) {
        fail(text("A file or folder with that name already exists.", "同名文件或文件夹已存在。"));
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        fail(text("Could not create the file.", "无法创建该文件。"));
        return false;
    }
    file.close();
    m_error.clear();
    emit stateChanged();
    refresh();
    return true;
}
bool FolderPage::rename(const QString &name) {
    const auto urls = m_entries.selectedUrls();
    if (busy() || !m_listed || isTrash() || urls.size() != 1 || !validName(name))
        return false;
    const auto target = QUrl::fromLocalFile(QDir(m_url.toLocalFile()).filePath(name));
    if (target == urls.first())
        return true;
    return start(KIO::rename(urls.first(), target, KIO::HideProgressInfo),
                 text("Renaming", "正在重命名"));
}
QVariantMap FolderPage::selectionProperties() const {
    const auto urls = m_entries.selectedUrls();
    const QUrl targetUrl = urls.size() == 1 ? urls.first() : m_url;
    if (!targetUrl.isLocalFile())
        return QVariantMap{{"valid", false}};
    const QFileInfo info(targetUrl.toLocalFile());
    if (!info.exists() && !info.isSymLink())
        return QVariantMap{{"valid", false}};
    const bool zh = qApp->property("owodeEffectiveChinese").toBool();
    const bool isDir = info.isDir();
    QMimeDatabase mimeDb;
    const auto mime = mimeDb.mimeTypeForFile(info);
    QString typeDesc = isDir ? (zh ? QStringLiteral("文件夹") : QStringLiteral("Folder"))
                             : mime.comment();
    if (typeDesc.isEmpty())
        typeDesc = mime.name();
    QString sizeText;
    int itemCount = -1;
    if (isDir) {
        const auto children = QDir(info.absoluteFilePath())
                                  .entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        itemCount = static_cast<int>(children.size());
        sizeText = zh ? QStringLiteral("%1 个项目").arg(itemCount)
                      : QStringLiteral("%1 items").arg(itemCount);
    } else {
        sizeText = QLocale().formattedDataSize(info.size()) +
                   QStringLiteral(" (%1 B)").arg(info.size());
    }
    const auto perms = info.permissions();
    QString permStr;
    permStr.reserve(9);
    permStr += (perms & QFileDevice::ReadOwner) ? u'r' : u'-';
    permStr += (perms & QFileDevice::WriteOwner) ? u'w' : u'-';
    permStr += (perms & QFileDevice::ExeOwner) ? u'x' : u'-';
    permStr += (perms & QFileDevice::ReadGroup) ? u'r' : u'-';
    permStr += (perms & QFileDevice::WriteGroup) ? u'w' : u'-';
    permStr += (perms & QFileDevice::ExeGroup) ? u'x' : u'-';
    permStr += (perms & QFileDevice::ReadOther) ? u'r' : u'-';
    permStr += (perms & QFileDevice::WriteOther) ? u'w' : u'-';
    permStr += (perms & QFileDevice::ExeOther) ? u'x' : u'-';
    return QVariantMap{
        {"valid", true},
        {"name", info.fileName().isEmpty() ? QStringLiteral("/") : info.fileName()},
        {"path", info.absoluteFilePath()},
        {"type", typeDesc},
        {"sizeText", sizeText},
        {"exactBytes", static_cast<qlonglong>(info.size())},
        {"modified", QLocale().toString(info.lastModified(), QLocale::ShortFormat)},
        {"permissions", permStr},
        {"isDir", isDir},
        {"itemCount", itemCount}};
}
bool FolderPage::trashSelection() {
    const auto urls = m_entries.selectedUrls();
    if (busy() || !m_listed || isTrash() || urls.isEmpty())
        return false;
    return start(KIO::trash(urls, KIO::HideProgressInfo),
                 text("Moving to Trash", "正在移到回收站"));
}
bool FolderPage::restoreSelection() {
    const auto urls = m_entries.selectedUrls();
    if (busy() || !m_listed || !isTrash() || urls.isEmpty())
        return false;
    return start(KIO::restoreFromTrash(urls, KIO::HideProgressInfo),
                 text("Restoring files", "正在恢复文件"));
}
void FolderPage::openSelectionInTab() {
    const auto rows = m_entries.selection()->selectedRows();
    if (rows.size() == 1 && m_entries.item(rows.first().row()).isDir())
        emit openTabRequested(m_entries.item(rows.first().row()).url());
}
bool FolderPage::start(KIO::Job *job, const QString &operation) {
    job->setUiDelegate(nullptr);
    m_job = job;
    m_progress = 0;
    m_operation = operation;
    m_error.clear();
    connect(job, &KJob::percentChanged, this, [this](KJob *, unsigned long value) {
        m_progress = static_cast<int>(value);
        emit stateChanged();
    });
    connect(job, &KJob::result, this, [this](KJob *finished) {
        m_job.clear();
        m_operation.clear();
        if (finished->error() && finished->error() != KIO::ERR_USER_CANCELED)
            m_error = finished->errorString();
        else if (finished->error() == KIO::ERR_USER_CANCELED)
            m_error = text("Operation canceled. Some files may already have been transferred.",
                           "操作已取消，部分文件可能已经完成传输。");
        m_entries.directoryModel()->dirLister()->updateDirectory(m_url);
        emit stateChanged();
        emit operationFinished(!finished->error());
    });
    emit stateChanged();
    return true;
}
void FolderPage::cancel() {
    if (m_job)
        m_job->kill(KJob::EmitResult);
}
void FolderPage::fail(const QString &message) {
    m_error = message;
    emit stateChanged();
}
void FolderPage::dismissError() {
    m_error.clear();
    emit stateChanged();
}
} // namespace owode
