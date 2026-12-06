// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalcBridge.h"
#include <QClipboard>
#include <QDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTcpServer>
#include <QtTest>
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
Q_DECLARE_METATYPE(QQmlError)
#endif
namespace {
QQuickItem *find(QQuickItem *root, const QString &name) {
    if (root->objectName() == name)
        return root;
    for (auto *child : root->childItems())
        if (auto *result = find(child, name))
            return result;
    return nullptr;
}
} // namespace
class UiTest : public QObject {
    Q_OBJECT
  private slots:
    void initTestCase() {
        qRegisterMetaType<QList<QQmlError>>();
        qmlRegisterSingletonType(QUrl("qrc:/qml/Theme.qml"), "Owo.Formula", 1, 0, "Theme");
    }
    void keyboardDrawingAndUndo() {
        qApp->setProperty("calcNoBackend", true);
        qApp->setProperty("calcLocale", "zh_CN");
        CalcBridge bridge;
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("CalcBridge", &bridge);
        engine.rootContext()->setContextProperty("initialHandwriting", false);
        QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.load(QUrl("qrc:/qml/Main.qml"));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto *field = find(window->contentItem(), "basicExpression");
        QVERIFY(field);
        field->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_2);
        QTest::keyClick(window, Qt::Key_Plus);
        QTest::keyClick(window, Qt::Key_3);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(field->property("text").toString(), QString("5"));
        QTest::keyClick(window, Qt::Key_3);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(field->property("text").toString(), QString("3"));
        auto *segment = find(window->contentItem(), "mode-1");
        QVERIFY(segment);
        auto click = [&](QQuickItem *item) {
            QTest::mouseClick(
                window, Qt::LeftButton, Qt::NoModifier,
                item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
        };
        click(segment);
        QTest::qWait(250);
        auto *pad = find(window->contentItem(), "handwritingPad");
        QVERIFY(pad);
        auto origin = pad->mapToScene(QPointF(30, 70)).toPoint();
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, origin);
        QTest::mouseMove(window, origin + QPoint(40, 15));
        QTest::mouseMove(window, origin + QPoint(65, 5));
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, origin + QPoint(65, 5));
        QTRY_COMPARE(pad->property("strokeCount").toInt(), 1);
        auto *undo = find(window->contentItem(), "undoStroke");
        QVERIFY(undo);
        click(undo);
        QTRY_COMPARE(pad->property("strokeCount").toInt(), 0);
        QCOMPARE(warnings.count(), 0);
    }
    void liveHandwritingAndCorrection() {
        if (qEnvironmentVariableIsEmpty("OWODE_TEST_PYTHON"))
            QSKIP("Set OWODE_TEST_PYTHON for real OCR integration");
        QTcpServer reservation;
        QVERIFY(reservation.listen(QHostAddress::LocalHost, 0));
        const int port = reservation.serverPort();
        reservation.close();
        qApp->setProperty("calcNoBackend", false);
        qApp->setProperty("calcNoOcr", false);
        qApp->setProperty("calcPython", qEnvironmentVariable("OWODE_TEST_PYTHON"));
        qApp->setProperty("calcModels", qEnvironmentVariable("OWODE_TEST_MODELS",
                                                             QStringLiteral(OWODE_CALC_SOURCE_DIR
                                                                            "/backend/models")));
        qApp->setProperty("calcPort", port);
        CalcBridge bridge;
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("CalcBridge", &bridge);
        engine.rootContext()->setContextProperty("initialHandwriting", true);
        QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.load(QUrl("qrc:/qml/Main.qml"));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QTRY_VERIFY_WITH_TIMEOUT(bridge.serverReady(), 60000);
        auto *pad = find(window->contentItem(), "handwritingPad");
        QVERIFY(pad);
        const QList<QList<QPointF>> strokes = {{{45, 85}, {65, 65}, {65, 140}},
                                               {{105, 102}, {160, 102}},
                                               {{132, 75}, {132, 130}},
                                               {{205, 85}, {225, 65}, {225, 140}}};
        QSignalSpy finished(&bridge, &CalcBridge::calculationFinished);
        for (const auto &stroke : strokes) {
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier,
                              pad->mapToScene(stroke.first()).toPoint());
            for (int i = 1; i < stroke.size(); ++i)
                QTest::mouseMove(window, pad->mapToScene(stroke[i]).toPoint(), 10);
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier,
                                pad->mapToScene(stroke.last()).toPoint());
        }
        QTRY_COMPARE(pad->property("strokeCount").toInt(), 4);
        QTRY_VERIFY_WITH_TIMEOUT(finished.size() > 0, 25000);
        auto *formula = find(window->contentItem(), "latexInput");
        QVERIFY(formula);
        QVERIFY2(!formula->property("text").toString().isEmpty(),
                 qPrintable(finished.last().last().toString()));
        qInfo() << "Actual handwriting OCR:" << formula->property("text").toString()
                << bridge.lastOcrMs() << "ms";
        QCOMPARE(pad->property("strokeCount").toInt(), 4);
        formula->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_1);
        QTest::keyClick(window, Qt::Key_Plus);
        QTest::keyClick(window, Qt::Key_1);
        auto *answer = find(window->contentItem(), "formulaResult");
        QVERIFY(answer);
        QTRY_COMPARE_WITH_TIMEOUT(answer->property("text").toString(), QString("2"), 20000);
        auto *copy = find(window->contentItem(), "copyFormula");
        QVERIFY(copy);
        QTest::mouseClick(
            window, Qt::LeftButton, Qt::NoModifier,
            copy->mapToScene(QPointF(copy->width() / 2, copy->height() / 2)).toPoint());
        QCOMPARE(QGuiApplication::clipboard()->text(), QString("2"));
        const auto captures = qEnvironmentVariable("OWODE_TEST_CAPTURE_DIR");
        if (!captures.isEmpty()) {
            QDir().mkpath(captures);
            QVERIFY(window->grabWindow().save(
                captures + QString("/handwriting-qt%1.png").arg(QT_VERSION_MAJOR)));
        }
        QCOMPARE(warnings.size(), 0);
    }
};
QTEST_MAIN(UiTest)
#include "test_ui.moc"
