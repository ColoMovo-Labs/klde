// SPDX-License-Identifier: GPL-3.0-or-later
#include "FilesController.h"
#include "TransferNotification.h"
#include <KJob>
#include <QApplication>
#include <QClipboard>
#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QSaveFile>
#include <QScopeGuard>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

namespace {
bool writeFile(const QString &path, const QByteArray &content) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}
QByteArray readFile(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
int rowFor(owode::FolderPage &page, const QString &name) {
    for (int row = 0; row < page.count(); ++row)
        if (page.entries()->data(page.entries()->index(row, 0), owode::FolderEntries::Name) == name)
            return row;
    return -1;
}
bool ready(owode::FolderPage &page) {
    return QTest::qWaitFor([&] { return !page.loading(); }, 10000) && page.error().isEmpty();
}
} // namespace

class TransferJobFixture final : public KJob {
  public:
    TransferJobFixture() { setCapabilities(KJob::Killable); }
    void start() override {}
    void percent(unsigned long value) { setPercent(value); }
  protected:
    bool doKill() override { return true; }
};

class NotificationFixture final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
  public:
    uint replaced = 0;
    uint closed = 0;
    uint nextId = 37;
    int count = 0;
    QVariantMap hints;
  public slots:
    uint Notify(const QString &, uint replace, const QString &, const QString &, const QString &,
                const QStringList &, const QVariantMap &values, int) {
        replaced = replace;
        hints = values;
        ++count;
        return nextId;
    }
    void CloseNotification(uint id) { closed = id; }
  signals:
    void ActionInvoked(uint id, const QString &key);
};

