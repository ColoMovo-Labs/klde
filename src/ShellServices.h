// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "applications/DesktopApplicationBackend.h"
#include "backends/BlurBackend.h"
#include "backends/KWinWindowManagerBackend.h"
#include "backends/MockSystemBackend.h"
#include "backends/MockWindowManagerBackend.h"
#include "backends/PresentationBackends.h"
#include "capture/KWinScreenshotBackend.h"
#include "desktop/DesktopItemsBackend.h"
#include "extensions/ExtensionManagerBackend.h"
#include "i18n/LocaleVoiceModel.h"
#include "input/Fcitx5Backend.h"
#include "live/HostTelemetrySource.h"
#include "live/LiveSystemBackend.h"
#include "live/LiveWaydroidBackend.h"
#include "live/MprisSource.h"
#include "live/PowerProfilesSource.h"
#include "live/UPowerBatterySource.h"
#include "live/UpdateService.h"
#include "mock/SystemStateModel.h"
#include "models/ApplicationModel.h"
#include "models/NotificationModel.h"
#include "models/PowerSceneController.h"
#include "notifications/NotificationServer.h"
#include "platform/common/AppearanceController.h"
#include "platform/common/DisplayScaleController.h"
#include "platform/common/DisplayServerBackend.h"
#include "platform/common/ScreenModel.h"
#include "platform/common/SessionRuntimeBackend.h"
#include "platform/common/SystemSettingsBridge.h"
#include "platform/wayland/NativeSurfaceController.h"
#include "settings/ShellSettings.h"
#include "settings/TodoStore.h"
#include "shortcuts/ShortcutRegistry.h"
#include "status/StatusModuleRegistry.h"
#include "status/StatusNotifierHost.h"
#include "theme/WallpaperMatting.h"
#include "theme/WallpaperTheme.h"
#include "weather/WeatherService.h"
#include <QTimer>
#include <QUrl>

class QQmlEngine;
class QJSEngine;

