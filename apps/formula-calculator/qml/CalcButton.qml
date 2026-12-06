// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.15
import QtQuick.Controls 2.15
import Owo.Formula 1.0

Button {
    id: control
    property bool emphasis: false
    property bool tonal: false
    implicitHeight: 48
    implicitWidth: Math.max(48, implicitContentWidth + 24)
    hoverEnabled: true
    scale: down ? 0.95 : 1
    opacity: enabled ? 1 : 0.38
    font.pixelSize: 16
    padding: 10
    Behavior on scale {
        NumberAnimation {
            duration: 110
            easing.type: Easing.OutCubic
        }
    }
    contentItem: Text {
        text: control.text
        textFormat: Text.PlainText
        color: control.emphasis ? Theme.onPrimary : control.tonal ? Theme.primary : Theme.text
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: control.down ? 8 : 14
        color: control.emphasis ? Theme.primary : control.hovered || control.down ? Theme.primaryContainer : control.tonal ? Theme.container : Theme.surface
        border.width: control.visualFocus ? 2 : 0
        border.color: Theme.primary
        Behavior on color {
            ColorAnimation {
                duration: 130
            }
        }
        Behavior on radius {
            NumberAnimation {
                duration: 130
            }
        }
    }
}
