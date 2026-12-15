// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    property string sourceName: "owoDE"
    property string heading: "欢迎回来"
    property string body: "这是一条模拟通知。"
    property int severity: 0
    property bool decorationVisible: true
    property bool highlighted: false
    property bool showSource: true
    property string iconName: root.severity === 2 ? "info" : "bell"
    property int bodyFormat: Text.PlainText
    property int bodyMaximumLines: 32767
    property int headingMaximumLines: 2
    property alias bodyLabel: bodyLabel
    property alias headingLabel: headingLabel
    property alias dismissButton: dismissButton
    implicitHeight: content.implicitHeight + (root.decorationVisible ? Tokens.space32 : Tokens.space16)
    radius: root.severity === 2 ? Tokens.radiusM : Tokens.radiusL
    color: root.decorationVisible ? root.severity === 2 ? Qt.tint(Tokens.glassSurfaceContainer, Qt.rgba(Tokens.error.r, Tokens.error.g, Tokens.error.b, 0.16)) : Tokens.glassSurfaceContainer : "transparent"
    border.width: root.decorationVisible ? root.highlighted ? Tokens.space2 : root.severity === 2 ? Tokens.space1 : 0 : 0
    border.color: root.highlighted ? Tokens.glassPrimary : Tokens.error
    RowLayout {
        id: content
        anchors.fill: parent
        anchors.margins: root.decorationVisible ? Tokens.space16 : Tokens.space8
        spacing: Tokens.space12
        Glyph {
            name: root.iconName
            lightInk: Tokens.glassDark
            tintColor: root.severity === 2 ? Tokens.error : root.highlighted ? Tokens.glassPrimary : Tokens.glassIconTint
            Layout.preferredWidth: Tokens.iconM
            Layout.preferredHeight: Tokens.iconM
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: Tokens.space2
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Tokens.space4
            Text {
                visible: root.showSource && root.sourceName.length > 0
                text: root.sourceName
                textFormat: Text.PlainText
                Layout.fillWidth: true
                elide: Text.ElideRight
                font: Tokens.caption
                color: Tokens.glassTextSecondary
            }
            Text {
                id: headingLabel
                objectName: "notificationHeading"
                text: root.heading
                visible: root.heading.length > 0
                textFormat: Text.PlainText
                maximumLineCount: root.headingMaximumLines
                elide: Text.ElideRight
                font: Tokens.notificationHeading
                color: root.severity === 2 ? Tokens.error : Tokens.glassTextPrimary
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            Text {
                id: bodyLabel
                visible: root.body.length > 0
                text: root.body
                textFormat: root.bodyFormat
                maximumLineCount: root.bodyMaximumLines
                elide: Text.ElideRight
                font: Tokens.body
                color: Tokens.glassTextSecondary
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
        }
        SmallButton {
            id: dismissButton
            Layout.alignment: Qt.AlignTop
            iconName: "close"
            text: "关闭 / Dismiss"
        }
    }
}
