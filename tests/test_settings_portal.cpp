// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsPortal.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class SettingsPortalTest : public QObject {
    Q_OBJECT
    uint m_seenColor = 999;
  private slots:
    void preferenceChanged(const QString &nameSpace, const QString &key,
                           const QDBusVariant &value) {
        if (nameSpace == "org.freedesktop.appearance" && key == "color-scheme")
            m_seenColor = value.variant().toUInt();
    }
    void headlessBackendPublishesTypedPreferencesAndTracksAtomicUpdates() {
        klde::registerPortalTypes();
        QTemporaryDir directory;
        QSettings colors(directory.filePath("kdeglobals"), QSettings::IniFormat);
        colors.setValue("ColorScheme", "owoDE-Dark");
        colors.setValue("KDE/AnimationDurationFactor", 0.0);
        colors.sync();
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.insert("XDG_CONFIG_HOME", directory.path());
        for (const auto *key :
             {"DISPLAY", "WAYLAND_DISPLAY", "QT_QPA_PLATFORM", "QT_QPA_PLATFORMTHEME"})
            environment.remove(key);
        QProcess process;
        process.setProcessEnvironment(environment);
        process.start(QStringLiteral(OWODE_SETTINGS_PORTAL_BIN));
        QVERIFY(process.waitForStarted(2000));
        auto bus = QDBusConnection::sessionBus();
        const auto service = QStringLiteral("org.freedesktop.impl.portal.desktop.owode");
        QTRY_VERIFY_WITH_TIMEOUT(bus.interface()->isServiceRegistered(service).value(), 5000);
        QDBusInterface portal(service, "/org/freedesktop/portal/desktop",
                              "org.freedesktop.impl.portal.Settings", bus);
        QVERIFY(portal.isValid());
        QVERIFY(bus.connect(service, "/org/freedesktop/portal/desktop",
                            "org.freedesktop.impl.portal.Settings", "SettingChanged", this,
                            SLOT(preferenceChanged(QString, QString, QDBusVariant))));
        const auto read = [&portal](const QString &key) {
            const QDBusReply<QDBusVariant> result =
                portal.call("Read", "org.freedesktop.appearance", key);
            return result.isValid() ? result.value().variant().toUInt() : 999u;
        };
        QCOMPARE(read("color-scheme"), 1u);
        QCOMPARE(read("reduced-motion"), 1u);
        const QDBusReply<QDBusVariant> gnomeScheme =
            portal.call("Read", "org.gnome.desktop.interface", "color-scheme");
        QVERIFY(gnomeScheme.isValid());
        QCOMPARE(gnomeScheme.value().variant().toString(), QStringLiteral("prefer-dark"));
        const QDBusReply<klde::PortalSettings> all =
            portal.call("ReadAll", QStringList{"org.freedesktop.*"});
        QVERIFY2(all.isValid(), qPrintable(all.error().message()));
        QCOMPARE(all.value().value("org.freedesktop.appearance").value("color-scheme").toUInt(),
                 1u);
        QVERIFY(!all.value().contains("org.gnome.desktop.interface"));
        const QDBusReply<klde::PortalSettings> wildcardAll =
            portal.call("ReadAll", QStringList{"*"});
        QVERIFY(wildcardAll.isValid());
        QCOMPARE(wildcardAll.value()
                     .value("org.gnome.desktop.interface")
                     .value("color-scheme")
                     .toString(),
                 QStringLiteral("prefer-dark"));
        QCOMPARE(
            wildcardAll.value().value("org.gnome.desktop.interface").value("gtk-theme").toString(),
            QStringLiteral("Adwaita"));
        const QDBusReply<QDBusVariant> missing = portal.call("Read", "org.example", "secret");
        QVERIFY(!missing.isValid());
        colors.setValue("ColorScheme", "owoDE-Light");
        colors.setValue("KDE/AnimationDurationFactor", 1.0);
        colors.sync();
        QTRY_COMPARE(read("color-scheme"), 2u);
        QTRY_COMPARE(m_seenColor, 2u);
        QTRY_COMPARE(read("reduced-motion"), 0u);
        const QDBusReply<QDBusVariant> lightGnome =
            portal.call("Read", "org.gnome.desktop.interface", "color-scheme");
        QVERIFY(lightGnome.isValid());
        QCOMPARE(lightGnome.value().variant().toString(), QStringLiteral("prefer-light"));
        colors.setValue("ColorScheme", "owoDE-Dark");
        colors.sync();
        QTRY_COMPARE(read("color-scheme"), 1u);
        QTRY_COMPARE(m_seenColor, 1u);
        process.terminate();
        if (!process.waitForFinished(2000)) {
            process.kill();
            process.waitForFinished(1000);
        }
    }
};
QTEST_GUILESS_MAIN(SettingsPortalTest)
#include "test_settings_portal.moc"
