// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

AppWindow {
    id: root
    width: 900
    height: 650
    minimumWidth: 480
    minimumHeight: 360
    visible: true
    chinese: Utilities.chinese
    floating: Utilities.floating
    reducedMotion: Utilities.reducedMotion
    windowColors: MonetPalette.withAccent(Utilities.palette.primary ? Utilities.palette
            : MonetPalette.paletteFor(Utilities.wallpaper, Utilities.dark), Utilities.accentChoice, Utilities.dark)
    palette.window: windowColors.background
    palette.windowText: windowColors.textPrimary
    palette.base: windowColors.surface
    palette.text: windowColors.textPrimary
    palette.placeholderText: windowColors.textSecondary
    palette.button: windowColors.surfaceContainer
    palette.buttonText: windowColors.textPrimary
    palette.highlight: windowColors.primary
    palette.highlightedText: windowColors.onPrimary
    font.pixelSize: 14
}
