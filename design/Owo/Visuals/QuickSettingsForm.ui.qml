// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    objectName: "quickSettingsForm"
    width: Tokens.panelWidth - Tokens.space32
    height: column.implicitHeight
    implicitHeight: column.implicitHeight
    property alias closeButton: closeButton
    property alias settingsButton: settingsButton
    property alias powerButton: powerButton
    property alias wifiButton: wifiButton
    property alias bluetoothButton: bluetoothButton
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
    property bool wifiOn: true
    property bool bluetoothOn: true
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
    property string provenance: "快捷控制 / Quick Settings"
    property string clockText: "12:00"
    property string dateText: ""
    property string wifiLabel: "Wi-Fi"
    property string bluetoothLabel: "蓝牙 / Bluetooth"
    property string dndLabel: "勿扰 / Do not disturb"
    property string nightLabel: "夜间模式 / Night light"
    property string motionLabel: "轻缓动效 / Reduced motion"
    property string microphoneLabel: "麦克风 / Microphone"
    property string brightnessLabel: "亮度 / Brightness"
    property string volumeLabel: "音量 / Volume"
    property string settingsLabel: "设置 / Settings"
    property string moreLabel: "更多设置 / More settings"
    property string powerLabel: "电源 / Power"
    Accessible.name: provenance
    property var profileLabels: ["性能", "均衡", "节能"]
    ColumnLayout {
        id: column
        width: parent.width
        spacing: Tokens.space8
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    text: root.clockText
                    font.family: Tokens.title.family
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: Tokens.textPrimary
                }
                Text {
                    Layout.fillWidth: true
                    text: root.dateText
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    elide: Text.ElideRight
                }
            }
            SmallButton {
                id: settingsButton
                iconName: "settings"
                text: root.settingsLabel
            }
            SmallButton {
                id: powerButton
                iconName: "power"
                text: root.powerLabel
            }
            SmallButton {
                id: closeButton
                iconName: "close"
                text: "关闭 / Close"
            }
        }
        CompactSliderForm {
            id: brightnessSlider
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
            AnimatedAction {
                id: wifiButton
                enabled: root.wifiAvailable
                objectName: "quickWifi"
                Layout.fillWidth: true
                implicitHeight: 88
                Accessible.name: root.wifiLabel + ", " + root.wifiDetail
                emphasized: root.wifiOn
                shapeRadius: down ? Tokens.radiusL : root.wifiOn ? Tokens.radiusXL : 44
                contentItem: RowLayout {
                    Glyph {
                        name: "wifi"
                        lightInk: root.wifiOn ? !Tokens.darkMode : Tokens.darkMode
                        tintColor: root.wifiOn ? Tokens.textOnPrimary : Tokens.iconTint
                        Layout.preferredWidth: Tokens.iconM
                        Layout.preferredHeight: Tokens.iconM
                    }
                    Column {
                        Layout.fillWidth: true
                        spacing: Tokens.space4
                        Text {
                            text: root.wifiLabel
                            font: Tokens.label
                            color: root.wifiOn ? Tokens.textOnPrimary : Tokens.textPrimary
                        }
                        Text {
                            width: parent.width
                            text: root.wifiDetail
                            textFormat: Text.PlainText
                            font: Tokens.caption
                            color: root.wifiOn ? Tokens.textOnPrimary : Tokens.textSecondary
                            elide: Text.ElideRight
                        }
                    }
                }
            }
            AnimatedAction {
                id: bluetoothButton
                objectName: "quickBluetooth"
                enabled: root.bluetoothAvailable
                Layout.fillWidth: true
                implicitHeight: 88
                Accessible.name: root.bluetoothLabel
                emphasized: root.bluetoothOn
                shapeRadius: down ? Tokens.radiusL : root.bluetoothOn ? Tokens.radiusXL : 44
                contentItem: RowLayout {
                    Glyph {
                        name: "bluetooth"
                        lightInk: root.bluetoothOn ? !Tokens.darkMode : Tokens.darkMode
                        tintColor: root.bluetoothOn ? Tokens.textOnPrimary : Tokens.iconTint
                        Layout.preferredWidth: Tokens.iconM
                        Layout.preferredHeight: Tokens.iconM
                    }
                    Text {
                        text: root.bluetoothLabel
                        font: Tokens.label
                        color: root.bluetoothOn ? Tokens.textOnPrimary : Tokens.textPrimary
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            SmallButton {
                id: nightButton
                enabled: root.nightAvailable
                implicitHeight: 56
                toggle: true
                objectName: "quickNight"
                Layout.fillWidth: true
                iconName: "moon"
                text: root.nightLabel
                selected: root.nightOn
            }
            SmallButton {
                id: motionButton
                implicitHeight: 56
                toggle: true
                objectName: "quickMotion"
                Layout.fillWidth: true
                iconName: "leaf"
                text: root.motionLabel
                selected: root.quietOn
            }
            SmallButton {
                id: dndButton
                implicitHeight: 56
                toggle: true
                objectName: "quickDnd"
                Layout.fillWidth: true
                iconName: "bell"
                text: root.dndLabel
                selected: root.dndOn
                Accessible.description: root.dndOn ? "On" : "Off"
            }
            SmallButton {
                id: microphoneButton
                implicitHeight: 56
                toggle: true
                objectName: "quickMicrophone"
                Layout.fillWidth: true
                iconName: "microphone"
                text: root.microphoneLabel
                selected: root.microphoneOn
                enabled: root.microphoneAvailable
            }
        }
        CompactSliderForm {
            id: volumeSlider
            enabled: root.volumeAvailable
            Layout.fillWidth: true
            label: root.volumeLabel
            glyph: "volume"
            value: 77
        }
        CompactSliderForm {
            id: microphoneSlider
            visible: root.microphoneAvailable
            Layout.fillWidth: true
            label: root.microphoneLabel
            glyph: "microphone"
            implicitHeight: 40
            value: 85
        }
        ComboBox {
            id: profileChoice
            enabled: root.profileAvailable
            objectName: "quickPowerProfile"
            Layout.fillWidth: true
            model: root.profileLabels
            currentIndex: 1
            Accessible.name: "电源模式 / Power profile"
            font: Tokens.label
            implicitHeight: 40
            background: Rectangle {
                radius: Tokens.radiusM
                color: Tokens.surfaceContainer
                border.width: profileChoice.visualFocus ? Tokens.space2 : 0
                border.color: Tokens.primary
            }
            contentItem: Text {
                text: profileChoice.currentText
                font: Tokens.label
                color: Tokens.textPrimary
                verticalAlignment: Text.AlignVCenter
                leftPadding: Tokens.space12
                rightPadding: Tokens.space32
                elide: Text.ElideRight
            }
            indicator: Glyph {
                name: "next"
                rotation: 90
                x: profileChoice.width - width - Tokens.space12
                anchors.verticalCenter: parent.verticalCenter
            }
            palette.text: Tokens.textPrimary
            palette.buttonText: Tokens.textPrimary
            palette.highlight: Tokens.primaryContainer
            palette.highlightedText: Tokens.textPrimary
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            SmallButton {
                id: screenshotButton
                iconName: "display"
                text: Tokens.locale === "zh_CN" ? "截屏 · Print" : "Screenshot · Print"
            }
            SmallButton {
                id: editButton
                iconName: "overview"
                text: Tokens.locale === "zh_CN" ? "编辑顶栏" : "Edit top bar"
            }
            Item {
                Layout.fillWidth: true
            }
            SmallButton {
                id: moreButton
                objectName: "quickMore"
                Layout.alignment: Qt.AlignRight
                iconName: "grid"
                text: root.moreLabel
            }
        }
    }
}
