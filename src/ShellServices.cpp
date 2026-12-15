// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellServices.h"
#if defined(OWODE_HAVE_NETWORKMANAGER)
#include "live/NetworkManagerSource.h"
#endif
#if defined(OWODE_HAVE_BLUEZ)
#include "live/BluetoothSource.h"
#endif
#if defined(OWODE_HAVE_PULSEAUDIO)
#include "live/PulseAudioSource.h"
#endif
#include "live/BrightnessSource.h"
#include "live/MprisSource.h"
#if defined(OWODE_HAVE_KCONFIG)
#include "live/NightLightSource.h"
#endif
#include "live/PowerProfilesSource.h"
#include <QClipboard>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QKeyEvent>
#include <QProcess>
#include <QQmlEngine>
#include <QSaveFile>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QWindow>
#include <algorithm>

namespace klde {
ShellServices *ShellServices::create(QQmlEngine *engine, QJSEngine *) {
    auto *services = new ShellServices(nullptr);
    engine->addImageProvider("applications",
                             new ApplicationIconProvider(services->desktopApplications()));
    engine->addImageProvider("notifications",
                             new NotificationIconProvider(services->notifications()));
    engine->addImageProvider("tray", new TrayIconProvider(services->tray()));
    engine->addImageProvider("screenshot", services->screenshot()->createImageProvider());
    services->m_smokeTest = engine->property("owodeSmokeTest").toBool();
    if (engine->property("owodeSystemApplications").toBool()) {
        services->m_agentSessions.clear();
        services->m_input.start();
        connect(&services->m_tray, &StatusNotifierHost::itemStatusChanged, &services->m_input,
                [services](const QString &applicationId) {
                    if (applicationId == "Fcitx")
                        services->m_input.refresh();
                });
        services->m_tray.start();
        services->m_systemSettings.setEnabled(true);
        const bool nativeOutputs = engine->property("owodeNativeWindowManager").toBool() &&
                                   QGuiApplication::platformName().startsWith("wayland");
        const auto updateScaling = [services, nativeOutputs] {
            services->m_displayScale.setEnabled(nativeOutputs &&
                                                services->m_session.waylandSession() &&
                                                services->m_session.kwinService());
            services->m_appearance.setEnabled(services->m_session.managed());
        };
        connect(&services->m_session, &SessionRuntimeBackend::changed, services, updateScaling);
        updateScaling();
        connect(&services->m_screens, &ScreenModel::configurationChanged, &services->m_displayScale,
                &DisplayScaleController::scheduleRefresh);
        services->m_weather.setPreviewEnabled(false);
        // Only real sessions read or write preferences; previews stay deterministic.
        const auto configDirectory =
            QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
            QStringLiteral("/owode");
        const bool firstProfile = !QFileInfo::exists(QDir(configDirectory).filePath("shell.conf"));
        if (services->m_settings.enablePersistence(configDirectory) && firstProfile &&
            engine->property("owodeManagedSession").toBool())
            services->m_settings.setValue("onboarding.pending", true);
        services->m_todos.open(QDir(configDirectory).filePath(QStringLiteral("todos.json")));
        services->m_desktopItems.configure(configDirectory);
        services->m_systemTime = std::make_unique<SystemTimeBackend>();
        const auto publishTime = [services] {
            services->m_state.publishLive(QStringLiteral("time"),
                                          services->m_systemTime->reading().value("dateTime"));
        };
        connect(services->m_systemTime.get(), &TimeBackend::changed, services, publishTime);
        publishTime();
        services->m_hostTelemetry = std::make_unique<HostTelemetrySource>(&services->m_state);
        services->m_hostTelemetry->start();
        services->m_battery = std::make_unique<UPowerBatterySource>(&services->m_state);
        services->m_battery->start();
#if defined(OWODE_HAVE_NETWORKMANAGER)
        auto network = std::make_unique<NetworkManagerSource>(&services->m_state);
        connect(network.get(), &NetworkManagerSource::requestRejected, services,
                &ShellServices::showNotice);
        network->start();
        services->m_network = std::move(network);
#else
        services->m_state.publishLive(QStringLiteral("capabilities.wifi"), false);
        services->m_state.publishLive(QStringLiteral("network.enabled"), false);
        services->m_state.publishLive(QStringLiteral("network.connected"), false);
        services->m_state.publishLive(QStringLiteral("network.internet"), false);
        services->m_state.publishLive(QStringLiteral("network.ssid"), QString{});
        services->m_state.publishLive(QStringLiteral("network.wifiSsid"), QString{});
#endif
#if defined(OWODE_HAVE_BLUEZ)
        auto bluetooth = std::make_unique<BluetoothSource>(&services->m_state);
        bluetooth->start();
        services->m_bluetooth = std::move(bluetooth);
#endif
        services->m_liveSystem =
            std::make_unique<LiveSystemBackend>(&services->m_state, &services->m_system);
        auto *live = services->m_liveSystem.get();
        // Never seed fixture notifications or advertise unimplemented hardware
        // policies as supported in a real desktop session.
        services->m_notifications.clearAll();
        services->m_notificationServer =
            std::make_unique<NotificationServer>(&services->m_notifications);
        if (!services->m_notificationServer->start())
            services->showNotice(services->m_notifications.serviceStatus() == "another-server"
                                     ? tr("Another notification service is active")
                                     : tr("Notification service is unavailable"));
        services->m_state.publishLive("notifications.count", 0);
        services->m_notifications.setDnd(services->m_state.value("notifications.dnd").toBool());
        connect(&services->m_state, &SystemStateModel::changed, services, [services] {
            services->m_notifications.setDnd(services->m_state.value("notifications.dnd").toBool());
        });
        for (const auto *capability : {"capabilities.cpuPolicy", "capabilities.gpuPolicy",
                                       "capabilities.refreshRate", "capabilities.discreteGpu"})
            services->m_state.publishLive(QString::fromLatin1(capability), false);
        connect(live, &SystemBackend::requestRejected, services, &ShellServices::showNotice);
        connect(live, &SystemBackend::osdRequested, services,
                [services](const QString &kind, int value) { services->showOsd(kind, value); });
#if defined(OWODE_HAVE_PULSEAUDIO)
        auto audio = std::make_unique<PulseAudioSource>(&services->m_state);
        connect(audio.get(), &PulseAudioSource::volumeChanged, live,
                [live](int value) { emit live->osdRequested(QStringLiteral("volume"), value); });
        audio->start();
        services->m_audio = std::move(audio);
#else
        services->m_state.publishLive(QStringLiteral("capabilities.audioOutput"), false);
        services->m_state.publishLive(QStringLiteral("capabilities.microphone"), false);
        services->m_state.publishLive(QStringLiteral("audio.volume"), 0);
        services->m_state.publishLive(QStringLiteral("audio.muted"), true);
        services->m_state.publishLive(QStringLiteral("audio.microphone"), 0);
        services->m_state.publishLive(QStringLiteral("audio.microphoneMuted"), true);
#endif
        auto brightness = std::make_unique<BrightnessSource>(&services->m_state);
        connect(brightness.get(), &BrightnessSource::brightnessChanged, live, [live](int value) {
            emit live->osdRequested(QStringLiteral("brightness"), value);
        });
        brightness->start();
        services->m_brightness = std::move(brightness);
#if defined(OWODE_HAVE_KCONFIG)
        auto nightLight = std::make_unique<NightLightSource>(&services->m_state);
        nightLight->start();
        services->m_nightLight = std::move(nightLight);
#endif
        services->m_profiles = std::make_unique<PowerProfilesSource>(&services->m_state);
        services->m_profiles->start();
        services->m_media = std::make_unique<MprisSource>(&services->m_state);
        services->m_media->start();
        // Scenes now drive the real profile daemon; an outside profile change
        // selects the matching default scene so the two never disagree.
        services->m_scenes.setSystemBackend(live);
        connect(&services->m_state, &SystemStateModel::changed, services, [services] {
            const auto profile = services->m_state.value(QStringLiteral("powerProfile")).toString();
            if (!services->m_state.isLive(QStringLiteral("powerProfile")) ||
                profile == services->m_lastProfile)
                return;
            services->m_lastProfile = profile;
            const auto scene =
                services->m_scenes.current().value(QStringLiteral("profile")).toString();
            if (LiveSystemBackend::profileId(scene) != profile)
                services->m_scenes.select(profile);
        });
        services->m_applications.replaceSystemApplications({});
        services->m_desktopApplications.setLocale(services->language()->locale());
        services->m_updates.setLiveEnabled(true);
        services->m_liveWaydroid = std::make_unique<LiveWaydroidBackend>(&services->m_settings);
        services->m_desktopApplications.setShowAndroidApps(
            services->m_liveWaydroid->state().value(QStringLiteral("indexApps"), true).toBool());
        connect(services->m_liveWaydroid.get(), &WaydroidBackend::indexAppsChanged,
                &services->m_desktopApplications, &DesktopApplicationBackend::setShowAndroidApps);
        services->m_desktopApplications.start();
        if (engine->property("owodeNativeWindowManager").toBool()) {
            services->m_liveWindowManager = std::make_unique<KWinWindowManagerBackend>();
            auto *manager = services->m_liveWindowManager.get();
            connect(manager, &WindowManagerBackend::windowsChanged, services,
                    &ShellServices::reconcileWindows);
            connect(manager, &WindowManagerBackend::requestRejected, services,
                    &ShellServices::showNotice);
            connect(manager, &KWinWindowManagerBackend::nativeShortcutActivated, services,
                    [services](const QString &action) {
                        if (action == "launcher")
                            emit services->launcherRequested();
                        else
                            services->previewAction(action);
                    });
            const bool managed = engine->property("owodeManagedSession").toBool();
            services->m_shortcuts.setCompositorWorkspaceShortcuts(managed);
            manager->start(managed, services->m_shortcuts.workspaceBindings());
        }
    }
    return services;
}
ShellServices::ShellServices(QObject *parent)
    : QObject(parent), m_dockApplications(&m_applications), m_search(&m_applications),
      m_scenes(&m_system, &m_blur), m_shortcuts(this),
      m_extensions(&m_wallpaperTheme, &m_language, &m_settings, &m_state, this),
      m_mockScenarios(&m_state), m_time(&m_state), m_telemetry(&m_state),
      m_wallpaperEffects(&m_state, &m_settings), m_waydroid(&m_state) {
    m_agentSessions = {
        QVariantMap{{QStringLiteral("id"), QStringLiteral("antigravity")},
                    {QStringLiteral("name"), QStringLiteral("Antigravity")},
                    {QStringLiteral("workspaceId"), QStringLiteral("workspace-2")},
                    {QStringLiteral("workspaceName"), QStringLiteral("2")},
                    {QStringLiteral("task"), QStringLiteral("YunShuang Shell Polish")},
                    {QStringLiteral("accent"), QStringLiteral("lilac")},
                    {QStringLiteral("active"), true}}};
    m_noticeTimer.setSingleShot(true);
    m_noticeTimer.setInterval(2400);
    connect(&m_noticeTimer, &QTimer::timeout, this, [this] {
        m_message.clear();
        m_osdValue = -1;
        emit messageChanged();
    });
    connect(&m_system, &SystemBackend::actionReported, this, &ShellServices::showNotice);
    connect(&m_system, &SystemBackend::requestRejected, this, &ShellServices::showNotice);
    connect(&m_windowManager, &WindowManagerBackend::requestRejected, this,
            &ShellServices::showNotice);
    connect(&m_scenes, &PowerSceneController::requestRejected, this, &ShellServices::showNotice);
    connect(&m_systemSettings, &SystemSettingsBridge::failed, this,
            [this] { showNotice(tr("System settings could not be started")); });
    connect(&m_weather, &WeatherService::changed, this, &ShellServices::weatherChanged);
    connect(&m_tray, &StatusNotifierHost::requestRejected, this, &ShellServices::showNotice);
    connect(&m_input, &InputMethodBackend::requestRejected, this, &ShellServices::showNotice);
    connect(&m_input, &InputMethodBackend::restarted, this,
            [this] { showNotice(m_language.text(QStringLiteral("input.restart.done"))); });
    connect(&m_input, &InputMethodBackend::restartFailed, this,
            [this](const QString &messageId) { showNotice(m_language.text(messageId)); });
    connect(&m_todos, &TodoStore::saveFailed, this,
            [this] { showNotice(m_language.text(QStringLiteral("temporal.todo.save-failed"))); });
    connect(&m_session, &SessionRuntimeBackend::autoLockWriteFailed, this, [this] {
        showNotice(m_language.text(QStringLiteral("settings.autolock.write-failed")));
    });
    connect(&m_session, &SessionRuntimeBackend::autoLockReloadFailed, this, [this] {
        showNotice(m_language.text(QStringLiteral("settings.autolock.reload-failed")));
    });
    connect(&m_system, &SystemBackend::osdRequested, this, &ShellServices::showOsd);
    connect(&m_state, &SystemStateModel::valueEdited, this, &ShellServices::projectState);
    connect(&m_mockScenarios, &MockScenarioManager::applied, this, [this] { projectState(); });
    connect(&m_system, &SystemBackend::stateChanged, this, &ShellServices::reconcileSystem);
    connect(&m_language, &LocaleVoiceModel::changed, this, [this] {
        m_desktopApplications.setLocale(m_language.locale());
        if (m_syncing)
            return;
        QScopedValueRollback guard(m_syncing, true);
        m_state.requestValue("locale", m_language.locale());
        m_state.requestValue("voice", m_language.voice());
    });
    connect(&m_input, &InputMethodBackend::changed, this, [this] {
        if (m_syncing)
            return;
        QScopedValueRollback guard(m_syncing, true);
        if (m_input.simulated())
            m_state.requestValue("input.currentId", m_input.currentId());
        else {
            m_state.publishLive("input.available", m_input.engineAvailable());
            m_state.publishLive("input.currentId", m_input.currentId());
        }
    });
    connect(&m_notifications, &NotificationModel::countChanged, this, [this] {
        if (m_syncing)
            return;
        QScopedValueRollback guard(m_syncing, true);
        if (m_notifications.native())
            m_state.publishLive("notifications.count", m_notifications.unreadCount());
        else
            m_state.requestValue("notifications.count", m_notifications.count());
    });
    connect(&m_applications, &ApplicationModel::activeChanged, this, [this] {
        if (m_syncing || !m_applications.preview())
            return;
        QScopedValueRollback guard(m_syncing, true);
        m_state.requestValue("activeApp", m_applications.activeId());
    });
    connect(&m_desktopApplications, &DesktopApplicationBackend::catalogChanged, this, [this] {
        m_applications.replaceSystemApplications(m_desktopApplications.entries());
        reconcileWindows();
    });
    connect(&m_applications, &ApplicationModel::pinRequested, &m_desktopApplications,
            &DesktopApplicationBackend::setPinned);
    connect(&m_desktopApplications, &DesktopApplicationBackend::launchFinished, this,
            [this](const QString &id, bool success, const QString &message) {
                showNotice(
                    success
                        ? tr("Started %1").arg(m_applications.nameFor(id))
                        : tr("Could not start %1: %2").arg(m_applications.nameFor(id), message));
            });
    connect(&m_scenes, &PowerSceneController::currentChanged, this, [this] {
        if (m_syncing)
            return;
        m_state.requestValue("powerScene", m_scenes.activeId());
    });
    connect(&m_windowManager, &WindowManagerBackend::activeWorkspaceChanged, this, [this] {
        if (m_syncing)
            return;
        QScopedValueRollback guard(m_syncing, true);
        m_state.requestValue("workspaces.active",
                             m_windowManager.activeWorkspace().mid(10).toInt());
    });
    connect(&m_settings, &ShellSettings::persistenceChanged, this, &ShellServices::updateWallpaper);
    connect(&m_settings, &ShellSettings::valueChanged, this, [this](const QString &key) {
        if (key == "appearance.wallpaperFile" || key == "appearance.paletteScheme" ||
            key == "wallpaper.depthEnabled" || key == "wallpaper.depthModel")
            updateWallpaper();
    });
    connect(&m_matting, &WallpaperMatting::modelSelected, this, [this](const QString &modelId) {
        m_settings.setValue("wallpaper.depthModel", modelId);
    });
    connect(&m_state, &SystemStateModel::changed, this, &ShellServices::updateWallpaper);
    connect(&m_wallpaperTheme, &WallpaperTheme::changed, this, [this] {
        if (!m_wallpaperTheme.error().isEmpty())
            m_lastWallpaperSelectionKey.clear();
    });
    connect(&m_wallpaperTheme, &WallpaperTheme::packsChanged, this, [this] {
        m_lastWallpaperSelectionKey.clear();
        updateWallpaper();
    });
    connect(&m_wallpaperTheme, &WallpaperTheme::imported, this, [this](const QUrl &source) {
        {
            QScopedValueRollback applying(m_applyingWallpaper, true);
            if (!m_settings.setValue("appearance.wallpaperFile", source.toString()))
                return;
            m_state.requestValue("appearance.wallpaper", QStringLiteral("custom"));
        }
        updateWallpaper();
    });
    projectState();
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        QCoreApplication::instance()->installEventFilter(this);
}
void ShellServices::reconcileSystem() {
    if (m_syncing)
        return;
    QScopedValueRollback guard(m_syncing, true);
    m_state.requestValue("audio.volume", m_system.volume());
    m_state.requestValue("brightness", m_system.brightness());
    m_state.requestValue("network.enabled", m_system.wifi());
    if (!m_system.wifi()) {
        m_state.requestValue("network.connected", false);
        m_state.requestValue("network.internet", false);
    }
    m_state.requestValue("bluetooth.enabled", m_system.bluetooth());
    m_state.requestValue("nightMode", m_system.nightMode());
}
void ShellServices::projectState(const QString &path) {
    if (m_syncing)
        return;
    QScopedValueRollback guard(m_syncing, true);
    const bool all = path.isEmpty();
    if (all || path.startsWith("audio.") || path.startsWith("network.") ||
        path.startsWith("bluetooth.") || path == "brightness" || path == "nightMode")
        m_system.applyPreviewState(m_state.snapshot());
    if (all || path == "locale")
        m_language.setLocale(m_state.value("locale").toString());
    if (all || path == "voice")
        m_language.setVoice(m_state.value("voice").toString());
    if (all || path == "input.currentId")
        m_input.selectPreview(m_state.value("input.currentId").toString());
    if (all)
        m_scenes.resetDefaults();
    if (all || path == "powerScene") {
        m_scenes.select(m_state.value("powerScene").toString());
        const auto scene = m_scenes.activeId();
        m_state.requestValue("policy.cpu", scene == "power-saver"   ? "efficient"
                                           : scene == "performance" ? "performance"
                                                                    : "balanced");
        const bool saver = scene == "power-saver", performance = scene == "performance";
        if (m_state.value("capabilities.cpuPolicy").toBool())
            m_state.requestValue("policy.frequency", saver ? 55 : performance ? 100 : 85);
        if (m_state.value("capabilities.gpuPolicy").toBool())
            m_state.requestValue("policy.gpu",
                                 performance && m_state.value("capabilities.discreteGpu").toBool()
                                     ? "hybrid"
                                     : "integrated");
        if (m_state.value("capabilities.refreshRate").toBool())
            m_state.requestValue("policy.refreshRate", saver ? 60 : performance ? 120 : 90);
        if (m_state.value("capabilities.brightness").toBool())
            m_state.requestValue("policy.brightness", saver ? "dim" : "adaptive");
    }
    if (all && m_state.value("nightMode").toBool())
        m_scenes.customize("theme", QStringLiteral("dark"));
    if (all || path.startsWith("weather.")) {
        WeatherReading reading;
        reading.location = m_state.value("weather.city").toString();
        reading.condition = m_state.value("weather.condition").toString().replace('-', ' ');
        reading.category = normalizeWeatherCondition(reading.condition);
        reading.temperature = m_state.value("weather.temperature").toDouble();
        reading.fetchedAt = QDateTime::fromString(m_state.value("time").toString(), Qt::ISODate);
        m_weather.applyPreview(reading, m_state.value("weather.available").toBool());
    }
    if (all || path == "notifications.count" || path == "battery.percent" ||
        path == "battery.charging" || path == "cpu.temperature" || path == "sessionError") {
        const auto alerts = m_state.alerts();
        const QString context = m_state.value("sessionError").toBool() ? QStringLiteral("session")
                                : alerts.value("battery").toInt() == 2 ? QStringLiteral("battery")
                                : alerts.value("temperature").toInt() == 2
                                    ? QStringLiteral("temperature")
                                    : QString();
        if (!m_liveSystem)
            m_notifications.seedDemo(m_state.value("notifications.count").toInt(), context);
    }
    if (all || path.startsWith("waydroid.")) {
        m_applications.setAndroidSource(m_state.value("waydroid.available").toBool() &&
                                        m_state.value("waydroid.indexApps").toBool());
        if ((!m_state.value("waydroid.available").toBool() ||
             !m_state.value("waydroid.indexApps").toBool() ||
             !m_state.value("waydroid.running").toBool()) &&
            m_state.value("activeApp") == "android-sketch") {
            m_state.requestValue("activeApp", QStringLiteral("desktop"));
            m_applications.resetPreview(QStringLiteral("desktop"));
        }
    }
    if (all || path == "activeApp")
        m_applications.resetPreview(m_state.value("activeApp").toString());
    if (all || path == "workspaces.layouts")
        m_windowManager.resetPreview(m_state.value("workspaces.layouts").toList(),
                                     m_state.value("workspaces.active").toInt());
    else if (path == "workspaces.active")
        m_windowManager.activateWorkspace(
            QStringLiteral("workspace-%1").arg(m_state.value(path).toInt()));
}
bool ShellServices::previewAction(const QString &action) {
    // This legacy entry point is also used by the shell's shortcut dispatcher.
    // Native window actions must never mutate the Visual Lab's mock manager.
    if (m_liveWindowManager && (action.startsWith("workspace.") || action.startsWith("move.") ||
                                action.startsWith("window."))) {
        const auto windows = m_liveWindowManager->windows();
        QString active;
        for (const auto &item : windows)
            if (item.toMap().value("active").toBool())
                active = item.toMap().value("id").toString();
        if (action.startsWith("workspace.") || action.startsWith("move.")) {
            bool valid = false;
            const int number = action.section('.', 1).toInt(&valid);
            const auto desktops = m_liveWindowManager->workspaces();
            if (!valid || number < 1 || number > desktops.size())
                return false;
            const auto id = desktops.at(number - 1).toMap().value("id").toString();
            return action.startsWith("move.") ? m_liveWindowManager->moveWindow(active, id)
                                              : m_liveWindowManager->activateWorkspace(id);
        }
        if (action == "window.close")
            return m_liveWindowManager->closeWindow(active);
        if (action == "window.float")
            return m_liveWindowManager->setWindowFloating(active, true);
        return false;
    }
    if (action.startsWith("workspace.") || action.startsWith("move.")) {
        const int number = action.section('.', 1).toInt();
        if (number < 1 || number > 5)
            return false;
        const auto id = QStringLiteral("workspace-%1").arg(number);
        return action.startsWith("move.")
                   ? m_windowManager.moveWindow(QStringLiteral("demo-terminal"), id)
                   : m_windowManager.activateWorkspace(id);
    }
    if (action == "window.float") {
        const auto windows = m_windowManager.windows();
        if (windows.isEmpty())
            return false;
        return m_windowManager.setWindowFloating(
            QStringLiteral("demo-terminal"), !windows.first().toMap().value("floating").toBool());
    }
    if (action == "window.close") {
        m_state.requestValue("activeApp", QStringLiteral("desktop"));
        showNotice(tr("Preview window closed. Host applications are unchanged."));
        return true;
    }
    if (action == "shell.scratchpad")
        return m_state.requestValue("scratchpad", !m_state.value("scratchpad").toBool());
    if (action == "shell.media")
        return m_state.requestValue("media.playing", !m_state.value("media.playing").toBool());
    if (action == "shell.media.previous" || action == "shell.media.next") {
        if (m_media)
            return action.endsWith("previous") ? m_media->previous() : m_media->next();
        showNotice(tr("Preview: no media player is connected"));
        return false;
    }
    return false;
}
void ShellServices::watchMediaProgress(bool visible) {
    if (m_media)
        m_media->setProgressVisible(visible);
}

bool ShellServices::seekMedia(const QString &trackToken, int percent) {
    return m_media && m_media->seek(trackToken, percent);
}

bool ShellServices::eventFilter(QObject *watched, QEvent *event) {
    if (m_session.managed())
        return false;
    if (!qobject_cast<QWindow *>(watched))
        return false;
    if (event->type() == QEvent::FocusOut || event->type() == QEvent::WindowDeactivate) {
        m_metaDown = false;
        m_metaUsed = false;
        return false;
    }
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->isAutoRepeat())
            return false;
        if (event->type() == QEvent::KeyPress) {
            if (key->key() == Qt::Key_Meta) {
                m_metaDown = true;
                m_metaUsed = false;
                emit dockPeekRequested();
            } else if (m_metaDown)
                m_metaUsed = true;
        } else if (key->key() == Qt::Key_Meta) {
            if (m_metaDown && !m_metaUsed)
                emit launcherRequested();
            m_metaDown = false;
        }
    }
    return false;
}
namespace {
const char *const SceneOptions[] = {"theme",       "transparency", "shadows", "blurEnabled",
                                    "blurQuality", "motion",       "density"};
} // namespace
void ShellServices::restoreSettings() {
    if (m_settingsRestored || m_settings.path().isEmpty())
        return;
    m_settingsRestored = true;
    if (m_settings.value("weather.onlineConsent").toBool())
        m_weather.enableOnline(m_settings.value("weather.city").toString(),
                               m_settings.value("weather.language").toString());
    connect(&m_weather, &WeatherService::changed, this, [this] {
        m_settings.setValue("weather.onlineConsent", m_weather.onlineEnabled());
        if (m_weather.onlineEnabled()) {
            m_settings.setValue("weather.city", m_weather.city());
            m_settings.setValue("weather.language", m_weather.language());
        }
    });
    m_ribbon.setEnabled(m_settings.value("ribbon.enabled").toBool());
    m_ribbon.setCompact(m_settings.value("ribbon.compact").toBool());
    m_ribbon.setMargin(m_settings.value("ribbon.margin").toInt());
    m_ribbon.setSpacing(m_settings.value("ribbon.spacing").toInt());
    m_ribbon.restoreLayout(m_settings.value("ribbon.layout").toString());
    if (const auto locale = m_settings.value("language.locale").toString(); !locale.isEmpty())
        m_language.setLocale(locale);
    m_language.setVoice(m_settings.value("language.voice").toString());
    for (const auto *key : {"appearance.wallpaper", "appearance.ambient", "appearance.focus",
                            "wallpaperEffects.mode"})
        m_state.requestValue(key, m_settings.value(key));
    for (const auto &item : m_scenes.scenes()) {
        const auto id = item.toMap().value("id").toString();
        QVariantMap overrides;
        for (const auto *option : SceneOptions) {
            const auto stored = m_settings.value(
                QStringLiteral("scenes.%1.%2").arg(id, QString::fromLatin1(option)));
            if (stored.isValid())
                overrides.insert(QString::fromLatin1(option), stored);
        }
        if (!overrides.isEmpty())
            m_scenes.restoreVisual(id, overrides);
    }
    connect(&m_ribbon, &StatusModuleRegistry::changed, this, [this] {
        m_settings.setValue("ribbon.enabled", m_ribbon.enabled());
        m_settings.setValue("ribbon.compact", m_ribbon.compact());
        m_settings.setValue("ribbon.margin", m_ribbon.margin());
        m_settings.setValue("ribbon.spacing", m_ribbon.spacing());
        m_settings.setValue("ribbon.layout", m_ribbon.saveLayout());
    });
    connect(&m_language, &LocaleVoiceModel::changed, this, [this] {
        m_settings.setValue("language.locale", m_language.locale());
        m_settings.setValue("language.voice", m_language.voice());
    });
    connect(&m_state, &SystemStateModel::valueEdited, this, [this](const QString &path) {
        if (path == "appearance.ambient" || path == "appearance.focus") {
            m_settings.setValue("appearance.ambient", m_state.value("appearance.ambient"));
            m_settings.setValue("appearance.focus", m_state.value("appearance.focus"));
        } else if (path == "appearance.wallpaper" || path == "wallpaperEffects.mode") {
            m_settings.setValue(path, m_state.value(path));
        }
    });
    connect(&m_scenes, &PowerSceneController::scenesChanged, this, &ShellServices::recordScenes);
}
void ShellServices::recordScenes() {
    for (const auto &item : m_scenes.scenes()) {
        const auto scene = item.toMap();
        const auto id = scene.value("id").toString();
        const auto visual = scene.value("visual").toMap();
        const bool customized = scene.value("customized").toBool();
        for (const auto *option : SceneOptions) {
            const auto key = QStringLiteral("scenes.%1.%2").arg(id, QString::fromLatin1(option));
            if (customized)
                m_settings.setValue(key, visual.value(QString::fromLatin1(option)));
            else
                m_settings.reset(key);
        }
    }
}
QVariantMap ShellServices::weather() const { return m_weather.reading(); }
QVariantList ShellServices::windowsForApplication(const QString &appId) {
    QVariantList result;
    if (appId.isEmpty())
        return result;
    const auto windows = windowManager()->windows();
    for (auto window = windows.crbegin(); window != windows.crend(); ++window) {
        if (windowApplication(window->toMap()) == appId)
            result.append(*window);
    }
    return result;
}
bool ShellServices::launch(const QString &appId) {
    if (!m_applications.preview()) {
        if (m_liveWindowManager) {
            const auto windows = m_liveWindowManager->windows();
            // Raise the already-focused instance of this group first. Otherwise
            // prefer its topmost visible window, then restore a minimized one.
            // An application's launch success is never a substitute for focus.
            for (int preference = 0; preference < 3; ++preference) {
                for (auto window = windows.crbegin(); window != windows.crend(); ++window) {
                    const auto data = window->toMap();
                    const bool minimized = data.value("minimized").toBool();
                    const bool selected = preference == 0
                                              ? data.value("active").toBool() && !minimized
                                          : preference == 1 ? !minimized
                                                            : true;
                    if (selected && windowApplication(data) == appId)
                        return m_liveWindowManager->activateWindow(data.value("id").toString());
                }
            }
        }
        if (m_desktopApplications.launch(appId))
            return true;
        showNotice(tr("That application is unavailable"));
        return false;
    }
    if (appId == "android-sketch" && !m_waydroid.state().value("running").toBool()) {
        showNotice(tr("Preview: start the Android session first"));
        return false;
    }
    if (!m_applications.activate(appId)) {
        showNotice(tr("That application is unavailable"));
        return false;
    }
    showNotice(tr("Preview: %1 is active").arg(m_applications.nameFor(appId)));
    return true;
}
bool ShellServices::captureScreenshot(const QString &screenName) {
    if (!m_applications.preview()) {
        const auto program = QStandardPaths::findExecutable(QStringLiteral("spectacle"));
        if (!program.isEmpty() && QProcess::startDetached(program, {"--region", "--gui"}))
            return true;
        showNotice(tr("Screenshot tool is unavailable. Install kde-spectacle."));
        return false;
    }
    m_screenshot.clearFrozenFrame();
    emit screenshotOverlayRequested(screenName, false);
    return true;
}
QString ShellServices::screenshotSavePath() const { return m_screenshot.savePath(); }
bool ShellServices::cropScreenshotFile(const QString &sourcePath, const QString &destPath, qreal x,
                                       qreal y, qreal w, qreal h, qreal dpr) const {
    return m_screenshot.cropAndSaveFile(sourcePath, destPath, x, y, w, h, dpr);
}
bool ShellServices::copyScreenshotFile(const QString &path) const {
    return m_screenshot.copyFileToClipboard(path);
}
QVariantMap ShellServices::agentForWorkspace(const QString &workspaceId) const {
    for (const auto &entry : m_agentSessions) {
        const auto map = entry.toMap();
        if (map.value("active").toBool() && map.value("workspaceId").toString() == workspaceId)
            return map;
    }
    return {};
}
void ShellServices::setAgentWorkspace(const QString &name, const QString &workspaceId,
                                      const QString &task) {
    const auto trimmedName = name.trimmed();
    const auto wsNumber = workspaceId.section('-', -1);
    for (qsizetype i = 0; i < m_agentSessions.size(); ++i) {
        auto map = m_agentSessions.at(i).toMap();
        if (map.value("name").toString() == trimmedName) {
            if (workspaceId.isEmpty()) {
                m_agentSessions.removeAt(i);
            } else {
                map["workspaceId"] = workspaceId;
                map["workspaceName"] = wsNumber.isEmpty() ? workspaceId : wsNumber;
                map["task"] = task;
                map["active"] = true;
                m_agentSessions[i] = map;
            }
            emit agentSessionsChanged();
            return;
        }
    }
    if (!trimmedName.isEmpty() && !workspaceId.isEmpty()) {
        m_agentSessions.append(
            QVariantMap{{"id", trimmedName.toLower()},
                        {"name", trimmedName},
                        {"workspaceId", workspaceId},
                        {"workspaceName", wsNumber.isEmpty() ? workspaceId : wsNumber},
                        {"task", task},
                        {"accent", QStringLiteral("lilac")},
                        {"active", true}});
        emit agentSessionsChanged();
    }
}
void ShellServices::updateWallpaper() {
    if (m_applyingWallpaper)
        return;
    const auto configDir =
        m_settings.persistent() ? QFileInfo(m_settings.path()).dir().absolutePath() : QString{};
    m_wallpaperTheme.configure(
        configDir,
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/wallpapers");
    const auto choice = m_state.value("appearance.wallpaper").toString();
    const auto customUrl = QUrl(m_settings.value("appearance.wallpaperFile").toString());
    const auto scheme = m_settings.value("appearance.paletteScheme").toString();
    const auto selectionKey =
        QStringLiteral("%1|%2|%3|%4").arg(configDir, choice, customUrl.toString(), scheme);
    if (!m_wallpaperTheme.enabled()) {
        m_lastWallpaperSelectionKey.clear();
        m_wallpaperTheme.selectPreviewPack(choice, scheme);
    } else if (selectionKey != m_lastWallpaperSelectionKey) {
        m_lastWallpaperSelectionKey = selectionKey;
        m_wallpaperTheme.select(choice, customUrl, scheme);
    }
    if (m_settings.persistent()) {
        const auto cacheDir =
            QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/wallpaper-depth";
        const auto modelDir =
            QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/owode/models";
        m_matting.configure(cacheDir, modelDir);
        m_matting.setActiveModel(m_settings.value("wallpaper.depthModel").toString());
        if (m_wallpaperTheme.hasThemePack(choice)) {
            const auto pack = m_wallpaperTheme.packInfo(choice);
            const bool hasAuthoredFg = !pack.value("foregroundDayUrl").toString().isEmpty();
            const auto packSource =
                hasAuthoredFg
                    ? QString{}
                    : QUrl(m_darkMode ? pack.value("nightUrl").toString()
                                      : pack.value("dayUrl").toString())
                          .toLocalFile();
            m_matting.selectSource(
                choice, packSource,
                !hasAuthoredFg && m_settings.value("wallpaper.depthEnabled").toBool());
        } else {
            const auto stem =
                choice == "snow"
                    ? (m_darkMode ? QStringLiteral("first-night") : QStringLiteral("first-light"))
                : QStringList{"abstract", "quiet", "kemono"}.contains(choice)
                    ? choice + (m_darkMode ? QStringLiteral("-night") : QString())
                    : (m_darkMode ? QStringLiteral("first-night") : QStringLiteral("first-light"));
            const auto sourcePath = choice == "custom"
                                        ? customUrl.toLocalFile()
                                        : QStringLiteral(":/assets/wallpapers/%1.svg").arg(stem);
            m_matting.selectSource(choice, sourcePath,
                                   m_settings.value("wallpaper.depthEnabled").toBool());
        }
    } else {
        m_matting.configure({}, {});
    }
}
void ShellServices::syncWallpaperAppearance(bool darkMode) {
    if (m_darkMode == darkMode && m_matting.enabled() == m_settings.persistent())
        return;
    m_darkMode = darkMode;
    updateWallpaper();
}
bool ShellServices::importWallpaper(const QUrl &source) {
    return m_wallpaperTheme.importImage(source,
                                        m_settings.value("appearance.paletteScheme").toString());
}
bool ShellServices::importWallpaperAddress(const QString &address) {
    auto location = address.trimmed();
    if (location.isEmpty())
        return false;
    if (location == "~" || location.startsWith("~/"))
        location = QDir::homePath() + location.mid(1);
    return importWallpaper(QUrl::fromUserInput(location, QDir::homePath(), QUrl::AssumeLocalFile));
}
QString ShellServices::windowApplication(const QVariantMap &window) const {
    return m_desktopApplications.windowGroupId(window);
}
void ShellServices::reconcileWindows() {
    if (m_liveWindowManager)
        m_applications.setRuntimeApplications(
            m_desktopApplications.runtimeApplications(m_liveWindowManager->windows()));
}
void ShellServices::showOsd(const QString &kind, int value) {
    showNotice(kind == "volume" ? tr("Volume") : tr("Brightness"));
    m_osdValue = value;
    emit messageChanged();
}
void ShellServices::showNotice(const QString &message) {
    m_message = message;
    m_osdValue = -1;
    m_noticeTimer.start();
    emit messageChanged();
}
void ShellServices::copyText(const QString &text) const {
    if (auto *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}
} // namespace klde
