// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalculatorController.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtQml/QQmlExtensionPlugin>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(OwoCalculatorPlugin)

namespace {
// Repeater delegates are visual children of the layout, while their QObject
// ownership can remain with the delegate model. Walk the actual input tree.
QQuickItem *findVisualItem(QQuickItem *root, const QString &name) {
    if (root->objectName() == name)
        return root;
    for (auto *child : root->childItems()) {
        if (auto *found = findVisualItem(child, name))
            return found;
    }
    return nullptr;
}
} // namespace

class CalculatorUiTest : public QObject {
    Q_OBJECT
  private slots:
    void keyboardAndButtons() {
        QQmlApplicationEngine engine;
        engine.loadFromModule("OwoDE.Calculator", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto *expression = window->findChild<QQuickItem *>("calculatorExpression");
        QVERIFY(expression);
        expression->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(window, Qt::Key_2);
        QTest::keyClick(window, Qt::Key_Plus);
        QTest::keyClick(window, Qt::Key_3);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(expression->property("text").toString(), QString("5"));
        for (const auto &key :
             {QString("C"), QString("9"), QString("×"), QString("8"), QString("=")}) {
            auto *button = findVisualItem(window->contentItem(), "calculatorKey-" + key);
            QVERIFY2(button, qPrintable("Missing keypad button: " + key));
            QTest::mouseClick(
                window, Qt::LeftButton, Qt::NoModifier,
                button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint());
        }
        QTRY_COMPARE(expression->property("text").toString(), QString("72"));
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_COMPARE(QGuiApplication::clipboard()->text(), QString("72"));
        expression->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTRY_COMPARE(expression->property("selectedText").toString(), QString("72"));
        auto *one = findVisualItem(window->contentItem(), "calculatorKey-1");
        QVERIFY(one);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                          one->mapToScene(QPointF(one->width() / 2, one->height() / 2)).toPoint());
        QTRY_COMPARE(expression->property("text").toString(), QString("1"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(expression->property("text").toString().isEmpty());

        auto *header = findVisualItem(window->contentItem(), "appTitleBar");
        QVERIFY(header && header->isVisible());
        auto *maximize = findVisualItem(window->contentItem(), "window-maximize");
        auto *minimize = findVisualItem(window->contentItem(), "window-minimize");
        auto *close = findVisualItem(window->contentItem(), "window-close");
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
    }
    void programmerAndBaseChanges() {
        QQmlApplicationEngine engine;
        engine.loadFromModule("OwoDE.Calculator", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto *calculator = engine.singletonInstance<owode::CalculatorController *>(
            "OwoDE.Calculator", "Calculator");
        QVERIFY(calculator);
        calculator->setProgrammer(true);
        auto *expression = window->findChild<QQuickItem *>("calculatorExpression");
        QVERIFY(expression);
        auto click = [&](const QString &name) {
            auto *button = findVisualItem(window->contentItem(), name);
            if (!button || !button->isEnabled())
                return false;
            QTest::mouseClick(
                window, Qt::LeftButton, Qt::NoModifier,
                button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint());
            return true;
        };
        // Wait for the enlarged window and the replacement keypad to lay out.
        QTRY_VERIFY(findVisualItem(window->contentItem(), "calculatorKey-F"));
        QTest::qWait(100);
        QVERIFY(click("calculatorBase-16"));
        QTRY_COMPARE(calculator->base(), 16);
        for (const auto &key : {"F", "F", "+", "C", "="})
            QVERIFY(click(QString("calculatorKey-") + key));
        QTRY_COMPARE(expression->property("text").toString(), QString("10B"));
        QVERIFY(click("calculatorBase-10"));
        QTRY_COMPARE(expression->property("text").toString(), QString("267"));
        auto *hexDigit = findVisualItem(window->contentItem(), "calculatorKey-C");
        QVERIFY(hexDigit && !hexDigit->isEnabled());
        // Invalid conversions keep the original expression and base.
        expression->setProperty("text", "2+");
        QVERIFY(click("calculatorBase-2"));
        QTRY_VERIFY(!calculator->error().isEmpty());
        QCOMPARE(calculator->base(), 10);
        QCOMPARE(expression->property("text").toString(), QString("2+"));
        QVERIFY(click("calculatorKey-AC"));
        QTRY_VERIFY(expression->property("text").toString().isEmpty());
        QVERIFY(click("calculatorBase-2"));
        QTRY_COMPARE(calculator->base(), 2);
        auto *invalidDigit = findVisualItem(window->contentItem(), "calculatorKey-2");
        QVERIFY(invalidDigit && !invalidDigit->isEnabled());
        expression->forceActiveFocus();
        for (const auto key : {Qt::Key_1, Qt::Key_0, Qt::Key_1, Qt::Key_0, Qt::Key_Plus, Qt::Key_1})
            QTest::keyClick(window, key);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(expression->property("text").toString(), QString("1011"));
        auto *decimal = findVisualItem(window->contentItem(), "calculatorConversion-DEC");
        QVERIFY(decimal);
        QCOMPARE(decimal->property("text").toString(), QString("11"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(decimal->property("text").toString().isEmpty());
    }
};
QTEST_MAIN(CalculatorUiTest)
#include "test_calculator_ui.moc"
