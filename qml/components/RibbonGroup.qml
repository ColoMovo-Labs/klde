// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import KLDE.Backends

Surface {
    id: root
    readonly property bool nativeInputSurface: true
    property int section: -1
    property int degradation: 0
    property int maximumWorkspaceMarkers: 5
    property RibbonWallpaperBackdrop wallpaperCache: null
    property int mappingRevision: 0
    // Ordinary capsules share one frozen wallpaper strip for this output.
    readonly property bool cacheRequested: wallpaperCache !== null
    readonly property bool cachedGlassActive: cacheRequested && wallpaperCache.ready && !nativeBlurActive
    decorationVisible: !cachedGlassActive
    Loader {
        anchors.fill: parent
        active: root.cachedGlassActive
        sourceComponent: CachedRibbonGlass {
            textureItem: root.wallpaperCache.texture
            cornerRadius: root.cornerRadius
            mappingRevision: root.mappingRevision
            onFailed: root.wallpaperCache.rejectShader()
        }
    }
    required property string groupId
    signal action(string moduleId, StatusModule anchor)
    // The ink weight of icon/text combinations is not symmetrical even when
    // their layout bounds are.  These tiny optical corrections keep the
    // visible group centered without changing its measured width.
    readonly property real opticalCenterOffset: groupId === "context" ? -Tokens.space2 : 0
    readonly property var entries: Shell.ribbon.modules.filter(module => {
        if (!module.enabled || module.group !== root.groupId)
            return false;
        if (root.section >= 0 && module.section !== root.section)
            return false;
        if (root.groupId === "connectivity" && root.degradation > 0) {
            // All hidden quick controls remain in the Quick Settings panel.
            // Keep the standalone tray capsule outside connectivity.
            const shortcuts = root.degradation === 1 ? ["network", "bluetooth", "audio"] : ["network"];
            if (!shortcuts.includes(module.id))
                return false;
        }
        switch (module.id) {
        case "tray":
            return Shell.tray.items.length > 0;
        case "temperature":
            return Shell.state.snapshot.capabilities.sensors;
        case "battery":
            return Shell.state.snapshot.capabilities.battery;
        default:
            return true;
        }
    })
    width: (groupId === "telemetry" ? telemetry.implicitWidth : row.implicitWidth) + Tokens.ribbonGroupPadding * 2 + (Shell.ribbon.editing ? editControls.implicitWidth + Tokens.space6 : 0)
    // All top-ribbon groups share one optical band.  The telemetry grid is
    // centered inside it instead of producing a two-pixel-short capsule.
    height: Tokens.ribbonBandHeight
    objectName: "ribbonGroup-" + groupId
    cornerRadius: height / 2
    padding: 0
    material: "mica"
    opacity: cacheRequested || Shell.blur.quality === BlurBackend.Off || !Tokens.transparencyEnabled ? 1 : Tokens.surfaceOpacityHigh
    SmoothWheelHandler {
        enabled: root.groupId === "connectivity"
        handleHorizontal: true
        onStepY: delta => {
            Shell.system.volume = Math.max(0, Math.min(100, Shell.system.volume + delta));
        }
        onStepX: delta => {
            if (Shell.state.snapshot.capabilities.brightness)
                Shell.system.brightness = Math.max(0, Math.min(100, Shell.system.brightness + delta));
        }
    }
    DragHandler {
        id: connectivityBrightnessDrag
        enabled: root.groupId === "connectivity" && Shell.state.snapshot.capabilities.brightness
        target: null
        yAxis.enabled: false
        property int startBrightness: 0
        onActiveChanged: {
            if (active)
                startBrightness = Shell.system.brightness;
        }
        onTranslationChanged: {
            if (active) {
                const delta = Math.round(translation.x / 2.5);
                Shell.system.brightness = Math.max(0, Math.min(100, startBrightness + delta));
            }
        }
    }
    Grid {
        id: telemetry
        objectName: "ribbonGroupTelemetry"
        visible: root.groupId === "telemetry"
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: root.opticalCenterOffset - (Shell.ribbon.editing ? (editControls.implicitWidth + Tokens.space4) / 2 : 0)
        columns: 2
        spacing: Tokens.space2
        Repeater {
            model: root.groupId === "telemetry" ? root.entries : []
            delegate: TelemetryCell {
                required property var modelData
                condensed: root.degradation > 0
                moduleId: modelData.id
                onClicked: root.action(moduleId, null)
            }
        }
    }
    Row {
        id: row
        objectName: "ribbonGroupModules"
        visible: root.groupId !== "telemetry"
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: root.opticalCenterOffset - (Shell.ribbon.editing ? (editControls.implicitWidth + Tokens.space4) / 2 : 0)
        spacing: Tokens.ribbonInnerGap
        onPositioningComplete: root.mappingRevision += 1
        Repeater {
            model: root.groupId === "telemetry" ? [] : root.entries
            delegate: Loader {
                id: cell
                required property int index
                required property var modelData
                width: item ? (item as Item).implicitWidth : 0
                height: Tokens.ribbonHeight
                sourceComponent: modelData.id === "workspaces" ? workspaceComponent : moduleComponent
                Component {
                    id: workspaceComponent
                    WorkspaceIndicator {
                        compact: true
                        grouped: true
                        maximumMarkers: root.maximumWorkspaceMarkers
                        onMoreRequested: root.action("ribbon-overflow", null)
                    }
                }
                Component {
                    id: moduleComponent
                    StatusModule {
                        id: statusModule
                        module: cell.modelData
                        condensed: root.degradation > 0
                        grouped: true
                        connectedBefore: cell.index > 0
                        connectedAfter: cell.index < root.entries.length - 1
                        ribbonAnchorX: {
                            // Use the same layout revision as the backdrop when
                            // a containing Row or the Ribbon's right edge moves.
                            const revision = root.mappingRevision;
                            return mapToItem(null, width / 2, height / 2).x;
                        }
                        onInvoked: moduleId => root.action(moduleId, statusModule)
                    }
                }
            }
        }
    }
    Rectangle {
        visible: Shell.ribbon.editing
        anchors.fill: parent
        radius: root.cornerRadius
        color: "transparent"
        border.width: Tokens.space2
        border.color: Tokens.primary
        z: 2
    }
    Row {
        id: editControls
        visible: Shell.ribbon.editing
        anchors.right: parent.right
        anchors.rightMargin: Tokens.space6
        anchors.verticalCenter: parent.verticalCenter
        spacing: Tokens.space2
        z: 3
        IconButton {
            width: 20
            height: 20
            iconName: "previous"
            text: I18n.t("lab.ribbon.earlier")
            onClicked: Shell.ribbon.moveGroup(root.groupId, -1)
        }
        IconButton {
            width: 20
            height: 20
            iconName: "next"
            text: I18n.t("lab.ribbon.later")
            onClicked: Shell.ribbon.moveGroup(root.groupId, 1)
        }
    }
}
