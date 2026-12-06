// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls

Slider {
    id: root
    property string label: "Volume"
    property string glyph: "volume"
    implicitHeight: 52
    from: 0
    to: 100
    stepSize: 1
    padding: 0
    Accessible.name: label
    opacity: enabled ? 1 : Tokens.mutedOpacity
    background: Rectangle {
        radius: height / 2
        color: Tokens.surfaceContainerHigh
        Rectangle {
            width: Math.min(parent.width, Math.max(parent.height, root.visualPosition * parent.width))
            height: parent.height
            radius: height / 2
            color: Tokens.primary
        }
        Glyph {
            x: Tokens.space16
            anchors.verticalCenter: parent.verticalCenter
            name: root.glyph
            lightInk: root.visualPosition > 0.14 ? !Tokens.darkMode : Tokens.darkMode
            tintColor: root.visualPosition > 0.14 ? Tokens.textOnPrimary : Tokens.iconTint
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: Tokens.space16
            anchors.verticalCenter: parent.verticalCenter
            text: Math.round(root.value) + "%"
            font: Tokens.label
            color: root.visualPosition > 0.85 ? Tokens.textOnPrimary : Tokens.textPrimary
        }
    }
    handle: Rectangle {
        x: Math.max(0, Math.min(root.availableWidth - width, root.visualPosition * root.availableWidth - width / 2))
        anchors.verticalCenter: parent.verticalCenter
        width: Tokens.space4
        height: root.height - Tokens.space8
        radius: Tokens.radiusPill
        color: Tokens.textOnPrimary
        border.width: 1
        border.color: Tokens.primary
    }
}
