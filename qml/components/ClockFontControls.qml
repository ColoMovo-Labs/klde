// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

ColumnLayout {
    id: root
    readonly property var styles: ["android", "condensed", "slender", "geometric", "rounded", "mono"].concat(Shell.settings.values["lockscreen.clockFontSource"] ? ["custom"] : [])
    property bool importFailed: false
    property bool showHeading: true
    Layout.fillWidth: true
    Label {
        visible: root.showHeading
        text: I18n.t("settings.clock.title")
        font: Tokens.title
        color: Tokens.textPrimary
    }
    OwoSelect {
        id: lockClockStyleChoice
        objectName: "lockClockStyleChoice"
        Accessible.name: I18n.t("settings.clock.style")
        Layout.fillWidth: true
        model: root.styles.map(style => I18n.t("settings.clock.style." + style))
        currentIndex: root.styles.indexOf(Shell.settings.values["lockscreen.clockStyle"])
        onActivated: index => {
            Shell.settings.setValue("lockscreen.clockStyle", root.styles[index]);
            lockClockStyleChoice.currentIndex = Qt.binding(() => root.styles.indexOf(Shell.settings.values["lockscreen.clockStyle"]));
        }
    }
    Label {
        visible: Shell.settings.values["lockscreen.clockStyle"] === "custom"
        text: Shell.settings.values["lockscreen.clockFontFamily"] || I18n.t("settings.clock.no-custom-font")
        font: Tokens.body
        color: Tokens.textSecondary
        textFormat: Text.PlainText
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    OwoButton {
        objectName: "importLockClockFont"
        text: I18n.t("settings.clock.import")
        enabled: Shell.settings.persistent
        onClicked: fontDialog.open()
    }
    Label {
        text: I18n.t(root.importFailed ? "settings.clock.import-failed" : "settings.clock.import-hint")
        font: Tokens.caption
        color: root.importFailed ? Tokens.error : Tokens.textSecondary
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    FileDialog {
        id: fontDialog
        title: I18n.t("settings.clock.import")
        options: FileDialog.DontUseNativeDialog
        nameFilters: [I18n.t("settings.clock.font-files") + " (*.ttf *.otf)"]
        onAccepted: root.importFailed = !Shell.settings.importClockFont(selectedFile)
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 240
        radius: Tokens.radiusXL
        clip: true
        LockLandscape {
            anchors.fill: parent
            readonly property string choice: Shell.state.snapshot.appearance.wallpaper
            readonly property var vals: Shell.settings.values
            clockFontsRoot: Assets.root + "fonts/"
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
            depthEnabled: Shell.settings.persistent ? (vals["wallpaper.depthEnabled"] === true) : true
            wallpaperSource: WallpaperSource.original
            foregroundSource: String(WallpaperSource.packForeground).length > 0 ? WallpaperSource.packForeground : (Shell.settings.persistent && String(Shell.matting.foregroundAsset).length > 0 ? Shell.matting.foregroundAsset : Assets.root + "wallpapers/snow-mountains" + (Tokens.darkMode ? "-night" : "") + ".svg")
            timeText: Shell.time.reading.timeText
            dateText: I18n.date(Shell.time.reading.dateTime, false)
            clockColor: Tokens.darkMode ? Tokens.primary : "#173b61"
            dateColor: Tokens.textPrimary
        }
    }
}
