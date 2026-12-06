// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts

LabPanel {
    heading: I18n.t("lab.apps.title")
    subtitle: I18n.t("lab.apps.disclosure")
    Repeater {
        model: [
            {
                id: "files",
                icon: "folder",
                name: "Lingmo File Manager / Peony"
            },
            {
                id: "terminal",
                icon: "terminal",
                name: "QTerminal / Lingmo Terminal"
            },
            {
                id: "settings",
                icon: "settings",
                name: Branding.displayName + " / Lingmo Settings"
            },
            {
                id: "images",
                icon: "display",
                name: "Lingmo Album"
            },
            {
                id: "editor",
                icon: "note",
                name: "Lingmo Text Editor"
            },
            {
                id: "screenshot",
                icon: "screenshot",
                name: "UKUI Screenshot / Spectacle"
            },
            {
                id: "calculator",
                icon: "grid",
                name: "Lingmo / Cutefish Calculator"
            },
            {
                id: "archive",
                icon: "folder",
                name: "Engrampa / UKUI archive tools"
            },
            {
                id: "software",
                icon: "apps",
                name: "Discover / distribution software tools"
            },
            {
                id: "media",
                icon: "music",
                name: "Lingmo Video Player / mpv"
            }
        ]
        delegate: Rectangle {
            id: appCard
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: Tokens.launcherRow + Tokens.space16
            radius: Tokens.radiusL
            color: Tokens.surfaceContainer
            RowLayout {
                anchors.fill: parent
                anchors.margins: Tokens.space12
                spacing: Tokens.space12
                Icon {
                    name: appCard.modelData.icon
                    width: Tokens.iconL + 4
                    height: Tokens.iconL + 4
                    Layout.alignment: Qt.AlignVCenter
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: I18n.t("lab.apps." + appCard.modelData.id)
                        font: Tokens.label
                        color: Tokens.primary
                    }
                    Label {
                        text: appCard.modelData.name
                        font: Tokens.body
                        color: Tokens.textPrimary
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }
}
