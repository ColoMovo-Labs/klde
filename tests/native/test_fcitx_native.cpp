// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellServices.h"
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QInputMethodEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QtTest>

namespace {
QQuickItem *surfaceItem(const QString &surface, const QString &name) {
    const auto findItem = [&name](auto &&find, QQuickItem *parent) -> QQuickItem * {
        if (parent->objectName() == name && parent->isVisible())
            return parent;
        for (auto *item : parent->childItems()) {
            if (auto *result = find(find, item))
                return result;
        }
        return nullptr;
    };
    for (auto *window : QGuiApplication::allWindows()) {
        if (window->objectName() == surface) {
            if (auto *quick = qobject_cast<QQuickWindow *>(window))
                return findItem(findItem, quick->contentItem());
        }
    }
    return nullptr;
}
} // namespace

class InputField final : public QLineEdit {
  public:
    QString lastPreedit;

  protected:
    void inputMethodEvent(QInputMethodEvent *event) override {
        if (!event->preeditString().isEmpty())
            lastPreedit = event->preeditString();
        QLineEdit::inputMethodEvent(event);
    }
};
class NativeInputTest final : public QObject {
    Q_OBJECT
    QString m_output;
    bool parentCommand(const QString &program, const QStringList &args) const {
        QProcess process;
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.insert("DISPLAY", qEnvironmentVariable("OWODE_INPUT_PARENT_DISPLAY"));
        environment.insert("XAUTHORITY", qEnvironmentVariable("OWODE_INPUT_PARENT_XAUTHORITY"));
        process.setProcessEnvironment(environment);
        process.start(program, args);
        if (!process.waitForStarted(1000))
            return false;
        QElapsedTimer timer;
        timer.start();
        // Keep Qt's text-input event processing alive while physical keys arrive.
        while (process.state() != QProcess::NotRunning && timer.elapsed() < 5000)
            QTest::qWait(10);
        const bool success = process.state() == QProcess::NotRunning && process.exitCode() == 0;
        if (process.state() != QProcess::NotRunning) {
            process.kill();
            process.waitForFinished(1000);
        }
        if (!success)
            qWarning() << program << process.errorString() << process.readAllStandardError();
        return success;
    }
    bool click(QQuickItem *item) const {
        if (!item)
            return false;
        const auto point = item->mapToGlobal(item->boundingRect().center()).toPoint();
        return parentCommand("xdotool", {"mousemove", QString::number(point.x()),
                                         QString::number(point.y()), "click", "1"});
    }
    bool capture(const QString &name) const {
        if (!QStandardPaths::findExecutable("magick").isEmpty())
            return parentCommand("magick",
                                 {"import", "-window", "root", m_output + "/" + name + ".png"});
        return parentCommand("import", {"-window", "root", m_output + "/" + name + ".png"});
    }
  private slots:
    void nativePinyinAndTrayUpdates() {
        QVERIFY(qEnvironmentVariable("OWODE_CLOUD_FCITX_TEST") == "1");
        QVERIFY(QFile::exists("/.dockerenv"));
        QVERIFY(qEnvironmentVariable("XDG_RUNTIME_DIR").startsWith("/tmp/owode-input-ci-"));
        QCOMPARE(qEnvironmentVariable("WAYLAND_DISPLAY"), QString("owode-input-ci"));
        QCOMPARE(QGuiApplication::platformName(), QString("wayland"));
        QVERIFY(qEnvironmentVariableIsEmpty("QT_IM_MODULE"));
        m_output = qEnvironmentVariable("OWODE_INPUT_EVIDENCE");
        QVERIFY(!m_output.isEmpty());
        QQmlApplicationEngine engine;
        const QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.setProperty("owodeSystemApplications", true);
        engine.setProperty("owodeNativeWindowManager", true);
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "zh_CN"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *root = engine.rootObjects().front();
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services);
        auto *input = services->input();
        QTRY_VERIFY_WITH_TIMEOUT(input->switchingSupported(), 15000);
        QVERIFY(!input->simulated());
        QTRY_VERIFY_WITH_TIMEOUT(!services->tray()->items().isEmpty(), 10000);
        QWidget window;
        window.setWindowTitle("owoDE native input verification");
        window.resize(640, 320);
        auto *layout = new QVBoxLayout(&window);
        layout->addWidget(new QLabel("Real Qt Wayland text input / 真正的拼音输入", &window));
        InputField field;
        layout->addWidget(&field);
        window.show();
        field.setFocus();
        QTRY_VERIFY(window.isActiveWindow());
        // The upstream launcher deliberately waits one second before reopening
        // its connection. Controller availability precedes that handover.
        QTest::qWait(1300);
        const auto method = qEnvironmentVariable("OWODE_INPUT_METHOD", "pinyin");
        QVERIFY(input->requestSwitch(method));
        QTRY_COMPARE(input->currentId(), method);
        const auto pinyinIndicator = input->indicator();
        // WowType loads its dictionary asynchronously after the controller is
        // registered. Establish readiness through real composition, not a fixed
        // delay or the presence of its D-Bus name.
        QElapsedTimer dictionaryDeadline;
        dictionaryDeadline.start();
        do {
            field.clear();
            field.lastPreedit.clear();
            QVERIFY(
                parentCommand("xdotool", {"type", "--clearmodifiers", "--delay", "80", "nihao"}));
            QTRY_VERIFY_WITH_TIMEOUT(!field.lastPreedit.isEmpty(), 5000);
            QVERIFY(field.text().isEmpty());
            QTest::qWait(200);
            QVERIFY(capture("pinyin-preedit"));
            QVERIFY(parentCommand("xdotool", {"key", "space"}));
            QTRY_VERIFY_WITH_TIMEOUT(!field.text().isEmpty(), 5000);
            if (field.text() == QStringLiteral("你好"))
                break;
            QVERIFY(method == "wowtype");
            QTest::qWait(500);
        } while (dictionaryDeadline.elapsed() < 20000);
        QCOMPARE(field.text(), QString("你好"));
        QVERIFY(capture("pinyin-committed"));
        QJsonArray trials;
        if (method == "wowtype") {
            const QString phrase = "nihaoshijiezhegeshurufaceshihenshunli";
            for (int delay : {20, 5, 1, 0}) {
                for (int attempt = 0; attempt < 12; ++attempt) {
                    field.clear();
                    field.lastPreedit.clear();
                    QVERIFY(parentCommand("xdotool", {"type", "--clearmodifiers", "--delay",
                                                      QString::number(delay), phrase}));
                    QVERIFY(parentCommand("xdotool", {"key", "Return"}));
                    QTRY_VERIFY_WITH_TIMEOUT(!field.text().isEmpty(), 10000);
                    const bool match = field.text() == phrase;
                    trials.append(QJsonObject{{"delayMs", delay},
                                              {"attempt", attempt},
                                              {"expected", phrase},
                                              {"observed", field.text()},
                                              {"matched", match}});
                    QFile result(m_output + "/wowtype-rapid-input.json");
                    QVERIFY(result.open(QIODevice::WriteOnly));
                    result.write(QJsonDocument(trials).toJson());
                    result.close();
                    QVERIFY2(match, "WowType's raw Enter commit lost or reordered synthetic "
                                    "letters; see wowtype-rapid-input.json");
                }
            }
            field.clear();
            QVERIFY(
                parentCommand("xdotool", {"type", "--clearmodifiers", "--delay", "80", "nihao"}));
            QVERIFY(parentCommand("xdotool", {"key", "space"}));
            QTRY_COMPARE(field.text(), QString("你好"));
        }
        // No explicit refresh: a physical Fcitx shortcut must update the backend
        // through the notification item's public event, without polling.
        QVERIFY(parentCommand("xdotool", {"key", "ctrl+space"}));
        QTRY_COMPARE(input->currentId(), QString("keyboard-us"));
        QVERIFY(input->indicator() != pinyinIndicator);
        // A fresh test profile may open the one-time Cloudpinyin prompt.
        services->notifications()->clearAll();
        auto *picker = root->findChild<QObject *>("inputPopup");
        QVERIFY(picker);
        QTRY_VERIFY(surfaceItem("nativeRibbonSurface", "statusModule-input"));
        const auto inputTrigger = [] {
            return surfaceItem("nativeRibbonSurface", "statusModule-input");
        };
        const auto triggerCenterX = [&inputTrigger] {
            auto *trigger = inputTrigger();
            return trigger ? trigger->mapToScene(trigger->boundingRect().center()).x() : -1.0;
        };
        const auto popupCenterX = [picker] {
            return picker->property("x").toReal() + picker->property("width").toReal() / 2;
        };
        QVERIFY(click(inputTrigger()));
        QTRY_VERIFY(picker->property("opened").toBool());
        QTRY_VERIFY(qAbs(triggerCenterX() - popupCenterX()) <= 1);
        const auto triggerX = triggerCenterX();
        const auto popupX = popupCenterX();
        QTRY_VERIFY(surfaceItem("nativePopupSurface", "inputMethod-" + method));
        QVERIFY(capture("native-ribbon-input-popup"));
        QVERIFY(click(surfaceItem("nativePopupSurface", "inputMethod-" + method)));
        QTRY_COMPARE(input->currentId(), method);
        QTRY_VERIFY(qAbs(triggerCenterX() - triggerX) > 1);
        QTRY_VERIFY(qAbs(triggerCenterX() - popupCenterX()) <= 1);
        const auto selectedTriggerX = triggerCenterX();
        const auto selectedPopupX = popupCenterX();
        QVERIFY(capture("native-ribbon-input-selected"));
        QVERIFY(click(surfaceItem("nativePopupSurface", "inputMethod-keyboard-us")));
        QTRY_COMPARE(input->currentId(), QString("keyboard-us"));
        QTRY_VERIFY(qAbs(triggerCenterX() - selectedTriggerX) > 1);
        QTRY_VERIFY(qAbs(triggerCenterX() - popupCenterX()) <= 1);
        auto *restartButton = surfaceItem("nativePopupSurface", "restartInputMethod");
        QVERIFY(restartButton);
        const bool canRestart = input->capabilities().value("canRestart").toBool();
        QSignalSpy restartCompleted(input, &klde::InputMethodBackend::restarted);
        QSignalSpy restartFailed(input, &klde::InputMethodBackend::restartFailed);
        if (canRestart) {
            const QSignalSpy clicked(restartButton, SIGNAL(clicked()));
            QVERIFY(click(restartButton));
            QTRY_COMPARE(clicked.count(), 1);
            QTRY_COMPARE_WITH_TIMEOUT(restartCompleted.count() + restartFailed.count(), 1, 15000);
            QTRY_VERIFY(input->switchingSupported());
        } else {
            QVERIFY(!restartButton->isEnabled());
            QVERIFY(!input->restart());
        }
        QVERIFY(parentCommand("xdotool", {"key", "Escape"}));
        QTRY_VERIFY(!picker->property("visible").toBool());
        QTRY_VERIFY(window.isActiveWindow());
        if (canRestart) {
            field.clear();
            QVERIFY(input->requestSwitch(method));
            QTRY_COMPARE(input->currentId(), method);
            QVERIFY(parentCommand("xdotool", {"type", "--clearmodifiers", "--delay", "80", "nihao"}));
            QVERIFY(parentCommand("xdotool", {"key", "space"}));
            QTRY_COMPARE(field.text(), QString("你好"));
            QVERIFY(parentCommand("xdotool", {"key", "ctrl+space"}));
            QTRY_COMPARE(input->currentId(), QString("keyboard-us"));
        }

