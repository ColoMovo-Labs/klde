// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import KLDE.Backends

Surface {
    id: root
    readonly property bool nativeInputSurface: true
    signal launcherRequested
    signal settingsRequested
    signal appWindowsRequested(string appId)
    implicitWidth: form.row.implicitWidth + Tokens.space32
    width: Math.min(implicitWidth, parent ? parent.width - Tokens.space32 : Tokens.previewWidth)
    height: Tokens.dockHeight
    padding: 0
    cornerRadius: Tokens.radiusXL
    material: "glass"
    function focusLauncher(): void {
        form.launcherButton.forceActiveFocus();
    }
    function activateApp(appId: string, index: int): void {
        if (appId === "settings")
            settingsRequested();
        else if (Shell.windowsForApplication(appId).length > 1)
            appWindowsRequested(appId);
        else
            Shell.launch(appId);
    }
    DockForm {
        id: form
        anchors.fill: parent
        decorationVisible: false
        applications: Shell.dockApplications
        launcherLogoSource: Shell.settings.values["dock.logoSource"] || ""
        actionTarget: root
    }
    WheelHandler {
        target: null
        onWheel: event => {
            const viewport = form.viewport;
            const limit = viewport.contentWidth - viewport.width;
            if (limit > 0) {
                const distance = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y / 120 * Tokens.dockItem;
                viewport.contentX = Math.max(0, Math.min(limit, viewport.contentX - distance));
                event.accepted = true;
            }
        }
    }
    Connections {
        target: form.launcherButton
        function onClicked(): void {
            root.launcherRequested();
        }
    }
}
