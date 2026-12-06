// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellServices.h"
#include "mock/SystemStateModel.h"
#include "models/NotificationModel.h"
#include "status/StatusModuleRegistry.h"
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
class VisualLabTest final : public QObject {
    Q_OBJECT
  private slots:
    void temporalCacheAndOptionalAppContracts() {
        klde::ShellServices shell(nullptr);
        QVERIFY(shell.mockScenarios()->apply("starry-night"));
        QCOMPARE(shell.time()->reading().value("phase").toString(), QStringLiteral("starry-night"));
        QCOMPARE(shell.time()->reading().value("season").toString(), QStringLiteral("winter"));
        QVERIFY(!shell.time()->reading().value("moonVisible").toBool());
        QVERIFY(shell.time()->reading().value("astronomy").toMap().value("simulated").toBool());
        QVERIFY(shell.state()->advanceMinutes(1));
        QCOMPARE(shell.time()->reading().value("timeText").toString(), QStringLiteral("22:21"));
        QVERIFY(shell.mockScenarios()->apply("wallpaper-depth-enabled"));
        QCOMPARE(shell.wallpaperEffects()->state().value("effectiveMode").toString(),
                 QStringLiteral("depth"));
        QVERIFY(shell.state()->requestValue("powerScene", QStringLiteral("power-saver")));
        QCOMPARE(shell.wallpaperEffects()->state().value("effectiveMode").toString(),
                 QStringLiteral("normal"));
        QCOMPARE(shell.state()->value("wallpaperEffects.mode").toString(), QStringLiteral("depth"));
        QVERIFY(shell.state()->requestValue("powerScene", QStringLiteral("balanced")));
        QCOMPARE(shell.wallpaperEffects()->state().value("effectiveMode").toString(),
                 QStringLiteral("depth"));
        QVERIFY(shell.state()->requestValue("appearance.wallpaper", QStringLiteral("abstract")));
        QVERIFY(!shell.wallpaperEffects()->state().value("cacheValid").toBool());
        QVERIFY(!shell.wallpaperEffects()->regeneratePreview());
        QVERIFY(shell.wallpaperEffects()->state().value("foregroundAsset").toString().isEmpty());
        QVERIFY(shell.mockScenarios()->apply("segmentation-failed"));
        QCOMPARE(shell.wallpaperEffects()->state().value("effectiveMode").toString(),
                 QStringLiteral("normal"));
        QVERIFY(!shell.state()->requestValue("wallpaperEffects.blurStrength", 4));
        QVERIFY(!shell.waydroid()->setRunning(true));
        const int linuxApps = shell.applications()->rowCount();
        QVERIFY(shell.mockScenarios()->apply("waydroid-ready"));
        QCOMPARE(shell.applications()->rowCount(), linuxApps + 1);
        QCOMPARE(
            shell.applications()
                ->data(shell.applications()->index(linuxApps), klde::ApplicationModel::OriginRole)
                .toString(),
            QStringLiteral("android"));
        QVERIFY(shell.launch(QStringLiteral("android-sketch")));
        QVERIFY(shell.waydroid()->setRunning(false));
        QVERIFY(!shell.launch(QStringLiteral("android-sketch")));
        QVERIFY(shell.state()->requestValue("waydroid.available", false));
        QCOMPARE(shell.applications()->rowCount(), linuxApps);
        QCOMPARE(shell.applications()->activeId(), QStringLiteral("desktop"));
    }
    void depthLayersImportIndependentlyAndRetainTheLastValidImage() {
        klde::ShellServices shell(nullptr);
        QTemporaryDir originals;
        QVERIFY(originals.isValid());
        const auto localFile = [&originals](const QString &name) {
            return QUrl::fromLocalFile(originals.filePath(name));
        };
        const auto background = localFile(QStringLiteral("background.png"));
        const auto foreground = localFile(QStringLiteral("foreground.png"));
        QImage image(24, 18, QImage::Format_ARGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(background.toLocalFile()));
        image.setPixelColor(0, 0, Qt::transparent);
        QVERIFY(image.save(foreground.toLocalFile()));

        auto *effects = shell.wallpaperEffects();
        effects->importDepthLayer(false, background);
        QTRY_VERIFY(!effects->state().value("depthBusy").toBool());
        const auto backgroundCopy = QUrl(effects->state().value("customBackground").toString());
        QVERIFY(backgroundCopy.isLocalFile());
        QVERIFY(QFile::remove(background.toLocalFile()));
        QVERIFY(!QImage(backgroundCopy.toLocalFile()).isNull());

        effects->importDepthLayer(true, foreground);
        QTRY_COMPARE(shell.state()->value("wallpaperEffects.mode").toString(),
                     QStringLiteral("depth"));
        QVERIFY(shell.state()->value("appearance.ambient").toBool());
        const auto foregroundCopy = QUrl(effects->state().value("customForeground").toString());
        const QImage saved(foregroundCopy.toLocalFile());
        QVERIFY(!saved.isNull());
        QCOMPARE(saved.pixelColor(0, 0).alpha(), 0);
        QCOMPARE(saved.pixelColor(1, 0), QColor(Qt::red));
        QVERIFY(effects->foregroundObscuresClock(QSizeF(24, 18), QRectF(4, 3, 16, 10)));

        effects->importDepthLayer(true, backgroundCopy);
        QTRY_COMPARE(effects->state().value("depthStatus").toString(),
                     QStringLiteral("needs-alpha"));
        QCOMPARE(QUrl(effects->state().value("customForeground").toString()), foregroundCopy);
        effects->clearDepthLayer(true);
        QVERIFY(effects->state().value("customForeground").toString().isEmpty());
        QVERIFY(!effects->foregroundObscuresClock(QSizeF(24, 18), QRectF(4, 3, 16, 10)));
        QVERIFY(QFile::exists(backgroundCopy.toLocalFile()));
    }
    void depthCanDownloadModelAndGenerateTransparentForeground() {
        const auto source = qEnvironmentVariable("OWODE_TEST_DEPTH_WALLPAPER");
        if (source.isEmpty())
            QSKIP("Run with a local wallpaper, Python ONNX Runtime and an isolated cache.");
        QVERIFY(QFileInfo(source).isFile());
        klde::ShellServices shell(nullptr);
        auto *effects = shell.wallpaperEffects();
        const auto model = qEnvironmentVariable("OWODE_TEST_DEPTH_MODEL", "u2netp");
        QVERIFY(shell.settings()->setValue("wallpaper.depthModel", model));
        effects->generateDepthInRegion(QUrl::fromLocalFile(source), QRectF(0.28, 0.20, 0.48, 0.54));
        QTRY_VERIFY_WITH_TIMEOUT(!effects->state().value("depthBusy").toBool(), 180000);
        const auto state = effects->state();
        QVERIFY2(state.value("depthStatus").toString().isEmpty(),
                 qPrintable(state.value("depthStatus").toString()));
        const auto foreground = QUrl(state.value("customForeground").toString());
        const QImage image(foreground.toLocalFile());
        QVERIFY(!image.isNull());
        QVERIFY(image.hasAlphaChannel());
        QCOMPARE(qAlpha(image.pixel(0, 0)), 0);
        QCOMPARE(qAlpha(image.pixel(image.width() - 1, image.height() - 1)), 0);
        bool transparent = false;
        bool opaque = false;
        for (int y = 0; y < image.height() && !(transparent && opaque); ++y) {
            for (int x = 0; x < image.width() && !(transparent && opaque); ++x) {
                const auto alpha = qAlpha(image.pixel(x, y));
                transparent |= alpha == 0;
                opaque |= alpha > 128;
            }
        }
        QVERIFY(transparent && opaque);
        QCOMPARE(shell.state()->value("wallpaperEffects.mode").toString(), QStringLiteral("depth"));
    }

