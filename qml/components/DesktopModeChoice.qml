// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

OwoSelect {
    id: root
    objectName: "desktopModeChoice"
    model: [I18n.t("temporal.mode.default"), I18n.t("temporal.mode.clock"), I18n.t("wallpaper.depth.title"), I18n.t("temporal.mode.focus")]
    currentIndex: selectedMode()
    function selectedMode(): int {
        const appearance = Shell.state.snapshot.appearance;
        if (!appearance.ambient)
            return 0;
        if (appearance.focus)
            return 3;
        return Shell.wallpaperEffects.state.mode === "depth" ? 2 : 1;
    }
    Accessible.name: I18n.t("temporal.desktop-mode")
    onActivated: index => {
        Shell.state.requestValue("appearance.focus", index === 3);
        Shell.state.requestValue("appearance.ambient", index !== 0);
        if (index === 2 || Shell.wallpaperEffects.state.mode === "depth")
            Shell.state.requestValue("wallpaperEffects.mode", index === 2 ? "depth" : "normal");
        root.currentIndex = Qt.binding(() => root.selectedMode());
    }
}
