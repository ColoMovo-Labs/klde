// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import Owo.Visuals

Switch {
    id: control
    property string description: ""
    implicitHeight: Math.max(64, label.implicitHeight + 24)
    implicitWidth: 300
    leftPadding: 20
    rightPadding: 88
    hoverEnabled: true
    font: Tokens.body
    opacity: enabled ? 1 : Tokens.mutedOpacity
    Accessible.name: text
    background: Rectangle {
        radius: 16
        color: control.hovered ? Tokens.surfaceContainerHighest : Tokens.surfaceContainer
        border.width: control.visualFocus ? 2 : 0
        border.color: Tokens.primary
    }
    contentItem: Column {
        id: label
        spacing: 4
        Text {
            width: parent.width
            text: control.text
            font: Tokens.body
            color: Tokens.textPrimary
            wrapMode: Text.WordWrap
        }
        Text {
            width: parent.width
            visible: control.description.length > 0
            text: control.description
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
        }
    }
    indicator: Rectangle {
        x: control.width - width - 20
        y: (control.height - height) / 2
        width: 52
        height: 32
        radius: 16
        color: control.checked ? Tokens.primary : Tokens.surfaceContainerHighest
        border.width: control.checked ? 0 : 2
        border.color: Tokens.outline
        Behavior on color {
            ColorAnimation {
                duration: Tokens.springEffectsFast.duration
            }
        }
        Rectangle {
            readonly property int diameter: control.down ? 28 : control.checked ? 24 : 16
            x: control.checked ? parent.width - width - 4 : (32 - width) / 2
            y: (parent.height - height) / 2
            width: diameter
            height: diameter
            radius: width / 2
            color: control.checked ? Tokens.textOnPrimary : Tokens.outline
            Behavior on x {
                NumberAnimation {
                    duration: Tokens.springSpatialMicro.duration
                    easing.type: Easing.OutCubic
                }
            }
            Behavior on width {
                NumberAnimation {
                    duration: Tokens.springSpatialMicro.duration
                    easing.type: Easing.OutCubic
                }
            }
            Behavior on height {
                NumberAnimation {
                    duration: Tokens.springSpatialMicro.duration
                    easing.type: Easing.OutCubic
                }
            }
            Text {
                anchors.centerIn: parent
                visible: control.checked
                text: "✓"
                font.pixelSize: 16
                font.bold: true
                color: Tokens.primary
            }
        }
    }
}