    void temporalAutoPhaseFollowsWeatherLayer() {
        klde::ShellServices shell(nullptr);
        QVERIFY(
            shell.state()->requestValue(QStringLiteral("temporal.phase"), QStringLiteral("auto")));
        QVERIFY(shell.state()->requestValue(QStringLiteral("time"),
                                            QStringLiteral("2026-07-10T14:30:00")));
        QVERIFY(shell.state()->requestValue(QStringLiteral("weather.condition"),
                                            QStringLiteral("rain")));
        QCOMPARE(shell.time()->reading().value("phase").toString(),
                 QStringLiteral("rainy-evening"));
        QVERIFY(shell.state()->requestValue(QStringLiteral("weather.condition"),
                                            QStringLiteral("snow")));
        QCOMPARE(shell.time()->reading().value("phase").toString(),
                 QStringLiteral("rainy-evening"));
        QVERIFY(shell.state()->requestValue(QStringLiteral("weather.condition"),
                                            QStringLiteral("fog")));
        QCOMPARE(shell.time()->reading().value("phase").toString(), QStringLiteral("cloudy-day"));
        QVERIFY(shell.state()->requestValue(QStringLiteral("weather.condition"),
                                            QStringLiteral("clear")));
        QCOMPARE(shell.time()->reading().value("phase").toString(), QStringLiteral("cloudy-day"));
    }
    void scenarioProjectionAndEditsStayCoherent() {
        klde::ShellServices shell(nullptr);
        QVERIFY(shell.mockScenarios()->apply("offline"));
        QVERIFY(!shell.system()->wifi());
        shell.system()->setWifi(true);
        QVERIFY(shell.state()->value("network.connected").toBool());
        QVERIFY(shell.state()->requestValue("audio.volume", 31));
        QCOMPARE(shell.system()->volume(), 31);
        shell.system()->setVolume(46);
        QCOMPARE(shell.state()->value("audio.volume").toInt(), 46);
        QVERIFY(shell.mockScenarios()->apply("critical-battery"));
        QCOMPARE(shell.state()->alerts().value("battery").toInt(), 2);
        shell.notifications()->clearAll();
        QCOMPARE(shell.state()->value("notifications.count").toInt(), 0);
        QVERIFY(shell.mockScenarios()->apply("hybrid-gpu-laptop"));
        QVERIFY(shell.scenes()->select("performance"));
        QCOMPARE(shell.state()->value("policy.gpu").toString(), QStringLiteral("hybrid"));
        QCOMPARE(shell.state()->value("policy.refreshRate").toInt(), 120);
        QVERIFY(shell.scenes()->select("power-saver"));
        QCOMPARE(shell.state()->value("policy.frequency").toInt(), 55);
        QVERIFY(shell.mockScenarios()->apply("dark-night"));
        QCOMPARE(shell.scenes()->current().value("visual").toMap().value("theme").toString(),
                 QStringLiteral("dark"));
        QVERIFY(shell.mockScenarios()->apply("laptop-balanced"));
        QCOMPARE(shell.state()->alerts().value("battery").toInt(), 0);
        QVERIFY(shell.state()->requestValue("input.currentId", QStringLiteral("pinyin")));
        QCOMPARE(shell.input()->currentId(), QStringLiteral("pinyin"));
    }

