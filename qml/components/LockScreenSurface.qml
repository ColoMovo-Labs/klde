// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

// Full-surface visual study only. It is deliberately not a session lock and
// never owns authentication credentials or a privileged helper.
Item {
    id: root
    required property string stateName
    readonly property bool authentication: stateName === "auth" || stateName === "error" || stateName === "reduced"
    readonly property bool errorState: stateName === "error"
    readonly property bool reducedMotion: stateName === "reduced" || Tokens.reducedMotion
    readonly property bool depthState: stateName === "depth"
    readonly property bool fallbackState: stateName === "fallback"
    readonly property var snapshot: Shell.state.snapshot
    readonly property var effects: Shell.wallpaperEffects.state
    focus: true
    clip: true
    Component.onCompleted: forceActiveFocus()
    Keys.onReturnPressed: if (!root.authentication)
        root.stateName = "auth"
    Keys.onEscapePressed: if (root.authentication)
        root.stateName = "ambient"

    LockLandscape {
        id: lockLandscape
        anchors.fill: parent
        readonly property string choice: root.snapshot.appearance.wallpaper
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
        depthEnabled: (Shell.settings.persistent ? vals["wallpaper.depthEnabled"] === true : choice === "snow") && !root.fallbackState
        depthStrength: vals["wallpaper.depthStrength"] !== undefined ? vals["wallpaper.depthStrength"] : 2
        timeText: Shell.time.reading.timeText
        dateText: I18n.date(Shell.time.reading.dateTime, false)
        clockColor: Tokens.darkMode ? Tokens.primary : "#173b61"
        dateColor: Tokens.textPrimary
        transparencyEnabled: Tokens.transparencyEnabled
        blurEnabled: Shell.scenes.current.visual.blurEnabled
        blurQuality: Shell.scenes.current.visual.blurQuality
    }

    Label {
        objectName: "lockEnvironment"
        visible: !root.authentication
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: Tokens.lockScreenEdgeMargin
        anchors.bottomMargin: Tokens.lockScreenEdgeMargin
        text: root.snapshot.weather.available ? root.snapshot.weather.city + " · " + I18n.t("weather.condition." + root.snapshot.weather.condition) + "  " + I18n.number(root.snapshot.weather.temperature, 0) + "°" : I18n.t("friendly.weather.unavailable")
        color: Tokens.textSecondary
        font: Tokens.label
    }

    ColumnLayout {
        id: authPanel
        objectName: "lockAuthenticationPanel"
        visible: root.authentication
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Math.max(Tokens.space64, Math.round(parent.height * 0.055) + Tokens.space24)
        width: Math.max(0, Math.min(270, parent.width - Tokens.lockScreenEdgeMargin * 2))
        spacing: Tokens.space8

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 46
            Layout.preferredHeight: 46
            radius: width / 2
            color: Tokens.surfaceContainer
            border.color: Tokens.primary
            Label {
                anchors.centerIn: parent
                text: I18n.t("lock.user").slice(0, 1).toLocaleUpperCase()
                color: Tokens.textPrimary
                font: Tokens.title
            }
        }

        Label {
            Layout.fillWidth: true
            text: I18n.t("lock.user")
            horizontalAlignment: Text.AlignHCenter
            color: Tokens.textPrimary
            font: Tokens.label
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 42
            radius: height / 2
            color: Qt.alpha(Tokens.surfaceContainer, Tokens.transparencyEnabled ? Tokens.surfaceOpacityMedium : 1)
            border.width: passwordField.activeFocus || previewUnlock.visualFocus ? 2 : 1
            border.color: Qt.alpha(Tokens.primary, border.width === 2 ? 1 : 0.48)

            RowLayout {
                anchors.fill: parent
                anchors.margins: Tokens.space4
                spacing: Tokens.space4

                TextField {
                    id: passwordField
                    objectName: "lockPasswordField"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    readOnly: true
                    placeholderText: I18n.t("lock.password")
                    echoMode: TextInput.Password
                    font: Tokens.body
                    leftPadding: Tokens.space8
                    background: Item {}
                }

                Button {
                    id: previewUnlock
                    Layout.preferredWidth: 34
                    Layout.fillHeight: true
                    text: Qt.application.layoutDirection === Qt.RightToLeft ? "←" : "→"
                    Accessible.name: root.errorState ? I18n.t("lock.try-again") : I18n.t("lock.unlock")
                    onClicked: root.stateName = "error"
                    contentItem: Label {
                        text: previewUnlock.text
                        color: Tokens.textOnPrimary
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: height / 2
                        color: Tokens.primary
                    }
                }
            }
        }

        Label {
            visible: root.errorState
            objectName: "lockError"
            Layout.fillWidth: true
            text: I18n.t("lock.error")
            horizontalAlignment: Text.AlignHCenter
            color: Tokens.error
            font: Tokens.label
            wrapMode: Text.WordWrap
        }
    }

    Row {
        visible: root.authentication
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: Tokens.lockScreenEdgeMargin
        anchors.bottomMargin: Tokens.lockScreenEdgeMargin
        spacing: Tokens.space8
        IconButton {
            iconName: "power"
            text: I18n.t("lock.power")
        }
    }

    Label {
        visible: root.authentication
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Tokens.space24
        text: I18n.t("lock.disclosure")
        color: Tokens.textSecondary
        font: Tokens.caption
    }

    GeometryDebugOverlay {
        anchors.fill: parent
        debugEnabled: Tokens.debugGeometry
        targetItems: root.authentication ? [authPanel, passwordField] : [lockLandscape]
        contentItems: root.authentication ? [authPanel] : []
        textItems: root.authentication ? [passwordField] : []
    }
}
