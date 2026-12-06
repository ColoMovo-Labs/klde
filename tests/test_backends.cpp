// SPDX-License-Identifier: GPL-3.0-or-later
#include "backends/BlurBackend.h"
#include "backends/KWinWindowManagerBackend.h"
#include "backends/MockSystemBackend.h"
#include "backends/MockWindowManagerBackend.h"
#include "backends/PresentationBackends.h"
#include "models/ApplicationModel.h"
#include "platform/common/SessionRuntimeBackend.h"
#include "status/StatusModuleRegistry.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {
// Fixed window list for the dock overlap contract.
class FixedWindows final : public klde::WindowManagerBackend {
  public:
    QVariantList items;
    QVariantList workspaces() const override { return {}; }
    QVariantList windows() const override { return items; }
    QString activeWorkspace() const override { return QStringLiteral("one"); }
    QVariantMap capabilities() const override { return {}; }
    bool activateWorkspace(const QString &) override { return false; }
    bool setWorkspaceLayout(const QString &, LayoutMode) override { return false; }
    bool setWindowFloating(const QString &, bool) override { return false; }
    bool moveWindow(const QString &, const QString &) override { return false; }
    bool applyWindowRule(const klde::WindowRule &) override { return false; }
};
QVariantMap window(const QString &workspace, const QRectF &geometry, bool minimized = false) {
    return {{"workspaceId", workspace},
            {"workspaceIds", QStringList{workspace}},
            {"minimized", minimized},
            {"geometry", geometry.isValid() ? QVariant(geometry) : QVariant()}};
}
} // namespace

