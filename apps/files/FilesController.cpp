// SPDX-License-Identifier: GPL-3.0-or-later
#include "FilesController.h"
#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QStandardPaths>

namespace owode {
FilesController::FilesController(QObject *parent) : QObject(parent), m_appearance(this) {
    qApp->setProperty("owodeEffectiveChinese", chinese());
    connect(&m_appearance, &AppAppearance::changed, this, &FilesController::appearanceChanged);
    connect(&m_appearance, &AppAppearance::changed, this, [this] {
        const bool languageChanged = qApp->property("owodeEffectiveChinese").toBool() != chinese();
        qApp->setProperty("owodeEffectiveChinese", chinese());
        if (languageChanged)
            for (auto *page : m_pages)
                page->retranslate();
    });
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this,
            &FilesController::clipboardChanged);
    const auto paths = qApp->property("owodeFilePaths").toStringList();
    for (const auto &path : paths)
        newTab(path);
    if (m_pages.isEmpty())
        newTab(QDir::homePath());
}
QVariantList FilesController::tabs() const {
    QVariantList result;
    for (auto *page : m_pages)
        result.append(QVariant::fromValue(page));
    return result;
}
void FilesController::setCurrentIndex(int index) {
    if (index < 0 || index >= m_pages.size() || index == m_current)
        return;
    m_current = index;
    emit currentChanged();
}
bool FilesController::newTab(const QString &path) {
    if (m_pages.size() >= 32) {
        m_message = chinese() ? QStringLiteral("最多打开 32 个标签页。")
                              : QStringLiteral("Up to 32 tabs can be open.");
        emit messageChanged();
        return false;
    }
    const auto url =
        path.isEmpty()
            ? (currentFolder() ? currentFolder()->url() : QUrl::fromLocalFile(QDir::homePath()))
            : FolderPage::resolve(path, currentFolder() ? currentFolder()->url()
                                                        : QUrl::fromLocalFile(QDir::currentPath()));
    if (url.isEmpty()) {
        m_message = chinese() ? QStringLiteral("请输入本地文件夹路径。")
                              : QStringLiteral("Enter a local folder path.");
        emit messageChanged();
        return false;
    }
    auto *page = new FolderPage(url, this);
    connect(page, &FolderPage::stateChanged, this, &FilesController::jobsChanged);
    connect(page, &FolderPage::openTabRequested, this,
            [this](const QUrl &url) { newTab(url.toString(QUrl::FullyEncoded)); });
    m_pages.append(page);
    m_current = m_pages.size() - 1;
    emit tabsChanged();
    emit currentChanged();
    return true;
}
bool FilesController::closeTab(int index) {
    if (index < 0 || index >= m_pages.size() || m_pages.size() == 1)
        return false;
    if (m_pages[index]->busy()) {
        m_message = chinese() ? QStringLiteral("请先完成或取消此标签页中的文件操作。")
                              : QStringLiteral("Finish or cancel this tab's file operation first.");
        emit messageChanged();
        return false;
    }
    auto *page = m_pages.takeAt(index);
    if (index < m_current)
        --m_current;
    else if (index == m_current)
        m_current = qMin(index, int(m_pages.size() - 1));
    emit tabsChanged();
    emit currentChanged();
    page->deleteLater();
    return true;
}
void FilesController::cycleTab(bool backward) {
    if (m_pages.size() < 2)
        return;
    const auto count = static_cast<int>(m_pages.size());
    setCurrentIndex((m_current + (backward ? count - 1 : 1)) % count);
}
void FilesController::copyLocation() {
    const auto *folder = currentFolder();
    if (!folder)
        return;
    QGuiApplication::clipboard()->setText(folder->location());
    m_message = chinese() ? QStringLiteral("已复制当前位置。")
                          : QStringLiteral("Location copied.");
    emit messageChanged();
}
void FilesController::copyText(const QString &text) {
    if (text.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(text);
    m_message = chinese() ? QStringLiteral("已复制到剪贴板。")
                          : QStringLiteral("Copied to clipboard.");
    emit messageChanged();
}
bool FilesController::openTerminal() {
    const auto *folder = currentFolder();
    if (!folder || folder->isTrash() || !folder->url().isLocalFile()) {
        m_message = chinese() ? QStringLiteral("只能在本地文件夹中打开终端。")
                              : QStringLiteral("Terminal can only be opened in a local folder.");
        emit messageChanged();
        return false;
    }
    const QString workDir = folder->url().toLocalFile();
    if (const QString owoTerm = QStandardPaths::findExecutable(QStringLiteral("owode-terminal"));
        !owoTerm.isEmpty()) {
        if (QProcess::startDetached(owoTerm, {QStringLiteral("--working-directory"), workDir}, workDir))
            return true;
    }
    for (const auto &candidate : {QStringLiteral("x-terminal-emulator"), QStringLiteral("konsole"),
                                  QStringLiteral("kgx"), QStringLiteral("gnome-terminal")}) {
        const QString exe = QStandardPaths::findExecutable(candidate);
        if (!exe.isEmpty() && QProcess::startDetached(exe, {}, workDir))
            return true;
    }
    m_message = chinese() ? QStringLiteral("未找到可用的终端程序（可安装 owode-terminal）。")
                          : QStringLiteral("No terminal emulator found (install owode-terminal).");
    emit messageChanged();
    return false;
}
bool FilesController::canPaste() const {
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    return mime && mime->hasUrls();
}
bool FilesController::busy() const {
    for (auto *page : m_pages)
        if (page->busy())
            return true;
    return false;
}
void FilesController::cancelAll() {
    for (auto *page : m_pages)
        page->cancel();
}
void FilesController::dismissMessage() {
    m_message.clear();
    emit messageChanged();
}
QVariantList FilesController::places() const {
    QVariantList result;
    const auto add = [&](const QString &label, const QString &path, const QString &icon) {
        if (!path.isEmpty())
            result.append(QVariantMap{{"label", label}, {"path", path}, {"icon", icon}});
    };
    add(chinese() ? "主文件夹" : "Home", QDir::homePath(), "user-home");
    add(chinese() ? "桌面" : "Desktop",
        QStandardPaths::writableLocation(QStandardPaths::DesktopLocation), "user-desktop");
    add(chinese() ? "文档" : "Documents",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), "folder-documents");
    add(chinese() ? "下载" : "Downloads",
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation), "folder-download");
    add(chinese() ? "图片" : "Pictures",
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation), "folder-pictures");
    add(chinese() ? "文件系统" : "File System", "/", "drive-harddisk");
    add(chinese() ? "回收站" : "Trash", "trash:/", "user-trash");
    return result;
}
} // namespace owode
