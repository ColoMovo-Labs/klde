// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick
import Owo.Visuals
import KLDE.Backends

QtObject {
    readonly property string choice: Shell.state.snapshot.appearance.wallpaper
    readonly property var effects: Shell.wallpaperEffects.state
    readonly property var themePack: Shell.wallpaperTheme.packInfo(choice, Shell.wallpaperTheme.packRevision)
    readonly property url packForeground: themePack ? (Tokens.darkMode ? (themePack.foregroundNightUrl || themePack.foregroundDayUrl || "") : (themePack.foregroundDayUrl || "")) : ""
    readonly property url original: effects.customBackground || selectedWallpaper
    readonly property string customForeground: {
        const generatedFor = effects.generatedFor;
        const followsWallpaper = generatedFor.startsWith("qrc:") || generatedFor.startsWith("file:");
        return followsWallpaper && generatedFor !== original.toString()
            ? "" : effects.customForeground;
    }
    readonly property url selectedWallpaper: {
        if (themePack && themePack.dayUrl)
            return Tokens.darkMode && themePack.nightUrl ? themePack.nightUrl : themePack.dayUrl;
        if (choice === "custom" && Shell.settings.values["appearance.wallpaperFile"])
            return Shell.settings.values["appearance.wallpaperFile"];
        return "qrc:/assets/wallpapers/" + (choice === "snow" || choice === "custom" ? (Tokens.darkMode ? "first-night" : "first-light") : choice + (Tokens.darkMode ? "-night" : "")) + ".svg";
    }
    readonly property url overlay: !effects.customBackground && !(themePack && themePack.dayUrl) && effects.effectiveMode === "soft-blur" && effects.softAsset.length > 0 ? (Tokens.darkMode ? effects.softAsset.replace(".svg", "-night.svg") : effects.softAsset) : ""
    readonly property real overlayOpacity: !effects.customBackground && !(themePack && themePack.dayUrl) && effects.effectiveMode === "soft-blur" ? effects.blurStrength / 3 : 0
}