class BackendTest final : public QObject {
    Q_OBJECT
  private slots:
    void ribbonRestoresPreferencesWithoutChangingTheCanonicalGroups() {
        klde::StatusModuleRegistry registry;
        QVERIFY(registry.restoreLayout(R"([
            {"id":"date","section":2,"group":"connectivity","enabled":true},
            {"id":"input","section":0,"group":"context","enabled":false},
            {"id":"notifications","section":2,"group":"session","enabled":false},
            {"id":"memory","section":0,"group":"context","enabled":true},
            {"id":"battery","section":0,"group":"context","enabled":false}
        ])"));
        QStringList groups;
        for (const auto &item : registry.modules()) {
            const auto module = item.toMap();
            const auto group = module.value("group").toString();
            if (!groups.contains(group))
                groups.append(group);
            if (module.value("required").toBool())
                QVERIFY(module.value("enabled").toBool());
            if (module.value("id") == QStringLiteral("battery"))
                QVERIFY(!module.value("enabled").toBool());
        }
        QCOMPARE(groups, QStringList({"workspaces", "notifications", "context", "temporal", "input",
                                      "telemetry", "connectivity", "tray", "power"}));
        QVERIFY(!registry.setVisible("notifications", false));
        QVERIFY(!registry.move("input", 1));
        const auto layout = registry.saveLayout();
        klde::StatusModuleRegistry restored;
        QVERIFY(restored.restoreLayout(layout));
        QCOMPARE(restored.modules(), registry.modules());
        QVERIFY(!restored.restoreLayout(R"([{"id":"time","enabled":"false"}])"));
        QCOMPARE(restored.saveLayout(), layout);

        // Moving modules across a multi-item group, swapping whole groups, and
        // swapping non-required modules between Left/Right sections should
        // round-trip cleanly across saves.
        QVERIFY(registry.move("audio", -1));
        QVERIFY(registry.moveGroup("telemetry", 1));
        QVERIFY(registry.setSection("battery", 0));
        QVERIFY(!registry.setSection("network", 0)); // required stays locked
        const auto customLayout = registry.saveLayout();
        klde::StatusModuleRegistry customRestored;
        QVERIFY(customRestored.restoreLayout(customLayout));
        QCOMPARE(customRestored.modules(), registry.modules());
    }
    void dockOverlapCountsOnlyVisibleWindowsOnTheActiveWorkspace() {
        FixedWindows manager;
        const QRectF dock(600, 1000, 400, 64);
        manager.items = {window("two", {0, 0, 1920, 1080}), window("one", {0, 0, 1920, 1080}, true),
                         window("one", {}), window("one", {100, 100, 800, 600})};
        QVERIFY(!manager.windowOverlaps(dock));
        manager.items.append(window("one", {500, 500, 600, 520}));
        QVERIFY(manager.windowOverlaps(dock));
        klde::MockWindowManagerBackend mock;
        QVERIFY(!mock.windowOverlaps(dock));
    }
    void quickSettingsClampAndRejectInvalidState() {
        klde::MockSystemBackend system;
        QSignalSpy osd(&system, &klde::SystemBackend::osdRequested);
        system.setVolume(150);
        QCOMPARE(system.volume(), 100);
        QCOMPARE(osd.count(), 1);
        system.setVolume(100);
        QCOMPARE(osd.count(), 1);
        system.setBrightness(-10);
        QCOMPARE(system.brightness(), 0);
        system.setPowerProfile(QStringLiteral("unknown"));
        QCOMPARE(system.powerProfile(), QStringLiteral("Balanced"));
        QVERIFY(!system.requestSessionAction(QStringLiteral("arbitrary-command")));
    }
    void searchAndActivationKeepStableApplicationIds() {
        klde::ApplicationModel apps;
        klde::ApplicationFilterModel search(&apps);
        search.setQuery(QStringLiteral("  TERMINAL  "));
        QCOMPARE(search.count(), 1);
        QCOMPARE(search.idAt(0), QStringLiteral("terminal"));
        QVERIFY(search.idAt(-1).isEmpty());
        QVERIFY(!apps.activate(QStringLiteral("unknown")));
        search.setQuery(QStringLiteral("no-such-application"));
        QCOMPARE(search.count(), 0);
    }
    void workspaceRequestsDoNotSilentlyAcceptUnsupportedOperations() {
        klde::MockWindowManagerBackend manager;
        QVERIFY(!manager.activateWorkspace(QStringLiteral("unknown")));
        QCOMPARE(manager.activeWorkspace(), QStringLiteral("workspace-1"));
        QVERIFY(manager.activateWorkspace(QStringLiteral("workspace-3")));
        QVERIFY(!manager.setWorkspaceLayout(
            QStringLiteral("workspace-3"), static_cast<klde::WindowManagerBackend::LayoutMode>(3)));
        QVERIFY(manager.setWindowFloating(QStringLiteral("demo-terminal"), false));
        QVERIFY(!manager.windows().first().toMap().value("floating").toBool());
    }
    void oldScrollingWorkspacesUpgradeToClassicTiling() {
        QTemporaryDir config;
        QVERIFY(config.isValid());
        const auto previousConfig = qgetenv("XDG_CONFIG_HOME");
        const auto restore = qScopeGuard([previousConfig] {
            if (previousConfig.isNull())
                qunsetenv("XDG_CONFIG_HOME");
            else
                qputenv("XDG_CONFIG_HOME", previousConfig);
        });
        qputenv("XDG_CONFIG_HOME", config.path().toUtf8());
        QVERIFY(QDir(config.path()).mkdir("owode"));
        QFile layouts(config.filePath("owode/layouts.json"));
        QVERIFY(layouts.open(QIODevice::WriteOnly));
        const QString tiledId = QStringLiteral("6ff72601-86a2-443f-aef1-5c7cc46ee513");
        const QString floatingId = QStringLiteral("1d5148fb-56f9-49c8-b19f-93fd13903121");
        const QJsonObject legacyPolicy{{tiledId, 3}, {floatingId, 0}};
        QVERIFY(layouts.write(QJsonDocument(legacyPolicy).toJson()) > 0);
        layouts.close();

        klde::KWinWindowManagerBackend manager;
        QVERIFY(layouts.open(QIODevice::ReadOnly));
        const auto policy = QJsonDocument::fromJson(layouts.readAll()).object();
        QCOMPARE(policy.value(tiledId).toInt(),
                 int(klde::WindowManagerBackend::ClassicTiling));
        QCOMPARE(policy.value(floatingId).toInt(-1),
                 int(klde::WindowManagerBackend::Floating));
    }
    void blurNeverClaimsUnownedContentSupport() {
        klde::PreviewBlurBackend blur;
        blur.setQuality(klde::BlurBackend::Medium);
        QCOMPARE(blur.strategyFor(true), klde::BlurBackend::OpaqueFallback);
        blur.setGraphicsAvailable(true);
        QCOMPARE(blur.strategyFor(true), klde::BlurBackend::OwnedContentGpu);
        QCOMPARE(blur.strategyFor(false), klde::BlurBackend::OpaqueFallback);
        blur.setRenderingAllowed(false);
        QCOMPARE(blur.strategyFor(true), klde::BlurBackend::OpaqueFallback);
        QVERIFY(!blur.nativeAvailable());
    }
    void disconnectedKwinAdapterNeverInventsWindowsOrAcceptsCallbacks() {
        klde::KWinWindowManagerBackend manager;
        QVERIFY(!manager.capabilities().value("mock").toBool());
        QVERIFY(!manager.capabilities().value("available").toBool());
        QVERIFY(manager.workspaces().isEmpty());
        QVERIFY(manager.windows().isEmpty());
        QVERIFY(!manager.snapshot("untrusted", "{\"schema\":1,\"sequence\":1}"));
        QVERIFY(!manager.activateWindow("made-up"));
        QVERIFY(!manager.activateWorkspace("workspace-1"));
        QVERIFY(!manager.moveWindow("made-up", "workspace-1"));
        QVERIFY(!manager.closeWindow("made-up"));
        manager.commandFinished("untrusted", "arbitrary-script", true);
        QVERIFY(manager.windows().isEmpty());
    }
    void sessionProbeReportsEnvironmentWithoutClaimingMockIntegration() {
        klde::SessionRuntimeBackend session;
        const auto capabilities = session.capabilities();
        QCOMPARE(capabilities.value("mock").toBool(), false);
        QCOMPARE(capabilities.value("wayland").toBool(), session.waylandSession());
        QCOMPARE(capabilities.value("kwinService").toBool(), session.kwinService());
        QVERIFY(!session.diagnostic().isEmpty());
    }
    void anOrdinaryPreviewCannotLogOutTheUser() {
        klde::SessionRuntimeBackend session;
        const QSignalSpy logout(&session, &klde::SessionRuntimeBackend::logoutRequested);
        QVERIFY(!session.managed());
        QVERIFY(!session.logout());
        QCOMPARE(logout.count(), 0);
    }
    void systemClockUsesCivilTimeWithoutInventingLocationOrWeather() {
        const auto before = QDateTime::fromString("2026-12-31T23:59:00+09:00", Qt::ISODate);
        const auto after = before.addSecs(60);
        const auto reading = klde::SystemTimeBackend::readingAt(before);
        QCOMPARE(reading.value("timeText").toString(), QString("23:59"));
        QCOMPARE(reading.value("dateTime").toString(), before.toString(Qt::ISODate));
        QCOMPARE(klde::SystemTimeBackend::readingAt(after).value("timeText").toString(),
                 QString("00:00"));
        QCOMPARE(after.date(), QDate(2027, 1, 1));
        QVERIFY(!reading.value("mock").toBool());
        QVERIFY(!reading.value("weatherAvailable").toBool());
        const auto astronomy = reading.value("astronomy").toMap();
        QVERIFY(astronomy.value("available").toBool());
        QVERIFY(!astronomy.value("simulated").toBool());
        QVERIFY(!astronomy.value("eventsAvailable").toBool());
        QCOMPARE(reading.value("season").toString(), QString("unavailable"));
        klde::SystemTimeBackend clock;
        const auto observed =
            QDateTime::fromString(clock.reading().value("dateTime").toString(), Qt::ISODate);
        QVERIFY(qAbs(observed.secsTo(QDateTime::currentDateTime())) <= 2);
    }
    void lunarEstimateTracksRealNewAndFullMoonsAcrossTimeZones() {
        // NASA phase table, 2001-01-09 20:24 UT full and 2001-01-24 13:07 UT new.
        const auto full = QDateTime::fromString("2001-01-09T20:24:00Z", Qt::ISODate);
        const auto newMoon = QDateTime::fromString("2001-01-24T13:07:00Z", Qt::ISODate);
        const auto fullReading =
            klde::SystemTimeBackend::readingAt(full).value("astronomy").toMap();
        const auto newReading =
            klde::SystemTimeBackend::readingAt(newMoon).value("astronomy").toMap();
        QCOMPARE(fullReading.value("moonPhase").toString(), QString("full"));
        QVERIFY(fullReading.value("moonIllumination").toDouble() > 0.98);
        QCOMPARE(newReading.value("moonPhase").toString(), QString("new"));
        QVERIFY(newReading.value("moonIllumination").toDouble() < 0.02);
        QCOMPARE(klde::SystemTimeBackend::readingAt(full.toOffsetFromUtc(8 * 3600))
                     .value("astronomy")
                     .toMap(),
                 fullReading);
    }
    void systemClockActuallyTicksAndCatchesUpAfterResume() {
        auto now = QDateTime::fromString("2026-11-01T10:59:59.980+08:00", Qt::ISODateWithMs);
        klde::SystemTimeBackend clock([&now] { return now; });
        QSignalSpy changes(&clock, &klde::TimeBackend::changed);
        QCOMPARE(clock.reading().value("timeText").toString(), QString("10:59"));
        now = now.addMSecs(20);
        QTRY_COMPARE(clock.reading().value("timeText").toString(), QString("11:00"));
        QVERIFY(changes.count() >= 1);
        now = now.addSecs(12 * 60 * 60);
        clock.prepareForSleep(false);
        QCOMPARE(clock.reading().value("timeText").toString(), QString("23:00"));
        QCOMPARE(clock.reading().value("phase").toString(), QString("starry-night"));
    }
};
QTEST_GUILESS_MAIN(BackendTest)
#include "test_backends.moc"