    void scenariosAreCompleteAndResettable() {
        klde::SystemStateModel state;
        klde::MockScenarioManager scenarios(&state);
        QVERIFY(state.ready());
        QVERIFY(scenarios.scenarios().size() >= 20);
        for (const auto &item : scenarios.scenarios()) {
            QVERIFY2(scenarios.apply(item.toMap().value("id").toString()),
                     qPrintable(item.toMap().value("id").toString()));
            QVERIFY(state.value("network.connected").isValid());
            QVERIFY(state.value("media.progress").isValid());
        }
        QVERIFY(scenarios.apply(QStringLiteral("critical-battery")));
        QCOMPARE(state.value("battery.percent").toInt(), 4);
        QVERIFY(scenarios.apply(QStringLiteral("laptop-balanced")));
        QCOMPARE(state.value("battery.percent").toInt(), 74);
        const auto before = state.snapshot();
        QVERIFY(!scenarios.apply(QStringLiteral("unknown")));
        QCOMPARE(state.snapshot(), before);
    }
    void controlsValidateTypesAndCapabilities() {
        klde::SystemStateModel state;
        klde::MockScenarioManager scenarios(&state);
        QVERIFY(!state.requestValue(QStringLiteral("cpu.usage"), true));
        QVERIFY(!state.requestValue(QStringLiteral("cpu.usage"), 101));
        QVERIFY(!state.requestValue(QStringLiteral("cpu.usage"), 10.5));
        QVERIFY(!state.requestValue(QStringLiteral("locale"), QStringLiteral("zh_CN_cute")));
        QVERIFY(!state.requestValue(QStringLiteral("appearance.wallpaper"),
                                    QStringLiteral("https://invalid.example/image")));
        QVERIFY(scenarios.apply(QStringLiteral("desktop-no-battery")));
        QVERIFY(!state.requestValue(QStringLiteral("battery.percent"), 40));
        QVERIFY(!state.requestValue(QStringLiteral("brightness"), 40));
        QVERIFY(scenarios.apply(QStringLiteral("hybrid-gpu-laptop")));
        QVERIFY(state.requestValue(QStringLiteral("policy.gpu"), QStringLiteral("discrete")));
        auto incomplete = state.snapshot();
        incomplete.remove("network");
        QVERIFY(!state.replacePreview(incomplete));
        QCOMPARE(state.value("policy.gpu").toString(), QStringLiteral("discrete"));
        QVERIFY(state.advanceMinutes(1));
        QVERIFY(state.value("time").toString().contains("08:31"));
    }
    void notificationActionsAndModuleCustomization() {
        klde::NotificationModel notifications;
        notifications.seedDemo(3, QStringLiteral("battery"));
        QCOMPARE(notifications.count(), 3);
        QVERIFY(notifications.data(notifications.index(0), klde::NotificationModel::TitleRole)
                    .toString()
                    .startsWith("critical."));
        QVERIFY(notifications.dismiss(QStringLiteral("fixture-0")));
        QCOMPARE(notifications.count(), 2);
        notifications.clearAll();
        QCOMPARE(notifications.count(), 0);
        klde::StatusModuleRegistry modules;
        QSet<QString> ids;
        for (const auto &value : modules.modules()) {
            const auto id = value.toMap().value("id").toString();
            QVERIFY(!id.isEmpty());
            QVERIFY(!ids.contains(id));
            ids.insert(id);
        }
        QVERIFY(ids.contains(QStringLiteral("time")));
        QVERIFY(ids.contains(QStringLiteral("tray")));
        QVERIFY(modules.move(QStringLiteral("memory"), -1));
        QVERIFY(!modules.setVisible(QStringLiteral("time"), false));
        QVERIFY(!modules.setVisible(QStringLiteral("unknown"), false));
        modules.setMargin(-1);
        QCOMPARE(modules.margin(), 4);
        modules.reset();
        QCOMPARE(modules.margin(), 16);
    }
};
QTEST_GUILESS_MAIN(VisualLabTest)
#include "test_visual_lab.moc"
