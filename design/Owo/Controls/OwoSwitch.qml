// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Vendor.Dux.Widgets as Dux

Dux.DToggle {
    id: root
    readonly property bool themeReady: ControlTheme.ready
    implicitWidth: showText ? Math.max(trackWidth + 220, trackWidth) : trackWidth
    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.description: description
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.focusable: enabled
    Accessible.focused: activeFocus
    Accessible.onToggleAction: handleClick()
    Accessible.onPressAction: handleClick()
}
