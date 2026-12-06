// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

// Cutefish-inspired task overview: presentation stays in the shell while
// activation and closing remain asynchronous WindowManagerBackend operations.
ShellPopup {
    id: root
    objectName: "windowOverview"
    modal: true
    dim: false
    focus: true
    padding: parent && parent.height < 700 ? Tokens.space16 : Tokens.space24
    readonly property int gridColumns: root.visibleWindows.length <= 1 ? 1 : (width >= 540 ? 2 : 1)
    readonly property int cardHeight: Math.round((root.visibleWindows.length <= 1 ? 116 : 132) * Tokens.densityScale)
    readonly property int visibleRowCount: Math.max(1, Math.ceil(visibleWindows.length / gridColumns))
    readonly property int naturalGridHeight: visibleWindows.length === 0 ? 132 : Math.min(cardHeight * 3, visibleRowCount * cardHeight)
    width: Math.min(root.visibleWindows.length <= 1 ? 620 : 820, parent ? parent.width - Tokens.space32 : 820)
    height: Math.min(parent ? Math.max(240, parent.height - Tokens.space32) : 600, contentLayout.implicitHeight + topPadding + bottomPadding)
    property int currentIndex: 0
    property string migrationId: ""
    property string migrationError: ""
    property var creationOffer: null
    signal manageWorkspacesRequested
    readonly property var supportedModes: [WindowManagerBackend.Floating, WindowManagerBackend.ClassicTiling]
    function stepWorkspace(delta: int): void {
        const list = Shell.windowManager.workspaces;
        if (list.length <= 1)
            return;
        const idx = list.findIndex(w => w.id === Shell.windowManager.activeWorkspace);
        const next = Math.max(0, Math.min(list.length - 1, (idx < 0 ? 0 : idx) + delta));
        if (next !== idx) {
            Shell.windowManager.activateWorkspace(list[next].id);
            root.currentIndex = 0;
        }
    }
    function cycleCurrentLayout(): void {
        const cur = root.activeWorkspaceInfo;
        if (!cur || !cur.id || Shell.windowManager.capabilities.workspaceLayouts !== true)
            return;
        const idx = root.supportedModes.indexOf(cur.layout);
        const next = root.supportedModes[(idx + 1) % root.supportedModes.length];
        Shell.windowManager.setWorkspaceLayout(cur.id, next);
    }
    readonly property var visibleWindows: {
        const windows = Shell.windowManager.windows;
        const active = Shell.windowManager.activeWorkspace;
        return windows.filter(window => window.onAllWorkspaces || window.workspaceId === active || (window.workspaceIds || []).indexOf(active) >= 0);
    }
    onOpened: {
        migrationError = "";
        currentIndex = Math.max(0, Math.min(currentIndex, visibleWindows.length - 1));
        overviewGrid.forceActiveFocus();
    }
    onClosed: {
        migrationId = "";
        creationOffer = null;
    }
    function layoutName(mode: int): string {
        return I18n.t(mode === WindowManagerBackend.Floating ? "shell.workspace.floating"
                    : mode === WindowManagerBackend.ClassicTiling ? "shell.workspace.tiled"
                    : mode === WindowManagerBackend.Mixed ? "shell.workspace.mixed" : "shell.workspace.custom");
    }
    readonly property var selectedWindow: visibleWindows[currentIndex] || ({})
    readonly property var activeWorkspaceInfo: Shell.windowManager.workspaces.find(space => space.id === Shell.windowManager.activeWorkspace) || ({})
    readonly property var selectedWorkspace: Shell.windowManager.workspaces.find(space => space.id === selectedWindow.workspaceId) || activeWorkspaceInfo
    function workspaceWindowCount(workspaceId: string): int {
        let count = 0;
        for (const win of Shell.windowManager.windows) {
            if (win.onAllWorkspaces || win.workspaceId === workspaceId || (win.workspaceIds || []).indexOf(workspaceId) >= 0)
                ++count;
        }
        return count;
    }
    Connections {
        target: Shell.windowManager
        function onWindowMigrated(window: var, workspace: var): void {
            if (root.migrationId === window.id)
                root.close();
        }
        function onRequestRejected(reason: string): void {
            if (root.migrationId.length > 0) {
                root.migrationId = "";
                root.migrationError = reason;
            }
        }
        function onMigrationNeedsWorkspace(windowId: string, sourceId: string, layout: int): void {
            if (root.opened && root.migrationId === windowId) {
                root.creationOffer = {
                    windowId,
                    sourceId,
                    layout,
                    app: Shell.desktopApplications.presentationForWindow(root.selectedWindow).name
                };
                Qt.callLater(() => {
                    if (root.creationOffer)
                        cancelCreation.forceActiveFocus();
                });
            }
        }
    }
    function activate(index: int): void {
        const window = visibleWindows[index];
        const accepted = window && Shell.windowManager.activateWindow(window.id);
        // The mock backend deliberately has no compositor to activate. Close
        // the preview after a valid mock selection while keeping live KWin
        // requests gated by the backend's acceptance result.
        if (accepted || (window && Shell.windowManager.capabilities.mock))
            root.close();
    }
    function closeWindow(index: int): void {
        const window = visibleWindows[index];
        if (window && window.closeable)
            Shell.windowManager.closeWindow(window.id);
    }
    contentItem: ColumnLayout {
        id: contentLayout
        spacing: Tokens.space16
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space12
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Tokens.space2
                Label {
                    Layout.fillWidth: true
                    text: I18n.t("lab.module.overview")
                    font: Tokens.title
                    color: Tokens.textPrimary
                    elide: Text.ElideRight
                    Accessible.role: Accessible.Heading
                }
                Label {
                    Layout.fillWidth: true
                    text: (root.activeWorkspaceInfo.name ? I18n.t("settings.workspaces.name").arg(root.activeWorkspaceInfo.displayName || root.activeWorkspaceInfo.name) + " · " + root.layoutName(root.activeWorkspaceInfo.layout || 0) : "") + (Shell.windowManager.capabilities.mock ? " · " + I18n.t("settings.about.preview") : "")
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    elide: Text.ElideRight
                }
            }
            ShellIconButton {
                id: layoutCycleButton
                objectName: "overviewCycleLayout"
                visible: Shell.windowManager.capabilities.workspaceLayouts === true
                iconName: "grid"
                text: root.layoutName(root.activeWorkspaceInfo.layout || 0)
                onClicked: root.cycleCurrentLayout()
            }
            ShellIconButton {
                id: manageWorkspacesButton
                objectName: "overviewManageWorkspaces"
                iconName: "settings"
                text: I18n.t("settings.page.workspaces")
                onClicked: {
                    root.close();
                    root.manageWorkspacesRequested();
                }
            }
            ShellIconButton {
                id: closeOverviewButton
                objectName: "closeWindowOverview"
                iconName: "close"
                text: I18n.t("lab.close")
                onClicked: root.close()
            }
        }
        Item {
            Layout.fillWidth: true
            implicitHeight: workspaceFlow.implicitHeight
            SmoothWheelHandler {
                handleHorizontal: true
                pixelsPerStep: 22
                onStepY: delta => root.stepWorkspace(delta > 0 ? -1 : 1)
                onStepX: delta => root.stepWorkspace(delta > 0 ? -1 : 1)
            }
            Flow {
                id: workspaceFlow
                width: parent.width
                spacing: Tokens.space6
                Repeater {
                    model: Shell.windowManager.workspaces
                    delegate: RowLayout {
                        id: wsChipRow
                        required property var modelData
                        readonly property bool isCurrent: modelData.id === Shell.windowManager.activeWorkspace
                        readonly property int count: root.workspaceWindowCount(modelData.id)
                        spacing: 2
                        OwoButton {
                            id: wsChip
                            objectName: "overviewWorkspace-" + wsChipRow.modelData.name
                            implicitHeight: Math.round(34 * Tokens.densityScale)
                            horizontalPadding: Tokens.space12
                            minimumWidth: 0
                            emphasized: wsChipRow.isCurrent
                            checkable: true
                            checked: wsChipRow.isCurrent
                            text: I18n.t("settings.workspaces.name").arg(wsChipRow.modelData.displayName || wsChipRow.modelData.name) + (wsChipRow.count > 0 ? " (" + wsChipRow.count + ")" : "")
                            Accessible.name: text
                            onClicked: {
                                Shell.windowManager.activateWorkspace(wsChipRow.modelData.id);
                                root.currentIndex = 0;
                            }
                        }
                        ShellIconButton {
                            objectName: "overviewRemoveWorkspace-" + wsChipRow.modelData.name
                            visible: Shell.windowManager.capabilities.workspaceManagement === true && Shell.windowManager.workspaces.length > 1
                            iconName: "close"
                            implicitWidth: 28
                            implicitHeight: Math.round(34 * Tokens.densityScale)
                            minimumWidth: 28
                            text: I18n.t("settings.workspaces.remove")
                            onClicked: Shell.windowManager.removeWorkspace(wsChipRow.modelData.id)
                        }
                    }
                }
                OwoButton {
                    objectName: "overviewAddWorkspace"
                    visible: Shell.windowManager.capabilities.workspaceManagement === true && Shell.windowManager.workspaces.length < 20
                    iconName: "add"
                    implicitHeight: Math.round(34 * Tokens.densityScale)
                    horizontalPadding: Tokens.space12
                    minimumWidth: 0
                    text: I18n.t("settings.workspaces.add")
                    onClicked: Shell.windowManager.createWorkspace("")
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.visibleWindows.length === 0
            text: I18n.t("shell.overview.empty")
            color: Tokens.textSecondary
            font: Tokens.body
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            Layout.preferredHeight: root.naturalGridHeight
        }
        GridView {
            id: overviewGrid
            objectName: "windowOverviewGrid"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: root.naturalGridHeight
            Layout.minimumHeight: root.visibleWindows.length > 0 ? Math.min(root.cardHeight, 120) : 0
            visible: root.visibleWindows.length > 0
            model: root.visibleWindows
            cellWidth: Math.max(220, Math.floor(width / root.gridColumns))
            cellHeight: root.cardHeight
            clip: true
            keyNavigationWraps: false
            currentIndex: root.currentIndex
            onCurrentIndexChanged: root.currentIndex = currentIndex
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Left || event.key === Qt.Key_Up) {
                    root.currentIndex = Math.max(0, root.currentIndex - 1);
                    event.accepted = true;
                } else if (event.key === Qt.Key_Right || event.key === Qt.Key_Down) {
                    root.currentIndex = Math.min(root.visibleWindows.length - 1, root.currentIndex + 1);
                    event.accepted = true;
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    root.activate(root.currentIndex);
                    event.accepted = true;
                } else if (event.key === Qt.Key_Delete) {
                    root.closeWindow(root.currentIndex);
                    event.accepted = true;
                } else if (event.key === Qt.Key_BracketLeft || event.key === Qt.Key_PageUp) {
                    root.stepWorkspace(-1);
                    event.accepted = true;
                } else if (event.key === Qt.Key_BracketRight || event.key === Qt.Key_PageDown) {
                    root.stepWorkspace(1);
                    event.accepted = true;
                }
            }
            delegate: Button {
                id: card
                required property var modelData
                required property int index
                readonly property var appInfo: Shell.desktopApplications.presentationForWindow(modelData)
                readonly property string primaryTitle: modelData.title || appInfo.name || modelData.applicationId || I18n.t("backend.window-manager.application")
                readonly property string subtitleText: {
                    if (modelData.minimized)
                        return I18n.t("shell.overview.minimized");
                    if (appInfo.name && appInfo.name.toLowerCase() !== primaryTitle.toLowerCase())
                        return appInfo.name;
                    if (modelData.applicationId && modelData.applicationId.toLowerCase() !== primaryTitle.toLowerCase())
                        return modelData.applicationId;
                    const ws = Shell.windowManager.workspaces.find(space => space.id === modelData.workspaceId);
                    return ws ? I18n.t("settings.workspaces.name").arg(ws.displayName || ws.name) : I18n.t("backend.window-manager.application");
                }
                objectName: "windowChoice-" + modelData.id
                width: overviewGrid.cellWidth - Tokens.space12
                height: overviewGrid.cellHeight - Tokens.space12
                padding: Tokens.space12
                property bool selected: index === root.currentIndex
                Accessible.name: primaryTitle + (modelData.minimized ? " · " + I18n.t("shell.overview.minimized") : "") + (selected ? " · " + I18n.t("common.selected") : "")
                hoverEnabled: true
                onClicked: root.activate(index)
                onPressAndHold: root.closeWindow(index)
                TapHandler {
                    acceptedButtons: Qt.MiddleButton
                    onTapped: root.closeWindow(card.index)
                }
                contentItem: ColumnLayout {
                    spacing: Tokens.space8
                    Item {
                        Layout.fillHeight: true
                        visible: !cardFooter.visible
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Tokens.space12
                        Rectangle {
                            Layout.preferredWidth: 44
                            Layout.preferredHeight: 44
                            radius: Tokens.radiusL
                            color: card.selected ? Qt.alpha(Tokens.primary, 0.14) : Tokens.surfaceContainerHigh
                            Icon {
                                anchors.centerIn: parent
                                name: card.appInfo.icon || "overview"
                                width: Tokens.iconL - Tokens.space8
                                height: width
                                lightInk: Tokens.darkMode
                                Accessible.ignored: true
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space2
                            Label {
                                Layout.fillWidth: true
                                text: card.primaryTitle
                                color: Tokens.textPrimary
                                font: Tokens.title
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: card.subtitleText
                                color: Tokens.textSecondary
                                font: Tokens.caption
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                            }
                        }
                        ShellIconButton {
                            id: cardCloseButton
                            objectName: "windowClose-" + card.modelData.id
                            visible: card.modelData.closeable === true
                            iconName: "close"
                            implicitWidth: 32
                            implicitHeight: 32
                            minimumWidth: 32
                            text: I18n.t("shell.dock.close-window").arg(card.primaryTitle)
                            opacity: card.hovered || card.selected || hovered ? 1.0 : 0.72
                            onClicked: root.closeWindow(card.index)
                        }
                    }
                    Item {
                        Layout.fillHeight: true
                    }
                    RowLayout {
                        id: cardFooter
                        visible: card.modelData.active === true || card.modelData.minimized === true || card.modelData.closeable === true
                        Layout.fillWidth: true
                        spacing: Tokens.space8
                        Rectangle {
                            visible: card.modelData.active === true || card.modelData.minimized === true
                            radius: Tokens.radiusPill
                            color: card.modelData.active ? Tokens.primary : Tokens.surfaceContainerHigh
                            implicitWidth: stateLabel.implicitWidth + Tokens.space16
                            implicitHeight: stateLabel.implicitHeight + Tokens.space4
                            Label {
                                id: stateLabel
                                anchors.centerIn: parent
                                text: card.modelData.minimized ? I18n.t("shell.overview.minimized") : I18n.t("common.selected")
                                font: Tokens.caption
                                color: card.modelData.active ? Tokens.textOnPrimary : Tokens.textSecondary
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Label {
                            visible: card.modelData.closeable === true
                            text: I18n.t("shell.overview.close-hint")
                            color: Tokens.textSecondary
                            font: Tokens.caption
                        }
                    }
                }
                background: Rectangle {
                    radius: Tokens.radiusXL
                    color: card.selected ? Tokens.primaryContainer : card.hovered ? Tokens.surfaceElevated : Tokens.surfaceContainer
                    border.width: card.visualFocus || card.selected ? Tokens.space2 : Tokens.space1
                    border.color: card.selected || card.visualFocus ? Tokens.primary : Qt.rgba(Tokens.outline.r, Tokens.outline.g, Tokens.outline.b, Tokens.outlineOpacity)
                }
            }
        }
        Flow {
            visible: !!root.selectedWindow.id && Shell.windowManager.workspaces.length > 1 && !root.creationOffer
            Layout.fillWidth: true
            spacing: Tokens.space6
            Label {
                height: Math.round(32 * Tokens.densityScale)
                verticalAlignment: Text.AlignVCenter
                text: I18n.t("shell.overview.move-to-workspace")
                font: Tokens.label
                color: Tokens.textSecondary
                rightPadding: Tokens.space4
            }
            Repeater {
                objectName: "overviewMoveTargets"
                model: Shell.windowManager.workspaces
                delegate: OwoButton {
                    required property var modelData
                    objectName: "overviewMoveTo-" + modelData.name
                    implicitHeight: Math.round(32 * Tokens.densityScale)
                    horizontalPadding: Tokens.space10
                    minimumWidth: 34
                    enabled: root.selectedWindow.workspaceId !== modelData.id
                    text: modelData.displayName || modelData.name
                    onClicked: Shell.windowManager.moveWindow(root.selectedWindow.id, modelData.id)
                }
            }
        }
        RowLayout {
            visible: Shell.windowManager.capabilities.layoutMigration === true && root.selectedWindow.canMigrate === true && !root.creationOffer
            Layout.fillWidth: true
            spacing: Tokens.space8
            Label {
                Layout.fillWidth: true
                text: I18n.t("shell.overview.move-to-layout")
                font: Tokens.label
                color: Tokens.textSecondary
                wrapMode: Text.WordWrap
            }
            Repeater {
                model: [
                    {mode: WindowManagerBackend.Floating, key: "shell.workspace.floating", label: "F"},
                    {mode: WindowManagerBackend.ClassicTiling, key: "shell.workspace.tiled", label: "T"}
                ]
                delegate: OwoButton {
                    required property var modelData
                    objectName: "windowMigration-" + modelData.label
                    text: I18n.t(modelData.key)
                    minimumWidth: 56
                    horizontalPadding: Tokens.space12
                    Accessible.name: I18n.t("shell.overview.move-to-layout") + ": " + I18n.t(modelData.key)
                    enabled: root.selectedWorkspace.layout !== modelData.mode && root.migrationId.length === 0
                    onClicked: {
                        root.migrationError = "";
                        root.migrationId = root.selectedWindow.id;
                        if (!Shell.windowManager.migrateWindowToLayout(root.migrationId, modelData.mode))
                            root.migrationId = "";
                    }
                }
            }
        }
        RowLayout {
            visible: !!root.creationOffer
            Layout.fillWidth: true
            spacing: Tokens.space8
            Label {
                Layout.fillWidth: true
                text: root.creationOffer ? I18n.t("shell.overview.migration-offer").arg(root.layoutName(root.creationOffer.layout)).arg(root.creationOffer.app) : ""
                textFormat: Text.PlainText
                font: Tokens.label
                color: Tokens.textPrimary
                wrapMode: Text.WordWrap
            }
            OwoButton {
                id: cancelCreation
                objectName: "cancelWorkspaceMigration"
                text: I18n.t("shell.overview.cancel-create")
                onClicked: {
                    root.creationOffer = null;
                    overviewGrid.forceActiveFocus();
                }
            }
            OwoButton {
                objectName: "createWorkspaceAndMigrate"
                text: I18n.t("shell.overview.create-and-move")
                emphasized: true
                onClicked: {
                    const offer = root.creationOffer;
                    if (!offer)
                        return;
                    root.creationOffer = null;
                    root.migrationId = offer.windowId;
                    if (!Shell.windowManager.createWorkspaceAndMigrate(offer.windowId, offer.sourceId, offer.layout))
                        root.migrationId = "";
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.migrationError.length > 0
            text: I18n.s(root.migrationError)
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            color: Tokens.textSecondary
            Accessible.role: Accessible.AlertMessage
        }
    }
}
