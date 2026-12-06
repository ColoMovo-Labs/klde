// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/ShellSettings.h"
#include "settings/TodoStore.h"

#include <QFile>
#include <QImage>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using klde::ShellSettings;

class SettingsTest : public QObject {
    Q_OBJECT
  private slots:
    void todosSurviveRestartAndIndependentWrites() {
        QTemporaryDir storage;
        QVERIFY(storage.isValid());
        const auto path = storage.filePath("todos.json");
        klde::TodoStore first, second;
        first.open(path);
        second.open(path);
        QVERIFY(first.add(QStringLiteral("中文待办")));
        QVERIFY(second.add(QStringLiteral("Copy complete"), QStringLiteral("Files")));
        QVERIFY(second.add(QStringLiteral("Copy complete"), QStringLiteral("Files")));
        QCOMPARE(second.entries().size(), 2);
        const auto id = first.entries().constFirst().toMap().value("id").toString();
        QVERIFY(first.setDone(id, true));
        klde::TodoStore restored;
        restored.open(path);
        QCOMPARE(restored.entries().size(), 2);
        QVERIFY(restored.entries().constLast().toMap().value("done").toBool());
        QVERIFY(restored.remove(id));
        first.open(path);
        QCOMPARE(first.entries().size(), 1);
        QCOMPARE(first.entries().constFirst().toMap().value("source").toString(), QString("Files"));
    }

