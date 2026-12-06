// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    readonly property var upd: Shell.updates.state
    readonly property bool isMock: upd.mock === true
    readonly property bool busy: !!upd.checking || !!upd.upgrading
    spacing: Tokens.space16

    SettingsSection {
        title: I18n.t("settings.page.updates")
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            visible: root.isMock
            MockBadge {}
            Label {
                text: I18n.t("settings.updates.mock")
                font: Tokens.caption
                color: Tokens.textSecondary
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space12
            Rectangle {
                implicitWidth: Math.round(44 * Tokens.densityScale)
                implicitHeight: Math.round(44 * Tokens.densityScale)
                radius: Tokens.radiusL
                color: (root.upd.upgradableCount || 0) > 0 ? Tokens.primaryContainer : Tokens.surfaceElevated
                Glyph {
                    anchors.centerIn: parent
                    name: root.upd.upToDate ? "check" : root.upd.available ? "update" : "info"
                    width: Tokens.iconL
                    height: Tokens.iconL
                    tintColor: root.upd.upToDate ? Tokens.success : Tokens.primary
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    objectName: "settingsUpdatesHeadline"
                    text: !root.upd.available ? I18n.t("settings.updates.unsupported")
                        : root.upd.upgrading ? I18n.t("settings.updates.upgrading")
                        : root.upd.checking ? I18n.t("settings.updates.checking")
                        : (root.upd.upgradableCount || 0) > 0 ? I18n.t("settings.updates.available").arg(root.upd.upgradableCount)
                        : root.upd.upToDate ? I18n.t("settings.updates.uptodate") : I18n.t("settings.updates.not-checked")
                    font: Tokens.title
                    color: Tokens.textPrimary
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Label {
                    text: root.upd.lastChecked ? I18n.t("settings.updates.last-checked").arg(root.upd.lastChecked) : I18n.t("settings.updates.not-checked")
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    Layout.fillWidth: true
                }
            }
        }

        Rectangle {
            visible: (root.upd.statusMessage || "").length > 0
            Layout.fillWidth: true
            implicitHeight: msgText.implicitHeight + Tokens.space16
            radius: Tokens.radiusM
            color: Tokens.surfaceElevated
            Label {
                id: msgText
                anchors.fill: parent
                anchors.margins: Tokens.space8
                text: root.upd.statusMessage || ""
                textFormat: Text.PlainText
                font: Tokens.caption
                color: Tokens.textPrimary
                wrapMode: Text.WordWrap
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                objectName: "settingsUpdatesCheckLocal"
                text: I18n.t("settings.updates.refresh")
                enabled: root.upd.available && !root.busy
                onClicked: Shell.updates.checkNow()
            }
            OwoButton {
                objectName: "settingsUpdatesCheckRemote"
                iconName: "update"
                text: I18n.t("settings.updates.check-online")
                enabled: root.upd.canManage && !root.busy
                onClicked: Shell.updates.checkRemote()
            }
            OwoButton {
                visible: (root.upd.owodeUpgradableCount || 0) > 0
                text: I18n.t("settings.updates.install-owode")
                enabled: root.upd.canManage && !root.busy
                onClicked: Shell.updates.installOwodeUpdates()
            }
            OwoButton {
                visible: (root.upd.upgradableCount || 0) > 0
                emphasized: true
                text: I18n.t("settings.updates.install-all")
                enabled: root.upd.canManage && !root.busy
                onClicked: Shell.updates.installAllUpdates()
            }
        }
    }

    SettingsSection {
        title: I18n.t("settings.updates.components")
        GridLayout {
            Layout.fillWidth: true
            columns: root.width >= 480 ? 2 : 1
            columnSpacing: Tokens.space12
            rowSpacing: Tokens.space8
            Repeater {
                model: root.upd.components || []
                delegate: Rectangle {
                    id: compTile
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: compCol.implicitHeight + Tokens.space12
                    radius: Tokens.radiusM
                    color: Tokens.surfaceElevated
                    ColumnLayout {
                        id: compCol
                        anchors.fill: parent
                        anchors.margins: Tokens.space8
                        spacing: 2
                        Label {
                            text: compTile.modelData.packageName || ""
                            font: Tokens.label
                            color: Tokens.textPrimary
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Label {
                            text: compTile.modelData.installed ? (compTile.modelData.version || "-") : I18n.t("settings.updates.not-installed")
                            font: Tokens.caption
                            color: Tokens.textSecondary
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }

    SettingsSection {
        visible: (root.upd.updates || []).length > 0
        title: I18n.t("settings.updates.pending")
        Repeater {
            model: root.upd.updates || []
            delegate: RowLayout {
                id: pkgRow
                required property var modelData
                Layout.fillWidth: true
                spacing: Tokens.space8
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    RowLayout {
                        spacing: Tokens.space8
                        Label {
                            text: pkgRow.modelData.packageName || ""
                            font: Tokens.body
                            color: Tokens.textPrimary
                        }
                        Rectangle {
                            visible: !!pkgRow.modelData.isOwode
                            implicitHeight: Math.round(20 * Tokens.densityScale)
                            implicitWidth: owodeTag.implicitWidth + Tokens.space8
                            radius: height / 2
                            color: Tokens.primaryContainer
                            Label {
                                id: owodeTag
                                anchors.centerIn: parent
                                text: Branding.shortName
                                font: Tokens.caption
                                color: Tokens.primary
                            }
                        }
                    }
                    Label {
                        text: (pkgRow.modelData.currentVersion || "") + " → " + (pkgRow.modelData.candidateVersion || "") + (pkgRow.modelData.arch ? " (" + pkgRow.modelData.arch + ")" : "")
                        font: Tokens.caption
                        color: Tokens.textSecondary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }
}
