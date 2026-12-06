// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Vendor.Dux.Widgets as Dux

Dux.DButton {
    id: root
    readonly property bool themeReady: ControlTheme.ready
    property bool emphasized: false
    variant: emphasized ? "filled" : "tonal"
    // Keep Dux's renderer, hit testing, state layers, focus and morphing.
    // Only translate owoDE semantic roles at this boundary.
    backgroundColor: variant === "outlined" ? ControlTheme.roles.surface : variant === "text" ? "transparent" : danger ? (variant === "tonal" ? ControlTheme.roles.errorContainer : ControlTheme.roles.error) : variant === "tonal" ? ControlTheme.roles.secondaryContainer : ControlTheme.roles.primary
    textColor: danger ? (variant === "text" || variant === "outlined" ? ControlTheme.roles.error : variant === "tonal" ? ControlTheme.roles.onErrorContainer : ControlTheme.roles.onError) : variant === "outlined" ? ControlTheme.roles.onSurface : variant === "text" ? ControlTheme.roles.primary : variant === "tonal" ? ControlTheme.roles.onSecondaryContainer : ControlTheme.roles.onPrimary
    border.color: enabled ? ControlTheme.roles.outline : ControlTheme.roles.outlineVariant
    Accessible.focusable: enabled
}
