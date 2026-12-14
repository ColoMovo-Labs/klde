// SPDX-License-Identifier: GPL-3.0-or-later
#include "Utilities.h"
#include <QFile>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtQml/QQmlExtensionPlugin>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(OwoUtilitiesPlugin)

class UtilitiesTest final : public QObject {
    Q_OBJECT
  private slots:
    void readsUtf8AndProtectsExternalEdits() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("测试.txt");
        const auto rewrite = [&](const QByteArray &bytes) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
        };
        QVERIFY(rewrite(QStringLiteral("\uFEFF早上好\r\n第二行\r\n").toUtf8()));
        owode::Utilities utility;
        const auto url = QUrl::fromLocalFile(path);
        QVERIFY(utility.openDocument(url));
        QCOMPARE(utility.loadedText(), QStringLiteral("早上好\n第二行\n"));
        QCOMPARE(utility.lineEnding(), QStringLiteral("CRLF"));
        auto text = utility.loadedText() + QStringLiteral("更新\n");
        QVERIFY(utility.saveDocument(url, text));
        {
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), QStringLiteral("\uFEFF早上好\r\n第二行\r\n更新\r\n").toUtf8());
        }
        QVERIFY(rewrite("changed externally"));
        QVERIFY(!utility.saveDocument(url, text));
        QVERIFY(utility.saveDocument(QUrl::fromLocalFile(dir.filePath("另存.txt")), text));
        QVERIFY(!utility.openDocument(QUrl("https://example.invalid/test.txt")));
        QVERIFY(rewrite(QByteArray("\xc3", 1)));
        QVERIFY(!utility.openDocument(url));
    }

    void listsSiblingImagesInNaturalOrder() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QImage frame(16, 16, QImage::Format_ARGB32);
        frame.fill(Qt::cyan);
        for (const auto &name : {"img10.png", "img2.png", "img1.webp"})
            QVERIFY(frame.save(dir.filePath(name)));
        QFile note(dir.filePath("readme.txt"));
        QVERIFY(note.open(QIODevice::WriteOnly));
        note.write("ignore");
        note.close();
        owode::Utilities utility;
        const auto list = utility.siblingImages(QUrl::fromLocalFile(dir.filePath("img2.png")));
        QCOMPARE(list.size(), 3);
        QCOMPARE(utility.fileName(list[0]), QStringLiteral("img1.webp"));
        QCOMPARE(utility.fileName(list[1]), QStringLiteral("img2.png"));
        QCOMPARE(utility.fileName(list[2]), QStringLiteral("img10.png"));
    }

    void loadsTheThreeInstalledWindowTypes() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto image = dir.filePath("preview.png");
        QImage frame(80, 60, QImage::Format_ARGB32);
        frame.fill(Qt::blue);
        QVERIFY(frame.save(image));
        for (const auto &type : {"Editor", "Viewer", "MetroList"}) {
            QQmlApplicationEngine engine;
            QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
            if (QByteArray(type) == "Viewer")
                engine.setInitialProperties({{"initialFile", QUrl::fromLocalFile(image)}});
            engine.loadFromModule("OwoDE.Utilities", QString::fromLatin1(type));
            QCOMPARE(engine.rootObjects().size(), 1);
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            QVERIFY(window);
            QVERIFY(QTest::qWaitForWindowExposed(window));
            if (QByteArray(type) == "Viewer")
                QTRY_VERIFY(window->property("loaded").toBool());
            QCOMPARE(warnings.count(), 0);
        }
    }
};

QTEST_MAIN(UtilitiesTest)
#include "test_utilities.moc"