        QVERIFY(QMetaObject::invokeMethod(root, "showView", Q_ARG(QString, QString("tray"))));
        auto *tray = root->findChild<QObject *>("trayPopup");
        QVERIFY(tray);
        QTRY_VERIFY(tray->property("opened").toBool());
        QTest::qWait(300);
        QVERIFY(capture("native-tray"));
        QFile evidence(m_output + "/input-result.json");
        QVERIFY(evidence.open(QIODevice::WriteOnly));
        evidence.write(QJsonDocument(QJsonObject{{"platform", QGuiApplication::platformName()},
                                                 {"text", field.text()},
                                                 {"preedit", field.lastPreedit},
                                                 {"methodAfterShortcut", input->currentId()},
                                                 {"indicatorAfterShortcut", input->indicator()},
                                                 {"popupTriggerCenterX", triggerX},
                                                 {"popupCenterX", popupX},
                                                 {"selectedTriggerCenterX", selectedTriggerX},
                                                 {"selectedPopupCenterX", selectedPopupX},
                                                 {"popupSelectedMethod", method},
                                                 {"restartSupported", canRestart},
                                                 {"restartConfirmed", !restartCompleted.isEmpty()},
                                                 {"restartReportedFailure", !restartFailed.isEmpty()},
                                                 {"focusRestoredAfterPopup", true},
                                                 {"trayItems", services->tray()->items().size()},
                                                 {"qtInputModuleOverride", false},
                                                 {"hardwareAcceptance", false}})
                           .toJson());
        QCOMPARE(warnings.count(), 0);
    }
};
QTEST_MAIN(NativeInputTest)
#include "test_fcitx_native.moc"
