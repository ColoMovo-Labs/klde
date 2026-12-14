// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalculatorController.h"
#include <QtTest>

class CalculatorTest : public QObject {
    Q_OBJECT
  private slots:
    void arithmetic_data() {
        QTest::addColumn<QString>("expression");
        QTest::addColumn<QString>("expected");
        QTest::newRow("precedence") << "2+3*4" << "14";
        QTest::newRow("parentheses") << "(2+3)*4" << "20";
        QTest::newRow("decimal") << "0.1+0.2" << "0.3";
        QTest::newRow("unicode") << "8÷2×3−1" << "11";
        QTest::newRow("negative") << "-5+2" << "-3";
        QTest::newRow("above-double-precision") << "9007199254740993+2" << "9007199254740995";
    }
    void arithmetic() {
        QFETCH(QString, expression);
        QFETCH(QString, expected);
        owode::CalculatorController calculator;
        QVERIFY(calculator.evaluate(expression));
        QCOMPARE(calculator.result(), expected);
        QVERIFY(calculator.error().isEmpty());
    }
    void invalidAndRecovery() {
        owode::CalculatorController calculator;
        for (const auto &input : {QString(), QString("1/0"), QString("2+"), QString("999!"),
                                  QString("2^999999"), QString(257, '9')}) {
            QVERIFY(!calculator.evaluate(input));
            QVERIFY(!calculator.error().isEmpty());
            QVERIFY(calculator.result().isEmpty());
        }
        QVERIFY(calculator.evaluate("6*7"));
        QCOMPARE(calculator.result(), QString("42"));
        QVERIFY(calculator.error().isEmpty());
    }
    void programmer_data() {
        QTest::addColumn<QString>("expression");
        QTest::addColumn<int>("base");
        QTest::addColumn<QString>("expected");
        QTest::newRow("hex") << "FF+1" << 16 << "100";
        QTest::newRow("binary") << "1010+1" << 2 << "1011";
        QTest::newRow("mixed-prefixes") << "0b1010+0o7+0xF" << 10 << "32";
        QTest::newRow("precedence") << "1|2^3&4" << 10 << "3";
        QTest::newRow("logical-right") << "0xFFFFFFFFFFFFFFFF >> 63" << 10 << "1";
        QTest::newRow("high-bit") << "1<<63" << 10 << "9223372036854775808";
        QTest::newRow("wrap") << "18446744073709551615+1" << 10 << "0";
        QTest::newRow("negative") << "-1" << 16 << "FFFFFFFFFFFFFFFF";
        QTest::newRow("unicode") << "8÷2×3−1" << 10 << "11";
    }
    void programmer() {
        QFETCH(QString, expression);
        QFETCH(int, base);
        QFETCH(QString, expected);
        owode::CalculatorController calculator;
        calculator.setProgrammer(true);
        calculator.setBase(base);
        QVERIFY(calculator.evaluate(expression));
        QCOMPARE(calculator.result(), expected);
    }
    void programmerErrorsAndConversion() {
        owode::CalculatorController calculator;
        calculator.setProgrammer(true);
        for (const auto &input : {QString(), QString("1/0"), QString("1%0"), QString("1<<64"),
                                  QString("18446744073709551616"), QString(513, '1'),
                                  QString(80, '~') + "0", QString("2+"), QString("1.5")}) {
            QVERIFY2(!calculator.evaluate(input), qPrintable(input));
            QVERIFY(!calculator.error().isEmpty());
            QCOMPARE(calculator.conversions(), QStringList({"", "", "", ""}));
        }
        calculator.setBase(8);
        QVERIFY(!calculator.evaluate("8"));
        calculator.setBase(16);
        QVERIFY(calculator.evaluate("FFFFFFFFFFFFFFFF"));
        QCOMPARE(calculator.conversions(),
                 QStringList({"FFFFFFFFFFFFFFFF", "18446744073709551615", "1777777777777777777777",
                              QString(64, '1')}));
        calculator.setBase(10);
        QCOMPARE(calculator.result(), QString("18446744073709551615"));
        calculator.setBase(3);
        QCOMPARE(calculator.base(), 10);
        calculator.clear();
        QCOMPARE(calculator.conversions(), QStringList({"", "", "", ""}));
        calculator.setProgrammer(false);
        QVERIFY(calculator.evaluate("0.1+0.2"));
        QCOMPARE(calculator.result(), QString("0.3"));
    }
    void livePreviewAndSessionHistory() {
        owode::CalculatorController calculator;
        QCOMPARE(calculator.preview("2+3*4"), QString("14"));
        QVERIFY(calculator.result().isEmpty());
        QVERIFY(calculator.error().isEmpty());
        QVERIFY(calculator.preview("42").isEmpty());
        QVERIFY(calculator.preview("1/0").isEmpty());
        QVERIFY(calculator.evaluate("12*12"));
        QCOMPARE(calculator.history().size(), 1);
        calculator.setProgrammer(true);
        calculator.setBase(16);
        QCOMPARE(calculator.preview("FF+1"), QString("100"));
        QVERIFY(calculator.evaluate("FF+1"));
        QCOMPARE(calculator.history().size(), 2);
        calculator.clearHistory();
        QVERIFY(calculator.history().isEmpty());
    }
};
QTEST_GUILESS_MAIN(CalculatorTest)
#include "test_calculator.moc"
