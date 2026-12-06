// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    readonly property var wd: Shell.waydroid.state
    readonly property bool isMock: wd.mock === true
    readonly property bool isReady: isMock ? !!wd.available : (!!wd.installed && !!wd.initialized)
    readonly property bool busy: !!wd.busy
    spacing: Tokens.space16

    SettingsSection {
        title: I18n.t("settings.page.android")
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            visible: root.isMock
            MockBadge {}
            Label {
                text: I18n.t("android.mock")
                font: Tokens.caption
                color: Tokens.textSecondary
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        // Live status chips
        Flow {
            Layout.fillWidth: true
            spacing: Tokens.space8
            Rectangle {
                implicitHeight: Math.round(28 * Tokens.densityScale)
                implicitWidth: sessionBadgeLabel.implicitWidth + Tokens.space16
                radius: height / 2
                color: root.wd.running ? Tokens.primaryContainer : Tokens.surfaceElevated
                Label {
                    id: sessionBadgeLabel
                    anchors.centerIn: parent
                    text: I18n.t(root.wd.running ? "android.badge.running" : !root.isMock && !root.wd.installed ? "android.badge.missing" : !root.isMock && !root.wd.initialized ? "android.badge.uninitialized" : "android.badge.stopped")
                    font: Tokens.caption
                    color: root.wd.running ? Tokens.primary : Tokens.textSecondary
                }
            }
            Rectangle {
                visible: !root.isMock && !!root.wd.installed
                implicitHeight: Math.round(28 * Tokens.densityScale)
                implicitWidth: containerBadgeLabel.implicitWidth + Tokens.space16
                radius: height / 2
                color: root.wd.containerRunning ? Tokens.primaryContainer : Tokens.surfaceElevated
                Label {
                    id: containerBadgeLabel
                    anchors.centerIn: parent
                    text: I18n.t(root.wd.containerRunning ? "android.container.running" : "android.container.stopped")
                    font: Tokens.caption
                    color: root.wd.containerRunning ? Tokens.primary : Tokens.textSecondary
                }
            }
            Rectangle {
                visible: !root.isMock && (root.wd.vendor || "").length > 0
                implicitHeight: Math.round(28 * Tokens.densityScale)
                implicitWidth: vendorBadgeLabel.implicitWidth + Tokens.space16
                radius: height / 2
                color: Tokens.surfaceElevated
                Label {
                    id: vendorBadgeLabel
                    anchors.centerIn: parent
                    text: root.wd.vendor || ""
                    font: Tokens.caption
                    color: Tokens.textSecondary
                }
            }
        }

        OwoSwitch {
            visible: root.isMock
            Layout.fillWidth: true
            objectName: "settingsWaydroidAvailable"
            text: I18n.t("android.available")
            checked: !!root.wd.available
            onToggled: requested => Shell.state.requestValue("waydroid.available", requested)
        }

        Label {
            objectName: "settingsWaydroidStatus"
            text: !root.isMock && !root.wd.installed ? I18n.t("android.not-installed") : !root.isMock && !root.wd.initialized ? I18n.t("android.needs-init") : !root.isReady ? I18n.t("android.unavailable") : root.wd.running ? (root.isMock ? I18n.t("android.running") : root.wd.ipAddress ? I18n.t("android.live.running.ip").arg(root.wd.ipAddress) : I18n.t("android.live.running")) : I18n.t(root.isMock ? "android.stopped" : "android.live.stopped")
            color: Tokens.textSecondary
            font: Tokens.body
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Rectangle {
            visible: (root.wd.statusMessage || "").length > 0
            Layout.fillWidth: true
            implicitHeight: statusMsgLabel.implicitHeight + Tokens.space16
            radius: Tokens.radiusM
            color: Tokens.surfaceElevated
            Label {
                id: statusMsgLabel
                anchors.fill: parent
                anchors.margins: Tokens.space8
                text: root.wd.statusMessage || ""
                font: Tokens.caption
                color: Tokens.textPrimary
                wrapMode: Text.WordWrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                objectName: "settingsWaydroidToggle"
                text: I18n.t(root.isMock ? (root.wd.running ? "android.stop" : "android.start") : (root.wd.running ? "android.live.stop" : "android.live.start"))
                emphasized: !root.wd.running
                enabled: !root.busy && root.isReady
                Layout.fillWidth: true
                onClicked: Shell.waydroid.setRunning(!root.wd.running)
            }
            OwoButton {
                objectName: "settingsWaydroidFullUi"
                visible: !root.isMock && !!root.wd.installed && !!root.wd.initialized
                text: I18n.t("android.open-ui")
                enabled: !root.busy
                Layout.fillWidth: true
                onClicked: Shell.waydroid.showFullUi()
            }
            OwoButton {
                objectName: "settingsWaydroidRefresh"
                visible: !root.isMock
                iconName: "update"
                text: I18n.t("android.refresh")
                enabled: !root.busy
                onClicked: Shell.waydroid.refresh()
            }
        }

        RowLayout {
            visible: !root.isMock && !!root.wd.installed && (!root.wd.initialized || !root.wd.containerRunning)
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                visible: !root.wd.initialized
                emphasized: true
                enabled: !root.busy
                text: I18n.t("android.init")
                Layout.fillWidth: true
                onClicked: Shell.waydroid.initialize("VANILLA")
            }
            OwoButton {
                visible: !!root.wd.initialized && !root.wd.containerRunning
                enabled: !root.busy
                text: I18n.t("android.container.start")
                Layout.fillWidth: true
                onClicked: Shell.waydroid.startContainer()
            }
        }
    }

    SettingsSection {
        title: I18n.t("android.integration.title")
        OwoSwitch {
            Layout.fillWidth: true
            objectName: "settingsWaydroidIndexApps"
            text: I18n.t("android.index")
            checked: root.wd.indexApps === true
            onToggled: requested => Shell.waydroid.setIndexApps(requested)
        }
        OwoSwitch {
            Layout.fillWidth: true
            objectName: "settingsWaydroidMultiWindow"
            text: I18n.t("android.multi-window")
            enabled: !root.busy && root.isReady
            checked: root.wd.multiWindow === true
            onToggled: requested => Shell.waydroid.setMultiWindow(requested)
        }
        Label {
            text: I18n.t("android.multi-window.help")
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        OwoButton {
            objectName: "settingsWaydroidInstallApk"
            visible: !root.isMock && !!root.wd.installed && !!root.wd.initialized
            enabled: !root.busy && !!root.wd.running
            text: I18n.t("android.install-apk")
            Layout.fillWidth: true
            onClicked: apkDialog.open()
        }
        FileDialog {
            id: apkDialog
            title: I18n.t("android.install-apk")
            options: FileDialog.DontUseNativeDialog
            nameFilters: ["Android Packages (*.apk)"]
            onAccepted: Shell.waydroid.installApk(selectedFile)
        }
    }

    SettingsSection {
        visible: !root.isMock && !!root.wd.installed && !!root.wd.initialized
        title: I18n.t("android.apps.title")
        Label {
            visible: !root.wd.running
            text: I18n.t("android.apps.start-first")
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            visible: !!root.wd.running && (root.wd.apps || []).length === 0
            text: I18n.t("android.apps.empty")
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Repeater {
            model: root.wd.running ? (root.wd.apps || []) : []
            delegate: RowLayout {
                id: appRow
                required property var modelData
                Layout.fillWidth: true
                spacing: Tokens.space8
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: appRow.modelData.name || appRow.modelData.id
                        font: Tokens.body
                        color: Tokens.textPrimary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Label {
                        text: appRow.modelData.id + (appRow.modelData.version ? " · " + appRow.modelData.version : "")
                        font: Tokens.caption
                        color: Tokens.textSecondary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                OwoButton {
                    text: I18n.t("android.apps.launch")
                    enabled: !root.busy
                    onClicked: Shell.waydroid.launchApp(appRow.modelData.id)
                }
                OwoButton {
                    text: I18n.t("android.apps.remove")
                    enabled: !root.busy
                    onClicked: Shell.waydroid.removeApp(appRow.modelData.id)
                }
            }
        }
    }
}
