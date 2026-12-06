// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/ShellSettings.h"
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class ClockFontTest : public QObject {
    Q_OBJECT
  private slots:
    void defaultsToRoundedBoldAndPreservesExplicitChoices() {
        QTemporaryDir directory;
        {
            klde::ShellSettings defaults;
            QVERIFY(defaults.enablePersistence(directory.path()));
            QCOMPARE(defaults.value("lockscreen.clockStyle").toString(), QStringLiteral("android"));
            QVERIFY(defaults.setValue("lockscreen.clockStyle", QStringLiteral("condensed")));
        }
        klde::ShellSettings reloaded;
        QVERIFY(reloaded.enablePersistence(directory.path()));
        QCOMPARE(reloaded.value("lockscreen.clockStyle").toString(), QStringLiteral("condensed"));
        reloaded.reset("lockscreen.clockStyle");
        QCOMPARE(reloaded.value("lockscreen.clockStyle").toString(), QStringLiteral("android"));
    }
    void importsACopyAndPublishesItToTheLocker() {
        QTemporaryDir directory;
        QTemporaryDir source;
        const auto bundled =
            QFINDTESTDATA("../assets/fonts/roboto-condensed/RobotoCondensed[wght].ttf");
        QVERIFY(!bundled.isEmpty());
        const auto original = source.filePath("custom.ttf");
        QVERIFY(QFile::copy(bundled, original));
        klde::ShellSettings settings;
        QVERIFY(!settings.importClockFont(QUrl::fromLocalFile(original)));
        QVERIFY(settings.enablePersistence(directory.path()));
        QVERIFY(settings.importClockFont(QUrl::fromLocalFile(original)));
        const auto url = QUrl(settings.value("lockscreen.clockFontSource").toString());
        QVERIFY(url.isLocalFile());
        QVERIFY(url.toLocalFile().startsWith(directory.path() + "/clock-fonts/"));
        QVERIFY(
            settings.value("lockscreen.clockFontFamily").toString().contains("Roboto Condensed"));
        QCOMPARE(settings.value("lockscreen.clockStyle").toString(), QStringLiteral("custom"));
        QVERIFY(settings.importClockFont(QUrl::fromLocalFile(original)));
        QCOMPARE(QDir(directory.filePath("clock-fonts")).entryList(QDir::Files).size(), 1);
        QVERIFY(QFile::remove(original));
        QVERIFY(QFile::exists(url.toLocalFile()));
        const int fontId = QFontDatabase::addApplicationFont(url.toLocalFile());
        QVERIFY(fontId >= 0);
        QFontDatabase::removeApplicationFont(fontId);
        QVERIFY(settings.publishLockAppearance(true, true, 2, false));
        QSettings snapshot(directory.filePath("lockscreen.conf"), QSettings::IniFormat);
        QCOMPARE(snapshot.value("Appearance/clockStyle").toString(), QStringLiteral("custom"));
        QCOMPARE(snapshot.value("Appearance/clockFontSource").toString(), url.toString());
        klde::ShellSettings reloaded;
        QVERIFY(reloaded.enablePersistence(directory.path()));
        QCOMPARE(reloaded.value("lockscreen.clockFontSource").toString(), url.toString());
    }
    void rejectsInvalidRemoteAndOversizedFontsWithoutChangingTheSelection() {
        QTemporaryDir directory;
        klde::ShellSettings settings;
        QVERIFY(settings.enablePersistence(directory.path()));
        QVERIFY(!settings.importClockFont(QUrl("https://example.com/font.ttf")));
        const auto invalid = directory.filePath("invalid.ttf");
        QFile file(invalid);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not a font");
        file.close();
        QVERIFY(!settings.importClockFont(QUrl::fromLocalFile(invalid)));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.resize(qint64{20} * 1024 * 1024 + 1));
        file.close();
        QVERIFY(!settings.importClockFont(QUrl::fromLocalFile(invalid)));
        QCOMPARE(settings.value("lockscreen.clockStyle").toString(), QStringLiteral("android"));
        QVERIFY(settings.value("lockscreen.clockFontSource").toString().isEmpty());
        QVERIFY(!QDir(directory.filePath("clock-fonts")).exists());
    }
    void publishesSharedCanvasAndDepthSettingsToLockscreen() {
        QTemporaryDir directory;
        klde::ShellSettings settings;
        QVERIFY(settings.enablePersistence(directory.path()));
        QVERIFY(settings.setValue("desktop.clockEnabled", false));
        QVERIFY(settings.setValue("lockscreen.clockEnabled", true));
        QVERIFY(settings.setValue("lockscreen.clockLayout", QStringLiteral("free")));
        const auto parts = QStringLiteral("[[220,180,80],null,[510,230,100]]");
        QVERIFY(settings.setValue("lockscreen.clockParts", parts));
        QVERIFY(!settings.setValue("lockscreen.clockParts", QStringLiteral("[[1001,50,100]]")));
        QVERIFY(settings.setValue("lockscreen.clockAlign", QStringLiteral("left")));
        QVERIFY(settings.setValue("lockscreen.clockX", 280));
        QVERIFY(settings.setValue("lockscreen.clockY", 540));
        QVERIFY(settings.setValue("lockscreen.clockScale", 135));
        QVERIFY(settings.setValue("lockscreen.clockWeight", 700));
        QVERIFY(settings.setValue("lockscreen.clockTracking", 4));
        QVERIFY(settings.setValue("lockscreen.clockOpacity", 88));
        QVERIFY(settings.setValue("lockscreen.clockShowDate", false));
        QVERIFY(settings.setValue("lockscreen.clockDatePosition", QStringLiteral("below")));
        QVERIFY(settings.setValue("lockscreen.clockColorMode", QStringLiteral("custom")));
        QVERIFY(settings.setValue("lockscreen.clockCustomColor", QStringLiteral("#ffaa33")));
        QVERIFY(!settings.setValue("lockscreen.clockCustomColor", QStringLiteral("not-a-color")));
        QVERIFY(settings.setValue("wallpaper.depthEnabled", true));
        QVERIFY(settings.setValue("wallpaper.depthStrength", 3));
        QVERIFY(settings.setValue("wallpaper.depthModel", QStringLiteral("u2netp")));

        const QString fg = QStringLiteral("file:///tmp/test-cutout.png");
        const QString bg = QStringLiteral("file:///tmp/test-wallpaper.png");
        QVERIFY(settings.publishLockAppearance(true, true, 2, false, {}, fg, bg));
        QSettings snapshot(directory.filePath("lockscreen.conf"), QSettings::IniFormat);
        QCOMPARE(snapshot.value("Appearance/clockLayout").toString(), QStringLiteral("free"));
        QCOMPARE(snapshot.value("Appearance/clockParts").toString(), parts);
        QCOMPARE(snapshot.value("Appearance/clockAlign").toString(), QStringLiteral("left"));
        QCOMPARE(snapshot.value("Appearance/clockX").toInt(), 280);
        QCOMPARE(snapshot.value("Appearance/clockY").toInt(), 540);
        QCOMPARE(snapshot.value("Appearance/clockScale").toInt(), 135);
        QCOMPARE(snapshot.value("Appearance/clockCustomColor").toString(),
                 QStringLiteral("#ffaa33"));
        QCOMPARE(snapshot.value("Appearance/foregroundAsset").toString(), fg);
        QCOMPARE(snapshot.value("Appearance/depthBackground").toString(), bg);

        settings.resetClockCanvas();
        QCOMPARE(settings.value("desktop.clockEnabled").toBool(), true);
        QCOMPARE(settings.value("lockscreen.clockLayout").toString(), QStringLiteral("horizontal"));
        QCOMPARE(settings.value("lockscreen.clockParts").toString(), QStringLiteral("[]"));
        QCOMPARE(settings.value("lockscreen.clockX").toInt(), 500);
        QCOMPARE(settings.value("lockscreen.clockY").toInt(), 225);
    }
};
QTEST_MAIN(ClockFontTest)
#include "test_clock_fonts.moc"
