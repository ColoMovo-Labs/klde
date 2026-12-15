// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.ItemDelegate {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding, 36)

    leftPadding: 14
    rightPadding: 14
    topPadding: 7
    bottomPadding: 7
    spacing: 10

    contentItem: Text {
        text: control.text
        font: control.font
        color: !control.enabled
               ? Qt.alpha(control.palette.windowText, 0.38)
               : control.palette.windowText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Item {
        implicitWidth: 120
        implicitHeight: 36

        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 4
            anchors.topMargin: 2
            anchors.bottomMargin: 2
            radius: 10
            visible: control.hovered || control.down || control.highlighted || control.checked
            color: (control.highlighted || control.checked)
                   ? Qt.alpha(control.palette.highlight, control.hovered ? 0.24 : 0.18)
                   : Qt.alpha(control.palette.windowText, control.down ? 0.12 : 0.065)

            Rectangle {
                width: 3.2
                height: Math.min(18, parent.height * 0.5)
                radius: 1.6
                x: 3
                anchors.verticalCenter: parent.verticalCenter
                visible: control.highlighted || control.checked
                color: control.palette.highlight
            }
        }
    }
}