    void unreadableTodoFileIsPreserved() {
        QTemporaryDir storage;
        QVERIFY(storage.isValid());
        QFile file(storage.filePath("todos.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("invalid json"), 12);
        file.close();
        klde::TodoStore todos;
        todos.open(file.fileName());
        QVERIFY(!todos.writable());
        QVERIFY(!todos.add(QStringLiteral("New item")));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("invalid json"));
    }
    void dockLogoImportCopiesAndPersistsTheImage() {
        QTemporaryDir source, storage;
        const auto original = source.filePath("logo.png");
        QImage logo(80, 40, QImage::Format_ARGB32);
        logo.fill(QColor(30, 150, 220, 128));
        QVERIFY(logo.save(original));
        ShellSettings settings;
        QVERIFY(!settings.importDockLogo(QUrl::fromLocalFile(original)));
        QVERIFY(settings.enablePersistence(storage.path()));
        QVERIFY(settings.importDockLogo(QUrl::fromLocalFile(original)));
        const auto selected = QUrl(settings.value("dock.logoSource").toString());
        QVERIFY(selected.toLocalFile().startsWith(storage.path() + "/dock-logos/"));
        QVERIFY(QFile::remove(original));
        QImage copy(selected.toLocalFile());
        QVERIFY(!copy.isNull());
        QCOMPARE(copy.pixelColor(0, 0), logo.pixelColor(0, 0));
        ShellSettings restored;
        QVERIFY(restored.enablePersistence(storage.path()));
        QCOMPARE(restored.value("dock.logoSource"), settings.value("dock.logoSource"));
        QVERIFY(!restored.importDockLogo(QUrl("https://example.com/logo.png")));
        restored.reset("dock.logoSource");
        QVERIFY(restored.value("dock.logoSource").toString().isEmpty());
    }

    void memoryOnlyByDefault() {
        ShellSettings settings;
        QVERIFY(!settings.persistent());
        QVERIFY(settings.path().isEmpty());
        QCOMPARE(settings.value("appearance.accent").toString(), QStringLiteral("auto"));
        QVERIFY(settings.setValue("appearance.accent", QStringLiteral("teal")));
        QCOMPARE(settings.value("appearance.accent").toString(), QStringLiteral("teal"));
        // Per-scene overrides are unset until stored.
        QVERIFY(!settings.value("scenes.balanced.motion").isValid());
    }

    void rejectsValuesOutsideTheSchema() {
        ShellSettings settings;
        QSignalSpy changed(&settings, &ShellSettings::changed);
        QVERIFY(!settings.setValue("appearance.accent", QStringLiteral("neon")));
        QVERIFY(!settings.setValue("appearance.accent", 3));
        QVERIFY(!settings.setValue("ribbon.margin", 400));
        QVERIFY(!settings.setValue("ribbon.margin", 4.5));
        QVERIFY(!settings.setValue("ribbon.enabled", QStringLiteral("true")));
        QVERIFY(!settings.setValue("unknown.key", true));
        QCOMPARE(changed.count(), 0);
        QVERIFY(settings.setValue("ribbon.margin", 24.0));
        QCOMPARE(settings.value("ribbon.margin").metaType().id(), QMetaType::Int);
        QCOMPARE(changed.count(), 1);
        QVERIFY(settings.setValue("ribbon.margin", 24));
        QCOMPARE(changed.count(), 1);
    }

    void persistsAndReloads() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        {
            ShellSettings settings;
            QVERIFY(settings.enablePersistence(directory.path()));
            QVERIFY(settings.persistent());
            QVERIFY(settings.setValue("appearance.wallpaper", QStringLiteral("quiet")));
            QVERIFY(settings.setValue("ribbon.compact", true));
            QVERIFY(settings.setValue("scenes.balanced.motion", 0));
            QVERIFY(settings.setValue("weather.city", QStringLiteral("Fixture Harbour")));
            QVERIFY(settings.setValue("weather.language", QStringLiteral("zh")));
            QVERIFY(settings.setValue("weather.onlineConsent", true));
        }
        QSettings file(directory.filePath("shell.conf"), QSettings::IniFormat);
        QCOMPARE(file.value("meta/version").toInt(), ShellSettings::CurrentVersion);
        QCOMPARE(file.value("appearance/wallpaper").toString(), QStringLiteral("quiet"));
        ShellSettings reloaded;
        QVERIFY(reloaded.enablePersistence(directory.path()));
        QCOMPARE(reloaded.value("appearance.wallpaper").toString(), QStringLiteral("quiet"));
        QCOMPARE(reloaded.value("ribbon.compact").toBool(), true);
        QCOMPARE(reloaded.value("ribbon.compact").metaType().id(), QMetaType::Bool);
        QCOMPARE(reloaded.value("scenes.balanced.motion").toInt(), 0);
        QCOMPARE(reloaded.value("weather.city").toString(), QStringLiteral("Fixture Harbour"));
        QCOMPARE(reloaded.value("weather.language").toString(), QStringLiteral("zh"));
        QVERIFY(reloaded.value("weather.onlineConsent").toBool());
        QVERIFY(reloaded.setValue("weather.onlineConsent", false));
        ShellSettings revoked;
        QVERIFY(revoked.enablePersistence(directory.path()));
        QVERIFY(!revoked.value("weather.onlineConsent").toBool());
        reloaded.reset("scenes.balanced.motion");
        QVERIFY(!reloaded.value("scenes.balanced.motion").isValid());
        QSettings after(directory.filePath("shell.conf"), QSettings::IniFormat);
        QVERIFY(!after.contains("scenes/balanced/motion"));
    }

    void migratesUnversionedFilesAndDropsInvalidValues() {
        QTemporaryDir directory;
        {
            QSettings legacy(directory.filePath("shell.conf"), QSettings::IniFormat);
            legacy.setValue("appearance/accent", "lilac");
            legacy.setValue("ribbon/margin", "999");
        }
        ShellSettings settings;
        QVERIFY(settings.enablePersistence(directory.path()));
        QCOMPARE(settings.value("appearance.accent").toString(), QStringLiteral("lilac"));
        QCOMPARE(settings.value("ribbon.margin").toInt(), 16);
        QSettings file(directory.filePath("shell.conf"), QSettings::IniFormat);
        QCOMPARE(file.value("meta/version").toInt(), ShellSettings::CurrentVersion);
        QVERIFY(!file.contains("ribbon/margin"));
    }

