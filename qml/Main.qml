// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQml.Models
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import KLDE.Backends

ApplicationWindow {
    id: window
    property string initialView: "desktop"
    property bool initialDark: false
    property bool initialDarkBackdrop: false
    property string initialLocale: ""
    property string initialVoice: ""
    property string initialScenario: "laptop-balanced"
    property int initialDensity: 1
    property string initialWallpaper: "snow"
    property bool initialAmbient: false
    property bool initialFocus: false
    property string initialLockState: "ambient"
    property string initialIslandState: "idle"
    property int initialWelcomePage: 0
    property bool initialDebugGeometry: false
    property bool developerTools: false
    property bool nativeSurfaceMode: false
    objectName: "shellWindow"
    width: Tokens.previewWidth
    height: Tokens.previewHeight
    minimumWidth: Tokens.previewMinimumWidth
    minimumHeight: Tokens.previewMinimumHeight
    // In native-surface mode this controller window is hidden; the wallpaper,
    // ribbon and dock are separate LayerShellQt-backed QWindows below.
    visible: !nativeSurfaceMode
    title: I18n.t("shell.title")
    color: Tokens.background
    font: Tokens.body
    palette.window: Tokens.surface
    palette.windowText: Tokens.textPrimary
    palette.base: Tokens.surfaceElevated
    palette.text: Tokens.textPrimary
    palette.button: Tokens.surfaceContainer
    palette.buttonText: Tokens.textPrimary
    palette.highlight: Tokens.primary
    palette.highlightedText: Tokens.textOnPrimary
    palette.dark: Tokens.primary
    palette.mid: Tokens.outline
    palette.midlight: Tokens.surfaceContainer
    palette.light: Tokens.surfaceElevated
    palette.shadow: Tokens.shadow

    readonly property bool renderingAllowed: nativeSurfaceMode ? nativeWallpapers.count > 0 : visible && visibility !== Window.Minimized
    // Output name of the native surface that triggered the next view; consumed by showView.
    property string triggerScreen: ""
    // Bumped when a native top bar changes, so popupTop re-reads its height.
    property int ribbonRevision: 0
    function nativeRibbonHeight(name: string): real {
        const revision = ribbonRevision;
        for (let i = 0; i < nativeRibbons.count; ++i) {
            const ribbon = nativeRibbons.objectAt(i);
            if (ribbon && ribbon.visible && (name.length > 0 ? ribbon.name === name : ribbon.primary))
                return ribbon.exclusiveZone;
        }
        return Shell.ribbon.margin;
    }
    function peekDocks(): void {
        for (let i = 0; i < nativeDocks.count; ++i)
            nativeDocks.objectAt(i).peek();
    }
    property var pendingNativePanel: null
    property Popup screenshotSource: null
    property string screenshotScreenName: ""
    readonly property bool nativePanelVisible: panels ? panels.some(panel => panel !== settingsCenter && panel.visible) : false
    onNativePanelVisibleChanged: {
        if (!nativePanelVisible && !initialDarkBackdrop)
            Shell.screenshot.resetBackdropProbe();
    }
    readonly property Item panelParent: nativeSurfaceMode ? (nativePopupLoader.item ? (nativePopupLoader.item as ApplicationWindow).contentItem : null) : Overlay.overlay
    readonly property bool lockSurfaceMode: initialView === "lock-screen"
    readonly property bool welcomeMode: initialView === "welcome"
    readonly property var snapshot: Shell.state.snapshot
    readonly property real popupTop: nativeSurfaceMode ? nativeRibbonHeight(nativePopupLoader.item ? nativePopupLoader.item.outputName : "") + Tokens.space8 : ribbon.y + ribbon.restingHeight + Tokens.space16
    readonly property var panels: [launcher, quickSettings, blurLab, settingsCenter, trayPopup, inputPopup, notificationCenter, statusDashboard, candidate, mockLab, appSuite, systemUiGallery, temporalSettings, desktopFileDrawer, lockPreview, clockCanvas, sessionMenu, windowOverview, dockWindowList]
    onRenderingAllowedChanged: Shell.blur.renderingAllowed = renderingAllowed
    readonly property bool useCanvasClock: WallpaperSource.effects.mode === "depth" || Shell.settings.values["lockscreen.clockLayout"] === "free"
    property url lastMatteAsset: ""
    function captureAfterClosing(panel: Popup): void {
        screenshotScreenName = nativeSurfaceMode && nativePopupLoader.item ? nativePopupLoader.item.outputName : "";
        screenshotSource = panel;
        panel.close();
    }
    Connections {
        target: window.screenshotSource
        function onClosed(): void {
            const screen = window.screenshotScreenName;
            window.screenshotSource = null;
            window.screenshotScreenName = "";
            Qt.callLater(() => Shell.captureScreenshot(screen));
        }
    }
    function openPendingNativePanel(): void {
        if (pendingNativePanel && nativePopupLoader.item && (nativePopupLoader.item as Window).visible) {
            const panel = pendingNativePanel;
            panel.open();
            pendingNativePanel = null;
        }
    }
    function applyScene(): void {
        const visual = Shell.scenes.current.visual;
        const automaticDark = Shell.settings.path.length > 0 ? Shell.appearance.scheduledDark(Shell.time.reading.dateTime, Shell.settings.values["appearance.dayStart"], Shell.settings.values["appearance.nightStart"]) : initialDark;
        Tokens.darkMode = visual.theme === "auto" ? automaticDark : visual.theme === "dark";
        Tokens.transparencyEnabled = visual.transparency;
        Tokens.shadowsEnabled = visual.shadows;
        Tokens.shadowLevel = visual.shadowLevel;
        Tokens.motionLevel = visual.motion;
        Tokens.reducedMotion = visual.motion === 0;
        Tokens.densityMode = visual.density;
        Shell.syncWallpaperAppearance(Tokens.darkMode);
        const activePack = WallpaperSource.themePack;
        const packBg = activePack && activePack.dayUrl ? (Tokens.darkMode && activePack.nightUrl ? activePack.nightUrl : activePack.dayUrl) : "";
        const packFg = activePack ? (Tokens.darkMode ? (activePack.foregroundNightUrl || activePack.foregroundDayUrl || "") : (activePack.foregroundDayUrl || "")) : "";
        const depthBackground = WallpaperSource.effects.customBackground || packBg;
        const depthForeground = WallpaperSource.customForeground || packFg || (WallpaperSource.effects.customBackground ? "" : Shell.matting.foregroundAsset.toString());
        Shell.settings.publishLockAppearance(visual.transparency, visual.blurEnabled, visual.blurQuality, Tokens.darkMode,
                                             Tokens.monetPalette, depthForeground, depthBackground);
        Shell.appearance.publish(Tokens.darkMode, {
            surface: Tokens.surface,
            view: Tokens.background,
            text: Tokens.textPrimary,
            secondary: Tokens.textSecondary,
            accent: Tokens.primary,
            onAccent: Tokens.textOnPrimary,
            error: Tokens.error
        }, Tokens.reducedMotion, Shell.settings.values["appearance.kdeSuiteTheme"] !== false);
        Shell.appearance.configureWindows(Shell.settings.values["appearance.windowRadius"], Shell.settings.values["appearance.focusBorder"], Tokens.primary, Tokens.reducedMotion);
    }
    function showNotification(notificationId: string): void {
        notificationCenter.focusedNotificationId = notificationId;
        Shell.notifications.markRead(notificationId);
        const moved = nativeSurfaceMode && nativePopupLoader.item && nativePopupLoader.item.outputName !== triggerScreen;
        if (!notificationCenter.opened || moved)
            showView("notifications");
    }
    function showView(view: string): void {
        let target = null;
        // Opening the settings center on a named page never toggles it closed.
        let toggle = true;
        const settingsPage = {
            "settings-appearance": "appearance",
            "wallpaper-effects": "appearance",
            "waydroid": "android",
            "updates": "updates",
            "power-scenes": "power",
            "weather": "weather",
            "language": "language",
            "ribbon-settings": "ribbon",
            "extensions": "extensions",
            "settings-extensions": "extensions",
            "settings-shortcuts": "shortcuts",
            "settings-displays": "displays",
            "settings-workspaces": "workspaces",
            "settings-about": "about"
        }[view];
        if (settingsPage !== undefined) {
            settingsCenter.openPage(settingsPage);
            target = settingsCenter;
            toggle = false;
        }
        switch (view) {
        case "settings":
            target = settingsCenter;
            break;
        case "session":
            target = sessionMenu;
            break;
        case "temporal":
        case "weather-preview":
            target = temporalSettings;
            break;
        case "lock-preview":
            target = lockPreview;
            break;
        case "clock-canvas":
            target = clockCanvas;
            break;
        case "launcher":
            target = launcher;
            break;
        case "quick-settings-expanded":
            quickSettings.expanded = true;
            target = quickSettings;
            break;
        case "quick-settings":
            target = quickSettings;
            break;
        case "blur":
            target = blurLab;
            break;
        case "tray":
            target = trayPopup;
            break;
        case "input":
            target = inputPopup;
            break;
        case "notifications":
            target = notificationCenter;
            break;
        case "overview":
            target = windowOverview;
            break;
        case "dock-windows":
            target = dockWindowList;
            break;
        case "ribbon":
            target = statusDashboard;
            break;
        case "input-candidate":
            target = candidate;
            break;
        case "mock-lab":
            target = mockLab;
            break;
        case "app-suite":
            target = appSuite;
            break;
        case "file-drawer":
            target = desktopFileDrawer;
            break;
        case "gallery":
            target = systemUiGallery;
            break;
        case "screenshot":
            for (const panel of panels)
                panel.close();
            if (!Shell.applications.preview) {
                Shell.captureScreenshot(triggerScreen);
                triggerScreen = "";
                return;
            }
            captureOverlay.openOverlay();
            triggerScreen = "";
            return;
        }
        if (captureOverlay.active)
            captureOverlay.closeOverlay();
        const close = toggle && target && target.opened;
        // A panel opened from another output closes here and reopens there.
        const standaloneSettings = nativeSurfaceMode && target === settingsCenter;
        const moved = nativeSurfaceMode && !standaloneSettings && nativePopupLoader.item && nativePopupLoader.item.outputName !== triggerScreen;
        for (const panel of panels)
            if (panel !== target)
                panel.close();
        if (target) {
            if (close && !moved) {
                pendingNativePanel = null;
                target.close();
            } else if (standaloneSettings && nativeSettingsLoader.item) {
                pendingNativePanel = null;
                nativeSettingsLoader.item.showOnOutput(triggerScreen);
                settingsCenter.open();
            } else if (nativeSurfaceMode) {
                if (Shell.settings.values["appearance.adaptiveBlurContrast"] !== false && !Tokens.darkMode) {
                    const hostW = nativePopupLoader.item ? nativePopupLoader.item.width : window.width;
                    const hostH = nativePopupLoader.item ? nativePopupLoader.item.height : window.height;
                    Shell.screenshot.probeBackdropRegion(triggerScreen, target.x, target.y,
                                                         Math.max(120, target.width),
                                                         Math.max(120, target.height),
                                                         hostW, hostH);
                }
                if (nativePopupLoader.item)
                    nativePopupLoader.item.route(triggerScreen);
                pendingNativePanel = target;
                Qt.callLater(openPendingNativePanel);
            } else {
                target.open();
            }
        }
        triggerScreen = "";
    }
    function moduleAction(id: string, anchor: StatusModule): void {
        if (id === "launcher")
            showView("launcher");
        else if (id === "overview" || id === "context")
            showView("overview");
        else if (id === "notifications")
            showView("notifications");
        else if (id === "weather")
            showView("weather");
        else if (id === "tray")
            showView("tray");
        else if (id === "input") {
            inputPopup.anchorControl = anchor;
            showView("input");
        } else if (id === "scene")
            showView("power-scenes");
        else if (id === "time")
            showView("temporal");
        else if (id === "ribbon-settings")
            showView("ribbon-settings");
        else if (id === "ribbon-overflow" || id === "cpu" || id === "memory" || id === "temperature" || id === "battery")
            showView("ribbon");
        else if (id === "power")
            requestSessionMenu();
        else
            showView("quick-settings");
    }
    function requestSessionMenu(): void {
        if (Shell.session.managed || window.nativeSurfaceMode)
            showView("session");
        else
            Shell.system.requestSessionAction("shutdown");
    }
    SessionMenu {
        id: sessionMenu
        parent: window.panelParent
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    WindowOverview {
        id: windowOverview
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
        onManageWorkspacesRequested: window.showView("settings-workspaces")
    }
    DockWindowList {
        id: dockWindowList
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? Math.max(Tokens.space16, parent.height - height - Tokens.dockHeight - Tokens.space24 * 2) : 0
    }
    Connections {
        target: Shell.scenes
        function onCurrentChanged(): void {
            window.applyScene();
        }
    }
    Connections {
        target: Shell.time
        function onChanged(): void {
            if (Shell.scenes.current.visual.theme === "auto")
                window.applyScene();
        }
    }
    Connections {
        target: Shell.appearance
        function onSyncRequested(): void {
            window.applyScene();
        }
    }
    Connections {
        target: Tokens
        function onPrimaryChanged(): void {
            Qt.callLater(window.applyScene);
        }
        function onMonetPaletteChanged(): void {
            Qt.callLater(window.applyScene);
        }
        function onWallpaperChoiceChanged(): void {
            Qt.callLater(window.applyScene);
        }
    }
    Connections {
        target: Shell.settings
        function onValueChanged(key: string): void {
            if (key.startsWith("lockscreen.clock") || key.startsWith("desktop.clock") || key.startsWith("wallpaper.") || ["appearance.dayStart", "appearance.nightStart", "appearance.windowRadius", "appearance.focusBorder", "appearance.wallpaper", "appearance.wallpaperFile", "appearance.paletteScheme", "appearance.kdeSuiteTheme"].indexOf(key) >= 0)
                window.applyScene();
            else if (key.startsWith("depth."))
                Qt.callLater(window.applyScene);
        }
    }
    Connections {
        target: Shell.matting
        function onChanged(): void {
            if (Shell.settings.persistent && Shell.matting.foregroundAsset !== window.lastMatteAsset) {
                window.lastMatteAsset = Shell.matting.foregroundAsset;
                window.applyScene();
            }
        }
    }
    Connections {
        target: Shell
        function onLauncherRequested(): void {
            window.showView("launcher");
        }
        function onDockPeekRequested(): void {
            dock.peek();
            window.peekDocks();
        }
        function onScreenshotOverlayRequested(screenName: string, hasFrozenFrame: bool): void {
            window.triggerScreen = screenName;
            window.showView("screenshot");
        }
    }
    Component.onCompleted: {
        if (Shell.applications.preview)
            Shell.mockScenarios.apply(initialScenario);
        if (initialLocale.length > 0)
            Shell.language.setLocale(initialLocale);
        if (initialVoice.length > 0)
            Shell.language.setVoice(initialVoice);
        Shell.scenes.customize("density", initialDensity);
        Shell.state.requestValue("appearance.wallpaper", initialWallpaper);
        Tokens.debugGeometry = initialDebugGeometry;
        // Persisted preferences win over the preview defaults set above.
        Shell.restoreSettings();
        if (initialAmbient || initialFocus)
            Shell.state.requestValue("appearance.ambient", true);
        if (initialFocus)
            Shell.state.requestValue("appearance.focus", true);
        applyScene();
        if (Shell.applications.preview && initialIslandState === "notification")
            Shell.notifications.presentDemoPopup();
        showView(developerTools ? "mock-lab" : initialView);
    }
    Binding {
        target: Tokens
        property: "locale"
        value: Shell.language.locale
    }
    Binding {
        target: Tokens
        property: "accentChoice"
        value: Shell.settings.values["appearance.accent"]
    }
    Binding {
        target: Tokens
        property: "wallpaperPalette"
        value: Tokens.darkMode ? Shell.wallpaperTheme.dark : Shell.wallpaperTheme.light
    }
    Binding {
        target: Tokens
        property: "darkWallpaperPalette"
        value: Shell.wallpaperTheme.dark
    }
    Binding {
        target: Tokens
        property: "glassBackdropDark"
        value: window.initialDarkBackdrop || (Shell.settings.values["appearance.adaptiveBlurContrast"] !== false && !Tokens.darkMode && window.nativePanelVisible && Shell.screenshot.backdropDark)
    }
    Binding {
        target: Tokens
        property: "wallpaperChoice"
        value: window.snapshot.appearance.wallpaper
    }
    DesktopForm {
        id: desktopLayout
        anchors.fill: parent
        showSamples: false
    }
    WallpaperLayers {
        id: wallpaper
        parent: desktopLayout.backgroundHost
        anchors.fill: parent
        allowDesktopClock: (Shell.settings.persistent || window.useCanvasClock) && !window.welcomeMode && (!window.snapshot.appearance.ambient || window.useCanvasClock)
        visible: !window.nativeSurfaceMode
    }
    DesktopCanvas {
        id: previewDesktopCanvas
        parent: desktopLayout.backgroundHost
        anchors.fill: parent
        anchors.topMargin: Tokens.ribbonBandHeight + Shell.ribbon.margin + Tokens.space16
        anchors.bottomMargin: Tokens.dockHeight + Tokens.space32
        anchors.leftMargin: Tokens.space16
        anchors.rightMargin: Tokens.space16
        z: 5
        visible: !window.nativeSurfaceMode && !window.welcomeMode && !window.lockSurfaceMode && !window.snapshot.appearance.focus
        onDrawerRequested: window.showView("file-drawer")
        onExtensionsRequested: window.showView("extensions")
        onWallpaperSettingsRequested: window.showView("settings-appearance")
    }
    StatusRibbon {
        id: ribbon
        objectName: "statusRibbon"
        visible: !window.nativeSurfaceMode && !window.welcomeMode && Shell.ribbon.enabled
        x: Shell.ribbon.margin
        y: Shell.ribbon.margin
        width: parent.width - x * 2
        height: implicitHeight
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        islandState: window.initialIslandState
        onAction: (moduleId, anchor) => window.moduleAction(moduleId, anchor)
        onNotificationRequested: notificationId => window.showNotification(notificationId)
    }
    WidgetHost {
        id: weatherLoader
        widgetId: "weather"
        visible: !window.welcomeMode && !window.snapshot.appearance.ambient
        x: Tokens.desktopMargin
        y: window.popupTop
        renderingAllowed: window.renderingAllowed
        sourceComponent: Component {
            WeatherWidget {
                weather: Shell.weather
                backdropSource: window.nativeSurfaceMode ? null : wallpaper
                onSettingsRequested: window.showView("weather")
            }
        }
    }
    ColumnLayout {
        id: welcomeColumn
        visible: !window.welcomeMode && !window.snapshot.appearance.ambient && window.snapshot.activeApp === "desktop"
        readonly property bool besideWeather: weatherLoader.item !== null && (dock.y - Tokens.space32 - (Tokens.display.pixelSize * 2 + Tokens.label.pixelSize + Tokens.space24)) < (weatherLoader.y + weatherLoader.height + Tokens.space16)
        x: besideWeather ? Tokens.desktopMargin + Tokens.weatherWidgetSize + Tokens.space24 : Tokens.desktopMargin
        anchors.bottom: dock.top
        anchors.bottomMargin: Tokens.space32
        width: Math.max(0, parent.width - x - Tokens.desktopMargin)
        spacing: Tokens.space8
        Label {
            text: I18n.t("shell.welcome")
            font: Tokens.display
            color: Tokens.textPrimary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            text: I18n.t("lab.desktop.hint")
            font: Tokens.label
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
    AmbientDesktop {
        id: desktopClock
        parent: desktopLayout.backgroundHost
        z: 1
        objectName: "desktopClockLayer"
        visible: !window.nativeSurfaceMode && !window.welcomeMode && window.snapshot.appearance.ambient && !window.useCanvasClock
        x: Tokens.desktopMargin
        y: window.popupTop + Tokens.space24
        width: parent.width - Tokens.desktopMargin * 2
        height: dock.y - y - Tokens.space24
    }
    WallpaperLayers {
        objectName: "desktopForeground"
        parent: desktopLayout.backgroundHost
        anchors.fill: parent
        foregroundOnly: true
        clockBounds: desktopClock.clockBounds
        z: obscuresClock ? 0 : 2
        visible: !window.nativeSurfaceMode && !window.welcomeMode && window.snapshot.appearance.ambient && !window.useCanvasClock
    }
    Surface {
        visible: !window.welcomeMode && window.snapshot.scratchpad
        anchors.centerIn: parent
        width: Math.min(Tokens.panelWidth, parent.width - Tokens.space32)
        height: Tokens.widgetSize
        ColumnLayout {
            anchors.fill: parent
            Label {
                text: I18n.t("lab.scratchpad.title")
                font: Tokens.title
                color: Tokens.textPrimary
            }
            OwoTextArea {
                Layout.fillWidth: true
                Layout.fillHeight: true
                placeholderText: I18n.t("lab.scratchpad.hint")
                Accessible.name: I18n.t("lab.scratchpad.title")
            }
        }
    }
    AutoHideDock {
        id: dock
        visible: !window.nativeSurfaceMode && !window.welcomeMode && !window.snapshot.appearance.focus && !launcher.visible
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        mode: Shell.settings.values["dock.mode"]
        anchors.horizontalCenter: parent.horizontalCenter
        y: desktopLayout.dockHost.y
        width: implicitWidth
        height: implicitHeight
        edgeGap: Math.max(0, window.height - desktopLayout.dockHost.y - Tokens.dockHeight)
        maximumWidth: window.width - Tokens.space32
        onLauncherRequested: window.showView("launcher")
        onSettingsRequested: window.showView("quick-settings")
        onAppWindowsRequested: appId => {
            dockWindowList.applicationId = appId;
            window.showView("dock-windows");
        }
    }
    Launcher {
        id: launcher
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? Math.max(Tokens.space16, parent.height - height - Tokens.space24) : 0
        onSettingsRequested: window.showView("quick-settings")
        onClosed: {
            if (!window.nativeSurfaceMode)
                dock.focusLauncher();
            else
                window.peekDocks();
        }
    }
    SettingsCenter {
        id: settingsCenter
        standalone: window.nativeSurfaceMode
        parent: standalone ? (nativeSettingsLoader.item ? (nativeSettingsLoader.item as ApplicationWindow).contentItem : null) : window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
        onViewRequested: view => window.showView(view)
        onClosed: {
            if (standalone && nativeSettingsLoader.item)
                nativeSettingsLoader.item.hide();
        }
    }
    QuickSettings {
        id: quickSettings
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? Math.round(Math.max(Shell.ribbon.margin, parent.width - width - Shell.ribbon.margin)) : 0
        y: window.popupTop
        onBlurRequested: window.showView("blur")
        onSettingsRequested: window.showView("settings")
        onViewRequested: view => window.showView(view)
        onScreenshotRequested: window.captureAfterClosing(quickSettings)
    }
    BlurLab {
        id: blurLab
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    TrayPopup {
        id: trayPopup
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? Math.round(Math.max(Shell.ribbon.margin, parent.width - width - Shell.ribbon.margin)) : 0
        y: window.popupTop
    }
    InputPopup {
        id: inputPopup
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        y: window.popupTop
        onSettingsRequested: window.showView("language")
    }
    NotificationCenter {
        id: notificationCenter
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: Shell.ribbon.margin
        y: window.popupTop
        heightLimit: parent ? Math.max(220, Math.min(Tokens.settingsHeight, parent.height - y - (dock.visible ? Tokens.dockHeight + Tokens.space24 : Tokens.space16))) : Tokens.settingsHeight
    }
    StatusDashboard {
        id: statusDashboard
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: window.popupTop
        onCustomizeRequested: window.showView("ribbon-settings")
        onAction: moduleId => window.moduleAction(moduleId, null)
    }
    CandidatePreview {
        id: candidate
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    MockLab {
        id: mockLab
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
        onViewRequested: view => window.showView(view)
    }
    AppSuitePreview {
        id: appSuite
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    SystemUiGallery {
        id: systemUiGallery
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    TemporalSettings {
        id: temporalSettings
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: window.popupTop
        heightLimit: parent ? Math.max(320, parent.height - y - (dock.visible ? Tokens.dockHeight + Tokens.space24 : Tokens.space16)) : Tokens.settingsHeight
        onWeatherRequested: window.showView("weather")
        onScreenshotRequested: window.captureAfterClosing(temporalSettings)
    }
    DesktopFileDrawerPopup {
        id: desktopFileDrawer
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? Math.round(Math.max(Shell.ribbon.margin, parent.width - width - Shell.ribbon.margin)) : 0
        y: window.popupTop
        heightLimit: parent ? Math.max(340, parent.height - y - (dock.visible ? Tokens.dockHeight + Tokens.space24 : Tokens.space16)) : 560
    }
    LockScreenPreview {
        id: lockPreview
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    ClockCanvasEditor {
        id: clockCanvas
        parent: window.panelParent
        backdropSource: window.nativeSurfaceMode ? null : wallpaper
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
    }
    CaptureOverlay {
        id: captureOverlay
        parent: window.panelParent
        captureTarget: desktopLayout
    }
    Shortcut {
        sequence: "Print"
        enabled: !window.nativeSurfaceMode && !window.lockSurfaceMode && !window.welcomeMode
        onActivated: Shell.captureScreenshot(window.nativeSurfaceMode && nativePopupLoader.item ? nativePopupLoader.item.outputName : "")
    }
    // Screen-edge long-press (3s) + inward swipe drawers
    MouseArea {
        id: leftEdgeDrawerTrigger
        objectName: "leftEdgeDrawerTrigger"
        property int edgeHoldMs: 350
        property bool holdArmed: false
        property real pressX: 0
        visible: !window.nativeSurfaceMode && !window.lockSurfaceMode && !window.welcomeMode
        x: 0
        y: ribbon.y + ribbon.restingHeight
        width: Tokens.space8
        height: Math.max(0, parent.height - y)
        z: 40
        hoverEnabled: false
        onPressed: mouse => {
            holdArmed = false;
            pressX = mouse.x;
        }
        onPositionChanged: mouse => {
            if (pressed && holdArmed && (mouse.x - pressX) >= 36) {
                holdArmed = false;
                window.showView("notifications");
            }
        }
        onReleased: holdArmed = false
        onCanceled: holdArmed = false
        Timer {
            interval: leftEdgeDrawerTrigger.edgeHoldMs
            running: leftEdgeDrawerTrigger.pressed && !leftEdgeDrawerTrigger.holdArmed
            onTriggered: leftEdgeDrawerTrigger.holdArmed = true
        }
        Rectangle {
            visible: leftEdgeDrawerTrigger.pressed
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: leftEdgeDrawerTrigger.holdArmed ? Tokens.space6 : Tokens.space3
            height: 72
            radius: width / 2
            color: leftEdgeDrawerTrigger.holdArmed ? Tokens.primary : Tokens.primaryContainer
        }
    }
    MouseArea {
        id: rightEdgeDrawerTrigger
        objectName: "rightEdgeDrawerTrigger"
        property int edgeHoldMs: 350
        property bool holdArmed: false
        property real pressX: 0
        visible: !window.nativeSurfaceMode && !window.lockSurfaceMode && !window.welcomeMode
        anchors.right: parent.right
        y: ribbon.y + ribbon.restingHeight
        width: Tokens.space8
        height: Math.max(0, parent.height - y)
        z: 40
        hoverEnabled: false
        onPressed: mouse => {
            holdArmed = false;
            pressX = mouse.x;
        }
        onPositionChanged: mouse => {
            if (pressed && holdArmed && (pressX - mouse.x) >= 36) {
                holdArmed = false;
                window.showView("quick-settings");
            }
        }
        onReleased: holdArmed = false
        onCanceled: holdArmed = false
        Timer {
            interval: rightEdgeDrawerTrigger.edgeHoldMs
            running: rightEdgeDrawerTrigger.pressed && !rightEdgeDrawerTrigger.holdArmed
            onTriggered: rightEdgeDrawerTrigger.holdArmed = true
        }
        Rectangle {
            visible: rightEdgeDrawerTrigger.pressed
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: rightEdgeDrawerTrigger.holdArmed ? Tokens.space6 : Tokens.space3
            height: 72
            radius: width / 2
            color: rightEdgeDrawerTrigger.holdArmed ? Tokens.primary : Tokens.primaryContainer
        }
    }
    LockScreenSurface {
        id: lockSurface
        anchors.fill: parent
        visible: window.lockSurfaceMode
        z: 1000
        stateName: window.initialLockState
    }
    Loader {
        anchors.fill: parent
        active: window.welcomeMode
        z: 1000
        sourceComponent: WelcomeFlow {
            pageIndex: window.initialWelcomePage
            onFinished: window.initialView = "desktop"
        }
    }

    Connections {
        target: Shell.session
        function onWindowOverviewRequested(): void {
            if (!windowOverview.opened && window.pendingNativePanel !== windowOverview)
                window.showView("overview");
        }
        function onHelloRequested(): void {
            helloWindowLoader.active = true;
            const hello = helloWindowLoader.item as Window;
            if (hello) {
                if (hello.visibility === Window.Minimized)
                    hello.showNormal();
                else
                    hello.show();
                hello.requestActivate();
            }
        }
    }
    Loader {
        id: helloWindowLoader
        active: false
        sourceComponent: ApplicationWindow {
            id: helloWindow
            objectName: "helloOwoWindow"
            title: "Hello, owo"
            transientParent: null
            flags: Qt.Window
            width: Math.min(860, Math.max(minimumWidth, Screen.width - Tokens.space32))
            height: Math.min(660, Math.max(minimumHeight, Screen.height - Tokens.ribbonBandHeight - Tokens.space32))
            minimumWidth: 420
            minimumHeight: 360
            color: Tokens.background
            font: Tokens.body
            palette: window.palette
            onClosing: {
                Shell.settings.setValue("onboarding.pending", false);
                Qt.callLater(() => {
                    if (!helloWindow.visible)
                        helloWindowLoader.active = false;
                });
            }
            WelcomeFlow {
                anchors.fill: parent
                focus: true
                onFinished: helloWindow.close()
            }
        }
    }
    OsdForm {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: dock.top
        anchors.bottomMargin: Tokens.space16
        width: Math.min(Tokens.panelWidth, parent.width - Tokens.space32)
        height: Math.max(Tokens.dockHeight, Tokens.controlHeight * Tokens.textScale)
        opacity: Shell.message.length > 0 ? 1 : 0
        visible: opacity > 0
        text: I18n.s(Shell.message) + (Shell.osdValue >= 0 ? "  " + Shell.osdValue + "%" : "")
        Accessible.role: Accessible.AlertMessage
        Behavior on opacity {
            NumberAnimation {
                duration: Tokens.springEffectsFast.duration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Tokens.springEffectsFast.curve
            }
        }
    }
    TemporalStudy {
        visible: window.initialView === "temporal-study"
        anchors.fill: parent
        z: 100
    }
    Loader {
        anchors.fill: parent
        z: 100
        active: window.initialView === "material-study"
        sourceComponent: Component {
            MaterialStudy {}
        }
    }
    ApplicationShortcuts {
        onAction: id => {
            if (id === "shell.launcher" || id === "shell.super-launcher")
                window.showView("launcher");
            else if (id === "shell.quick-settings")
                window.showView("quick-settings");
            else if (id === "preview.blur-lab")
                window.showView("blur");
            else if (id === "shell.mock-lab")
                window.showView("mock-lab");
            else if (id === "shell.notifications")
                window.showView("notifications");
            else if (id === "effects.reduced-motion")
                Shell.scenes.customize("motion", Tokens.reducedMotion ? 2 : 0);
            else
                Shell.previewAction(id);
        }
    }

    // Core surfaces never take keyboard focus. A separate, dismissible popup
    // host is mapped only while a panel is visible; it releases focus on close.
    // Keep these QWindows unloaded in preview mode. That prevents duplicate
    // object names from changing Visual Lab geometry queries and keeps the
    // ordinary preview a single xdg-toplevel window.
    //
    // Every output gets its own wallpaper. The top bar and dock live on the
    // primary output unless Settings > Displays puts them on every output.
    // Shell.screens adds and removes rows on hotplug, so only the surfaces of
    // the affected output are created or destroyed. Each QWindow follows its
    // own QScreen, which gives it that output's device pixel ratio.
    Instantiator {
        id: nativeWallpapers
        model: window.nativeSurfaceMode ? Shell.screens : null
        delegate: Window {
            id: nativeWallpaperSurface
            required property string name
            required property rect geometry
            objectName: "nativeWallpaperSurface"
            // These are independent shell surfaces, not transient children of
            // the deliberately hidden preview window.
            transientParent: null
            property bool attached: false
            visible: attached && geometry.width > 0 && geometry.height > 0
            flags: Qt.FramelessWindowHint | Qt.Tool
            color: "transparent"
            width: geometry.width
            height: geometry.height
            onVisibleChanged: {
                if (visible)
                    nativeWallpaperSurface.requestUpdate();
            }
            onWidthChanged: {
                if (visible)
                    nativeWallpaperSurface.requestUpdate();
            }
            onHeightChanged: {
                if (visible)
                    nativeWallpaperSurface.requestUpdate();
            }
            WallpaperLayers {
                anchors.fill: parent
                allowDesktopClock: !window.welcomeMode && (!window.snapshot.appearance.ambient || window.useCanvasClock)
                visible: true
            }
            AmbientDesktop {
                id: nativeClock
                z: 1
                objectName: "nativeDesktopClockLayer"
                mediaControls: false
                anchors.fill: parent
                anchors.margins: Tokens.desktopMargin
                anchors.topMargin: Tokens.ribbonBandHeight + Shell.ribbon.margin + Tokens.space24
                anchors.bottomMargin: Tokens.dockHeight + Tokens.space32
                visible: window.snapshot.appearance.ambient && !window.useCanvasClock
            }
            WallpaperLayers {
                anchors.fill: parent
                foregroundOnly: true
                clockBounds: nativeClock.clockBounds
                z: obscuresClock ? 0 : 2
                visible: window.snapshot.appearance.ambient && !window.useCanvasClock
            }
            DesktopCanvas {
                anchors.fill: parent
                anchors.topMargin: Tokens.ribbonBandHeight + Shell.ribbon.margin + Tokens.space16
                anchors.bottomMargin: Tokens.dockHeight + Tokens.space32
                anchors.leftMargin: Tokens.space16
                anchors.rightMargin: Tokens.space16
                z: 4
                visible: !window.welcomeMode && !window.lockSurfaceMode && !window.snapshot.appearance.focus
                onDrawerRequested: {
                    window.triggerScreen = nativeWallpaperSurface.name;
                    window.showView("file-drawer");
                }
                onExtensionsRequested: {
                    window.triggerScreen = nativeWallpaperSurface.name;
                    window.showView("extensions");
                }
                onWallpaperSettingsRequested: {
                    window.triggerScreen = nativeWallpaperSurface.name;
                    window.showView("settings-appearance");
                }
            }
            Component.onCompleted: {
                attached = Shell.surface.attach(nativeWallpaperSurface, "wallpaper", name);
            }
        }
    }

    Instantiator {
        id: nativeRibbons
        model: window.nativeSurfaceMode ? Shell.screens : null
        delegate: Window {
            id: nativeRibbonSurface
            required property string name
            required property bool primary
            required property rect geometry
            objectName: "nativeRibbonSurface"
            property size materialOutputSize: Qt.size(geometry.width, geometry.height)
            property point materialOrigin: Qt.point(0, 0)
            // These are independent shell surfaces, not transient children of
            // the deliberately hidden preview window.
            transientParent: null
            property bool attached: false
            readonly property bool placed: primary || Shell.settings.values["ribbon.allScreens"] === true
            visible: attached && placed && Shell.ribbon.enabled && geometry.width > 0
            flags: Qt.FramelessWindowHint | Qt.Tool
            color: "transparent"
            width: geometry.width
            height: nativeRibbon.implicitHeight + Shell.ribbon.margin * 2
            readonly property int exclusiveZone: placed && Shell.ribbon.enabled ? Math.ceil(nativeRibbon.restingHeight + Shell.ribbon.margin * 2) : 0
            onExclusiveZoneChanged: {
                if (attached)
                    Shell.surface.setExclusiveZone(nativeRibbonSurface, exclusiveZone);
            }
            onVisibleChanged: {
                window.ribbonRevision++;
                if (attached)
                    Shell.surface.setExclusiveZone(nativeRibbonSurface, exclusiveZone);
                if (visible)
                    nativeRibbonSurface.requestUpdate();
            }
            onHeightChanged: {
                window.ribbonRevision++;
                if (attached)
                    Shell.surface.setExclusiveZone(nativeRibbonSurface, exclusiveZone);
            }
            StatusRibbon {
                id: nativeRibbon
                wallpaperSize: Qt.size(nativeRibbonSurface.geometry.width, nativeRibbonSurface.geometry.height)
                anchors.fill: parent
                anchors.margins: Shell.ribbon.margin
                islandState: window.initialIslandState
                onAction: (moduleId, anchor) => {
                    window.triggerScreen = nativeRibbonSurface.name;
                    window.moduleAction(moduleId, anchor);
                }
                onNotificationRequested: notificationId => {
                    window.triggerScreen = nativeRibbonSurface.name;
                    window.showNotification(notificationId);
                }
            }
            Connections {
                target: Shell.ribbon
                enabled: nativeRibbonSurface.attached
                function onEditingChanged(): void {
                    Shell.surface.setEditingFocus(nativeRibbonSurface, Shell.ribbon.editing);
                }
            }
            Component.onCompleted: {
                attached = Shell.surface.attach(nativeRibbonSurface, "ribbon", name);
                if (attached) {
                    Shell.surface.setExclusiveZone(nativeRibbonSurface, exclusiveZone);
                    if (Shell.ribbon.editing)
                        Shell.surface.setEditingFocus(nativeRibbonSurface, true);
                }
            }
        }
    }

    Instantiator {
        id: nativeDocks
        model: window.nativeSurfaceMode ? Shell.screens : null
        delegate: Window {
            id: nativeDockSurface
            required property string name
            required property bool primary
            required property rect geometry
            objectName: "nativeDockSurface"
            property size materialOutputSize: Qt.size(geometry.width, geometry.height)
            property point materialOrigin: Qt.point(0, geometry.height - height)
            // These are independent shell surfaces, not transient children of
            // the deliberately hidden preview window.
            transientParent: null
            property bool attached: false
            readonly property bool placed: primary || Shell.settings.values["dock.allScreens"] === true
            readonly property string dockMode: Shell.settings.values["dock.mode"]
            // Reserve the dock plus its margins only in "reserve" mode.
            readonly property int exclusiveZone: placed && dockMode === "reserve" ? height : 0
            function peek(): void {
                nativeDock.peek();
            }
            visible: attached && placed && !window.snapshot.appearance.focus && !launcher.visible && geometry.width > 0
            flags: Qt.FramelessWindowHint | Qt.Tool
            color: "transparent"
            width: geometry.width
            height: Tokens.dockHeight + Tokens.space32 + Tokens.space16
            onExclusiveZoneChanged: {
                if (attached)
                    Shell.surface.setExclusiveZone(nativeDockSurface, exclusiveZone);
            }
            onVisibleChanged: {
                if (attached)
                    Shell.surface.setExclusiveZone(nativeDockSurface, exclusiveZone);
                if (visible)
                    nativeDockSurface.requestUpdate();
            }
            onHeightChanged: {
                if (attached)
                    Shell.surface.setExclusiveZone(nativeDockSurface, exclusiveZone);
            }
            AutoHideDock {
                id: nativeDock
                mode: nativeDockSurface.dockMode
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: Tokens.space24
                width: implicitWidth
                height: implicitHeight
                edgeGap: Tokens.space24
                maximumWidth: nativeDockSurface.width - Tokens.space32
                overlapEnabled: true
                globalOrigin: Qt.point(nativeDockSurface.geometry.x, nativeDockSurface.geometry.y + nativeDockSurface.geometry.height - nativeDockSurface.height)
                onLauncherRequested: {
                    window.triggerScreen = nativeDockSurface.name;
                    window.showView("launcher");
                }
                onSettingsRequested: {
                    window.triggerScreen = nativeDockSurface.name;
                    window.showView("quick-settings");
                }
                onAppWindowsRequested: appId => {
                    window.triggerScreen = nativeDockSurface.name;
                    dockWindowList.applicationId = appId;
                    window.showView("dock-windows");
                }
            }
            Component.onCompleted: {
                attached = Shell.surface.attach(nativeDockSurface, "dock", name);
                if (attached)
                    Shell.surface.setExclusiveZone(nativeDockSurface, exclusiveZone);
            }
        }
    }

    Loader {
        id: nativeSettingsLoader
        active: window.nativeSurfaceMode
        sourceComponent: ApplicationWindow {
            id: settingsWindow
            objectName: "nativeSettingsWindow"
            title: I18n.t("settings.title")
            transientParent: null
            flags: Qt.Window | Qt.FramelessWindowHint
            color: "transparent"
            palette: window.palette
            font: window.font
            readonly property int settingsWidth: Math.min(Tokens.settingsCenterWidth, Math.max(320, Screen.width - Tokens.space32))
            // Keep both scroll areas inside the usable space on shorter logical screens.
            readonly property int edgeClearance: Tokens.ribbonBandHeight + Tokens.space24 * 2
            readonly property int settingsHeight: Math.min(Tokens.settingsCenterHeight, Math.max(320, Screen.height - edgeClearance))
            width: settingsWidth
            minimumWidth: settingsWidth
            maximumWidth: settingsWidth
            height: settingsHeight
            minimumHeight: settingsHeight
            maximumHeight: settingsHeight
            function showOnOutput(name: string): void {
                if (!visible && name.length) {
                    const output = Qt.application.screens.find(screen => screen.name === name);
                    if (output)
                        screen = output;
                }
                show();
                requestActivate();
            }
            onClosing: event => {
                if (settingsCenter.visible) {
                    event.accepted = false;
                    settingsCenter.close();
                }
            }
        }
    }

    Component {
        id: nativePopupComponent
        ApplicationWindow {
            id: nativePopupSurface
            objectName: "nativePopupSurface"
            property size materialOutputSize: output ? Qt.size(output.geometry.width, output.geometry.height) : Qt.size(window.width, window.height)
            property point materialOrigin: Qt.point(0, 0)
            // These are independent shell surfaces, not transient children of
            // the deliberately hidden preview window.
            transientParent: null
            property bool attached: false
            // Output of the surface that opened the current panel; empty means
            // the compositor's active output (keyboard shortcuts).
            property string outputName: ""
            property bool remapping: false
            readonly property var output: {
                const revision = Shell.screens.count;
                for (let row = 0; row < Shell.screens.count; ++row) {
                    const entry = Shell.screens.get(row);
                    if (outputName.length > 0 ? entry.name === outputName : entry.primary)
                        return entry;
                }
                return null;
            }
            // A layer surface keeps its output for its lifetime: unmap, retarget,
            // and map again when a panel is requested from another output.
            function route(name: string): void {
                if (name === outputName)
                    return;
                remapping = true;
                outputName = name;
                Shell.surface.setOutput(nativePopupSurface, name);
                Qt.callLater(() => {
                    remapping = false;
                });
            }
            visible: attached && !remapping && (window.pendingNativePanel !== null || window.nativePanelVisible || captureOverlay.active)
            flags: Qt.FramelessWindowHint | Qt.Tool
            color: "transparent"
            width: output ? output.geometry.width : window.width
            height: output ? output.geometry.height : window.height
            palette: window.palette
            font: window.font
            onVisibleChanged: {
                if (visible)
                    Qt.callLater(window.openPendingNativePanel);
            }
            Component.onCompleted: attached = Shell.surface.attach(nativePopupSurface, "popup")
        }
    }
    Loader {
        id: nativePopupLoader
        active: window.nativeSurfaceMode
        sourceComponent: nativePopupComponent
    }
}
