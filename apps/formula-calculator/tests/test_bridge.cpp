// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalcBridge.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>
class BridgeTest : public QObject {
    Q_OBJECT
  private slots:
    void initTestCase() { qApp->setProperty("calcNoBackend", true); }
    void arithmetic_data() {
        QTest::addColumn<QString>("expression");
        QTest::addColumn<QString>("answer");
        QTest::newRow("precedence") << "2+3*4" << "14";
        QTest::newRow("decimal") << "0.1+0.2" << "0.3";
        QTest::newRow("negative") << "-(2+3)*4" << "-20";
        QTest::newRow("percent") << "200*10%" << "20";
        QTest::newRow("unicode") << "8÷2×3−1" << "11";
        QTest::newRow("scientific-result-reuse") << "1e+3/2" << "500";
    }
    void arithmetic() {
        QFETCH(QString, expression);
        QFETCH(QString, answer);
        CalcBridge bridge;
        QCOMPARE(bridge.evalBasicExpression(expression), answer);
    }
    void errorsAndRecovery() {
        CalcBridge bridge;
        for (const auto &input : {QString("1/0"), QString("2+"), QString("(2"),
                                  QString("Math.random()"), QString("1;2"), QString(257, '1')}) {
            QVERIFY(bridge.evalBasicExpression(input).isEmpty());
            QVERIFY(!bridge.basicError().isEmpty());
        }
        QCOMPARE(bridge.evalBasicExpression("6*7"), QString("42"));
        QVERIFY(bridge.basicError().isEmpty());
    }
    void actualPythonTransportAndLifetime() {
        const auto python = qEnvironmentVariable("OWODE_TEST_PYTHON");
        if (python.isEmpty())
            QSKIP("Set OWODE_TEST_PYTHON for real backend integration");
        QTcpServer reservation;
        QVERIFY(reservation.listen(QHostAddress::LocalHost, 0));
        const int port = reservation.serverPort();
        reservation.close();
        qApp->setProperty("calcNoBackend", false);
        qApp->setProperty("calcNoOcr", true);
        qApp->setProperty("calcPython", python);
        qApp->setProperty("calcPort", port);
        {
            CalcBridge bridge;
            QTRY_VERIFY_WITH_TIMEOUT(bridge.evaluationReady(), 20000);
            QSignalSpy finished(&bridge, &CalcBridge::calculationFinished);
            bridge.evaluateLatex("2+2");
            bridge.evaluateLatex("7+8");
            QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 20000);
            QCOMPARE(finished.first().at(0).toBool(), true);
            QCOMPARE(finished.first().at(2).toString(), QString("15"));
            finished.clear();
            bridge.evaluateLatex("10+10");
            bridge.invalidatePending();
            QTRY_VERIFY_WITH_TIMEOUT(!bridge.busy(), 20000);
            QCOMPARE(finished.size(), 0);
        }
        QTcpSocket socket;
        socket.connectToHost(QHostAddress::LocalHost, port);
        QVERIFY(!socket.waitForConnected(500));
        qApp->setProperty("calcNoBackend", true);
    }
};
QTEST_MAIN(BridgeTest)
#include "test_bridge.moc"
