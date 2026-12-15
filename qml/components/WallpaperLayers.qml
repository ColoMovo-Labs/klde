// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import KLDE.Backends

Item {
    id: root
    property bool foregroundOnly: false
    property bool lockPreview: false
    property bool allowDesktopClock: false
    readonly property var effects: Shell.wallpaperEffects.state
    readonly property string choice: Shell.state.snapshot.appearance.wallpaper
    readonly property string backdropKey: original + "|" + WallpaperSource.overlay + "|" + WallpaperSource.overlayOpacity
    readonly property string original: WallpaperSource.original
    readonly property bool useLiveMatting: Shell.settings.persistent && Shell.matting.enabled
    property rect clockBounds: Qt.rect(0, 0, 0, 0)
    readonly property string customForegroundAsset: WallpaperSource.customForeground
    readonly property var themePack: WallpaperSource.themePack
    readonly property string packForegroundAsset: themePack ? (Tokens.darkMode ? (themePack.foregroundNightUrl || themePack.foregroundDayUrl || "") : (themePack.foregroundDayUrl || "")) : ""
    readonly property bool hasPackForeground: packForegroundAsset.length > 0
    readonly property bool customComposition: effects.customBackground.length > 0 || effects.hasStoredForeground
    readonly property bool obscuresClock: foregroundOnly && customComposition && customForegroundAsset.length > 0
                                         && Shell.wallpaperEffects.foregroundObscuresClock(Qt.size(width, height), clockBounds)
    readonly property bool liveDepthEnabled: customComposition ? (effects.mode === "depth" && effects.depthAllowed && Shell.settings.values["wallpaper.depthEnabled"] !== false) : hasPackForeground ? (Shell.settings.values["wallpaper.depthEnabled"] !== false) : useLiveMatting ? (Shell.settings.values["wallpaper.depthEnabled"] === true) : (effects.effectiveMode === "depth")
    readonly property url effectiveForeground: {
        if (customComposition)
            return customForegroundAsset;
        if (hasPackForeground)
            return packForegroundAsset;
        if (useLiveMatting && String(Shell.matting.foregroundAsset).length > 0)
            return Shell.matting.foregroundAsset;
        if (choice === "snow")
            return "qrc:/assets/wallpapers/snow-mountains" + (Tokens.darkMode ? "-night" : "") + ".svg";
        if (!useLiveMatting && effects.effectiveMode === "depth")
            return nightAsset(effects.foregroundAsset);
        return "";
    }
    property real unlockShift: 0.0
    property bool wasLocked: Shell.notifications.locked
    Connections {
        target: Shell.notifications
        function onPopupChanged(): void {
            const nowLocked = Shell.notifications.locked;
            if (nowLocked === root.wasLocked)
                return;
            root.wasLocked = nowLocked;
            if (!nowLocked)
                unlockAnim.restart();
            else
                root.unlockShift = 0.45;
        }
    }
    NumberAnimation {
        id: unlockAnim
        target: root
        property: "unlockShift"
        from: 0.45
        to: 0.0
        duration: Tokens.reducedMotion ? 0 : 420
        easing.type: Easing.OutCubic
    }
    function nightAsset(source: string): string {
        return Tokens.darkMode && source.length > 0 ? source.replace(".svg", "-night.svg") : source;
    }

    LockLandscape {
        anchors.fill: parent
        visible: !root.foregroundOnly
        wallpaperSource: root.original
        foregroundSource: root.effectiveForeground
        depthEnabled: root.liveDepthEnabled
        clockFontsRoot: "qrc:/assets/fonts/"
        clockVisible: root.allowDesktopClock && (Shell.settings.values["desktop.clockEnabled"] !== false)
        clockStyle: Shell.settings.values["lockscreen.clockStyle"]
        clockFontSource: Shell.settings.values["lockscreen.clockFontSource"]
        clockLayout: Shell.settings.values["lockscreen.clockLayout"] || "horizontal"
        clockParts: Shell.settings.values["lockscreen.clockParts"] || "[]"
        calendarDate: new Date(Shell.time.reading.dateTime)
        clockAlign: Shell.settings.values["lockscreen.clockAlign"] || "center"
        clockX: Shell.settings.values["lockscreen.clockX"] !== undefined ? Shell.settings.values["lockscreen.clockX"] : 500
        clockY: Shell.settings.values["lockscreen.clockY"] !== undefined ? Shell.settings.values["lockscreen.clockY"] : 225
        clockScale: Shell.settings.values["lockscreen.clockScale"] !== undefined ? Shell.settings.values["lockscreen.clockScale"] : 100
        clockWeightOverride: Shell.settings.values["lockscreen.clockWeight"] !== undefined ? Shell.settings.values["lockscreen.clockWeight"] : 0
        clockTracking: Shell.settings.values["lockscreen.clockTracking"] !== undefined ? Shell.settings.values["lockscreen.clockTracking"] : 0
        clockOpacityPercent: Shell.settings.values["lockscreen.clockOpacity"] !== undefined ? Shell.settings.values["lockscreen.clockOpacity"] : -1
        showDate: Shell.settings.values["lockscreen.clockShowDate"] !== false
        datePosition: Shell.settings.values["lockscreen.clockDatePosition"] || "above"
        clockColorMode: Shell.settings.values["lockscreen.clockColorMode"] || "auto"
        clockCustomColor: Shell.settings.values["lockscreen.clockCustomColor"] || ""
        accentColor: Tokens.primary
        depthStrength: Shell.settings.values["wallpaper.depthStrength"] !== undefined ? Shell.settings.values["wallpaper.depthStrength"] : 2
        depthShiftY: root.unlockShift
        timeText: Shell.time.reading.timeText
        dateText: I18n.date(Shell.time.reading.dateTime, false)
        clockColor: Tokens.darkMode ? ((root.themePack && root.themePack.clockColorDark) ? root.themePack.clockColorDark : Tokens.primary) : ((root.themePack && root.themePack.clockColorLight) ? root.themePack.clockColorLight : "#173b61")
        dateColor: Tokens.textPrimary
        dimColor: Tokens.background
        dimOpacity: root.lockPreview && !Tokens.darkMode ? Tokens.wallpaperDim : 0
        topSafeMargin: root.lockPreview ? 16 : (Shell.ribbon.enabled ? Tokens.ribbonBandHeight + Shell.ribbon.margin + Tokens.space16 : 16)
        transparencyEnabled: Tokens.transparencyEnabled
        blurEnabled: Shell.scenes.current.visual.blurEnabled
        blurQuality: Shell.scenes.current.visual.blurQuality
    }
    Image {
        anchors.fill: parent
        visible: !root.foregroundOnly && !root.customComposition && (root.lockPreview ? root.effects.lockAsset.length > 0 : root.effects.effectiveMode === "soft-blur")
        source: visible ? root.nightAsset(root.lockPreview ? root.effects.lockAsset : root.effects.softAsset) : ""
        opacity: (root.lockPreview ? root.effects.lockBlurStrength : root.effects.blurStrength) / 3
        sourceSize: Qt.size(width, height)
        fillMode: Image.PreserveAspectCrop
    }
    Image {
        anchors.fill: parent
        visible: root.foregroundOnly && (root.hasPackForeground ? (root.effects.effectiveMode === "depth") : root.liveDepthEnabled)
        source: visible ? root.effectiveForeground : ""
        sourceSize: Qt.size(width, height)
        fillMode: Image.PreserveAspectCrop
        scale: root.customComposition ? 1 : 1 + [0, Tokens.depthLow, Tokens.depthMedium, Tokens.depthHigh][root.effects.depthTier]
    }
}
