// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts

// Runtime control composition; preserves the backend-free design form
// layout and alias API while importing the compiled Owo.Controls adapters.
Item {
    id: root
    objectName: "quickSettingsForm"
    width: Tokens.panelWidth - Tokens.space32
    height: column.implicitHeight
    implicitHeight: column.implicitHeight
    property alias closeButton: closeButton
    property alias settingsButton: settingsButton
    property alias powerButton: powerButton
    property alias wifiButton: wifiTile.toggleButton
    property alias wifiNetworksButton: wifiTile.detailsButton
    property alias bluetoothButton: bluetoothTile.toggleButton
    property alias themeButton: themeButton
    property alias nightButton: nightButton
    property alias motionButton: motionButton
    property alias dndButton: dndButton
    property alias microphoneButton: microphoneButton
    property alias brightnessSlider: brightnessSlider
    property alias volumeSlider: volumeSlider
    property alias microphoneSlider: microphoneSlider
    property alias profileChoice: profileChoice
    property alias moreButton: moreButton
    property alias screenshotButton: screenshotButton
    property alias editButton: editButton
    property alias expandButton: expandButton
    property alias autoLockButton: autoLockButton
    property alias clockCanvasButton: clockCanvasButton
    property bool expandedControls: false
    property bool autoLockAvailable: false
    property string screenshotLabel: "Screenshot"
    property string clockCanvasLabel: "Wallpaper & Clock Canvas"
    property string autoLockDetail: ""
    property string autoLockLabel: "Auto-lock"
    property string expandLabel: "More toggles"
    property bool wifiOn: true
    property bool bluetoothOn: true
    property bool darkThemeOn: false
    property bool nightOn: false
    property bool quietOn: false
    property bool dndOn: false
    property bool microphoneOn: true
    property bool bluetoothAvailable: true
    property bool wifiAvailable: true
    property bool volumeAvailable: true
    property bool nightAvailable: true
    property bool profileAvailable: true
    property bool microphoneAvailable: true
    property bool brightnessAvailable: true
    property string wifiDetail: "Snowline_5G"
    property string bluetoothDetail: ""
    property bool canShowWifiNetworks: false
    property bool canManageBluetooth: false
    property bool allowBackgroundWheelVolume: false
    property string wifiNetworksLabel: ""
    property string manageBluetoothLabel: ""
    signal wifiNetworksRequested
    signal manageBluetooth
    signal volumeScrolled(int delta)
    property string provenance: "Quick Settings"
    property string clockText: "12:00"
    property string dateText: ""
    property string wifiLabel: "Wi-Fi"
    property string bluetoothLabel: "Bluetooth"
    property string themeLabel: "Dark mode"
    property string dndLabel: "Do not disturb"
    property string nightLabel: "Night light"
    property string motionLabel: "Reduced motion"
    property string microphoneLabel: "Microphone"
    property string brightnessLabel: "Brightness"
    property string volumeLabel: "Volume"
    property string unavailableLabel: ""
    property string settingsLabel: "Settings"
    property string moreLabel: "More settings"
    property string powerLabel: "Power"
    property string closeLabel: "Close"
    property string profileAccessibleLabel: "Power profile"
    property string editLabel: "Edit top bar"
    Accessible.name: provenance
    property var profileLabels: ["Performance", "Balanced", "Power Saver"]

    SmoothWheelHandler {
        enabled: root.volumeAvailable && root.allowBackgroundWheelVolume && !brightnessSlider.hovered && !microphoneSlider.hovered && !profileChoice.popup.visible
        onStepY: delta => root.volumeScrolled(delta)
    }
    ColumnLayout {
        id: column
        width: parent.width
        spacing: (Window.window && Window.window.height < 700) ? Tokens.space6 : Tokens.space8
        RowLayout {
            Layout.fillWidth: true
            SmoothWheelHandler {
                enabled: root.volumeAvailable && !root.allowBackgroundWheelVolume
                onStepY: delta => root.volumeScrolled(delta)
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    text: root.clockText
                    font.family: Tokens.title.family
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: Tokens.glassTextPrimary
                }
                Text {
                    Layout.fillWidth: true
                    text: root.dateText
                    font: Tokens.caption
                    color: Tokens.glassTextSecondary
                    elide: Text.ElideRight
                }
            }
            ShellIconButton {
                id: settingsButton
                iconName: "settings"
                text: root.settingsLabel
            }
            ShellIconButton {
                id: powerButton
                iconName: "power"
                text: root.powerLabel
            }
            ShellIconButton {
                id: closeButton
                iconName: "close"
                text: root.closeLabel
            }
        }
        QuickLevelSlider {
            id: brightnessSlider
            objectName: "quickBrightness"
            visible: root.brightnessAvailable
            Layout.fillWidth: true
            label: root.brightnessLabel
            glyph: "sun"
            value: 73
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            uniformCellSizes: true
            QuickRadioTile {
                id: wifiTile
                Layout.fillWidth: true
                label: root.wifiLabel
                glyph: root.wifiOn ? "wifi" : "wifi-off"
                detail: root.wifiDetail
                available: root.wifiAvailable
                radioOn: root.wifiOn
                showDetails: root.canShowWifiNetworks
                detailsLabel: root.wifiNetworksLabel
                toggleButton.objectName: "quickWifi"
                detailsButton.objectName: "quickShowWifiNetworks"
                onDetailsRequested: root.wifiNetworksRequested()
            }
            QuickRadioTile {
                id: bluetoothTile
                Layout.fillWidth: true
                label: root.bluetoothLabel
                glyph: root.bluetoothOn ? "bluetooth" : "bluetooth-off"
                detail: root.bluetoothDetail
                available: root.bluetoothAvailable
                radioOn: root.bluetoothOn
                showDetails: root.canManageBluetooth
                detailsLabel: root.manageBluetoothLabel
                toggleButton.objectName: "quickBluetooth"
                detailsButton.objectName: "quickManageBluetooth"
                onDetailsRequested: root.manageBluetooth()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            ShellIconButton {
                id: themeButton
                implicitHeight: Math.round(50 * Tokens.densityScale)
                toggle: true
                objectName: "quickTheme"
                Layout.fillWidth: true
                iconName: "moon"
                text: root.themeLabel
                selected: root.darkThemeOn
            }
            ShellIconButton {
                id: nightButton
                enabled: root.nightAvailable
                implicitHeight: Math.round(50 * Tokens.densityScale)
                toggle: true
                objectName: "quickNight"
                Layout.fillWidth: true
                iconName: "sun"
                text: root.nightLabel
                selected: root.nightOn
            }
            ShellIconButton {
                id: motionButton
                implicitHeight: Math.round(50 * Tokens.densityScale)
                toggle: true
                objectName: "quickMotion"
                Layout.fillWidth: true
                iconName: "leaf"
                text: root.motionLabel
                selected: root.quietOn
            }
            ShellIconButton {
                id: dndButton
                implicitHeight: Math.round(50 * Tokens.densityScale)
                toggle: true
                objectName: "quickDnd"
                Layout.fillWidth: true
                iconName: root.dndOn ? "bell-off" : "bell"
                text: root.dndLabel
                selected: root.dndOn
                Accessible.description: root.dndOn ? "On" : "Off"
            }
            ShellIconButton {
                id: microphoneButton
                implicitHeight: Math.round(50 * Tokens.densityScale)
                toggle: true
                objectName: "quickMicrophone"
                Layout.fillWidth: true
                iconName: root.microphoneOn ? "microphone" : "microphone-off"
                text: root.microphoneLabel
                selected: root.microphoneOn
                enabled: root.microphoneAvailable
            }
        }
        QuickLevelSlider {
            id: volumeSlider
            objectName: "quickVolume"
            enabled: root.volumeAvailable
            Layout.fillWidth: true
            label: root.volumeLabel
            unavailableLabel: root.unavailableLabel
            glyph: root.volumeSlider.value <= 0 ? "volume-off" : "volume"
            value: 77
        }
        QuickLevelSlider {
            id: microphoneSlider
            objectName: "quickMicrophoneLevel"
            visible: root.microphoneAvailable
            Layout.fillWidth: true
            label: root.microphoneLabel
            glyph: root.microphoneOn ? "microphone" : "microphone-off"
            value: 85
        }
        OwoSelect {
            id: profileChoice
            enabled: root.profileAvailable
            objectName: "quickPowerProfile"
            Layout.fillWidth: true
            model: root.profileLabels
            currentIndex: 1
            Accessible.name: root.profileAccessibleLabel
        }
        OwoButton {
            id: clockCanvasButton
            objectName: "quickClockCanvas"
            Layout.fillWidth: true
            visible: root.expandedControls
            text: root.clockCanvasLabel
            useCustomContent: true
            horizontalPadding: Tokens.space12
            contentItem: RowLayout {
                spacing: Tokens.space8
                Glyph {
                    name: "palette"
                    lightInk: Tokens.darkMode
                    Layout.preferredWidth: Tokens.iconS
                    Layout.preferredHeight: Tokens.iconS
                    Accessible.ignored: true
                }
                Label {
                    Layout.fillWidth: true
                    text: root.clockCanvasLabel
                    textFormat: Text.PlainText
                    font: Tokens.caption
                    color: ControlTheme.roles.onSecondaryContainer
                    elide: Text.ElideRight
                }
            }
        }
        OwoButton {
            id: autoLockButton
            objectName: "quickAutoLock"
            Layout.fillWidth: true
            visible: root.expandedControls
            enabled: root.autoLockAvailable
            text: root.autoLockLabel
            useCustomContent: true
            horizontalPadding: Tokens.space12
            Accessible.description: root.autoLockDetail
            contentItem: RowLayout {
                spacing: Tokens.space8
                Glyph {
                    name: "lock"
                    lightInk: Tokens.darkMode
                    Layout.preferredWidth: Tokens.iconS
                    Layout.preferredHeight: Tokens.iconS
                    Accessible.ignored: true
                }
                Label {
                    Layout.fillWidth: true
                    text: root.autoLockLabel
                    textFormat: Text.PlainText
                    font: Tokens.caption
                    color: ControlTheme.roles.onSecondaryContainer
                    elide: Text.ElideRight
                }
                Label {
                    Layout.maximumWidth: autoLockButton.availableWidth / 2
                    text: root.autoLockDetail
                    textFormat: Text.PlainText
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    elide: Text.ElideRight
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            ShellIconButton {
                id: screenshotButton
                objectName: "quickCaptureRegion"
                iconName: "screenshot"
                text: root.screenshotLabel
            }
            ShellIconButton {
                id: editButton
                iconName: "list"
                text: root.editLabel
            }
            ShellIconButton {
                id: expandButton
                objectName: "quickExpand"
                iconName: "chevron-down"
                rotation: root.expandedControls ? 180 : 0
                toggle: true
                selected: root.expandedControls
                text: root.expandLabel
            }
            Item {
                Layout.fillWidth: true
            }
            ShellIconButton {
                id: moreButton
                objectName: "quickMore"
                Layout.alignment: Qt.AlignRight
                iconName: "grid"
                text: root.moreLabel
            }
        }
    }
}
