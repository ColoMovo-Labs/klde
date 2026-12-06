// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls

// The SNI host confirms checked state. A click requests an action without
// optimistically toggling the item's backend-owned state.
OwoMenuItem {
    id: control
    required property var entry
    signal activated(int entryId, bool submenu)
    objectName: "trayMenuEntry-" + entry.id
    text: entry.label
    enabled: entry.enabled && !entry.separator
    checkable: entry.checkable && !entry.separator
    checked: entry.checked
    // Keep Qt's real indicator/accessibility state while restoring the
    // backend binding synchronously after an interactive toggle request.
    onToggled: checked = Qt.binding(() => entry.checked)
    highlighted: enabled && (hovered || activeFocus)
    implicitHeight: entry.separator ? Tokens.space8 : Math.ceil(Math.max(48 * Tokens.densityScale, font.pixelSize + 24))
    Accessible.checkable: entry.checkable
    Accessible.checked: entry.checked
    Accessible.ignored: entry.separator
    contentItem: Text {
        objectName: "trayMenuEntryText"
        text: control.entry.separator ? "" : control.text + (control.entry.submenu ? "  ›" : "")
        textFormat: Text.PlainText
        font: control.font
        color: control.enabled ? Tokens.textPrimary : Tokens.textDisabled
        verticalAlignment: Text.AlignVCenter
        leftPadding: !control.mirrored && control.checkable ? Tokens.space24 : 0
        rightPadding: control.mirrored && control.checkable ? Tokens.space24 : 0
        elide: Text.ElideRight
        Accessible.ignored: true
    }
    Rectangle {
        visible: control.entry.separator
        anchors.verticalCenter: parent.verticalCenter
        x: control.leftPadding
        width: Math.max(0, control.width - control.leftPadding - control.rightPadding)
        height: 1
        color: Tokens.outline
        opacity: Tokens.outlineOpacity
        Accessible.ignored: true
    }
    onClicked: activated(entry.id, entry.submenu)
    Keys.onRightPressed: event => {
        if (enabled && entry.submenu) {
            activated(entry.id, true);
            event.accepted = true;
        } else {
            event.accepted = false;
        }
    }
}
