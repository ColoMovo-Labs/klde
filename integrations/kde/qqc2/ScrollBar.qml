// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.ScrollBar {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    padding: 2
    visible: control.policy !== T.ScrollBar.AlwaysOff
    minimumSize: orientation === Qt.Horizontal ? height / width : width / height

    contentItem: Rectangle {
        implicitWidth: control.interactive && control.hovered ? 7 : 5
        implicitHeight: control.interactive && control.hovered ? 7 : 5
        radius: width * 0.5
        color: control.pressed
               ? control.palette.highlight
               : Qt.alpha(control.palette.windowText, control.hovered ? 0.45 : 0.25)
        opacity: control.policy === T.ScrollBar.AlwaysOn || (control.active && control.size < 1.0) ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 180 } }
    }
}