    void neverOverwritesANewerSchema() {
        QTemporaryDir directory;
        {
            QSettings newer(directory.filePath("shell.conf"), QSettings::IniFormat);
            newer.setValue("meta/version", ShellSettings::CurrentVersion + 1);
            newer.setValue("appearance/accent", "apricot");
            newer.setValue("future/key", "kept");
        }
        ShellSettings settings;
        settings.enablePersistence(directory.path());
        QVERIFY(settings.readOnly());
        QVERIFY(!settings.persistent());
        QCOMPARE(settings.value("appearance.accent").toString(), QStringLiteral("apricot"));
        QVERIFY(settings.setValue("appearance.accent", QStringLiteral("teal")));
        QSettings file(directory.filePath("shell.conf"), QSettings::IniFormat);
        QCOMPARE(file.value("appearance/accent").toString(), QStringLiteral("apricot"));
        QCOMPARE(file.value("future/key").toString(), QStringLiteral("kept"));
        QCOMPARE(file.value("meta/version").toInt(), ShellSettings::CurrentVersion + 1);
    }

    void lockerReceivesOnlyEffectiveAppearance() {
        ShellSettings settings;
        QVERIFY(!settings.publishLockAppearance(true, true, 2, false));
        QTemporaryDir directory;
        QVERIFY(settings.enablePersistence(directory.path()));
        QVERIFY(settings.publishLockAppearance(true, true, 3, true));
        QSettings file(directory.filePath("lockscreen.conf"), QSettings::IniFormat);
        QCOMPARE(file.value("Appearance/transparencyEnabled").toBool(), true);
        QCOMPARE(file.value("Appearance/blurQuality").toInt(), 3);
        QCOMPARE(file.value("Appearance/darkMode").toBool(), true);
        QVERIFY(settings.publishLockAppearance(false, false, 1, false));
        file.sync();
        QCOMPARE(file.value("Appearance/transparencyEnabled").toBool(), false);
        QCOMPARE(file.value("Appearance/blurEnabled").toBool(), false);
        QCOMPARE(file.value("Appearance/clockStyle").toString(), QStringLiteral("android"));
        QCOMPARE(file.value("Appearance/clockLayout").toString(), QStringLiteral("horizontal"));
        QCOMPARE(file.value("Appearance/clockParts").toString(), QStringLiteral("[]"));
        QCOMPARE(file.value("Appearance/depthBackground").toString(), QString());
        QCOMPARE(file.allKeys().size(), 26);
        for (const QString &key : file.allKeys())
            QVERIFY(key.startsWith(QStringLiteral("Appearance/")));
        QVERIFY(!settings.setValue("lockscreen.clockStyle", "unknown"));
        QVERIFY(!settings.setValue("lockscreen.clockLayout", "diagonal"));
        QVERIFY(!settings.setValue("lockscreen.clockAlign", "justified"));
        QVERIFY(!settings.setValue("lockscreen.clockFontSource", "https://example.com/font.ttf"));
        QVERIFY(!settings.publishLockAppearance(true, true, 99, true));
        file.sync();
        QCOMPARE(file.value("Appearance/blurQuality").toInt(), 1);
    }

    void keysDefinedLaterAreLoaded() {
        QTemporaryDir directory;
        {
            QSettings file(directory.filePath("shell.conf"), QSettings::IniFormat);
            file.setValue("meta/version", ShellSettings::CurrentVersion);
            file.setValue("shortcuts/shell/launcher", "Meta+Space");
        }
        ShellSettings settings;
        QVERIFY(settings.enablePersistence(directory.path()));
        settings.define("shortcuts.shell.launcher", QMetaType::fromType<QString>(),
                        QStringLiteral("Ctrl+Alt+Space"));
        settings.define("shortcuts.shell.notifications", QMetaType::fromType<QString>(),
                        QStringLiteral("Meta+N"));
        QCOMPARE(settings.value("shortcuts.shell.launcher").toString(),
                 QStringLiteral("Meta+Space"));
        QCOMPARE(settings.value("shortcuts.shell.notifications").toString(),
                 QStringLiteral("Meta+N"));
    }
};

QTEST_GUILESS_MAIN(SettingsTest)
#include "test_settings.moc"
