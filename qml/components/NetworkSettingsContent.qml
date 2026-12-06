// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    readonly property var snapshot: Shell.state.snapshot
    spacing: 20

    SettingsSection {
        title: I18n.t("shell.network.wifi")
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            Item {
                Layout.fillWidth: true
                implicitWidth: settingsWifiSwitch.implicitWidth
                implicitHeight: settingsWifiSwitch.implicitHeight
                OwoSwitch {
                    id: settingsWifiSwitch
                    anchors.fill: parent
                    objectName: "settingsWifi"
                    text: I18n.t("shell.network.wifi")
                    enabled: root.snapshot.capabilities.wifi
                    checked: Shell.system.wifi
                    onToggled: requested => Shell.system.wifi = requested
                }
            }
            MockBadge {
                path: "network.enabled"
            }
        }
        Label {
            text: root.snapshot.network.connected ? I18n.t("settings.network.connected").arg(root.snapshot.network.ssid) : !root.snapshot.capabilities.wifi ? I18n.t("settings.network.no-wifi") : !root.snapshot.network.enabled ? I18n.t("settings.network.off") : I18n.t("lab.network.offline")
            font: Tokens.body
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        SystemSettingsButton {
            panel: "network"
            label: I18n.t("settings.bridge.network")
        }
    }

    SettingsSection {
        title: I18n.t("shell.network.bluetooth")
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            Item {
                Layout.fillWidth: true
                implicitWidth: settingsBluetoothSwitch.implicitWidth
                implicitHeight: settingsBluetoothSwitch.implicitHeight
                OwoSwitch {
                    id: settingsBluetoothSwitch
                    anchors.fill: parent
                    objectName: "settingsBluetooth"
                    text: I18n.t("shell.network.bluetooth")
                    enabled: root.snapshot.capabilities.bluetooth
                    checked: Shell.system.bluetooth
                    onToggled: requested => Shell.system.bluetooth = requested
                }
            }
            MockBadge {
                path: "bluetooth.enabled"
            }
        }
        Label {
            visible: !root.snapshot.capabilities.bluetooth
            text: I18n.t("settings.network.no-bluetooth")
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        SystemSettingsButton {
            panel: "bluetooth"
            label: I18n.t("settings.bridge.bluetooth")
        }
    }
}
