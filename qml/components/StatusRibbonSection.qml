// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import KLDE.Backends

Row {
    id: root
    // A single horizontal lane. Fit actual group widths before positioning them.
    required property int section
    property int degradation: 0
    property Item backdropSource: null
    property RibbonWallpaperBackdrop wallpaperCache: null
    signal action(string moduleId, StatusModule anchor)
    property int layoutRevision: 0
    property real availableWidth: width
    // Keep a single status overview trigger on the right lane so overflow never
    // duplicates between the workspace side and the system side.
    property bool externalOverflow: false
    readonly property bool canShowOverflow: root.section === 2
    readonly property var fit: {
        const revision = layoutRevision;
        const candidates = [];
        for (let i = 0; i < groups.count; ++i) {
            const cell = groups.itemAt(i);
            if (!cell)
                continue;
            if (cell.entries.length > 0)
                candidates.push(cell);
        }
        const total = candidates.reduce((sum, cell) => sum + cell.width, 0) + Math.max(0, candidates.length - 1) * spacing;
        if (total <= availableWidth && !externalOverflow)
            return {
                ids: candidates.map(cell => cell.modelData),
                overflow: false,
                hiddenGroups: false,
                width: total
            };
        // Choose the most useful groups first. The Row still renders them in
        // canonical order; only the right lane exposes the trailing dashboard button.
        const priority = ["workspaces", "notifications", "tray", "power", "context", "connectivity", "input", "telemetry"];
        candidates.sort((a, b) => priority.indexOf(a.modelData) - priority.indexOf(b.modelData));
        const ids = [];
        const showOverflow = root.canShowOverflow && overflowCell.width <= availableWidth;
        let used = showOverflow ? overflowCell.width : 0;
        for (const cell of candidates) {
            const gap = ids.length > 0 || showOverflow ? spacing : 0;
            if (used + gap + cell.width <= availableWidth) {
                ids.push(cell.modelData);
                used += gap + cell.width;
            }
        }
        return {
            ids: ids,
            overflow: showOverflow,
            hiddenGroups: ids.length < candidates.length,
            width: used
        };
    }
    readonly property real naturalWidth: fit.width
    spacing: Tokens.ribbonGroupGap + Math.max(0, Shell.ribbon.spacing - Tokens.space6)
    // Row moves the delegate wrapper, not its nested Surface. Refresh only
    // after layout or section movement so cached wallpaper samples stay aligned.
    function refreshBackdrops(): void {
        overflowCell.mappingRevision += 1;
        for (let i = 0; i < groups.count; ++i) {
            const item = groups.itemAt(i);
            if (item && item.visible)
                item.refreshBackdrop();
        }
    }
    onPositioningComplete: Qt.callLater(refreshBackdrops)
    onXChanged: Qt.callLater(refreshBackdrops)
    onYChanged: Qt.callLater(refreshBackdrops)
    Repeater {
        id: groups
        model: {
            const result = [];
            for (const module of Shell.ribbon.modules) {
                const group = module.group;
                if (module.id !== "time" && module.section === root.section && result.indexOf(group) < 0)
                    result.push(group);
            }
            return result;
        }
        onItemAdded: root.layoutRevision += 1
        onItemRemoved: root.layoutRevision += 1
        delegate: Item {
            id: groupCell
            required property string modelData
            width: group.width
            height: Tokens.ribbonBandHeight
            readonly property var entries: group.entries
            visible: root.fit.ids.indexOf(modelData) >= 0
            function refreshBackdrop(): void {
                group.refreshCapture();
                group.mappingRevision += 1;
            }
            RibbonGroup {
                id: group
                section: root.section
                degradation: root.degradation
                maximumWorkspaceMarkers: root.availableWidth < 200 ? 1 : root.availableWidth < 270 ? 2 : root.availableWidth < 340 ? 3 : 5
                groupId: groupCell.modelData
                backdropSource: root.wallpaperCache !== null ? null : root.backdropSource
                wallpaperCache: root.wallpaperCache
                y: (parent.height - height) / 2
                onAction: (moduleId, anchor) => root.action(moduleId, anchor)
            }
        }
    }
    Surface {
        id: overflowCell
        objectName: "ribbonOverflowSurface-" + root.section
        readonly property bool nativeInputSurface: true
        property int mappingRevision: 0
        visible: root.canShowOverflow && root.fit.overflow
        width: Math.max(Tokens.ribbonHeight, overflowCapsule.implicitWidth) + Tokens.ribbonGroupPadding * 2
        height: Tokens.ribbonBandHeight
        padding: 0
        cornerRadius: height / 2
        material: "mica"
        decorationVisible: !root.wallpaperCache || !root.wallpaperCache.ready
        Loader {
            anchors.fill: parent
            active: root.wallpaperCache !== null && root.wallpaperCache.ready
            sourceComponent: CachedRibbonGlass {
                textureItem: root.wallpaperCache.texture
                cornerRadius: overflowCell.cornerRadius
                mappingRevision: overflowCell.mappingRevision
                onFailed: root.wallpaperCache.rejectShader()
            }
        }
        StatusCapsule {
            id: overflowCapsule
            anchors.centerIn: parent
            objectName: "ribbonOverflow-" + root.section
            grouped: true
            iconName: "list"
            label: I18n.t("lab.dashboard.title")
            onClicked: root.action("ribbon-overflow", null)
        }
    }
}
