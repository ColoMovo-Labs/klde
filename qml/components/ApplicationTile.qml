// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts

OwoButton {
    id: root
    useCustomContent: true
    enableScaleAnimation: true
    padding: 6
    horizontalPadding: 6
    radius: Tokens.radiusL
    backgroundColor: selected ? Tokens.primaryContainer : "transparent"
    textColor: Tokens.textPrimary
    property string appId: ""
    property int index: 0
    property var actionTarget: null
    onClicked: if (actionTarget)
        actionTarget.activateApp(appId, index)
    TapHandler {
        acceptedButtons: Qt.RightButton
        enabled: root.actionTarget !== null && typeof root.actionTarget.requestApplicationMenu === "function"
        onTapped: root.actionTarget.requestApplicationMenu(root.appId)
    }
    Keys.onPressed: event => {
        if ((event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) && root.actionTarget && typeof root.actionTarget.requestApplicationMenu === "function") {
            root.actionTarget.requestApplicationMenu(root.appId);
            event.accepted = true;
        }
    }
    property string label: "Application"
    property string detail: ""
    property string glyph: "folder"
    property bool selected: false
    property bool listMode: false
    hoverEnabled: true
    Accessible.name: label + ", " + detail
    Accessible.selected: selected
    contentItem: Item {
        Glyph {
            id: appIcon
            width: Tokens.iconL
            height: Tokens.iconL
            x: root.listMode ? Tokens.space12 : (parent.width - width) / 2
            y: root.listMode ? (parent.height - height) / 2 : Tokens.space6
            name: root.glyph
        }
        Column {
            x: root.listMode ? appIcon.x + appIcon.width + Tokens.space16 : Tokens.space4
            y: root.listMode ? (parent.height - height) / 2 : appIcon.y + appIcon.height + Tokens.space8
            width: root.listMode ? parent.width - x - Tokens.space12 : parent.width - Tokens.space8
            spacing: Tokens.space4
            Text {
                objectName: "applicationLabel"
                width: parent.width
                text: root.label
                textFormat: Text.PlainText
                font: Tokens.label
                color: Tokens.textPrimary
                horizontalAlignment: root.listMode ? Text.AlignLeft : Text.AlignHCenter
                elide: Text.ElideRight
            }
            Text {
                objectName: "applicationDetail"
                width: parent.width
                visible: root.listMode
                text: root.detail
                textFormat: Text.PlainText
                font: Tokens.caption
                color: Tokens.textSecondary
                elide: Text.ElideRight
            }
        }
    }
}
