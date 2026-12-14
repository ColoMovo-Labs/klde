// SPDX-License-Identifier: GPL-3.0-or-later
#include "Utilities.h"
#include <QClipboard>
#include <QCollator>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QStringDecoder>
#include <algorithm>

namespace owode {
namespace {
constexpr qint64 maxDocumentBytes = 4 * 1024 * 1024;
const QByteArray utf8Bom("\xEF\xBB\xBF", 3);

const QSet<QString> &imageExtensions() {
    static const QSet<QString> exts = {
        QStringLiteral("png"),  QStringLiteral("jpg"),  QStringLiteral("jpeg"),
        QStringLiteral("webp"), QStringLiteral("bmp"),  QStringLiteral("gif"),
        QStringLiteral("avif"), QStringLiteral("svg"),  QStringLiteral("ico"),
        QStringLiteral("tif"),  QStringLiteral("tiff")};
    return exts;
}

QString metroListHelper() {
    return QCoreApplication::applicationDirPath() + QStringLiteral("/owode-metrolist");
}

QString dataDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
}

bool hasLocalPath(const QUrl &url) {
    return url.isLocalFile() && url.host().isEmpty() && !url.toLocalFile().isEmpty();
}

bool readTextFile(const QString &path, QByteArray &bytes) {
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > maxDocumentBytes)
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    bytes = file.read(maxDocumentBytes + 1);
    return file.error() == QFile::NoError && bytes.size() <= maxDocumentBytes;
}
} // namespace

Utilities::Utilities(QObject *parent) : QObject(parent), m_appearance(this) {
    connect(&m_appearance, &AppAppearance::changed, this, &Utilities::appearanceChanged);
    connect(&m_metrolist, &QProcess::stateChanged, this, &Utilities::metroListChanged);
    connect(&m_metrolist, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            setMessage(chinese() ? QStringLiteral("无法启动 MetroList 集成工具。")
                                 : QStringLiteral("Could not start the MetroList integration tool."));
    });
    connect(&m_metrolist, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const auto details = QString::fromUtf8(m_metrolist.readAllStandardError()).trimmed();
        setMessage(code == 0 && status == QProcess::NormalExit
                       ? (chinese() ? QStringLiteral("已更新 MetroList 应用菜单入口。")
                                    : QStringLiteral("MetroList launcher updated."))
                       : details);
        emit metroListChanged();
    });
}

bool Utilities::setMessage(const QString &message) {
    if (m_message != message) {
        m_message = message;
        emit messageChanged();
    }
    return message.isEmpty();
}

QString Utilities::fileName(const QUrl &url) const {
    return QFileInfo(url.toLocalFile()).fileName();
}

bool Utilities::openDocument(const QUrl &url) {
    QByteArray bytes;
    if (!hasLocalPath(url) || !readTextFile(url.toLocalFile(), bytes))
        return setMessage(chinese() ? QStringLiteral("无法读取文件，或文件超过 4 MB。")
                                    : QStringLiteral("Unable to read the file, or it exceeds 4 MB."));

    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    QString text = decoder(bytes);
    if (decoder.hasError() || text.contains(QChar::Null))
        return setMessage(chinese() ? QStringLiteral("请选择 UTF-8 文本文件。")
                                    : QStringLiteral("Choose a UTF-8 text file."));

    m_utf8Bom = bytes.startsWith(utf8Bom);
    m_windowsEndings = text.contains(QStringLiteral("\r\n")) &&
                       !QString(text).remove(QStringLiteral("\r\n")).contains(u'\n');
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    m_original = bytes;
    m_text = text;
    m_document = url;
    emit documentChanged();
    return setMessage({});
}

bool Utilities::saveDocument(const QUrl &url, const QString &text) {
    if (!hasLocalPath(url))
        return setMessage(chinese() ? QStringLiteral("请选择本地文件。")
                                    : QStringLiteral("Choose a local file."));
    const bool current = url == m_document;
    bool existsUnchanged = true;
    if (current) {
        QByteArray present;
        existsUnchanged = readTextFile(url.toLocalFile(), present) && present == m_original;
    }
    if (!existsUnchanged)
        return setMessage(chinese() ? QStringLiteral("磁盘上的文件已变更。可使用「另存为」保留编辑。")
                                    : QStringLiteral("The file changed on disk. Use Save As to keep your edits."));

    auto bytes = text.toUtf8();
    if (m_windowsEndings)
        bytes.replace("\n", "\r\n");
    if (m_utf8Bom)
        bytes.prepend(utf8Bom);
    if (bytes.size() > maxDocumentBytes)
        return setMessage(chinese() ? QStringLiteral("文本超过 4 MB。")
                                    : QStringLiteral("The text exceeds 4 MB."));

    QSaveFile file(url.toLocalFile());
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return setMessage(chinese() ? QStringLiteral("保存失败。") : QStringLiteral("Could not save the file."));
    m_document = url;
    m_original = bytes;
    m_text = text;
    emit documentChanged();
    return setMessage({});
}

void Utilities::clearDocument() {
    m_document = QUrl();
    m_original.clear();
    m_text.clear();
    m_utf8Bom = m_windowsEndings = false;
    emit documentChanged();
    setMessage({});
}

QList<QUrl> Utilities::siblingImages(const QUrl &url) const {
    if (!hasLocalPath(url))
        return {};
    const QFileInfo info(url.toLocalFile());
    const QDir dir = info.dir();
    if (!dir.exists())
        return {};
    QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Readable, QDir::NoSort);
    QFileInfoList images;
    images.reserve(entries.size());
    for (const auto &entry : entries) {
        if (imageExtensions().contains(entry.suffix().toLower()))
            images.append(entry);
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(images.begin(), images.end(), [&collator](const QFileInfo &a, const QFileInfo &b) {
        return collator.compare(a.fileName(), b.fileName()) < 0;
    });
    QList<QUrl> result;
    result.reserve(images.size());
    for (const auto &entry : images)
        result.append(QUrl::fromLocalFile(entry.absoluteFilePath()));
    return result;
}

void Utilities::copyPath(const QUrl &url) {
    if (!hasLocalPath(url))
        return;
    if (auto *clipboard = QGuiApplication::clipboard())
        clipboard->setText(url.toLocalFile());
}

bool Utilities::metroListEnabled() const {
    const auto data = dataDirectory();
    return QFileInfo::exists(data + QStringLiteral("/applications/org.owode.MetroList.desktop")) &&
           QFileInfo(data + QStringLiteral("/owode/metrolist/MetroList.AppImage")).isExecutable();
}

void Utilities::runMetroList(const QStringList &args) {
    if (!metroListBusy()) {
        setMessage({});
        m_metrolist.start(metroListHelper(), args);
    }
}

void Utilities::enableMetroList(const QUrl &image, const QUrl &checksums) {
    if (hasLocalPath(image) && hasLocalPath(checksums))
        runMetroList({QStringLiteral("enable"), image.toLocalFile(), checksums.toLocalFile()});
}

void Utilities::disableMetroList() {
    runMetroList({QStringLiteral("disable")});
}

void Utilities::launchMetroList() {
    if (!QProcess::startDetached(metroListHelper(), {QStringLiteral("launch")}))
        setMessage(chinese() ? QStringLiteral("无法启动 MetroList。") : QStringLiteral("Could not launch MetroList."));
}
} // namespace owode
