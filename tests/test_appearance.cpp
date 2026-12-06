// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/common/AppearanceController.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QScopeGuard>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class AppearanceTest : public QObject {
    Q_OBJECT
    static QVariantMap colors() {
        return {{"surface", QColor("#111822")}, {"view", QColor("#0e141b")},
                {"text", QColor("#f3f5f7")},    {"secondary", QColor("#b1becd")},
                {"accent", QColor("#81bdda")},  {"onAccent", QColor("#082533")},
                {"error", QColor("#ffb4ab")}};
    }
  private slots:
    void scheduleRespectsBoundariesAndMidnight() {
        klde::AppearanceController controller({}, {}, nullptr);
        QVERIFY(controller.scheduledDark("2026-11-12T06:59:59+08:00", 420, 1140));
        QVERIFY(!controller.scheduledDark("2026-11-12T07:00:00+08:00", 420, 1140));
        QVERIFY(!controller.scheduledDark("2026-11-12T18:59:59+08:00", 420, 1140));
        QVERIFY(controller.scheduledDark("2026-11-12T19:00:00+08:00", 420, 1140));
        QVERIFY(controller.scheduledDark("2026-11-13T00:00:00+08:00", 420, 1140));
        QVERIFY(!controller.scheduledDark("2026-11-12T23:00:00+08:00", 1200, 60));
        QVERIFY(controller.scheduledDark("2026-11-12T02:00:00+08:00", 1200, 60));
        QVERIFY(!controller.scheduledDark("invalid", 420, 1140));
        QVERIFY(!controller.scheduledDark("2026-11-12T20:00:00+08:00", 420, 420));
    }
    void previewNeverWritesApplicationPreferences() {
        QTemporaryDir directory;
        klde::AppearanceController controller(directory.path(),
                                              QCoreApplication::applicationFilePath(), nullptr);
        QVERIFY(!controller.publish(true, colors()));
        QVERIFY(!QFile::exists(directory.filePath("kdeglobals")));
        QVERIFY(!controller.configureWindows(12, true, QColor("#81bdda"), true));
        QVERIFY(!QFile::exists(directory.filePath("kwinrc")));
    }
    void publishesPaletteAndFixedGtkPreferences() {
#if defined(OWODE_TEST_KCONFIG)
        QTemporaryDir directory;
        QVERIFY(QDir().mkpath(directory.filePath("gtk-3.0")));
        QVERIFY(QDir().mkpath(directory.filePath("gtk-4.0")));
        QVERIFY(QDir().mkpath(directory.filePath("glib-2.0/settings")));
        {
            QFile gtk3(directory.filePath("gtk-3.0/settings.ini"));
            QVERIFY(gtk3.open(QIODevice::WriteOnly));
            gtk3.write(
                "[Settings]\ngtk-font-name=MiSans 9\ngtk-application-prefer-dark-theme=false\n");
            QFile gtk3Css(directory.filePath("gtk-3.0/gtk.css"));
            QVERIFY(gtk3Css.open(QIODevice::WriteOnly));
            gtk3Css.write("@import url(\"file:///usr/share/lingmo-services/gtk/gtk-3.0.css\");\n");
            QFile keyfile(directory.filePath("glib-2.0/settings/keyfile"));
            QVERIFY(keyfile.open(QIODevice::WriteOnly));
            keyfile.write("[org/gnome/desktop/interface]\ncolor-scheme='default'\n");
        }
        const auto log = directory.filePath("settings.jsonl");
        qputenv("OWODE_THEME_FIXTURE", log.toUtf8());
        const auto cleanup = qScopeGuard([] { qunsetenv("OWODE_THEME_FIXTURE"); });
        klde::AppearanceController controller(directory.path(),
                                              QCoreApplication::applicationFilePath(), nullptr);
        controller.setEnabled(true);
        QVERIFY(controller.publish(true, colors()));
        QTRY_VERIFY(!controller.busy());
        QVERIFY(controller.applicationThemeReady());
        QSettings settings(directory.filePath("kdeglobals"), QSettings::IniFormat);
        // QSettings represents KDE's literal [General] section as root keys.
        QCOMPARE(settings.value("ColorScheme").toString(), QStringLiteral("owoDE-Dark"));
        QCOMPARE(settings.value("Colors:Window/BackgroundNormal").toStringList().join(','),
                 QStringLiteral("17,24,34"));
        {
            QFile gtk3(directory.filePath("gtk-3.0/settings.ini"));
            QVERIFY(gtk3.open(QIODevice::ReadOnly));
            const auto text = gtk3.readAll();
            QVERIFY(text.contains("gtk-font-name=MiSans 9"));
            QVERIFY(text.contains("gtk-application-prefer-dark-theme=true"));
            QVERIFY(text.contains("gtk-theme-name=Adwaita"));
            QFile gtk4(directory.filePath("gtk-4.0/settings.ini"));
            QVERIFY(gtk4.open(QIODevice::ReadOnly));
            QVERIFY(gtk4.readAll().contains("gtk-application-prefer-dark-theme=true"));
            QFile gtk3Css(directory.filePath("gtk-3.0/gtk.css"));
            QVERIFY(gtk3Css.open(QIODevice::ReadOnly));
            QVERIFY(!gtk3Css.readAll().contains("lingmo-services"));
            QFile keyfile(directory.filePath("glib-2.0/settings/keyfile"));
            QVERIFY(keyfile.open(QIODevice::ReadOnly));
            const auto keyfileText = keyfile.readAll();
            QVERIFY(keyfileText.contains("color-scheme='prefer-dark'"));
            QVERIFY(keyfileText.contains("gtk-theme='Adwaita'"));
        }
        QFile calls(log);
        QVERIFY(calls.open(QIODevice::ReadOnly));
        const auto recorded = calls.readAll();
        QVERIFY(recorded.contains("prefer-dark"));
        QVERIFY(recorded.contains("\"gtk-theme\",\"Adwaita\""));
        calls.close();
        QVERIFY(controller.publish(false, colors()));
        QTRY_VERIFY(!controller.busy());
        settings.sync();
        QCOMPARE(settings.value("ColorScheme").toString(), QStringLiteral("owoDE-Light"));
        {
            QFile gtk3(directory.filePath("gtk-3.0/settings.ini"));
            QVERIFY(gtk3.open(QIODevice::ReadOnly));
            QVERIFY(gtk3.readAll().contains("gtk-application-prefer-dark-theme=false"));
            QFile gtk4(directory.filePath("gtk-4.0/settings.ini"));
            QVERIFY(gtk4.open(QIODevice::ReadOnly));
            QVERIFY(gtk4.readAll().contains("gtk-application-prefer-dark-theme=false"));
            QFile keyfile(directory.filePath("glib-2.0/settings/keyfile"));
            QVERIFY(keyfile.open(QIODevice::ReadOnly));
            QVERIFY(keyfile.readAll().contains("color-scheme='prefer-light'"));
        }
        QVERIFY(calls.open(QIODevice::ReadOnly));
        QVERIFY(calls.readAll().contains("prefer-light"));
        calls.close();
        QVERIFY(controller.publish(false, colors(), true));
        QTRY_VERIFY(!controller.busy());
        settings.sync();
        QCOMPARE(settings.value("KDE/AnimationDurationFactor").toDouble(), 0.0);
        QVERIFY(calls.open(QIODevice::ReadOnly));
        QVERIFY(calls.readAll().contains("\"enable-animations\",\"false\""));
#else
        QSKIP("Native application palette needs KF6 Config");
#endif
    }
};
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();
    if (arguments.size() == 5 && arguments[1] == "set" &&
        !qEnvironmentVariableIsEmpty("OWODE_THEME_FIXTURE")) {
        QFile output(qEnvironmentVariable("OWODE_THEME_FIXTURE"));
        if (!output.open(QIODevice::WriteOnly | QIODevice::Append))
            return 1;
        QJsonArray values;
        for (const auto &argument : arguments.mid(1))
            values.append(argument);
        output.write(QJsonDocument(values).toJson(QJsonDocument::Compact) + '\n');
        return 0;
    }
    AppearanceTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "test_appearance.moc"
