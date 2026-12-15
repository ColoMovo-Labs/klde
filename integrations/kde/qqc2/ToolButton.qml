// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.ToolButton {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding, 34)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding, 34)

    leftPadding: text.length > 0 ? 12 : 8
    rightPadding: text.length > 0 ? 12 : 8
    topPadding: 6
    bottomPadding: 6
    spacing: 6

    contentItem: Text {
        text: control.text
        font: control.font
        color: !control.enabled
               ? Qt.alpha(control.palette.windowText, 0.38)
               : (control.checked ? control.palette.highlight : control.palette.windowText)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 34
        implicitHeight: 34
        visible: control.hovered || control.down || control.checked || control.highlighted
        radius: Math.min(height * 0.5, 11)
        color: control.checked || control.highlighted
               ? Qt.alpha(control.palette.highlight, control.down ? 0.28 : 0.19)
               : Qt.alpha(control.palette.windowText, control.down ? 0.14 : 0.08)
        border.width: control.checked ? 1 : 0
        border.color: Qt.alpha(control.palette.highlight, 0.35)
        Behavior on color { ColorAnimation { duration: 120 } }
    }
}
