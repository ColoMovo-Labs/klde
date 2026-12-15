// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.Slider {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitHandleHeight + topPadding + bottomPadding, 26)

    padding: 4

    handle: Rectangle {
        x: control.leftPadding + (control.horizontal ? control.visualPosition * (control.availableWidth - width)
                                                     : (control.availableWidth - width) * 0.5)
        y: control.topPadding + (control.horizontal ? (control.availableHeight - height) * 0.5
                                                    : control.visualPosition * (control.availableHeight - height))
        implicitWidth: 18
        implicitHeight: 18
        radius: 9
        scale: control.pressed ? 1.12 : 1.0
        color: control.enabled ? control.palette.highlight : Qt.alpha(control.palette.highlight, 0.4)

        Rectangle {
            width: 8
            height: 8
            radius: 4
            anchors.centerIn: parent
            color: control.palette.base
        }

        Behavior on scale { NumberAnimation { duration: 100 } }
    }

    background: Rectangle {
        x: control.leftPadding + (control.horizontal ? 0 : (control.availableWidth - width) * 0.5)
        y: control.topPadding + (control.horizontal ? (control.availableHeight - height) * 0.5 : 0)
        implicitWidth: control.horizontal ? 180 : 6
        implicitHeight: control.horizontal ? 6 : 180
        width: control.horizontal ? control.availableWidth : implicitWidth
        height: control.horizontal ? implicitHeight : control.availableHeight
        radius: 3
        color: Qt.alpha(control.palette.windowText, 0.14)

        Rectangle {
            x: 0
            y: control.horizontal ? 0 : control.visualPosition * parent.height
            width: control.horizontal ? control.position * parent.width : parent.width
            height: control.horizontal ? parent.height : control.position * parent.height
            radius: 3
            color: control.enabled ? control.palette.highlight : Qt.alpha(control.palette.highlight, 0.4)
        }
    }
}