namespace klde {
class ShellServices final : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Shell)
    QML_SINGLETON
    Q_PROPERTY(klde::SystemBackend *system READ system CONSTANT)
    Q_PROPERTY(klde::WindowManagerBackend *windowManager READ windowManager CONSTANT)
    Q_PROPERTY(klde::BlurBackend *blur READ blur CONSTANT)
    Q_PROPERTY(klde::ApplicationModel *applications READ applications CONSTANT)
    Q_PROPERTY(klde::DockApplicationModel *dockApplications READ dockApplications CONSTANT)
    Q_PROPERTY(
        klde::DesktopApplicationBackend *desktopApplications READ desktopApplications CONSTANT)
    Q_PROPERTY(klde::ApplicationFilterModel *search READ search CONSTANT)
    Q_PROPERTY(klde::PowerSceneController *scenes READ scenes CONSTANT)
    Q_PROPERTY(klde::ShortcutRegistry *shortcuts READ shortcuts CONSTANT)
    Q_PROPERTY(QVariantMap weather READ weather NOTIFY weatherChanged)
    Q_PROPERTY(klde::WeatherService *weatherService READ weatherService CONSTANT)
    Q_PROPERTY(klde::LocaleVoiceModel *language READ language CONSTANT)
    Q_PROPERTY(klde::InputMethodBackend *input READ input CONSTANT)
    Q_PROPERTY(klde::DisplayServerBackend *displayServer READ displayServer CONSTANT)
    Q_PROPERTY(klde::SessionRuntimeBackend *session READ session CONSTANT)
    Q_PROPERTY(klde::NativeSurfaceController *surface READ surface CONSTANT)
    Q_PROPERTY(klde::ScreenModel *screens READ screens CONSTANT)
    Q_PROPERTY(klde::DisplayScaleController *displayScale READ displayScale CONSTANT)
    Q_PROPERTY(klde::AppearanceController *appearance READ appearance CONSTANT)
    Q_PROPERTY(klde::SystemStateModel *state READ state CONSTANT)
    Q_PROPERTY(klde::ShellSettings *settings READ settings CONSTANT)
    Q_PROPERTY(klde::TodoStore *todos READ todos CONSTANT)
    Q_PROPERTY(klde::KWinScreenshotBackend *screenshot READ screenshot CONSTANT)
    Q_PROPERTY(klde::DesktopItemsBackend *desktopItems READ desktopItems CONSTANT)
    Q_PROPERTY(klde::ExtensionManagerBackend *extensions READ extensions CONSTANT)
    Q_PROPERTY(klde::SystemSettingsBridge *systemSettings READ systemSettings CONSTANT)
    Q_PROPERTY(QObject *wifiNetworks READ wifiNetworks CONSTANT)
    Q_PROPERTY(klde::MockScenarioManager *mockScenarios READ mockScenarios CONSTANT)
    Q_PROPERTY(klde::NotificationModel *notifications READ notifications CONSTANT)
    Q_PROPERTY(klde::StatusModuleRegistry *ribbon READ ribbon CONSTANT)
    Q_PROPERTY(klde::StatusNotifierHost *tray READ tray CONSTANT)
    Q_PROPERTY(klde::TimeBackend *time READ time CONSTANT)
    Q_PROPERTY(klde::TelemetryBackend *telemetry READ telemetry CONSTANT)
    Q_PROPERTY(klde::WallpaperEffectsBackend *wallpaperEffects READ wallpaperEffects CONSTANT)
    Q_PROPERTY(klde::WaydroidBackend *waydroid READ waydroid CONSTANT)
    Q_PROPERTY(klde::UpdateService *updates READ updates CONSTANT)
    Q_PROPERTY(klde::WallpaperTheme *wallpaperTheme READ wallpaperTheme CONSTANT)
    Q_PROPERTY(klde::WallpaperMatting *matting READ matting CONSTANT)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(int osdValue READ osdValue NOTIFY messageChanged)
    Q_PROPERTY(QVariantList agentSessions READ agentSessions NOTIFY agentSessionsChanged)
    Q_PROPERTY(bool smokeTest READ smokeTest CONSTANT)
  public:
    explicit ShellServices(QObject *parent);
    static ShellServices *create(QQmlEngine *engine, QJSEngine *scriptEngine);
    SystemBackend *system() {
        if (m_liveSystem)
            return m_liveSystem.get();
        return &m_system;
    }
    WindowManagerBackend *windowManager() {
        if (m_liveWindowManager)
            return m_liveWindowManager.get();
        return &m_windowManager;
    }
    BlurBackend *blur() { return &m_blur; }
    ApplicationModel *applications() { return &m_applications; }
    DockApplicationModel *dockApplications() { return &m_dockApplications; }
    DesktopApplicationBackend *desktopApplications() { return &m_desktopApplications; }
    ApplicationFilterModel *search() { return &m_search; }
    PowerSceneController *scenes() { return &m_scenes; }
    ShortcutRegistry *shortcuts() { return &m_shortcuts; }
    WeatherService *weatherService() { return &m_weather; }
    LocaleVoiceModel *language() { return &m_language; }
    InputMethodBackend *input() { return &m_input; }
    DisplayServerBackend *displayServer() { return &m_displayServer; }
    SessionRuntimeBackend *session() { return &m_session; }
    NativeSurfaceController *surface() { return &m_surface; }
    ScreenModel *screens() { return &m_screens; }
    DisplayScaleController *displayScale() { return &m_displayScale; }
    AppearanceController *appearance() { return &m_appearance; }
    SystemStateModel *state() { return &m_state; }
    ShellSettings *settings() { return &m_settings; }
    TodoStore *todos() { return &m_todos; }
    KWinScreenshotBackend *screenshot() { return &m_screenshot; }
    DesktopItemsBackend *desktopItems() { return &m_desktopItems; }
    ExtensionManagerBackend *extensions() { return &m_extensions; }
    SystemSettingsBridge *systemSettings() { return &m_systemSettings; }
    QObject *wifiNetworks() const { return m_network.get(); }
    MockScenarioManager *mockScenarios() { return &m_mockScenarios; }
    NotificationModel *notifications() { return &m_notifications; }
    StatusModuleRegistry *ribbon() { return &m_ribbon; }
    StatusNotifierHost *tray() { return &m_tray; }
    Q_INVOKABLE bool previewAction(const QString &action);
    Q_INVOKABLE void watchMediaProgress(bool visible);
    Q_INVOKABLE bool seekMedia(const QString &trackToken, int percent);
    QVariantMap weather() const;
    TimeBackend *time() {
        if (m_systemTime)
            return m_systemTime.get();
        return &m_time;
    }
    TelemetryBackend *telemetry() { return &m_telemetry; }
    WallpaperEffectsBackend *wallpaperEffects() { return &m_wallpaperEffects; }
    WaydroidBackend *waydroid() {
        if (m_liveWaydroid)
            return m_liveWaydroid.get();
        return &m_waydroid;
    }
    UpdateService *updates() { return &m_updates; }
    QString message() const { return m_message; }
    int osdValue() const { return m_osdValue; }
    bool smokeTest() const { return m_smokeTest; }
    QVariantList agentSessions() const { return m_agentSessions; }
    Q_INVOKABLE QVariantMap agentForWorkspace(const QString &workspaceId) const;
    Q_INVOKABLE void setAgentWorkspace(const QString &name, const QString &workspaceId,
                                       const QString &task = {});
    Q_INVOKABLE bool launch(const QString &appId);
    Q_INVOKABLE QVariantList windowsForApplication(const QString &appId);
    Q_INVOKABLE bool captureScreenshot(const QString &screenName = {});
    Q_INVOKABLE QString screenshotSavePath() const;
    Q_INVOKABLE bool cropScreenshotFile(const QString &sourcePath, const QString &destPath, qreal x,
                                        qreal y, qreal w, qreal h, qreal dpr) const;
    Q_INVOKABLE bool copyScreenshotFile(const QString &path) const;
    Q_INVOKABLE void copyText(const QString &text) const;
    Q_INVOKABLE bool importWallpaper(const QUrl &source);
    Q_INVOKABLE bool importWallpaperAddress(const QString &address);
    Q_INVOKABLE void syncWallpaperAppearance(bool darkMode);
    WallpaperTheme *wallpaperTheme() { return &m_wallpaperTheme; }
    WallpaperMatting *matting() { return &m_matting; }
    Q_INVOKABLE void showNotice(const QString &message);
    // Applies persisted preferences once QML has set up the preview state, then
    // records later changes. A no-op unless persistence was enabled.
    Q_INVOKABLE void restoreSettings();
    void showOsd(const QString &kind, int value);
    void setGraphicsAvailable(bool available) { m_blur.setGraphicsAvailable(available); }
  signals:
    void messageChanged();
    void weatherChanged();
    void launcherRequested();
    // Super was pressed while the shell had keyboard focus.
    void dockPeekRequested();
    void agentSessionsChanged();
    void screenshotOverlayRequested(const QString &screenName, bool hasFrozenFrame);

  protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

  private:
    void projectState(const QString &path = {});
    void reconcileSystem();
    void reconcileWindows();
    QString windowApplication(const QVariantMap &window) const;
    void recordScenes();
    void updateWallpaper();
    MockSystemBackend m_system;
    MockWindowManagerBackend m_windowManager;
    std::unique_ptr<KWinWindowManagerBackend> m_liveWindowManager;
    PreviewBlurBackend m_blur;
    ApplicationModel m_applications;
    DockApplicationModel m_dockApplications;
    DesktopApplicationBackend m_desktopApplications;
    ApplicationFilterModel m_search;
    PowerSceneController m_scenes;
    ShortcutRegistry m_shortcuts;
    WeatherService m_weather;
    LocaleVoiceModel m_language;
    Fcitx5Backend m_input;
    DisplayServerBackend m_displayServer;
    SessionRuntimeBackend m_session;
    NativeSurfaceController m_surface;
    ScreenModel m_screens;
    DisplayScaleController m_displayScale;
    AppearanceController m_appearance;
    SystemStateModel m_state;
    ShellSettings m_settings;
    TodoStore m_todos;
    KWinScreenshotBackend m_screenshot;
    WallpaperTheme m_wallpaperTheme;
    WallpaperMatting m_matting;
    DesktopItemsBackend m_desktopItems;
    ExtensionManagerBackend m_extensions;
    QString m_lastWallpaperSelectionKey;
    bool m_applyingWallpaper = false;
    bool m_darkMode = false;
    SystemSettingsBridge m_systemSettings;
    MockScenarioManager m_mockScenarios;
    MockTimeBackend m_time;
    std::unique_ptr<SystemTimeBackend> m_systemTime;
    // Live system sources; created only for system/native sessions.
    std::unique_ptr<HostTelemetrySource> m_hostTelemetry;
    std::unique_ptr<UPowerBatterySource> m_battery;
    std::unique_ptr<QObject> m_network;
    std::unique_ptr<QObject> m_bluetooth;
    std::unique_ptr<LiveSystemBackend> m_liveSystem;
    std::unique_ptr<QObject> m_audio;
    std::unique_ptr<QObject> m_brightness;
    std::unique_ptr<QObject> m_nightLight;
    std::unique_ptr<PowerProfilesSource> m_profiles;
    std::unique_ptr<MprisSource> m_media;
    QString m_lastProfile;
    MockTelemetryBackend m_telemetry;
    WallpaperEffectsController m_wallpaperEffects;
    MockWaydroidBackend m_waydroid;
    std::unique_ptr<LiveWaydroidBackend> m_liveWaydroid;
    UpdateService m_updates;
    NotificationModel m_notifications;
    std::unique_ptr<NotificationServer> m_notificationServer;
    StatusModuleRegistry m_ribbon;
    StatusNotifierHost m_tray;
    bool m_syncing = false;
    bool m_settingsRestored = false;
    bool m_metaDown = false;
    bool m_metaUsed = false;
    QTimer m_noticeTimer;
    QString m_message;
    int m_osdValue = -1;
    QVariantList m_agentSessions;
    bool m_smokeTest = false;
};
} // namespace klde
