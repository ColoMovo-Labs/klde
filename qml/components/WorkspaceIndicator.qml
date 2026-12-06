// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import KLDE.Backends

Surface {
    id: root
    property bool compact: false
    property bool grouped: false
    property int maximumMarkers: 0
    signal moreRequested
    signal workspaceFocused(real itemX, real itemWidth)
    readonly property var workspaces: Shell.windowManager.workspaces
    readonly property int markerHeight: compact ? Tokens.ribbonHeight - Tokens.space8 : Tokens.controlHeight
    readonly property var occupiedMap: {
        const map = ({});
        for (const win of Shell.windowManager.windows) {
            if (win.minimized)
                continue;
            if (win.workspaceId)
                map[win.workspaceId] = true;
            if (win.workspaceIds) {
                for (const id of win.workspaceIds)
                    map[id] = true;
            }
        }
        return map;
    }
    readonly property var markers: {
        if (maximumMarkers <= 0 || workspaces.length <= maximumMarkers)
            return workspaces;
        const activeIndex = workspaces.findIndex(workspace => workspace.id === Shell.windowManager.activeWorkspace);
        const start = Math.max(0, Math.min(activeIndex - maximumMarkers + 1, workspaces.length - maximumMarkers));
        return workspaces.slice(start, start + maximumMarkers);
    }
    readonly property bool hasMoreMarkers: markers.length < workspaces.length
    decorationVisible: !grouped
    implicitWidth: workspaceRow.implicitWidth + (grouped ? Tokens.space8 : Tokens.space16)
    width: implicitWidth
    implicitHeight: compact ? Tokens.ribbonHeight : Tokens.controlHeight + Tokens.space16
    height: implicitHeight
    padding: Tokens.capsuleHorizontalPadding
    cornerRadius: Tokens.radiusPill

    function stepWorkspace(delta: int): void {
        if (root.workspaces.length <= 1)
            return;
        const idx = root.workspaces.findIndex(w => w.id === Shell.windowManager.activeWorkspace);
        const cur = idx < 0 ? 0 : idx;
        const next = Math.max(0, Math.min(root.workspaces.length - 1, cur + delta));
        if (next !== cur)
            Shell.windowManager.activateWorkspace(root.workspaces[next].id);
    }

    SmoothWheelHandler {
        handleHorizontal: true
        pixelsPerStep: 22
        onStepY: delta => root.stepWorkspace(delta > 0 ? -1 : 1)
        onStepX: delta => root.stepWorkspace(delta > 0 ? -1 : 1)
    }

    Row {
        id: workspaceRow
        anchors.centerIn: parent
        spacing: root.grouped ? Tokens.ribbonInnerGap : Tokens.space4
        Repeater {
            model: root.markers
            delegate: Button {
                id: workspaceButton
                required property var modelData
                required property int index
                objectName: "workspaceMarker-" + modelData.name
                readonly property bool connectedBefore: root.grouped && index > 0
                readonly property bool connectedAfter: root.grouped && (index < root.markers.length - 1 || root.hasMoreMarkers)
                readonly property bool layoutKnown: modelData.layoutKnown !== false
                readonly property string modeChar: layoutKnown ? (["F", "T", "M", "", "C"][Math.min(Math.max(modelData.layout || 0, 0), 4)] || "") : ""
                readonly property bool selected: modelData.id === Shell.windowManager.activeWorkspace
                readonly property var agentInfo: Shell.agentForWorkspace(modelData.id)
                readonly property bool agentActive: Boolean(agentInfo && agentInfo.active)
                readonly property bool occupied: Boolean(root.occupiedMap[modelData.id])
                readonly property bool compactDot: !selected && !agentActive && !occupied && Tokens.densityMode === 2
                readonly property string modeLabel: !layoutKnown ? I18n.t("shell.workspace.compositor") : modelData.layout === WindowManagerBackend.Floating ? I18n.t("shell.workspace.floating") : modelData.layout === WindowManagerBackend.ClassicTiling ? I18n.t("shell.workspace.tiled") : modelData.layout === WindowManagerBackend.Mixed ? I18n.t("shell.workspace.mixed") : I18n.t("shell.workspace.custom")
                readonly property color chipForeground: selected ? Tokens.textOnPrimary : agentActive ? (Tokens.darkMode ? "#f5e8ff" : "#5e367a") : Tokens.textPrimary
                width: Math.max(Tokens.controlHeight, markerMetrics.advanceWidth + Tokens.space12)
                height: root.markerHeight
                text: compactDot ? "•" : markerMetrics.text
                font: Tokens.label
                TextMetrics {
                    id: markerMetrics
                    text: workspaceButton.modelData.name + workspaceButton.modeChar
                    font.family: Tokens.label.family
                    font.pixelSize: Tokens.label.pixelSize
                    font.weight: Font.DemiBold
                }
                Accessible.name: I18n.t("shell.workspace.accessible").arg(modelData.name).arg(modeLabel).arg(selected ? I18n.t("common.selected") : "")
                HoverHint {
                    control: workspaceButton
                    hovering: workspaceButton.hovered
                    pressed: workspaceButton.down
                    text: workspaceButton.agentActive ? workspaceButton.modeLabel + " · " + I18n.t("yunshuang.workspace.agent-hint").arg(workspaceButton.agentInfo.name).arg(workspaceButton.modelData.name) : workspaceButton.modeLabel + " · " + I18n.t("yunshuang.workspace.shortcut-hint").arg(workspaceButton.modelData.name)
                }
                onClicked: Shell.windowManager.activateWorkspace(modelData.id)
                TapHandler {
                    acceptedButtons: Qt.MiddleButton
                    enabled: Shell.windowManager.capabilities.workspaceManagement === true && root.workspaces.length > 1
                    onTapped: Shell.windowManager.removeWorkspace(workspaceButton.modelData.id)
                }
                onActiveFocusChanged: {
                    if (activeFocus)
                        root.workspaceFocused(workspaceRow.x + x, width);
                }
                scale: root.grouped ? 1 : down ? Tokens.pressScale : hovered ? Tokens.hoverScale : 1
                Behavior on scale {
                    NumberAnimation {
                        duration: Tokens.springSpatialMicro.duration
                        easing.type: Easing.BezierSpline
                        easing.bezierCurve: Tokens.springSpatialMicro.curve
                    }
                }
                contentItem: Text {
                    text: workspaceButton.text
                    textFormat: Text.PlainText
                    font.family: workspaceButton.font.family
                    font.pixelSize: workspaceButton.compactDot ? Tokens.label.pixelSize + 2 : Tokens.label.pixelSize
                    font.weight: workspaceButton.selected || workspaceButton.agentActive ? Font.DemiBold : Tokens.label.weight
                    color: workspaceButton.chipForeground
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: Text.AlignHCenter
                }
                background: Rectangle {
                    property real joinRadius: workspaceButton.down ? Tokens.space2 : Tokens.ribbonJoinRadius
                    radius: workspaceButton.selected || workspaceButton.agentActive ? Tokens.radiusPill : Tokens.radiusM
                    topLeftRadius: workspaceButton.connectedBefore ? joinRadius : radius
                    bottomLeftRadius: topLeftRadius
                    topRightRadius: workspaceButton.connectedAfter ? joinRadius : radius
                    bottomRightRadius: topRightRadius
                    gradient: workspaceButton.agentActive && !workspaceButton.selected ? agentGradient : null
                    color: workspaceButton.selected ? Tokens.primary : workspaceButton.hovered ? Tokens.primaryContainer : "transparent"
                    border.width: workspaceButton.visualFocus || workspaceButton.agentActive ? Tokens.space2 : 0
                    border.color: workspaceButton.visualFocus ? Tokens.primary : Tokens.accentLilac
                    Gradient {
                        id: agentGradient
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0.0
                            color: Qt.tint(Tokens.surfaceElevated, Qt.rgba(Tokens.accentLilac.r, Tokens.accentLilac.g, Tokens.accentLilac.b, Tokens.darkMode ? 0.42 : 0.28))
                        }
                        GradientStop {
                            position: 1.0
                            color: Qt.tint(Tokens.surfaceElevated, Qt.rgba(Tokens.accentTeal.r, Tokens.accentTeal.g, Tokens.accentTeal.b, Tokens.darkMode ? 0.34 : 0.22))
                        }
                    }
                    Rectangle {
                        visible: workspaceButton.agentActive
                        width: Tokens.space6
                        height: Tokens.space6
                        radius: width / 2
                        color: Tokens.accentApricot
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.margins: Tokens.space2
                    }
                    Behavior on joinRadius {
                        NumberAnimation {
                            duration: Tokens.springSpatialMicro.duration
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: Tokens.springSpatialMicro.curve
                        }
                    }
                    Behavior on radius {
                        NumberAnimation {
                            duration: Tokens.springSpatialMicro.duration
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: Tokens.springSpatialMicro.curve
                        }
                    }
                    Behavior on color {
                        ColorAnimation {
                            duration: Tokens.springEffectsFast.duration
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: Tokens.springEffectsFast.curve
                        }
                    }
                }
            }
        }
        StatusCapsule {
            height: root.markerHeight
            visible: root.hasMoreMarkers
            connectedBefore: root.grouped && root.markers.length > 0
            connectedAfter: root.grouped && workspaceAddButton.visible
            objectName: "workspaceOverflow"
            grouped: true
            iconName: "list"
            valueText: "•"
            label: I18n.t("lab.module.workspaces")
            onClicked: root.moreRequested()
        }
        StatusCapsule {
            id: workspaceAddButton
            objectName: "workspaceAdd"
            height: root.markerHeight
            visible: Shell.windowManager.capabilities.workspaceManagement === true && root.workspaces.length < 20
            connectedBefore: root.grouped && (root.markers.length > 0 || root.hasMoreMarkers)
            grouped: true
            iconName: "add"
            valueText: ""
            label: I18n.t("settings.workspaces.add")
            onClicked: Shell.windowManager.createWorkspace("")
        }
    }
}
