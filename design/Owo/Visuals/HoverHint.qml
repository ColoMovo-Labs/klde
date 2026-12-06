// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import Owo.Visuals

Item {
    id: root
    required property Item control
    property bool hovering: false
    property bool pressed: false
    property string text: ""
    property font font: Tokens.caption
    readonly property var palette: ({
            toolTipText: Tokens.textPrimary
        })
    property Item contentItem: Text {
        text: root.text
        textFormat: Text.PlainText
        font: root.font
        color: Tokens.textPrimary
    }
    property bool showing: false
    readonly property bool opened: visible
    parent: control ? control.Overlay.overlay : null
    visible: showing && hovering && !pressed && control && control.visible
    enabled: false
    z: 1000
    implicitWidth: Math.min(contentItem.implicitWidth + 24, parent ? parent.width - 16 : 320)
    implicitHeight: contentItem.implicitHeight + 16
    width: implicitWidth
    height: implicitHeight
    Accessible.ignored: true
    // A plain Item has no popup filter, mouse grab or separate input window.
    function place(): void {
        if (!parent)
            return;
        const point = control.mapToItem(parent, control.width / 2, 0);
        x = Math.max(8, Math.min(parent.width - width - 8, point.x - width / 2));
        const below = control.mapToItem(parent, 0, control.height).y + 8;
        y = point.y - height - 8 >= 8 ? point.y - height - 8 : below;
    }
    function schedule(): void {
        showing = false;
        delay.stop();
        expiry.stop();
        if (hovering && !pressed && text.length > 0)
            delay.start();
    }
    onHoveringChanged: schedule()
    onPressedChanged: schedule()
    onContentItemChanged: if (contentItem)
        contentItem.parent = ink
    Component.onCompleted: {
        contentItem.parent = ink;
        schedule();
    }
    Timer {
        id: delay
        interval: 700
        onTriggered: {
            root.place();
            root.showing = true;
            expiry.start();
        }
    }
    Timer {
        id: expiry
        interval: 4500
        onTriggered: root.showing = false
    }
    Rectangle {
        anchors.fill: parent
        radius: 8
        color: Tokens.surfaceContainerHigh
        border.width: 1
        border.color: Tokens.outline
    }
    Item {
        id: ink
        anchors.fill: parent
        anchors.margins: 8
        clip: true
    }
}
