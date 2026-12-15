// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.Switch {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding, 32)

    padding: 4
    spacing: 10

    indicator: Rectangle {
        implicitWidth: 46
        implicitHeight: 26
        x: control.text ? (control.mirrored ? control.width - width - control.rightPadding : control.leftPadding)
                        : control.leftPadding + (control.availableWidth - width) * 0.5
        y: control.topPadding + (control.availableHeight - height) * 0.5
        radius: height * 0.5
        color: control.checked
               ? (control.enabled ? control.palette.highlight : Qt.alpha(control.palette.highlight, 0.4))
               : Qt.tint(control.palette.button, Qt.alpha(control.palette.windowText, 0.08))
        border.width: control.checked ? 0 : 1.5
        border.color: control.activeFocus
                      ? control.palette.highlight
                      : Qt.alpha(control.palette.windowText, 0.28)

        Behavior on color { ColorAnimation { duration: 150 } }

        Rectangle {
            readonly property real thumbSize: control.down ? 20 : (control.checked ? 18 : 14)
            width: thumbSize
            height: thumbSize
            radius: height * 0.5
            y: (parent.height - height) * 0.5
            x: control.checked ? (parent.width - width - 4) : 5
            color: control.checked
                   ? control.palette.highlightedText
                   : Qt.alpha(control.palette.windowText, control.enabled ? 0.68 : 0.35)

            Behavior on x { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
            Behavior on width { NumberAnimation { duration: 120 } }
            Behavior on height { NumberAnimation { duration: 120 } }
        }
    }

    contentItem: Text {
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
        text: control.text
        font: control.font
        color: control.enabled ? control.palette.windowText : Qt.alpha(control.palette.windowText, 0.38)
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
