// SPDX-License-Identifier: GPL-3.0-or-later
#include "FilesController.h"
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtQml/QQmlExtensionPlugin>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(OwoFilesPlugin)

namespace {
QQuickItem *findVisual(QQuickItem *item, const QString &name) {
    if (item->objectName() == name)
        return item;
    for (auto *child : item->childItems())
        if (auto *found = findVisual(child, name))
            return found;
    return nullptr;
}
void click(QQuickWindow *window, QQuickItem *item) {
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                      item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
}
} // namespace

class FilesUiTest : public QObject {
    Q_OBJECT
  private slots:
    void navigationFilterAndNewFolder() {
        QTemporaryDir fixture;
        QVERIFY(fixture.isValid());
        QVERIFY(QDir(fixture.path()).mkdir("child"));
        QFile file(fixture.filePath("hello.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        qApp->setProperty("owodeFilePaths", QStringList{fixture.path()});
        qApp->setProperty("owodeLocale", "en");
        QQmlApplicationEngine engine;
        // A simple image provider avoids depending on an installed icon theme.
        class Icons : public QQuickImageProvider {
          public:
            Icons() : QQuickImageProvider(Image) {}
            QImage requestImage(const QString &, QSize *size, const QSize &) override {
                QImage image(32, 32, QImage::Format_RGB32);
                image.fill(Qt::blue);
                if (size)
                    *size = image.size();
                return image;
            }
        };
        engine.addImageProvider("fileicons", new Icons);
        QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.loadFromModule("OwoDE.Files", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto *files = engine.singletonInstance<owode::FilesController *>("OwoDE.Files", "Files");
        QVERIFY(files);
        QTRY_VERIFY(!files->currentFolder()->loading());
        QTRY_COMPARE(files->currentFolder()->count(), 2);
        QTRY_VERIFY(findVisual(window->contentItem(), "fileRow-child"));
        auto *list = findVisual(window->contentItem(), "filesList");
        QVERIFY(list);
        list->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(files->currentFolder()->location(), fixture.filePath("child"));
        auto *parentCrumb = findVisual(window->contentItem(), "filesCrumb-" + fixture.path());
        QTRY_VERIFY(parentCrumb && parentCrumb->isVisible());
        click(window, parentCrumb);
        QTRY_COMPARE(files->currentFolder()->location(), fixture.path());
        QTRY_COMPARE(files->currentFolder()->count(), 2);
        auto *filter = findVisual(window->contentItem(), "filesFilter");
        QVERIFY(filter);
        filter->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_H);
        QTRY_COMPARE(files->currentFolder()->count(), 2); // child and hello both contain h
        QTest::keyClick(window, Qt::Key_E);
        QTRY_COMPARE(files->currentFolder()->count(), 1);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_COMPARE(files->currentFolder()->count(), 2);
        auto *newFolder = findVisual(window->contentItem(), "filesNewFolder");
        QVERIFY(newFolder);
        click(window, newFolder);
        auto *name = findVisual(window->contentItem(), "filesNameInput");
        QTRY_VERIFY(name && name->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_N);
        QTest::keyClick(window, Qt::Key_E);
        QTest::keyClick(window, Qt::Key_W);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(QFileInfo(fixture.filePath("new")).isDir());
        list->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_T, Qt::ControlModifier);
        QTRY_COMPARE(files->tabs().size(), 2);
        QCOMPARE(files->currentIndex(), 1);
        QTest::keyClick(window, Qt::Key_Tab, Qt::ControlModifier);
        QTRY_COMPARE(files->currentIndex(), 0);
        QTest::keyClick(window, Qt::Key_Tab, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_COMPARE(files->currentIndex(), 1);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_COMPARE(QGuiApplication::clipboard()->text(), fixture.path());
        QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier);
        QTRY_COMPARE(files->tabs().size(), 1);
        window->resize(640, 480);
        QTest::qWait(100);
        QVERIFY(!window->grabWindow().isNull());

        auto *header = findVisual(window->contentItem(), "appTitleBar");
        QVERIFY(header && header->isVisible());
        auto *maximize = findVisual(window->contentItem(), "window-maximize");
        auto *minimize = findVisual(window->contentItem(), "window-minimize");
        auto *close = findVisual(window->contentItem(), "window-close");
        QVERIFY(maximize && minimize && close);
        const auto press = [&](QQuickItem *item) {
            QTest::mouseClick(
                window, Qt::LeftButton, Qt::NoModifier,
                item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
        };
        press(maximize);
        QTRY_COMPARE(window->visibility(), QWindow::Maximized);
        press(maximize);
        QTRY_COMPARE(window->visibility(), QWindow::Windowed);
        window->setProperty("floating", false);
        QTRY_VERIFY(!header->isVisible());
        QCOMPARE(header->height(), 0.0);
        window->setProperty("floating", true);
        QTRY_VERIFY(header->isVisible());
        press(minimize);
        QTRY_COMPARE(window->visibility(), QWindow::Minimized);
        window->showNormal();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        press(close);
        QTRY_VERIFY(!window->isVisible());
        QCOMPARE(warnings.size(), 0);
    }
};
QTEST_MAIN(FilesUiTest)
#include "test_files_ui.moc"
