// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "launcher"
    modal: true
    dim: false
    transformOrigin: Item.Bottom
    property bool gridMode: true
    property int currentIndex: -1
    readonly property var applicationNames: ({
            files: I18n.s("Files"),
            web: I18n.s("Browser"),
            terminal: I18n.s("Terminal"),
            notes: I18n.s("Notes"),
            music: I18n.s("Music"),
            settings: I18n.s("Settings")
        })
    readonly property var applicationDescriptions: ({
            files: I18n.s("Your everyday places"),
            web: I18n.s("A little window to the world"),
            terminal: I18n.s("Make something happen"),
            notes: I18n.s("Keep a thought close"),
            music: I18n.s("Find your rhythm"),
            settings: I18n.s("Make this space yours")
        })
    width: Math.min(Math.max(Tokens.launcherWidth, integratedDock.implicitWidth + padding * 2), parent ? parent.width - Tokens.space32 : Tokens.launcherWidth)
    readonly property int gridColumns: form.gridColumns
    readonly property real resultsHeight: gridMode ? Math.max(1, Math.min(3, Math.ceil(Shell.search.count / gridColumns))) * Tokens.launcherGridCellHeight * Tokens.textScale : Math.max(1, Math.min(6, Shell.search.count)) * (Tokens.launcherRow * Tokens.textScale + Tokens.space4)
    height: Math.min(Math.min(resultsHeight, Tokens.launcherHeight) + Tokens.controlHeight + Tokens.dockHeight + padding * 2 + Tokens.space32 + Tokens.space1, parent ? parent.height - Tokens.space32 : Tokens.previewHeight)
    Behavior on height {
        NumberAnimation {
            duration: Tokens.springSpatial.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springSpatial.curve
        }
    }
    onOpened: {
        if (!Shell.applications.preview)
            Shell.desktopApplications.refresh();
        Shell.search.query = "";
        resetSelection();
        form.searchField.forceActiveFocus();
    }
    function resetSelection(): void {
        currentIndex = Shell.search.count > 0 ? 0 : -1;
    }
    function activateApp(appId: string, index: int): void {
        if (appId === "settings") {
            close();
            settingsRequested();
        } else if (Shell.launch(appId)) {
            close();
        }
    }
    signal settingsRequested
    property string menuApplication: ""
    property bool menuPinned: false
    function requestApplicationMenu(appId: string): void {
        if (appId.length === 0 || Shell.applications.preview)
            return;
        menuApplication = appId;
        menuPinned = Shell.applications.isPinned(appId);
        applicationMenu.popup();
    }
    OwoMenu {
        id: applicationMenu
        objectName: "applicationContextMenu"
        OwoMenuItem {
            text: root.menuPinned ? I18n.t("shell.launcher.unpin") : I18n.t("shell.launcher.pin")
            enabled: Shell.applications.canPin(root.menuApplication)
            onTriggered: Shell.applications.setPinned(root.menuApplication, !root.menuPinned)
        }
    }
    function revealSelection(): void {
        if (currentIndex < 0)
            return;
        if (gridMode)
            form.gridView.positionViewAtIndex(currentIndex, GridView.Contain);
        else
            form.listView.positionViewAtIndex(currentIndex, ListView.Contain);
    }
    function navigateResults(event: var): void {
        if (currentIndex < 0 || form.searchField.inputMethodComposing
            || (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier | Qt.ShiftModifier)))
            return;

        const columns = gridMode ? gridColumns : 1;
        const column = currentIndex % columns;
        const rowStart = currentIndex - column;
        const count = Shell.search.count;
        let next = currentIndex;
        switch (event.key) {
        case Qt.Key_Up:
            if (rowStart > 0)
                next -= columns;
            break;
        case Qt.Key_Down:
            if (rowStart + columns < count)
                next = Math.min(currentIndex + columns, count - 1);
            break;
        case Qt.Key_Left:
        case Qt.Key_Right: {
            const forward = (event.key === Qt.Key_Right) === (form.gridView.effectiveLayoutDirection === Qt.LeftToRight);
            if (!gridMode)
                next = Math.max(0, Math.min(count - 1, currentIndex + (forward ? 1 : -1)));
            else if (forward && column + 1 < columns && currentIndex + 1 < count)
                next += 1;
            else if (!forward && column > 0)
                next -= 1;
            break;
        }
        default:
            return;
        }

        event.accepted = true;
        currentIndex = next;
        revealSelection();
        if (!form.searchField.activeFocus)
            form.searchField.forceActiveFocus(Qt.OtherFocusReason);
    }
    contentItem: ColumnLayout {
        spacing: Tokens.space12
        Keys.onPressed: event => {
            if (!form.searchField.activeFocus)
                root.navigateResults(event);
        }
        LauncherContent {
            id: form
            Layout.fillWidth: true
            Layout.fillHeight: true
            gridMode: root.gridMode
            applications: Shell.search
            appNames: root.applicationNames
            appDescriptions: root.applicationDescriptions
            actionTarget: root
            currentIndex: root.currentIndex
            searchPlaceholder: I18n.t("shell.launcher.placeholder")
            emptyText: I18n.t("shell.launcher.empty")
            searchField.text: Shell.search.query
            onResultFocused: index => root.currentIndex = index
            onSearchKeyPressed: event => {
                if ((event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) && root.currentIndex >= 0 && !Shell.applications.preview) {
                    root.requestApplicationMenu(Shell.search.idAt(root.currentIndex));
                    event.accepted = true;
                } else {
                    root.navigateResults(event);
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Tokens.surfaceEdge
        }
        Dock {
            id: integratedDock
            Layout.alignment: Qt.AlignHCenter
            decorationVisible: false
            onLauncherRequested: root.close()
            onSettingsRequested: {
                root.close();
                root.settingsRequested();
            }
        }
    }
    Connections {
        target: form.searchField
        function onTextEdited(): void {
            Shell.search.query = form.searchField.text;
        }
        function onAccepted(): void {
            if (root.currentIndex >= 0)
                root.activateApp(Shell.search.idAt(root.currentIndex), root.currentIndex);
        }
    }
    Connections {
        target: form.gridButton
        function onClicked(): void {
            root.gridMode = true;
            form.searchField.forceActiveFocus();
            Qt.callLater(root.revealSelection);
        }
    }
    Connections {
        target: form.listButton
        function onClicked(): void {
            root.gridMode = false;
            form.searchField.forceActiveFocus();
            Qt.callLater(root.revealSelection);
        }
    }
    Connections {
        target: form.closeButton
        function onClicked(): void {
            root.close();
        }
    }
    Connections {
        target: Shell.search
        function onQueryChanged(): void {
            root.resetSelection();
        }
        function onCountChanged(): void {
            if (Shell.search.count === 0)
                root.resetSelection();
            else
                root.currentIndex = Math.max(0, Math.min(root.currentIndex, Shell.search.count - 1));
        }
    }
}
