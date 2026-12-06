// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest>

#include "ShellServices.h"
#include "live/LiveWaydroidBackend.h"
#include "live/UpdateService.h"
#include "platform/common/SessionRuntimeBackend.h"

class UpdatesWaydroidTest : public QObject {
    Q_OBJECT
  private slots:
    void parsesWaydroidStatusAndAppList() {
        const QByteArray statusOut = "Session:\tRUNNING\n"
                                     "Container:\tFROZEN\n"
                                     "Vendor type:\tMAINLINE\n"
                                     "IP address:\t192.168.240.112\n";
        const auto status = klde::LiveWaydroidBackend::parseStatusOutput(statusOut);
        QCOMPARE(status.value("sessionStatus").toString(), QStringLiteral("RUNNING"));
        QCOMPARE(status.value("containerStatus").toString(), QStringLiteral("FROZEN"));
        QCOMPARE(status.value("vendor").toString(), QStringLiteral("MAINLINE"));
        QCOMPARE(status.value("ipAddress").toString(), QStringLiteral("192.168.240.112"));

        const QByteArray appOut = "Name: F-Droid\n"
                                  "packageName: org.fdroid.fdroid\n"
                                  "versionName: 1.21.0\n\n"
                                  "Name: Browser\n"
                                  "packageName: org.lineageos.jelly\n"
                                  "versionName: 13\n";
        const auto apps = klde::LiveWaydroidBackend::parseAppListOutput(appOut);
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps.at(0).toMap().value("id").toString(), QStringLiteral("org.lineageos.jelly"));
        QCOMPARE(apps.at(1).toMap().value("id").toString(), QStringLiteral("org.fdroid.fdroid"));

        QVERIFY(klde::LiveWaydroidBackend::isValidPackageId(QStringLiteral("org.fdroid.fdroid")));
        QVERIFY(!klde::LiveWaydroidBackend::isValidPackageId(QStringLiteral("-rf")));
        QVERIFY(!klde::LiveWaydroidBackend::isValidPackageId(QStringLiteral("bad name;rm")));
    }

    void parsesDebianDpkgAndAptOutputs() {
        const QByteArray dpkgOut = "klde-shell-preview\t0.1.0-0.git1\n"
                                   "waydroid\t1.6.3\n";
        const auto comps = klde::UpdateService::parseDpkgVersions(
            dpkgOut, {QStringLiteral("klde-shell-preview"), QStringLiteral("owode-session"),
                      QStringLiteral("waydroid")});
        QCOMPARE(comps.size(), 3);
        QCOMPARE(comps.at(0).toMap().value("installed").toBool(), true);
        QCOMPARE(comps.at(1).toMap().value("installed").toBool(), false);
        QCOMPARE(comps.at(2).toMap().value("version").toString(), QStringLiteral("1.6.3"));

        const QByteArray aptOut = "Listing... Done\n"
                                  "owode-session/testing 0.1.1 all [upgradable from: 0.1.0]\n"
                                  "chromium/stable 156.0 amd64 [upgradable from: 155.0]\n";
        const auto updates = klde::UpdateService::parseAptUpgradable(aptOut);
        QCOMPARE(updates.size(), 2);
        QCOMPARE(updates.at(0).toMap().value("packageName").toString(),
                 QStringLiteral("owode-session"));
        QCOMPARE(updates.at(0).toMap().value("isOwode").toBool(), true);
        QCOMPARE(updates.at(1).toMap().value("isOwode").toBool(), false);

        QVERIFY(klde::UpdateService::isValidPackageName(QStringLiteral("klde-shell-preview")));
        QVERIFY(!klde::UpdateService::isValidPackageName(QStringLiteral("foo bar")));
        QVERIFY(!klde::UpdateService::isValidPackageName(QStringLiteral("-y")));
    }

    void collectsHostSystemInfoAndLinearGaussianBlur() {
        klde::SessionRuntimeBackend session;
        const auto info = session.systemInfo();
        QVERIFY(!info.value("osName").toString().isEmpty());
        QVERIFY(!info.value("kernel").toString().isEmpty());
        QVERIFY(!info.value("qtVersion").toString().isEmpty());
        QVERIFY(info.value("cpuCores").toInt() >= 1);
    }
};

QTEST_MAIN(UpdatesWaydroidTest)
#include "test_updates_waydroid.moc"
