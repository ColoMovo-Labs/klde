// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals

Pane {
    id: section
    property string title: ""
    property string subtitle: ""
    default property alias entries: body.data
    Layout.fillWidth: true
    padding: 20
    background: Rectangle {
        radius: 24
        color: Tokens.surfaceContainer
    }
    contentItem: ColumnLayout {
        spacing: 16
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            visible: section.title.length > 0 || section.subtitle.length > 0
            Label {
                visible: section.title.length > 0
                text: section.title
                font: Tokens.title
                color: Tokens.textPrimary
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                Accessible.role: Accessible.Heading
            }
            Label {
                visible: section.subtitle.length > 0
                text: section.subtitle
                font: Tokens.caption
                color: Tokens.textSecondary
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
        }
        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: 16
        }
    }
}
