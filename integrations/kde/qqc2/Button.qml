// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.Button {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding, 36)

    leftPadding: 18
    rightPadding: 18
    topPadding: 7
    bottomPadding: 7
    spacing: 8

    readonly property bool accentFilled: control.highlighted || control.checked

    contentItem: Text {
        text: control.text
        font: control.font
        color: !control.enabled
               ? Qt.alpha(control.palette.windowText, 0.38)
               : (control.accentFilled ? control.palette.highlightedText : control.palette.windowText)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 88
        implicitHeight: 36
        visible: !control.flat || control.hovered || control.down || control.checked
        radius: Math.min(height * 0.5, 14)
        scale: control.down ? 0.975 : 1.0
        color: {
            if (control.accentFilled) {
                if (!control.enabled)
                    return Qt.alpha(control.palette.highlight, 0.35);
                return control.down ? Qt.darker(control.palette.highlight, 1.12)
                                    : (control.hovered ? Qt.lighter(control.palette.highlight, 1.08)
                                                       : control.palette.highlight);
            }
            const baseCol = Qt.tint(control.palette.button,
                                    Qt.alpha(control.palette.highlight, control.hovered ? 0.13 : 0.06));
            return control.down ? Qt.tint(baseCol, Qt.alpha(control.palette.highlight, 0.18)) : baseCol;
        }
        border.width: control.activeFocus ? 1.6 : (control.accentFilled ? 0 : 1)
        border.color: control.activeFocus
                      ? control.palette.highlight
                      : Qt.alpha(control.palette.windowText, 0.11)

        Behavior on color { ColorAnimation { duration: 140 } }
        Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }
    }
}
