// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.ProgressBar {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, 180)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, 8)

    contentItem: Item {
        implicitWidth: 180
        implicitHeight: 8

        Rectangle {
            width: control.indeterminate ? parent.width * 0.35 : control.position * parent.width
            height: parent.height
            radius: height * 0.5
            color: control.palette.highlight
        }
    }

    background: Rectangle {
        implicitWidth: 180
        implicitHeight: 8
        radius: height * 0.5
        color: Qt.alpha(control.palette.windowText, 0.13)
    }
}
