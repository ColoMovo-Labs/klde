// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/common/DisplayScaleController.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

namespace {
QJsonObject readState() {
    QFile file(qEnvironmentVariable("OWODE_SCALE_FIXTURE"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}
bool writeState(const QJsonObject &state) {
    QFile file(qEnvironmentVariable("OWODE_SCALE_FIXTURE"));
    const auto data = QJsonDocument(state).toJson();
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}
int fixture(const QString &argument) {
    // Inherited overrides must not select read-only QScreen or break native
    // output-ID mapping through an in-process backend.
    if (argument != "-merge" && (qEnvironmentVariableIsSet("KSCREEN_BACKEND") ||
        qEnvironmentVariableIsSet("KSCREEN_BACKEND_INPROCESS") ||
        qEnvironmentVariable("QT_QPA_PLATFORM") != "wayland"))
        return 6;
    auto state = readState();
    if (argument == "-merge") {
        QFile input;
        input.open(stdin, QIODevice::ReadOnly);
        state.insert("xresources", QString::fromUtf8(input.readAll()));
        return writeState(state) ? 0 : 3;
    }
    if (argument == "-j") {
        QFile output;
        output.open(stdout, QIODevice::WriteOnly);
        output.write(state.value("malformed").toBool() ? QByteArray("truncated")
                                                       : QJsonDocument(state).toJson());
        return 0;
    }
    auto writes = state.value("writes").toArray();
    writes.append(argument);
    state.insert("writes", writes);
    const auto parts = argument.split('.');
    if (parts.size() < 4 || parts[0] != "output" || parts[2] != "scale")
        return 2;
    if (!state.value("reject").toBool()) {
        auto outputs = state.value("outputs").toArray();
        for (qsizetype i = 0; i < outputs.size(); ++i) {
            auto item = outputs.at(i).toObject();
            if (item.value("id").toInt() == parts[1].toInt()) {
                item.insert("scale", parts.mid(3).join('.').toDouble());
                outputs[i] = item;
            }
        }
        state.insert("outputs", outputs);
    }
    return writeState(state) ? 0 : 3;
}
} // namespace

class DisplayScaleTest : public QObject {
    Q_OBJECT
    QTemporaryDir m_directory;
    void reset() {
        qputenv("OWODE_SCALE_FIXTURE", m_directory.filePath("outputs.json").toUtf8());
        const QJsonArray outputs{QJsonObject{{"id", 1},
                                             {"name", "Virtual-1"},
                                             {"scale", 1.0},
                                             {"connected", true},
                                             {"enabled", true}},
                                 QJsonObject{{"id", 2},
                                             {"name", "Virtual-2"},
                                             {"scale", 2.0},
                                             {"connected", true},
                                             {"enabled", true}}};
        QVERIFY(writeState({{"outputs", outputs}}));
    }
  private slots:
    void init() { reset(); }
    void cleanupTestCase() { qunsetenv("OWODE_SCALE_FIXTURE"); }
    void previewNeverStartsOrChangesDisplays() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.refresh();
        QVERIFY(!controller.available());
        QVERIFY(!controller.apply("Virtual-1", 125));
        QVERIFY(readState().value("writes").toArray().isEmpty());
    }
    void readsActualScaleAndRejectsUnsafeRequests() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QCOMPARE(controller.scaleFor("Virtual-2"), 2.0);
        for (int percent : {0, 74, 101, 301, 10000})
            QVERIFY(!controller.apply("Virtual-1", percent));
        QVERIFY(!controller.apply("Virtual-1;touch /tmp/unwanted", 125));
        QVERIFY(readState().value("writes").toArray().isEmpty());
    }
    void appliesAndKeepsOnlyAfterReadback() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QVERIFY(controller.apply("Virtual-1", 125));
        QVERIFY(!controller.apply("Virtual-2", 150));
        QTRY_VERIFY(controller.pendingConfirmation() && !controller.busy());
        QCOMPARE(controller.scaleFor("Virtual-1"), 1.25);
        QCOMPARE(controller.scaleFor("Virtual-2"), 2.0);
        controller.keep();
        QVERIFY(!controller.pendingConfirmation());
        QCOMPARE(controller.secondsRemaining(), 0);
        QCOMPARE(readState().value("writes").toArray().at(0).toString(),
                 QStringLiteral("output.1.scale.1.25"));
    }
    void publishesXWaylandDpiAndRollbackWithoutChangingNativeClientEnvironment() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr,
                                                QCoreApplication::applicationFilePath());
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QTRY_COMPARE(readState().value("xresources").toString(), QString("Xft.dpi: 192\n"));
        QVERIFY(controller.apply("Virtual-1", 250));
        QTRY_VERIFY(controller.pendingConfirmation() && !controller.busy());
        QTRY_COMPARE(readState().value("xresources").toString(), QString("Xft.dpi: 240\n"));
        controller.revert();
        QTRY_VERIFY(!controller.pendingConfirmation() && !controller.busy());
        QTRY_COMPARE(readState().value("xresources").toString(), QString("Xft.dpi: 192\n"));
    }
    void revertsUnconfirmedChangesAutomatically() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QVERIFY(controller.apply("Virtual-1", 150));
        QTRY_VERIFY(controller.pendingConfirmation() && !controller.busy());
        QTRY_VERIFY_WITH_TIMEOUT(!controller.pendingConfirmation() && !controller.busy(), 18000);
        QCOMPARE(controller.scaleFor("Virtual-1"), 1.0);
        QCOMPARE(readState().value("writes").toArray().size(), 2);
    }
    void ignoresSuccessfulExitWithoutTheRequestedScale() {
        auto state = readState();
        state.insert("reject", true);
        QVERIFY(writeState(state));
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QVERIFY(controller.apply("Virtual-1", 200));
        QTRY_VERIFY(!controller.busy());
        QVERIFY(!controller.pendingConfirmation());
        QVERIFY(!controller.error().isEmpty());
        QCOMPARE(controller.scaleFor("Virtual-1"), 1.0);
    }
    void rollbackDoesNotOverwriteNewerExternalChanges() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QVERIFY(controller.apply("Virtual-1", 125));
        QTRY_VERIFY(controller.pendingConfirmation() && !controller.busy());
        auto state = readState();
        auto outputs = state.value("outputs").toArray();
        auto first = outputs.at(0).toObject();
        first.insert("scale", 1.75);
        outputs[0] = first;
        state.insert("outputs", outputs);
        QVERIFY(writeState(state));
        controller.revert();
        QTRY_VERIFY(!controller.pendingConfirmation() && !controller.busy());
        QCOMPARE(controller.scaleFor("Virtual-1"), 1.75);
        QCOMPARE(controller.error(), QStringLiteral("changed"));
        QCOMPARE(readState().value("writes").toArray().size(), 1);
    }
    void refreshesOtherOutputAfterConfirmation() {
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(controller.available() && !controller.busy());
        QVERIFY(controller.apply("Virtual-1", 125));
        QTRY_VERIFY(controller.pendingConfirmation() && !controller.busy());
        auto state = readState();
        auto outputs = state.value("outputs").toArray();
        auto other = outputs.at(1).toObject();
        other.insert("scale", 1.5);
        outputs[1] = other;
        state.insert("outputs", outputs);
        QVERIFY(writeState(state));
        controller.scheduleRefresh();
        controller.keep();
        QTRY_COMPARE(controller.scaleFor("Virtual-2"), 1.5);
        QCOMPARE(controller.scaleFor("Virtual-1"), 1.25);
        QCOMPARE(readState().value("writes").toArray().size(), 1);
    }
    void malformedResponsesFailClosed() {
        auto state = readState();
        state.insert("malformed", true);
        QVERIFY(writeState(state));
        klde::DisplayScaleController controller(QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QTRY_VERIFY(!controller.busy());
        QVERIFY(!controller.available());
        QVERIFY(!controller.error().isEmpty());
        QVERIFY(!controller.apply("Virtual-1", 150));
    }
};
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();
    if ((arguments.size() == 2 && (arguments[1] == "-j" || arguments[1].startsWith("output."))) ||
        (arguments.size() == 3 && arguments[1] == "-merge" && arguments[2] == "-nocpp"))
        return fixture(arguments[1]);
    DisplayScaleTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "test_display_scale.moc"
