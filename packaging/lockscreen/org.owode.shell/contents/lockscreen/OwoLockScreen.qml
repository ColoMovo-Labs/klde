// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtCore
import org.kde.kirigami 2.20 as Kirigami

// Presentation only. The attributed KDE Greeter below talks to
// KScreenLocker's authenticator. This file never handles a password or unlocks.
Item {
    id: root
    property bool locked: false
    property alias capsLockOn: greeter.capsLockOn
    signal unlockRequested
    ThemeValues {
        id: theme
        visible: false
    }
    property date currentTime: new Date()
    property real entranceShift: 0.45
    onVisibleChanged: {
        if (visible) {
            entranceShift = 0.45;
            entranceAnim.restart();
        }
    }
    Component.onCompleted: entranceAnim.restart()
    NumberAnimation {
        id: entranceAnim
        target: root
        property: "entranceShift"
        from: 0.45
        to: 0.0
        duration: 420
        easing.type: Easing.OutCubic
    }
    Settings {
        id: appearanceSettings
        location: StandardPaths.writableLocation(StandardPaths.GenericConfigLocation) + "/owode/lockscreen.conf"
        category: "Appearance"
        property bool transparencyEnabled: true
        property bool blurEnabled: true
        property int blurQuality: 2
        property bool darkMode: Kirigami.Theme.backgroundColor.hslLightness < 0.5
        property string clockStyle: "android"
        property string clockFontSource: ""
        property bool clockEnabled: true
        property string clockLayout: "horizontal"
        property string clockParts: "[]"
        property string depthBackground: ""
        property string clockAlign: "center"
        property int clockX: 500
        property int clockY: 225
        property int clockScale: 100
        property int clockWeight: 0
        property int clockTracking: 0
        property int clockOpacity: -1
        property bool clockShowDate: true
        property string clockDatePosition: "above"
        property string clockColorMode: "auto"
        property string clockCustomColor: ""
        property bool depthEnabled: true
        property int depthStrength: 2
        property string foregroundAsset: ""
        property string wallpaper: "snow"
        property string wallpaperFile: ""
        property string accentColor: ""
        property string textColor: ""
    }
    readonly property bool darkAppearance: appearanceSettings.darkMode
    LockLandscape {
        anchors.fill: parent
        wallpaperSource: appearanceSettings.depthBackground.startsWith("file:///") ? appearanceSettings.depthBackground : appearanceSettings.wallpaper === "custom" && appearanceSettings.wallpaperFile.startsWith("file:///") ? appearanceSettings.wallpaperFile : "../assets/" + (appearanceSettings.wallpaper === "snow" || appearanceSettings.wallpaper === "custom" ? root.darkAppearance ? "first-night" : "snow" : appearanceSettings.wallpaper + (root.darkAppearance ? "-night" : "")) + ".svg"
        depthEnabled: appearanceSettings.depthEnabled
        foregroundSource: {
            if (appearanceSettings.foregroundAsset.startsWith("file:///"))
                return appearanceSettings.foregroundAsset;
            if (appearanceSettings.depthBackground.length === 0 && appearanceSettings.wallpaper === "snow")
                return root.darkAppearance ? "../assets/snow-mountains-night.svg" : "../assets/snow-mountains.svg";
            return "";
        }
        clockFontsRoot: Qt.resolvedUrl("../assets/fonts/")
        clockVisible: appearanceSettings.clockEnabled
        clockStyle: appearanceSettings.clockStyle
        clockFontSource: appearanceSettings.clockFontSource
        clockLayout: appearanceSettings.clockLayout
        clockParts: appearanceSettings.clockParts
        calendarDate: root.currentTime
        clockAlign: appearanceSettings.clockAlign
        clockX: appearanceSettings.clockX
        clockY: appearanceSettings.clockY
        clockScale: appearanceSettings.clockScale
        clockWeightOverride: appearanceSettings.clockWeight
        clockTracking: appearanceSettings.clockTracking
        clockOpacityPercent: appearanceSettings.clockOpacity
        showDate: appearanceSettings.clockShowDate
        datePosition: appearanceSettings.clockDatePosition
        clockColorMode: appearanceSettings.clockColorMode
        clockCustomColor: appearanceSettings.clockCustomColor
        accentColor: appearanceSettings.accentColor || (root.darkAppearance ? theme.primaryDark : theme.primaryLight)
        depthStrength: appearanceSettings.depthStrength
        depthShiftY: -root.entranceShift
        timeText: Qt.formatTime(root.currentTime, "hh:mm")
        dateText: Qt.formatDate(root.currentTime, Qt.locale().dateFormat(Locale.LongFormat))
        clockColor: appearanceSettings.accentColor || (root.darkAppearance ? theme.primaryDark : "#173b61")
        dateColor: appearanceSettings.textColor || (root.darkAppearance ? theme.textPrimaryDark : theme.textPrimaryLight)
        transparencyEnabled: appearanceSettings.transparencyEnabled
        blurEnabled: appearanceSettings.blurEnabled
        blurQuality: appearanceSettings.blurQuality
    }
    Timer {
        interval: 60000 - (Date.now() % 60000)
        repeat: true
        running: root.visible
        // Update only on a minute boundary, including after waking from sleep.
        onTriggered: {
            root.currentTime = new Date();
            interval = 60000 - (Date.now() % 60000);
        }
    }
    Greeter {
        id: greeter
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Math.max(theme.space24, Math.round(parent.height * 0.055))
        width: Math.max(0, Math.min(parent.width - 2 * theme.space16, implicitWidth))
        visible: root.locked
        switchUserEnabled: false
        capsuleAppearance: true
        capsuleFill: Qt.alpha(root.darkAppearance ? theme.surfaceDark : theme.surfaceContainerLight, appearanceSettings.transparencyEnabled ? theme.surfaceOpacityMedium : 1)
        capsuleInk: root.darkAppearance ? theme.textPrimaryDark : theme.textPrimaryLight
        capsuleAccent: root.darkAppearance ? theme.primaryDark : theme.primaryLight
        accountInk: appearanceSettings.textColor || capsuleInk
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        Kirigami.Theme.textColor: capsuleInk
        Kirigami.Theme.disabledTextColor: Qt.alpha(capsuleInk, 0.7)
    }
    function returnToLogin(): void {
        if (root.locked)
            greeter.resetFocus();
    }
}