class FilesTest : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> m_directory;
    QString root() const { return m_directory->path(); }
  private slots:
    void init() {
        m_directory = std::make_unique<QTemporaryDir>();
        QVERIFY(m_directory->isValid());
        QVERIFY(QDir(root()).mkdir("alpha"));
        QVERIFY(QDir(root()).mkdir("beta"));
        QVERIFY(writeFile(root() + "/file2.txt", "two"));
        QVERIFY(writeFile(root() + "/file10.txt", "ten"));
        QVERIFY(writeFile(root() + "/.hidden", "hidden"));
        qApp->setProperty("owodeFilePaths", QStringList{root()});
        qApp->setProperty("owodeLocale", "en");
    }
    void cleanup() { QGuiApplication::clipboard()->clear(); }
    void pathResolution() {
        using owode::FolderPage;
        const auto current = QUrl::fromLocalFile(root());
        QCOMPARE(FolderPage::resolve("alpha", current).toLocalFile(), root() + "/alpha");
        const auto special = root() + "/中文 # 100% :name";
        QCOMPARE(FolderPage::resolve(special).toLocalFile(), special);
        QCOMPARE(FolderPage::resolve(QUrl::fromLocalFile(special).toString(QUrl::FullyEncoded))
                     .toLocalFile(),
                 special);
        QCOMPARE(FolderPage::resolve("trash:/"), QUrl("trash:/"));
        for (const auto &input : {QString("smb://server/share"), QString("file://foreign-host/tmp"),
                                  QString("file:///tmp?query"), QString("file:///tmp#fragment"),
                                  QString("file:///tmp/%00tail"), QString()})
            QVERIFY(FolderPage::resolve(input).isEmpty());
    }
    void listingFilteringAndHistory() {
        owode::FolderPage page(QUrl::fromLocalFile(root()));
        QVERIFY(ready(page));
        QCOMPARE(page.count(), 4);
        QCOMPARE(rowFor(page, "alpha"), 0);
        QCOMPARE(rowFor(page, "file2.txt"), 2);
        QCOMPARE(rowFor(page, "file10.txt"), 3);
        QVERIFY(!page.canGoBack());
        page.select(rowFor(page, "alpha"));
        page.setViewPosition(120);
        QVERIFY(page.navigate("alpha"));
        QVERIFY(ready(page));
        QCOMPARE(page.count(), 0);
        page.back();
        QVERIFY(ready(page));
        QCOMPARE(page.selectedName(), QString("alpha"));
        QCOMPARE(page.viewPosition(), 120.0);
        QVERIFY(page.canGoForward());
        page.forward();
        QVERIFY(ready(page));
        page.back();
        QVERIFY(ready(page));
        QVERIFY(page.navigate("beta"));
        QVERIFY(ready(page));
        QVERIFY(!page.canGoForward());
        page.up();
        QVERIFY(ready(page));
        page.setQuery("FILE1");
        QCOMPARE(page.count(), 1);
        page.setQuery("");
        page.setShowHidden(true);
        QTRY_COMPARE(page.count(), 5);
    }
    void tabsAreIndependent() {
        owode::FilesController files;
        auto *first = files.currentFolder();
        QVERIFY(ready(*first));
        first->setQuery("file2");
        QVERIFY(files.newTab(root() + "/alpha"));
        QVERIFY(ready(*files.currentFolder()));
        QCOMPARE(files.tabs().size(), 2);
        QCOMPARE(files.currentFolder()->count(), 0);
        files.setCurrentIndex(0);
        QCOMPARE(files.currentFolder(), first);
        QCOMPARE(first->query(), QString("file2"));
        QVERIFY(files.closeTab(1));
        QCOMPARE(files.currentFolder(), first);
        QVERIFY(!files.closeTab(0));
    }
    void mkdirRenameAndErrors() {
        owode::FolderPage page(QUrl::fromLocalFile(root()));
        QVERIFY(ready(page));
        for (const auto &name :
             {QString(), QString("."), QString(".."), QString("../escape"), QString("a/b")})
            QVERIFY(!page.newFolder(name));
        QVERIFY(page.newFolder("新目录 % #"));
        QTRY_VERIFY(!page.busy());
        QVERIFY2(page.error().isEmpty(), qPrintable(page.error()));
        QVERIFY(QFileInfo(root() + "/新目录 % #").isDir());
        QVERIFY(page.newFolder("alpha"));
        QTRY_VERIFY(!page.busy());
        QVERIFY(!page.error().isEmpty());
        page.select(rowFor(page, "file2.txt"));
        QVERIFY(page.rename("renamed.txt"));
        QTRY_VERIFY(!page.busy());
        QCOMPARE(readFile(root() + "/renamed.txt"), QByteArray("two"));
        QTRY_VERIFY(rowFor(page, "renamed.txt") >= 0);
        page.select(rowFor(page, "renamed.txt"));
        QVERIFY(page.rename("file10.txt"));
        QTRY_VERIFY(!page.busy());
        QVERIFY(!page.error().isEmpty());
        QCOMPARE(readFile(root() + "/file10.txt"), QByteArray("ten"));
        QCOMPARE(readFile(root() + "/renamed.txt"), QByteArray("two"));
    }
    void copyMoveAndConflicts() {
        owode::FolderPage source(QUrl::fromLocalFile(root()));
        owode::FolderPage destination(QUrl::fromLocalFile(root() + "/alpha"));
        QVERIFY(ready(source));
        QVERIFY(ready(destination));
        source.select(rowFor(source, "file2.txt"));
        source.copy();
        QVERIFY(destination.paste());
        QTRY_VERIFY(!destination.busy());
        QVERIFY2(destination.error().isEmpty(), qPrintable(destination.error()));
        QCOMPARE(readFile(root() + "/alpha/file2.txt"), QByteArray("two"));
        QVERIFY(QFileInfo::exists(root() + "/file2.txt"));
        QVERIFY(destination.paste());
        QTRY_VERIFY(!destination.busy());
        QVERIFY2(destination.error().isEmpty(), qPrintable(destination.error()));
        const auto copies = QDir(root() + "/alpha").entryList(QDir::Files);
        QCOMPARE(copies.size(), 2);
        for (const auto &name : copies)
            QCOMPARE(readFile(root() + "/alpha/" + name), QByteArray("two"));
        source.select(rowFor(source, "file10.txt"));
        source.copy(true);
        QVERIFY(destination.paste());
        QTRY_VERIFY(!destination.busy());
        QVERIFY2(destination.error().isEmpty(), qPrintable(destination.error()));
        QVERIFY(!QFileInfo::exists(root() + "/file10.txt"));
        QCOMPARE(readFile(root() + "/alpha/file10.txt"), QByteArray("ten"));
        const auto *afterMove = QGuiApplication::clipboard()->mimeData();
        // KIO may retain the relocated URLs as a copy operation. The completed
        // cut must be consumed and must not refer to a now-missing source.
        QVERIFY(afterMove->data("application/x-kde-cutselection") != "1");
        QVERIFY(!afterMove->data("x-special/gnome-copied-files").startsWith("cut\n"));
        QVERIFY(!afterMove->urls().contains(QUrl::fromLocalFile(root() + "/file10.txt")));
    }
    void invalidFolderCannotReceivePaste() {
        owode::FolderPage source(QUrl::fromLocalFile(root()));
        QVERIFY(ready(source));
        source.select(rowFor(source, "file2.txt"));
        source.copy(true);
        owode::FolderPage invalid(QUrl::fromLocalFile(root() + "/missing"));
        QTRY_VERIFY(!invalid.loading());
        QVERIFY(!invalid.error().isEmpty());
        QVERIFY(!invalid.paste());
        QVERIFY(!invalid.newFolder("child"));
        QVERIFY(QFileInfo::exists(root() + "/file2.txt"));
        QVERIFY(QGuiApplication::clipboard()->mimeData()->hasUrls());
    }
    void directoryAndLinkTransfer() {
        QVERIFY(writeFile(root() + "/alpha/nested.txt", "nested"));
        QVERIFY(QFile::link(root() + "/file10.txt", root() + "/link.txt"));
        owode::FolderPage source(QUrl::fromLocalFile(root()));
        owode::FolderPage destination(QUrl::fromLocalFile(root() + "/beta"));
        QVERIFY(ready(source));
        QVERIFY(ready(destination));
        source.select(rowFor(source, "alpha"));
        source.copy();
        QVERIFY(destination.paste());
        QTRY_VERIFY(!destination.busy());
        QVERIFY2(destination.error().isEmpty(), qPrintable(destination.error()));
        QCOMPARE(readFile(root() + "/beta/alpha/nested.txt"), QByteArray("nested"));
        source.select(rowFor(source, "link.txt"));
        source.copy();
        QVERIFY(destination.paste());
        QTRY_VERIFY(!destination.busy());
        QVERIFY2(destination.error().isEmpty(), qPrintable(destination.error()));
        QVERIFY(QFileInfo(root() + "/beta/link.txt").isSymLink());
        source.select(rowFor(source, "file2.txt"));
        source.copy(true);
        QVERIFY(destination.paste());
        QGuiApplication::clipboard()->setText("New clipboard content");
        QTRY_VERIFY(!destination.busy());
        QCOMPARE(QGuiApplication::clipboard()->text(), QString("New clipboard content"));
    }
    void cancellationAndBusyTab() {
        owode::FilesController files;
        auto *page = files.currentFolder();
        QVERIFY(ready(*page));
        QVERIFY(files.newTab(root() + "/alpha"));
        QVERIFY(page->newFolder("cancel-me"));
        QVERIFY(files.busy());
        QVERIFY(!files.closeTab(0));
        QSignalSpy finished(page, &owode::FolderPage::operationFinished);
        page->cancel();
        QTRY_VERIFY(!page->busy());
        QCOMPARE(finished.size(), 1);
        QCOMPARE(finished.first().first().toBool(), false);
        QVERIFY(page->error().contains("canceled"));
        QVERIFY(files.closeTab(0));
    }
    void transferNotificationUsesJobProgressAndCancelsThroughDBus() {
        const auto name = QStringLiteral("files-notification-fixture");
        const auto service = QStringLiteral("org.freedesktop.Notifications");
        const auto path = QStringLiteral("/org/freedesktop/Notifications");
        auto bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, name);
        const auto disconnect = qScopeGuard([&] {
            bus.unregisterObject(path);
            bus.unregisterService(service);
            QDBusConnection::disconnectFromBus(name);
        });
        NotificationFixture notifications;
        QVERIFY(bus.registerObject(path, &notifications,
                                   QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals));
        QVERIFY(bus.registerService(service));
        TransferJobFixture job;
        job.setAutoDelete(false);
        QSignalSpy result(&job, &KJob::result);
        new owode::TransferNotification(&job, QStringLiteral("Copying files"), QStringLiteral("Cancel"));
        QTRY_COMPARE(notifications.count, 1);
        QVERIFY(!notifications.hints.contains("value"));
        job.percent(24);
        QTRY_COMPARE(notifications.hints.value("value").toInt(), 24);
        QCOMPARE(notifications.replaced, 37u);
        emit notifications.ActionInvoked(37, QStringLiteral("cancel"));
        QTRY_COMPARE(result.count(), 1);
        QVERIFY(job.error());
        QTRY_COMPARE(notifications.closed, 37u);
    }
    void transferNotificationRecoversAfterServerReplacement() {
        const auto first = QStringLiteral("files-original-notifications");
        const auto second = QStringLiteral("files-replacement-notifications");
        const auto service = QStringLiteral("org.freedesktop.Notifications");
        const auto path = QStringLiteral("/org/freedesktop/Notifications");
        auto oldBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, first);
        auto newBus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, second);
        const auto disconnect = qScopeGuard([&] {
            newBus.unregisterService(service);
            QDBusConnection::disconnectFromBus(first);
            QDBusConnection::disconnectFromBus(second);
        });
        NotificationFixture oldServer, newServer;
        newServer.nextId = 18;
        const auto exports = QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals;
        QVERIFY(oldBus.registerObject(path, &oldServer, exports));
        QVERIFY(newBus.registerObject(path, &newServer, exports));
        QVERIFY(oldBus.registerService(service));
        TransferJobFixture job;
        job.setAutoDelete(false);
        QSignalSpy result(&job, &KJob::result);
        new owode::TransferNotification(&job, QStringLiteral("Moving files"), QStringLiteral("Cancel"));
        job.percent(41);
        QTRY_COMPARE(oldServer.count, 1);
        QVERIFY(oldBus.unregisterService(service));
        job.percent(57);
        QVERIFY(newBus.registerService(service));
        QTRY_COMPARE(newServer.count, 1);
        QCOMPARE(newServer.replaced, 0u);
        QCOMPARE(newServer.hints.value("value").toInt(), 57);
        QVERIFY(newServer.hints.value("x-owode-close-on-sender-exit").toBool());
        QVERIFY(newServer.hints.value("x-owode-restore-task").toBool());
        QTRY_COMPARE(oldServer.closed, 37u);
        emit oldServer.ActionInvoked(18, QStringLiteral("cancel"));
        job.percent(68);
        QTRY_COMPARE(newServer.hints.value("value").toInt(), 68);
        QCOMPARE(newServer.replaced, 18u);
        QCOMPARE(result.count(), 0);
        emit newServer.ActionInvoked(18, QStringLiteral("cancel"));
        QTRY_COMPARE(result.count(), 1);
        QTRY_COMPARE(newServer.closed, 18u);
    }
    void trashAndRestore() {
        owode::FolderPage source(QUrl::fromLocalFile(root()));
        QVERIFY(ready(source));
        source.select(rowFor(source, "file2.txt"));
        QVERIFY(source.trashSelection());
        QTRY_VERIFY(!source.busy());
        QVERIFY2(source.error().isEmpty(), qPrintable(source.error()));
        QVERIFY(!QFileInfo::exists(root() + "/file2.txt"));
        owode::FolderPage trash(QUrl("trash:/"));
        QVERIFY2(ready(trash), qPrintable(trash.error()));
        QTRY_VERIFY(rowFor(trash, "file2.txt") >= 0);
        trash.select(rowFor(trash, "file2.txt"));
        QVERIFY(trash.restoreSelection());
        QTRY_VERIFY(!trash.busy());
        QVERIFY2(trash.error().isEmpty(), qPrintable(trash.error()));
        QCOMPARE(readFile(root() + "/file2.txt"), QByteArray("two"));
    }
    void restoreConflictPreservesExistingFile() {
        owode::FolderPage source(QUrl::fromLocalFile(root()));
        QVERIFY(ready(source));
        source.select(rowFor(source, "file2.txt"));
        QVERIFY(source.trashSelection());
        QTRY_VERIFY(!source.busy());
        QVERIFY2(source.error().isEmpty(), qPrintable(source.error()));
        QVERIFY(writeFile(root() + "/file2.txt", "replacement"));
        owode::FolderPage trash(QUrl("trash:/"));
        QVERIFY(ready(trash));
        QTRY_VERIFY(rowFor(trash, "file2.txt") >= 0);
        trash.select(rowFor(trash, "file2.txt"));
        QVERIFY(trash.restoreSelection());
        QTRY_VERIFY(!trash.busy());
        QVERIFY(!trash.error().isEmpty());
        QCOMPARE(readFile(root() + "/file2.txt"), QByteArray("replacement"));
    }
    void windowModeFollowsOwnProcessAcrossAtomicUpdates() {
        QTemporaryDir config;
        owode::AppAppearance appearance(nullptr, config.path());
        const auto publish = [&](qint64 pid, bool floating, int version = 1) {
            QSaveFile file(config.filePath("window-state.json"));
            if (!file.open(QIODevice::WriteOnly))
                return false;
            const auto bytes =
                QJsonDocument(
                    QJsonObject{{"version", version},
                                {"windows", QJsonArray{QJsonObject{{"pid", pid},
                                                                   {"floating", floating},
                                                                   {"layout", floating ? 0 : 1}}}}})
                    .toJson();
            return file.write(bytes) == bytes.size() && file.commit();
        };
        QVERIFY(appearance.floating());
        QVERIFY(publish(QCoreApplication::applicationPid() + 1, false));
        QTest::qWait(100);
        QVERIFY(appearance.floating());
        QVERIFY(publish(QCoreApplication::applicationPid(), false));
        QTRY_VERIFY(!appearance.floating());
        QVERIFY(publish(QCoreApplication::applicationPid(), true));
        QTRY_VERIFY(appearance.floating());
        QVERIFY(publish(QCoreApplication::applicationPid(), false));
        QTRY_VERIFY(!appearance.floating());
        QVERIFY(QFile::remove(config.filePath("window-state.json")));
        QTRY_VERIFY(appearance.floating());
        QVERIFY(publish(QCoreApplication::applicationPid(), false, 99));
        QTest::qWait(100);
        QVERIFY(appearance.floating());
    }
    void appearanceFollowsAtomicWrites() {
        qApp->setProperty("owodeLocale", QVariant());
        QTemporaryDir config;
        QVERIFY(config.isValid());
        owode::AppAppearance appearance(nullptr, config.path());
        QSaveFile file(config.filePath("shell.conf"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[appearance]\nwallpaper=quiet\n[language]\nlocale=zh_CN\n");
        QVERIFY(file.commit());
        QTRY_COMPARE(appearance.wallpaper(), QString("quiet"));
        QTRY_VERIFY(appearance.chinese());
        QSettings lock(config.filePath("lockscreen.conf"), QSettings::IniFormat);
        lock.setValue("Appearance/darkMode", true);
        lock.sync();
        QTRY_VERIFY(appearance.dark());
        qApp->setProperty("owodeDark", false);
        QSaveFile overrideCheck(config.filePath("lockscreen.conf"));
        QVERIFY(overrideCheck.open(QIODevice::WriteOnly));
        overrideCheck.write("[Appearance]\ndarkMode=true\n; atomic replacement\n");
        QVERIFY(overrideCheck.commit());
        QTRY_VERIFY(!appearance.dark());
        qApp->setProperty("owodeDark", QVariant());
        QSaveFile replacement(config.filePath("shell.conf"));
        QVERIFY(replacement.open(QIODevice::WriteOnly));
        replacement.write("[appearance]\nwallpaper=abstract\n[language]\nlocale=en\n");
        QVERIFY(replacement.commit());
        QTRY_COMPARE(appearance.wallpaper(), QString("abstract"));
        QTRY_VERIFY(!appearance.chinese());
        QTRY_VERIFY(appearance.dark());
    }
    void newTextFileAndSelectionProperties() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        owode::FolderPage page(QUrl::fromLocalFile(dir.path()));
        QTRY_VERIFY(!page.loading());
        QVERIFY(page.newTextFile(QStringLiteral("notes.txt")));
        QVERIFY(QFileInfo::exists(dir.filePath("notes.txt")));
        // Reject overwriting an existing file and invalid names
        QVERIFY(!page.newTextFile(QStringLiteral("notes.txt")));
        QVERIFY(!page.newTextFile(QStringLiteral("bad/name.txt")));
        const auto folderProps = page.selectionProperties();
        QVERIFY(folderProps.value("valid").toBool());
        QVERIFY(folderProps.value("isDir").toBool());
        QCOMPARE(folderProps.value("itemCount").toInt(), 1);
    }
};

int main(int argc, char **argv) {
    QTemporaryDir state;
    if (!state.isValid())
        return 1;
    qputenv("XDG_DATA_HOME", state.filePath("data").toUtf8());
    qputenv("XDG_CONFIG_HOME", state.filePath("config").toUtf8());
    QApplication app(argc, argv);
    FilesTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "test_files.moc"
