// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Controls
import Owo.Visuals
import KLDE.Backends

ColumnLayout {
    id: root
    objectName: "quickWifiNetworks"
    required property QtObject backend
    required property bool wifiOn
    required property bool wifiAvailable
    signal backRequested()
    signal settingsRequested()
    property string passwordNetwork: ""
    readonly property var passwordTarget: backend.networks.find(network => network.id === passwordNetwork)
    readonly property bool canOpenSettings: Shell.systemSettings.enabled &&
        Shell.systemSettings.entries.some(entry => entry.id === "wifi" && entry.available)
    spacing: Tokens.space8

    function focusBack(): void {
        backButton.forceActiveFocus();
    }

    function submitPassword(): void {
        if (!passwordTarget || backend.joining || !passwordField.length)
            return;
        if (backend.joinNetwork(passwordNetwork, passwordField.text))
            passwordNetwork = "";
        passwordField.clear();
    }

    onPasswordTargetChanged: {
        if (passwordNetwork.length && !passwordTarget)
            passwordNetwork = "";
    }
    onPasswordNetworkChanged: passwordField.clear()

    RowLayout {
        Layout.fillWidth: true
        OwoButton {
            id: backButton
            objectName: "quickWifiBack"
            text: I18n.t("quick.wifi.back")
            onClicked: root.backRequested()
        }
        Label {
            Layout.fillWidth: true
            text: I18n.t("quick.wifi.networks")
            font: Tokens.title
            color: Tokens.textPrimary
            elide: Text.ElideRight
        }
        OwoButton {
            objectName: "quickWifiRescan"
            text: I18n.t("quick.wifi.scan")
            enabled: root.wifiOn && !root.backend.scanning && !root.backend.joining
            onClicked: root.backend.scanNetworks()
        }
    }

    Label {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.backend.joining ? I18n.t("quick.wifi.connecting")
            : !root.wifiOn ? I18n.t("settings.network.off")
            : root.backend.scanning ? I18n.t("quick.wifi.scanning")
            : !root.backend.networks.length ? I18n.t("quick.wifi.no-networks") : ""
        color: Tokens.textSecondary
        font: Tokens.body
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.StaticText
    }
    OwoButton {
        visible: !root.wifiOn && root.wifiAvailable
        Layout.fillWidth: true
        emphasized: true
        text: I18n.t("quick.wifi.enable")
        onClicked: Shell.system.wifi = true
    }

    RowLayout {
        visible: !!root.passwordTarget
        Layout.fillWidth: true
        spacing: Tokens.space8
        OwoTextField {
            id: passwordField
            objectName: "quickWifiPassword"
            Layout.fillWidth: true
            placeholderText: I18n.t("quick.wifi.password").arg(root.passwordTarget ? root.passwordTarget.name : "")
            Accessible.name: placeholderText
            echoMode: TextInput.Password
            passwordMaskDelay: 0
            inputMethodHints: Qt.ImhHiddenText | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
            onAccepted: root.submitPassword()
        }
        OwoButton {
            objectName: "quickWifiConnect"
            text: I18n.t("quick.wifi.connect")
            emphasized: true
            enabled: passwordField.length > 0 && !root.backend.joining
            onClicked: root.submitPassword()
        }
    }

    Repeater {
        model: root.backend.networks
        delegate: ColumnLayout {
            id: entry
            required property var modelData
            Layout.fillWidth: true
            spacing: Tokens.space4
            OwoButton {
                objectName: "quickWifiNetwork-" + entry.modelData.id
                Layout.fillWidth: true
                implicitHeight: 60
                useCustomContent: true
                enabled: !root.backend.joining && !entry.modelData.connected &&
                         (entry.modelData.canJoin || root.canOpenSettings)
                Accessible.name: entry.modelData.name + ", " + status.text
                onClicked: {
                    if (root.passwordNetwork !== entry.modelData.id)
                        root.passwordNetwork = "";
                    if (!entry.modelData.canJoin) {
                        root.settingsRequested();
                    } else if (entry.modelData.passwordRequired) {
                        root.passwordNetwork = entry.modelData.id;
                        Qt.callLater(passwordField.forceActiveFocus);
                    } else if (!root.backend.joinNetwork(entry.modelData.id, "")) {
                        Shell.showNotice(I18n.t("quick.wifi.unavailable"));
                    }
                }
                contentItem: ColumnLayout {
                    spacing: Tokens.space4
                    Label {
                        Layout.fillWidth: true
                        text: entry.modelData.name
                        textFormat: Text.PlainText
                        font: Tokens.label
                        color: Tokens.textPrimary
                        elide: Text.ElideRight
                    }
                    Label {
                        id: status
                        Layout.fillWidth: true
                        text: entry.modelData.connected ? I18n.t("quick.wifi.connected")
                            : !entry.modelData.canJoin ? I18n.t("quick.wifi.advanced")
                            : I18n.t(entry.modelData.secured ? "quick.wifi.secured" : "quick.wifi.open")
                                .arg(entry.modelData.strength)
                        font: Tokens.caption
                        color: Tokens.textSecondary
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    OwoButton {
        Layout.fillWidth: true
        visible: root.canOpenSettings
        text: I18n.t("settings.bridge.wifi")
        onClicked: root.settingsRequested()
    }
}
