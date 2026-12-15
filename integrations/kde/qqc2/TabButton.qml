// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.TabButton {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding, 34)

    leftPadding: 16
    rightPadding: 16
    topPadding: 6
    bottomPadding: 6

    contentItem: Text {
        text: control.text
        font.family: control.font.family
        font.pixelSize: control.font.pixelSize
        font.bold: control.checked
        color: control.checked ? control.palette.windowText : Qt.alpha(control.palette.windowText, 0.72)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitHeight: 34
        radius: 10
        visible: control.checked || control.hovered
        color: control.checked
               ? control.palette.base
               : Qt.alpha(control.palette.windowText, 0.06)
        border.width: control.checked ? 1 : 0
        border.color: Qt.alpha(control.palette.windowText, 0.10)

        Rectangle {
            width: Math.min(22, parent.width * 0.32)
            height: 2.8
            radius: 1.4
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 2.5
            visible: control.checked
            color: control.palette.highlight
        }
    }
}
