// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.Frame {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)

    padding: 14

    background: Rectangle {
        radius: 16
        color: Qt.tint(control.palette.base, Qt.alpha(control.palette.highlight, 0.035))
        border.width: 1
        border.color: Qt.alpha(control.palette.windowText, 0.09)
    }
}
