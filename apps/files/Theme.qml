// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

QtObject {
    readonly property var colors: MonetPalette.withAccent(Files.palette.primary ? Files.palette : MonetPalette.paletteFor(Files.wallpaper, Files.dark), Files.accentChoice, Files.dark)
}
