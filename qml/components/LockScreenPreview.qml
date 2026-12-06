// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

LabPanel {
    heading: I18n.t("wallpaper.lock-preview")
    subtitle: I18n.t("wallpaper.lock-disclosure")
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: Tokens.settingsWidth * 0.65
        radius: Tokens.radiusXL
        clip: true
        LockLandscape {
            anchors.fill: parent
            readonly property string choice: Shell.state.snapshot.appearance.wallpaper
            readonly property string stem: choice === "snow" ? Tokens.darkMode ? "first-night" : "first-light" : choice + (Tokens.darkMode ? "-night" : "")
            readonly property var vals: Shell.settings.values
            wallpaperSource: choice === "custom" ? vals["appearance.wallpaperFile"] : "qrc:/assets/wallpapers/" + stem + ".svg"
            foregroundSource: Shell.settings.persistent && String(Shell.matting.foregroundAsset).length > 0 ? Shell.matting.foregroundAsset : (choice === "snow" ? "qrc:/assets/wallpapers/snow-mountains" + (Tokens.darkMode ? "-night" : "") + ".svg" : "")
            clockFontsRoot: "qrc:/assets/fonts/"
            clockVisible: vals["lockscreen.clockEnabled"] !== false
            clockStyle: vals["lockscreen.clockStyle"]
            clockFontSource: vals["lockscreen.clockFontSource"]
            clockLayout: vals["lockscreen.clockLayout"] || "horizontal"
            clockParts: Shell.settings.values["lockscreen.clockParts"] || "[]"
            calendarDate: new Date(Shell.time.reading.dateTime)
            clockAlign: vals["lockscreen.clockAlign"] || "center"
            clockX: vals["lockscreen.clockX"] !== undefined ? vals["lockscreen.clockX"] : 500
            clockY: vals["lockscreen.clockY"] !== undefined ? vals["lockscreen.clockY"] : 225
            clockScale: vals["lockscreen.clockScale"] !== undefined ? vals["lockscreen.clockScale"] : 100
            clockWeightOverride: vals["lockscreen.clockWeight"] !== undefined ? vals["lockscreen.clockWeight"] : 0
            clockTracking: vals["lockscreen.clockTracking"] !== undefined ? vals["lockscreen.clockTracking"] : 0
            clockOpacityPercent: vals["lockscreen.clockOpacity"] !== undefined ? vals["lockscreen.clockOpacity"] : -1
            showDate: vals["lockscreen.clockShowDate"] !== false
            datePosition: vals["lockscreen.clockDatePosition"] || "above"
            clockColorMode: vals["lockscreen.clockColorMode"] || "auto"
            clockCustomColor: vals["lockscreen.clockCustomColor"] || ""
            accentColor: Tokens.primary
            depthEnabled: Shell.settings.persistent ? (vals["wallpaper.depthEnabled"] === true) : (choice === "snow")
            depthStrength: vals["wallpaper.depthStrength"] !== undefined ? vals["wallpaper.depthStrength"] : 2
            timeText: Shell.time.reading.timeText
            dateText: I18n.date(Shell.time.reading.dateTime, false)
            clockColor: Tokens.darkMode ? Tokens.primary : "#173b61"
            dateColor: Tokens.textPrimary
            transparencyEnabled: Tokens.transparencyEnabled
            blurEnabled: Shell.scenes.current.visual.blurEnabled
            blurQuality: Shell.scenes.current.visual.blurQuality
        }
    }
    Label {
        text: I18n.t(Shell.wallpaperEffects.state.cacheValid && Shell.wallpaperEffects.state.lockLinked ? "wallpaper.cache.ready" : "wallpaper.lock-fallback")
        font: Tokens.body
        color: Tokens.textSecondary
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
