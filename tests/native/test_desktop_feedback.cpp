// SPDX-License-Identifier: GPL-3.0-or-later
#include "backends/KWinWindowManagerBackend.h"
#include "platform/common/AppearanceController.h"
#include "platform/common/DisplayScaleController.h"
#include <QApplication>
#include <QDBusConnection>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPalette>
#include <QProcess>
#include <QScopeGuard>
#include <QScreen>
#include <QVBoxLayout>
#include <QWidget>
#include <QtTest>

class DesktopFeedbackTest : public QObject {
    Q_OBJECT
    QString m_output;
    static QVariantMap palette(bool dark) {
        return {{"surface", QColor(dark ? "#111822" : "#f5f7fb")},
                {"view", QColor(dark ? "#0e141b" : "#ffffff")},
                {"text", QColor(dark ? "#f3f5f7" : "#15222d")},
                {"secondary", QColor(dark ? "#b1becd" : "#4a5a6b")},
                {"accent", QColor("#3587bd")},
                {"onAccent", QColor("#ffffff")},
                {"error", QColor("#b3261e")}};
    }
    bool command(const QString &program, const QStringList &arguments,
                 QByteArray *output = nullptr) {
        QProcess process;
        process.start(program, arguments);
        QElapsedTimer deadline;
        deadline.start();
        while (process.state() != QProcess::NotRunning && deadline.elapsed() < 15000)
            QTest::qWait(10);
        if (process.state() != QProcess::NotRunning) {
            process.kill();
            process.waitForFinished(1000);
            return false;
        }
        if (output)
            *output = process.readAllStandardOutput();
        if (process.exitCode() != 0)
            qWarning() << process.readAllStandardError();
        return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
    }
    bool capture(const QString &name) {
        return command(QCoreApplication::applicationDirPath() + "/owode-native-capture",
                       {m_output + "/" + name + ".png"});
    }
  private slots:
    void initTestCase() {
        QVERIFY(qEnvironmentVariable("OWODE_NATIVE_TEST_ISOLATED") == "1");
        QVERIFY(qEnvironmentVariable("XDG_RUNTIME_DIR").startsWith("/tmp/owode-native-ci-"));
        QCOMPARE(qEnvironmentVariable("WAYLAND_DISPLAY"), QStringLiteral("owode-ci"));
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("wayland"));
        m_output = qEnvironmentVariable("OWODE_NATIVE_EVIDENCE");
        QVERIFY(!m_output.isEmpty());
    }
    void actualOutputScaleIsConfirmedAndRestored() {
        klde::DisplayScaleController scale;
        connect(&scale, &klde::DisplayScaleController::changed, this, [&scale] {
            qInfo() << "Scale state" << scale.busy() << scale.available()
                    << scale.pendingConfirmation() << scale.error() << scale.outputs();
        });
        scale.setEnabled(true);
        QTRY_VERIFY_WITH_TIMEOUT(!scale.busy() && scale.available(), 10000);
        const auto first = scale.outputs().first().toMap();
        const auto name = first.value("name").toString();
        const double previous = first.value("scale").toDouble();
        const int percent = qFuzzyCompare(previous, 1.25) ? 150 : 125;
        const auto previousSize = QGuiApplication::primaryScreen()->geometry().size();
        QVERIFY(scale.apply(name, percent));
        QTRY_VERIFY_WITH_TIMEOUT(!scale.busy() && scale.pendingConfirmation(), 10000);
        QCOMPARE(scale.scaleFor(name), percent / 100.0);
        QTRY_VERIFY(QGuiApplication::primaryScreen()->geometry().size() != previousSize);
        const auto scaledSize = QGuiApplication::primaryScreen()->geometry().size();
        scale.revert();
        QTRY_VERIFY_WITH_TIMEOUT(!scale.busy() && !scale.pendingConfirmation(), 10000);
        QCOMPARE(scale.scaleFor(name), previous);
        QTRY_COMPARE(QGuiApplication::primaryScreen()->geometry().size(), previousSize);
        QFile evidence(m_output + "/display-scale.json");
        QVERIFY(evidence.open(QIODevice::WriteOnly));
        evidence.write(QJsonDocument(QJsonObject{{"output", name},
                                                 {"previousScale", previous},
                                                 {"testedScale", percent / 100.0},
                                                 {"restoredScale", scale.scaleFor(name)},
                                                 {"previousWidth", previousSize.width()},
                                                 {"scaledWidth", scaledSize.width()},
                                                 {"compositorGeometryChanged", true},
                                                 {"physicalHardwareTested", false}})
                           .toJson());
    }
    void nativeAppsFollowThePaletteAndFocusedWindowHasAnEffect() {
        klde::AppearanceController appearance;
        appearance.setEnabled(true);
        QVERIFY(appearance.publish(true, palette(true), true));
        QTRY_VERIFY_WITH_TIMEOUT(!appearance.busy() && appearance.applicationThemeReady(), 10000);
        QTRY_COMPARE(QApplication::palette().color(QPalette::Window), QColor("#111822"));
        QByteArray preference;
        QVERIFY(command("gsettings", {"get", "org.gnome.desktop.interface", "color-scheme"},
                        &preference));
        QVERIFY(preference.contains("prefer-dark"));
        const QString gtkProbe = QStringLiteral(
            "import gi,json;gi.require_version('Adw','1');from gi.repository import Adw,GLib;"
            "Adw.init();loop=GLib.MainLoop();GLib.timeout_add(1500,loop.quit);loop.run();"
            "print(json.dumps({'dark':Adw.StyleManager.get_default().get_dark(),"
            "'supported':Adw.StyleManager.get_default().get_system_supports_color_schemes()}))");
        QByteArray gtkOutput;
        QVERIFY(command("python3", {"-c", gtkProbe}, &gtkOutput));
        const auto gtkDark = QJsonDocument::fromJson(gtkOutput).object();
        QVERIFY2(gtkDark.value("dark").toBool(), gtkOutput.constData());
        QTRY_VERIFY_WITH_TIMEOUT(appearance.frameAvailable(), 10000);
        QVERIFY(appearance.configureWindows(12, true, QColor("#3587bd"), true));
        QTRY_VERIFY_WITH_TIMEOUT(appearance.frameActive(), 10000);
        QWidget window;
        window.setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        window.setWindowTitle("owoDE DPI and focus fixture");
        window.resize(520, 360);
        auto *layout = new QVBoxLayout(&window);
        layout->addWidget(new QLabel("Native Qt application · accent focus outline", &window));
        window.show();
        QTRY_VERIFY_WITH_TIMEOUT(window.isActiveWindow(), 20000);
        klde::KWinWindowManagerBackend manager;
        manager.start();
        const auto selected = [&manager] {
            for (const auto &item : manager.windows()) {
                if (item.toMap().value("title").toString() == "owoDE DPI and focus fixture")
                    return item.toMap();
            }
            return QVariantMap{};
        };
        QTRY_VERIFY_WITH_TIMEOUT(!selected().isEmpty(), 10000);
        QVERIFY(manager.activateWindow(selected().value("id").toString()));
        QTRY_VERIFY(selected().value("active").toBool());
        QTRY_COMPARE(manager.pendingRequests(), 0);
        QTest::qWait(250);
        QVERIFY(capture("native-focused-window-dark"));
        QFile evidence(m_output + "/appearance-render.json");
        QVERIFY(evidence.open(QIODevice::WriteOnly));
        evidence.write(
            QJsonDocument(QJsonObject{{"qtWindowColor",
                                       QApplication::palette().color(QPalette::Window).name()},
                                      {"gtk", gtkDark},
                                      {"frameEffectLoaded", appearance.frameActive()},
                                      {"accent", "#3587bd"},
                                      {"window", QJsonObject::fromVariantMap(selected())},
                                      {"physicalHardwareTested", false}})
                .toJson());
        evidence.close();
        QVERIFY(appearance.publish(false, palette(false), true));
        QTRY_VERIFY(!appearance.busy() && appearance.applicationThemeReady());
        QTRY_COMPARE(QApplication::palette().color(QPalette::Window), QColor("#f5f7fb"));
        QVERIFY(command("python3", {"-c", gtkProbe}, &gtkOutput));
        QVERIFY(!QJsonDocument::fromJson(gtkOutput).object().value("dark").toBool());
        QTest::qWait(250);
        QVERIFY(capture("native-focused-window-light"));
    }
};
QTEST_MAIN(DesktopFeedbackTest)
#include "test_desktop_feedback.moc"
