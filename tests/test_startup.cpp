// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellServices.h"
#include <QFont>
#include <QImageReader>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRawFont>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtQml/QQmlExtensionPlugin>
#include <QtTest>
#include <algorithm>

Q_IMPORT_QML_PLUGIN(KldeShellPlugin)
Q_IMPORT_QML_PLUGIN(KldeBackendsPlugin)

class ShellStartupTest final : public QObject {
    Q_OBJECT
  private slots:
    void realNativeTimeAdvancesWithoutRestart() {
        if (qEnvironmentVariableIntValue("OWODE_CLOUD_CLOCK_TEST") != 1)
            QSKIP("The real minute-wait integration check is cloud-only and opt-in");
        QTemporaryDir config;
        const auto previousConfig = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", config.path().toUtf8());
        const auto restoreConfig = qScopeGuard([previousConfig] {
            if (previousConfig.isNull())
                qunsetenv("XDG_CONFIG_HOME");
            else
                qputenv("XDG_CONFIG_HOME", previousConfig);
        });
        QQmlEngine engine;
        engine.setProperty("owodeSystemApplications", true);
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport KLDE.Shell\nSystemIsland {}", QUrl());
        QScopedPointer<QObject> island(component.create());
        QVERIFY2(island, qPrintable(component.errorString()));
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(qobject_cast<klde::SystemTimeBackend *>(services->time()));
        auto *text = island->findChild<QObject *>(QStringLiteral("temporalTimeText"));
        QVERIFY(text);
        const auto before = text->property("text").toString();
        QCOMPARE(before, services->time()->reading().value("timeText").toString());
        QTRY_VERIFY_WITH_TIMEOUT(text->property("text").toString() != before, 65000);
        QCOMPARE(text->property("text").toString(),
                 services->time()->reading().value("timeText").toString());
        QVERIFY(!services->time()->reading().value("mock").toBool());
        qInfo() << "Real native clock advanced" << before << "to" << text->property("text");
    }
    void weatherViewsFollowTheServiceInsteadOfFixtureState() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport KLDE.Shell\nStatusModule { module: ({id: "
                          "'weather', titleId: 'lab.module.weather', icon: 'weather'}) }",
                          QUrl());
        QScopedPointer<QObject> status(component.create());
        QVERIFY2(status, qPrintable(component.errorString()));
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        services->language()->setLocale(QStringLiteral("en"));
        klde::WeatherReading result;
        result.location = QStringLiteral("Service fixture");
        result.temperature = 7.25;
        result.condition = QStringLiteral("Clear");
        result.category = klde::WeatherCondition::Clear;
        services->weatherService()->applyPreview(result, true);
        QCOMPARE(services->state()->value("weather.temperature").toInt(), 21);
        QTRY_COMPARE(status->property("valueText").toString(), QString("7°"));
        QCOMPARE(status->property("iconName").toString(), QString("weather-clear"));
    }
    void temporalTextFollowsAnActualMinuteTimer() {
        auto now = QDateTime::fromString("2026-11-01T10:59:59.980+08:00", Qt::ISODateWithMs);
        klde::SystemTimeBackend clock([&now] { return now; });
        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("liveClock"), &clock);
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport KLDE.Shell\nTemporalCapsule { readingOverride: "
                          "liveClock.reading }",
                          QUrl());
        QScopedPointer<QObject> capsule(component.create());
        QVERIFY2(capsule, qPrintable(component.errorString()));
        auto *text = capsule->findChild<QObject *>(QStringLiteral("temporalTimeText"));
        QVERIFY(text);
        QCOMPARE(text->property("text").toString(), QString("10:59"));
        now = now.addMSecs(20);
        QTRY_COMPARE(text->property("text").toString(), QString("11:00"));
    }
    void appearanceControlClicksPersistAndReload() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QQmlApplicationEngine engine;
        const QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services != nullptr);
        QVERIFY(services->settings()->enablePersistence(directory.path()));
        services->restoreSettings();
        engine.setInitialProperties({{"initialView", "settings"}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window != nullptr);
        auto *center = window->findChild<QObject *>("settingsCenter");
        QVERIFY(center != nullptr);
        QTRY_VERIFY(center->property("opened").toBool());
        QVERIFY(services->scenes()->customize("motion", 0));
        auto *toggle = window->findChild<QQuickItem *>("appearanceTransparency");
        auto *scroll = window->findChild<QObject *>("settingsPageScroll");
        QVERIFY(toggle != nullptr && scroll != nullptr);
        QVERIFY(toggle->property("themeReady").toBool());
        auto *flickable = scroll->property("contentItem").value<QQuickItem *>();
        QVERIFY(flickable != nullptr);
        const auto point = toggle->mapToItem(flickable, QPointF(0, 0));
        flickable->setProperty(
            "contentY", std::max(0.0, flickable->property("contentY").toDouble() + point.y() - 50));
        QCoreApplication::processEvents();
        const bool before =
            services->scenes()->current().value("visual").toMap().value("transparency").toBool();
        const auto click =
            toggle->mapToScene(QPointF(toggle->width() - 28, toggle->height() / 2)).toPoint();
        QVERIFY(click.x() > 0 && click.x() < window->width());
        QVERIFY(click.y() > 0 && click.y() < window->height());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, click);
        QTRY_COMPARE(toggle->property("checked").toBool(), !before);
        const auto key =
            QStringLiteral("scenes.%1.transparency").arg(services->scenes()->activeId());
        QTRY_COMPARE(services->settings()->value(key).toBool(), !before);
        klde::ShellSettings stored;
        QVERIFY(stored.enablePersistence(directory.path()));
        QCOMPARE(stored.value(key).toBool(), !before);
        QQmlEngine secondEngine;
        auto *restored =
            secondEngine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(restored != nullptr);
        QVERIFY(restored->settings()->enablePersistence(directory.path()));
        restored->restoreSettings();
        QCOMPARE(
            restored->scenes()->current().value("visual").toMap().value("transparency").toBool(),
            !before);
        QCOMPARE(warnings.count(), 0);
        window->close();
    }
    void quickSettingsClicksPersistAndReload() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QQmlApplicationEngine engine;
        const QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services != nullptr);
        QVERIFY(services->settings()->enablePersistence(directory.path()));
        services->restoreSettings();
        engine.setInitialProperties({{"initialView", "quick-settings"}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window != nullptr);
        auto *popup = window->findChild<QObject *>("quickSettings");
        QVERIFY(popup != nullptr);
        QTRY_VERIFY(popup->property("opened").toBool());
        QVERIFY(services->scenes()->customize("motion", 0));
        auto *tokens = engine.singletonInstance<QObject *>("Owo.Visuals", "Tokens");
        QVERIFY(tokens != nullptr);
        QTRY_VERIFY(tokens->property("reducedMotion").toBool());
        auto *button = window->findChild<QQuickItem *>("quickMotion");
        QVERIFY(button != nullptr);
        const auto point =
            button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
        QVERIFY(point.x() > 0 && point.x() < window->width());
        QVERIFY(point.y() > 0 && point.y() < window->height());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, point);
        QTRY_COMPARE(services->scenes()->current().value("visual").toMap().value("motion").toInt(),
                     1);
        const auto key = QStringLiteral("scenes.%1.motion").arg(services->scenes()->activeId());
        QTRY_COMPARE(services->settings()->value(key).toInt(), 1);
        QQmlEngine secondEngine;
        auto *restored =
            secondEngine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(restored != nullptr);
        QVERIFY(restored->settings()->enablePersistence(directory.path()));
        restored->restoreSettings();
        QCOMPARE(restored->scenes()->current().value("visual").toMap().value("motion").toInt(), 1);
        QCOMPARE(warnings.count(), 0);
        window->close();
    }
    void loadsPackagedModuleWithoutQmlWarnings() {
        QVERIFY2(QImageReader::supportedImageFormats().contains("svg"),
                 "The Qt SVG image plugin is required (Ubuntu: qt6-svg-plugins)");
        QQmlApplicationEngine engine;
        const QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.loadFromModule(QStringLiteral("KLDE.Shell"), QStringLiteral("Main"));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window != nullptr);
        QVERIFY(window->isVisible());
        QVERIFY(window->title().contains(QStringLiteral("owoDE")));
        // The corner "preview · mock services" caption is gone; mock data is
        // marked next to its control and summarized in Settings > About.
        QVERIFY(window->findChild<QObject *>(QStringLiteral("statusLabel")) == nullptr);
        QCoreApplication::processEvents();
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        auto *tokens = engine.singletonInstance<QObject *>("Owo.Visuals", "Tokens");
        QVERIFY(services != nullptr && tokens != nullptr);
        QVERIFY(services->language()->setLocale(QStringLiteral("zh_CN")));
        QTRY_VERIFY(window->title().contains(QStringLiteral("桌面外壳")));
        QVERIFY(QRawFont::fromFont(QFont(QStringLiteral("Noto Sans CJK SC")))
                    .supportsCharacter(0x4e2dU));
        auto *center = window->findChild<QQuickItem *>(QStringLiteral("ribbonCenter"));
        QVERIFY(center != nullptr);
        const auto centerPoint =
            center->mapToScene(QPointF(center->width() / 2, center->height() / 2));
        QVERIFY(qAbs(centerPoint.x() - window->width() / 2.0) <= 1.0);
        QTest::mouseClick(
            window, Qt::LeftButton, Qt::NoModifier,
            center->mapToScene(QPointF(center->width() / 2, center->height() / 2)).toPoint());
        auto *detail = window->findChild<QObject *>(QStringLiteral("temporalDetail"));
        QVERIFY(detail != nullptr);
        QTRY_VERIFY(detail->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(detail, "close"));
        auto *clockLayer = window->findChild<QObject *>(QStringLiteral("desktopClockLayer"));
        QVERIFY(clockLayer != nullptr);
        QVERIFY(!clockLayer->property("visible").toBool());
        QVERIFY(services->state()->requestValue("appearance.ambient", true));
        QTRY_VERIFY(clockLayer->property("visible").toBool());
        QVERIFY(services->state()->requestValue("appearance.ambient", false));
        QTRY_VERIFY(!clockLayer->property("visible").toBool());
        QVERIFY(services->scenes()->select(QStringLiteral("power-saver")));
        QTRY_COMPARE(tokens->property("reducedMotion").toBool(), true);
        QVERIFY(services->scenes()->select(QStringLiteral("performance")));
        QTRY_COMPARE(tokens->property("reducedMotion").toBool(), false);
        QVERIFY(services->scenes()->customize(QStringLiteral("theme"), QStringLiteral("dark")));
        QTRY_COMPARE(tokens->property("darkMode").toBool(), true);
        QVERIFY(services->scenes()->customize(QStringLiteral("blurEnabled"), false));
        QCOMPARE(services->blur()->quality(), klde::BlurBackend::Off);
        QVERIFY(services->language()->setVoice(QStringLiteral("cute")));
        QVERIFY(!services->displayServer()->capabilities().value("sessionHost").toBool());
        QCOMPARE(warnings.count(), 0);
        window->close();
    }
    void nativeRibbonExclusiveZoneTracksEnabledAndMargin() {
        QTemporaryDir config;
        const auto previousConfig = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", config.path().toUtf8());
        const auto restoreConfig = qScopeGuard([previousConfig] {
            if (previousConfig.isNull())
                qunsetenv("XDG_CONFIG_HOME");
            else
                qputenv("XDG_CONFIG_HOME", previousConfig);
        });
        QQmlApplicationEngine engine;
        const QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.setInitialProperties({{QStringLiteral("nativeSurfaceMode"), true}});
        engine.loadFromModule(QStringLiteral("KLDE.Shell"), QStringLiteral("Main"));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *root = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(root != nullptr);
        auto *ribbon = root->findChild<QQuickWindow *>(QStringLiteral("nativeRibbonSurface"));
        QVERIFY(ribbon != nullptr);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services != nullptr);
        const int baselineHeight = ribbon->height();
        QVERIFY(baselineHeight >= 80);
        QTRY_COMPARE(ribbon->property("exclusiveZone").toInt(), baselineHeight);
        services->ribbon()->setEnabled(false);
        QTRY_COMPARE(ribbon->property("exclusiveZone").toInt(), 0);
        services->ribbon()->setEnabled(true);
        QTRY_COMPARE(ribbon->height(), baselineHeight);
        QTRY_COMPARE(ribbon->property("exclusiveZone").toInt(), baselineHeight);
        services->ribbon()->setMargin(services->ribbon()->margin() + 8);
        QTRY_COMPARE(ribbon->height(), baselineHeight + 16);
        QTRY_COMPARE(ribbon->property("exclusiveZone").toInt(), ribbon->height());
        QCOMPARE(warnings.count(), 0);
        root->close();
    }
};

QTEST_MAIN(ShellStartupTest)
#include "test_startup.moc"
