// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppWindow {
    id: root
    width: 1100
    height: 740
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: folder.title + (Files.chinese ? " · 文件 · owoDE" : " · Files · owoDE")
    windowColors: Theme.colors
    chinese: Files.chinese
    floating: Files.floating
    reducedMotion: Files.reducedMotion
    palette.window: Theme.colors.surface
    palette.windowText: Theme.colors.textPrimary
    palette.text: Theme.colors.textPrimary
    palette.buttonText: Theme.colors.textPrimary
    palette.button: Theme.colors.surfaceContainer
    palette.base: Theme.colors.surface
    palette.highlight: Theme.colors.primary
    palette.highlightedText: Theme.colors.onPrimary
    palette.placeholderText: Theme.colors.textSecondary
    palette.dark: Theme.colors.textSecondary
    font.pixelSize: 14
    readonly property FolderPage folder: Files.currentFolder
    readonly property bool modalOpen: nameDialog.opened || trashDialog.opened || propertiesDialog.opened || about.opened || quitDialog.opened
    readonly property bool fileKeys: !pathInput.activeFocus && !filterInput.activeFocus && !modalOpen
    property bool renaming: false
    property string nameDialogMode: "newFolder"
    property var currentProps: ({})
    property bool editingPath: false
    readonly property var crumbs: {
        const path = folder.location;
        if (folder.isTrash)
            return [
                {
                    label: Files.chinese ? "回收站" : "Trash",
                    path: path
                }
            ];
        const home = Files.places.length ? String(Files.places[0].path) : "";
        const inHome = home.length && (path === home || path.startsWith(home + "/"));
        const base = inHome ? home : "";
        const parts = path.slice(base.length).split("/").filter(p => p.length);
        const result = [
            {
                label: inHome ? (Files.chinese ? "我的文件" : "My files") : (Files.chinese ? "文件系统" : "File System"),
                path: base || "/"
            }
        ];
        let location = base;
        for (const part of parts) {
            location += "/" + part;
            result.push({
                label: part,
                path: location
            });
        }
        return result;
    }
    function focusPath(): void {
        editingPath = true;
        Qt.callLater(() => {
            pathInput.forceActiveFocus();
            pathInput.selectAll();
        });
    }
    function syncPath(): void {
        pathInput.text = folder.location;
    }
    function closeTab(index: int): void {
        if (Files.tabs.length === 1)
            root.close();
        else
            Files.closeTab(index);
    }
    function openNameDialog(mode: string): void {
        nameDialogMode = mode;
        renaming = mode === "rename";
        const initial = renaming ? folder.selectedName : "";
        nameInput.text = initial;
        nameDialog.open();
        nameInput.forceActiveFocus();
        if (renaming) {
            const dot = initial.lastIndexOf(".");
            const props = folder.selectionProperties();
            if (!props.isDir && dot > 0)
                nameInput.select(0, dot);
            else
                nameInput.selectAll();
        } else {
            nameInput.selectAll();
        }
    }
    function editName(rename: bool): void {
        openNameDialog(rename ? "rename" : "newFolder");
    }
    function openProperties(): void {
        const info = folder.selectionProperties();
        if (info && info.valid) {
            currentProps = info;
            propertiesDialog.open();
        }
    }
    function restoreView(): void {
        syncPath();
        Qt.callLater(() => {
            fileList.contentY = Math.max(fileList.originY, Math.min(folder.viewPosition, Math.max(fileList.originY, fileList.contentHeight - fileList.height)));
        });
    }
    Component.onCompleted: syncPath()
    onFolderChanged: Qt.callLater(restoreView)
    onClosing: close => {
        if (Files.busy) {
            close.accepted = false;
            quitDialog.open();
        }
    }
    Connections {
        target: root.folder
        function onLocationChanged(): void {
            root.syncPath();
        }
        function onReady(): void {
            root.restoreView();
        }
    }
    Shortcut {
        sequence: "Ctrl+Tab"
        enabled: !root.modalOpen && Files.tabs.length > 1
        onActivated: Files.cycleTab(false)
    }
    Shortcut {
        sequence: "Ctrl+Shift+Tab"
        enabled: !root.modalOpen && Files.tabs.length > 1
        onActivated: Files.cycleTab(true)
    }
    Shortcut {
        sequence: "Ctrl+Shift+C"
        enabled: root.fileKeys
        onActivated: Files.copyLocation()
    }
    Shortcut {
        sequence: "Ctrl+T"
        enabled: root.fileKeys
        onActivated: Files.newTab()
    }
    Shortcut {
        sequence: "Ctrl+W"
        enabled: root.fileKeys
        onActivated: root.closeTab(Files.currentIndex)
    }
    Shortcut {
        sequence: "Ctrl+L"
        enabled: !root.modalOpen
        onActivated: {
            root.focusPath();
        }
    }
    Shortcut {
        sequence: "Ctrl+F"
        enabled: !root.modalOpen
        onActivated: filterInput.forceActiveFocus()
    }
    Shortcut {
        sequence: "Alt+Left"
        enabled: root.fileKeys
        onActivated: root.folder.back()
    }
    Shortcut {
        sequence: "Alt+Right"
        enabled: root.fileKeys
        onActivated: root.folder.forward()
    }
    Shortcut {
        sequence: "Alt+Up"
        enabled: root.fileKeys
        onActivated: root.folder.up()
    }
    Shortcut {
        sequence: "F5"
        enabled: root.fileKeys
        onActivated: root.folder.refresh()
    }
    Shortcut {
        sequence: "Ctrl+H"
        enabled: root.fileKeys
        onActivated: root.folder.showHidden = !root.folder.showHidden
    }
    Shortcut {
        sequence: "Ctrl+A"
        enabled: root.fileKeys
        onActivated: root.folder.selectAll()
    }
    Shortcut {
        sequence: "Ctrl+C"
        enabled: root.fileKeys
        onActivated: root.folder.copy()
    }
    Shortcut {
        sequence: "Ctrl+X"
        enabled: root.fileKeys && !root.folder.busy
        onActivated: root.folder.copy(true)
    }
    Shortcut {
        sequence: "Ctrl+V"
        enabled: root.fileKeys && !root.folder.busy
        onActivated: root.folder.paste()
    }
    Shortcut {
        sequence: "F2"
        enabled: root.fileKeys && root.folder.selectedCount === 1 && !root.folder.isTrash && !root.folder.busy
        onActivated: root.editName(true)
    }
    Shortcut {
        sequence: "Ctrl+Shift+N"
        enabled: root.fileKeys && !root.folder.busy && !root.folder.isTrash
        onActivated: root.openNameDialog("newFolder")
    }
    Shortcut {
        sequence: "Ctrl+Alt+N"
        enabled: root.fileKeys && !root.folder.busy && !root.folder.isTrash
        onActivated: root.openNameDialog("newFile")
    }
    Shortcut {
        sequence: "Alt+Return"
        enabled: root.fileKeys && !root.folder.isTrash
        onActivated: root.openProperties()
    }
    Shortcut {
        sequence: "F4"
        enabled: root.fileKeys && !root.folder.isTrash
        onActivated: Files.openTerminal()
    }
    Shortcut {
        sequence: "Delete"
        enabled: root.fileKeys && root.folder.selectedCount > 0 && !root.folder.busy && !root.folder.isTrash
        onActivated: trashDialog.open()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8
        RowLayout {
            visible: Files.tabs.length > 1
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            Repeater {
                model: Files.tabs
                delegate: Button {
                    id: tab
                    required property FolderPage modelData
                    required property int index
                    objectName: "filesTab-" + index
                    Layout.preferredWidth: 180
                    Layout.maximumWidth: 220
                    Layout.fillWidth: true
                    text: modelData.title
                    onClicked: Files.currentIndex = index
                    Accessible.checked: Files.currentIndex === index
                    contentItem: RowLayout {
                        Label {
                            text: tab.text
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                            color: Theme.colors.textPrimary
                        }
                        ActionButton {
                            glyph: "close"
                            implicitWidth: 30
                            implicitHeight: 30
                            Accessible.name: (Files.chinese ? "关闭标签页 " : "Close tab ") + tab.text
                            onClicked: root.closeTab(tab.index)
                        }
                    }
                    background: Rectangle {
                        radius: 12
                        color: Files.currentIndex === tab.index ? Theme.colors.primaryContainer : "transparent"
                    }
                }
            }
            ActionButton {
                glyph: "add"
                Accessible.name: Files.chinese ? "新标签页" : "New tab"
                onClicked: Files.newTab()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16
            ColumnLayout {
                visible: root.width >= 800
                Layout.preferredWidth: 196
                Layout.maximumWidth: 196
                Layout.minimumWidth: 196
                Layout.fillHeight: true
                spacing: 4
                Label {
                    text: Files.chinese ? "文件" : "Files"
                    font.pixelSize: 24
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                    leftPadding: 16
                    topPadding: 8
                    bottomPadding: 24
                }
                Label {
                    text: Files.chinese ? "我的文件" : "My files"
                    color: Theme.colors.textSecondary
                    font.pixelSize: 12
                    leftPadding: 16
                    bottomPadding: 8
                }
                Repeater {
                    model: Files.places
                    delegate: Button {
                        id: place
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 44
                        leftPadding: 16
                        rightPadding: 16
                        Accessible.name: String(modelData.label)
                        Accessible.checked: root.folder.location === modelData.path
                        onClicked: {
                            root.editingPath = false;
                            root.folder.navigate(String(modelData.path));
                        }
                        contentItem: RowLayout {
                            spacing: 14
                            Image {
                                source: "image://fileicons/" + place.modelData.icon
                                sourceSize.width: 22
                                sourceSize.height: 22
                                Layout.preferredWidth: 22
                                Layout.preferredHeight: 22
                            }
                            Label {
                                text: place.modelData.label
                                color: Theme.colors.textPrimary
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                font.weight: root.folder.location === place.modelData.path ? Font.DemiBold : Font.Normal
                            }
                        }
                        background: Rectangle {
                            radius: 22
                            color: root.folder.location === place.modelData.path ? Theme.colors.primaryContainer : place.hovered ? Theme.colors.surfaceContainer : "transparent"
                            border.width: place.visualFocus ? 2 : 0
                            border.color: Theme.colors.primary
                        }
                    }
                }
                Item {
                    Layout.fillHeight: true
                }
                ActionButton {
                    text: Files.chinese ? "关于文件" : "About Files"
                    onClicked: about.open()
                    Layout.leftMargin: 8
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    ActionButton {
                        visible: root.width < 800
                        glyph: "menu"
                        Accessible.name: Files.chinese ? "位置" : "Places"
                        onClicked: placesMenu.open()
                    }
                    ActionButton {
                        objectName: "filesBack"
                        glyph: "back"
                        enabled: root.folder.canGoBack
                        Accessible.name: Files.chinese ? "后退" : "Back"
                        onClicked: root.folder.back()
                    }
                    ActionButton {
                        objectName: "filesForward"
                        glyph: "forward"
                        enabled: root.folder.canGoForward
                        Accessible.name: Files.chinese ? "前进" : "Forward"
                        onClicked: root.folder.forward()
                    }
                    Flickable {
                        visible: !root.editingPath
                        Layout.fillWidth: true
                        Layout.preferredHeight: 42
                        contentWidth: breadcrumbRow.width
                        contentHeight: height
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        onContentWidthChanged: contentX = Math.max(0, contentWidth - width)
                        Row {
                            id: breadcrumbRow
                            spacing: 2
                            Repeater {
                                model: root.crumbs
                                delegate: Row {
                                    required property var modelData
                                    required property int index
                                    Label {
                                        visible: parent.index > 0
                                        text: "›"
                                        color: Theme.colors.textSecondary
                                        height: 42
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: 4
                                        rightPadding: 4
                                    }
                                    ActionButton {
                                        objectName: "filesCrumb-" + parent.modelData.path
                                        text: parent.modelData.label
                                        onClicked: root.folder.navigate(parent.modelData.path)
                                        font.weight: parent.index === root.crumbs.length - 1 ? Font.DemiBold : Font.Normal
                                    }
                                }
                            }
                        }
                    }
                    TextField {
                        id: pathInput
                        objectName: "filesPath"
                        visible: root.editingPath
                        Layout.fillWidth: true
                        implicitHeight: 42
                        selectByMouse: true
                        leftPadding: 14
                        Accessible.name: Files.chinese ? "文件夹路径" : "Folder path"
                        onAccepted: {
                            if (root.folder.navigate(text)) {
                                root.editingPath = false;
                                fileList.forceActiveFocus();
                            }
                        }
                        Keys.onEscapePressed: {
                            root.syncPath();
                            root.editingPath = false;
                            fileList.forceActiveFocus();
                        }
                        background: Rectangle {
                            radius: 12
                            color: Theme.colors.surface
                            border.width: pathInput.activeFocus ? 2 : 1
                            border.color: pathInput.activeFocus ? Theme.colors.primary : Theme.colors.outline
                        }
                    }
                    ActionButton {
                        glyph: "path"
                        Accessible.name: Files.chinese ? "编辑路径" : "Edit path"
                        onClicked: root.focusPath()
                    }
                    ActionButton {
                        glyph: "more"
                        Accessible.name: Files.chinese ? "更多操作" : "More actions"
                        onClicked: optionsMenu.popup()
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    TextField {
                        id: filterInput
                        objectName: "filesFilter"
                        Layout.fillWidth: true
                        implicitHeight: 44
                        leftPadding: 42
                        rightPadding: 14
                        selectByMouse: true
                        text: root.folder.query
                        placeholderText: Files.chinese ? "搜索当前文件夹" : "Search this folder"
                        Accessible.name: placeholderText
                        onTextEdited: root.folder.query = text
                        Keys.onEscapePressed: {
                            root.folder.query = "";
                            fileList.forceActiveFocus();
                        }
                        FileSymbol {
                            name: "search"
                            x: 14
                            anchors.verticalCenter: parent.verticalCenter
                            ink: Theme.colors.textSecondary
                        }
                        background: Rectangle {
                            radius: 22
                            color: Theme.colors.surfaceContainer
                            border.width: filterInput.activeFocus ? 2 : 0
                            border.color: Theme.colors.primary
                        }
                    }
                    ActionButton {
                        objectName: "filesNewFolder"
                        glyph: "add"
                        emphasis: true
                        text: root.width >= 1000 ? (Files.chinese ? "新建文件夹" : "New folder") : ""
                        Accessible.name: Files.chinese ? "新建文件夹" : "New folder"
                        enabled: !root.folder.isTrash && !root.folder.busy
                        onClicked: root.editName(false)
                    }
                }
                RowLayout {
                    visible: root.folder.selectedCount > 0
                    Layout.fillWidth: true
                    Label {
                        text: (Files.chinese ? "已选 " : "Selected ") + root.folder.selectedCount
                        color: Theme.colors.primary
                        Layout.fillWidth: true
                    }
                    ActionButton {
                        text: Files.chinese ? "复制" : "Copy"
                        enabled: !root.folder.isTrash
                        onClicked: root.folder.copy()
                    }
                    ActionButton {
                        text: Files.chinese ? "剪切" : "Cut"
                        enabled: !root.folder.isTrash && !root.folder.busy
                        onClicked: root.folder.copy(true)
                    }
                    ActionButton {
                        visible: root.folder.isTrash
                        text: Files.chinese ? "恢复" : "Restore"
                        enabled: !root.folder.busy
                        onClicked: root.folder.restoreSelection()
                    }
                    ActionButton {
                        visible: !root.folder.isTrash
                        text: Files.chinese ? "回收站" : "Trash"
                        enabled: !root.folder.busy
                        onClicked: trashDialog.open()
                    }
                }
                Rectangle {
                    visible: root.folder.error.length > 0 || Files.message.length > 0
                    Layout.fillWidth: true
                    implicitHeight: errorRow.implicitHeight + 16
                    radius: 16
                    color: Theme.colors.surfaceContainer
                    RowLayout {
                        id: errorRow
                        anchors.fill: parent
                        anchors.margins: 8
                        Label {
                            text: root.folder.error || Files.message
                            textFormat: Text.PlainText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            color: Files.dark ? "#ffb4ab" : "#a92d2d"
                            Accessible.role: Accessible.AlertMessage
                        }
                        ToolButton {
                            text: "×"
                            Accessible.name: Files.chinese ? "关闭提示" : "Dismiss message"
                            onClicked: {
                                root.folder.dismissError();
                                Files.dismissMessage();
                            }
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 24
                    color: Theme.colors.surface
                    clip: true
                    RowLayout {
                        id: columnHeading
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 20
                        height: 28
                        Label {
                            text: Files.chinese ? "名称" : "Name"
                            color: Theme.colors.textSecondary
                            Layout.fillWidth: true
                            font.pixelSize: 12
                        }
                        Label {
                            visible: root.width >= 900
                            text: Files.chinese ? "修改时间" : "Modified"
                            color: Theme.colors.textSecondary
                            Layout.preferredWidth: 160
                            font.pixelSize: 12
                        }
                        Label {
                            text: Files.chinese ? "大小" : "Size"
                            color: Theme.colors.textSecondary
                            Layout.preferredWidth: 72
                            horizontalAlignment: Text.AlignRight
                            font.pixelSize: 12
                        }
                    }
                    ListView {
                        id: fileList
                        objectName: "filesList"
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: columnHeading.bottom
                        anchors.bottom: parent.bottom
                        anchors.margins: 8
                        clip: true
                        focus: true
                        boundsBehavior: Flickable.StopAtBounds
                        model: root.folder.entries
                        currentIndex: -1
                        onMovementEnded: root.folder.viewPosition = Math.max(0, contentY)
                        ScrollBar.vertical: ScrollBar {}
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Down || event.key === Qt.Key_Up) {
                                currentIndex = Math.max(0, Math.min(count - 1, currentIndex + (event.key === Qt.Key_Down ? 1 : -1)));
                                root.folder.select(currentIndex, event.modifiers);
                                positionViewAtIndex(currentIndex, ListView.Contain);
                                root.folder.viewPosition = Math.max(0, contentY);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                                root.folder.activate(currentIndex);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_Escape) {
                                root.folder.clearSelection();
                                event.accepted = true;
                            }
                        }
                        delegate: Item {
                            id: row
                            required property int index
                            required property string fileName
                            required property url fileUrl
                            required property bool directory
                            required property string fileIcon
                            required property string fileSize
                            required property string modified
                            required property bool selected
                            objectName: "fileRow-" + fileName
                            width: ListView.view.width
                            height: 52
                            Accessible.role: Accessible.ListItem
                            Accessible.name: fileName
                            Accessible.selected: selected
                            Accessible.onPressAction: {
                                root.folder.select(index);
                                root.folder.activate(index);
                            }
                            Rectangle {
                                anchors.fill: parent
                                radius: 12
                                color: row.selected ? Theme.colors.primaryContainer : rowMouse.containsMouse ? Theme.colors.surfaceContainer : "transparent"
                                border.width: fileList.activeFocus && fileList.currentIndex === row.index ? 2 : 0
                                border.color: Theme.colors.primary
                            }
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 12
                                Image {
                                    source: "image://fileicons/" + encodeURIComponent(row.fileIcon)
                                    sourceSize.width: 32
                                    sourceSize.height: 32
                                    Layout.preferredWidth: 32
                                    Layout.preferredHeight: 32
                                }
                                Label {
                                    text: row.fileName
                                    textFormat: Text.PlainText
                                    color: Theme.colors.textPrimary
                                    Layout.fillWidth: true
                                    elide: Text.ElideMiddle
                                    font.weight: row.directory ? Font.Medium : Font.Normal
                                }
                                Label {
                                    visible: root.width >= 900
                                    text: row.modified
                                    color: Theme.colors.textSecondary
                                    Layout.preferredWidth: 160
                                    elide: Text.ElideRight
                                    font.pixelSize: 12
                                }
                                Label {
                                    text: row.fileSize
                                    horizontalAlignment: Text.AlignRight
                                    color: Theme.colors.textSecondary
                                    Layout.preferredWidth: 72
                                    font.pixelSize: 12
                                }
                            }
                            MouseArea {
                                id: rowMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton | (row.directory && !root.folder.isTrash ? Qt.MiddleButton : Qt.NoButton)
                                onClicked: mouse => {
                                    if (mouse.button === Qt.MiddleButton) {
                                        Files.newTab(String(row.fileUrl));
                                        return;
                                    }
                                    fileList.currentIndex = row.index;
                                    fileList.forceActiveFocus();
                                    if (mouse.button === Qt.RightButton) {
                                        if (!row.selected)
                                            root.folder.select(row.index);
                                        contextMenu.popup(row, mouse.x, mouse.y);
                                    } else
                                        root.folder.select(row.index, mouse.modifiers);
                                }
                                onDoubleClicked: mouse => {
                                    if (mouse.button === Qt.LeftButton)
                                        root.folder.activate(row.index);
                                }
                            }
                        }
                    }
                    Column {
                        anchors.centerIn: parent
                        spacing: 12
                        visible: root.folder.count === 0 && !root.folder.loading && root.folder.error.length === 0
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "◇"
                            font.pixelSize: 40
                            color: Theme.colors.primary
                        }
                        Label {
                            text: root.folder.query.length ? (Files.chinese ? "没有匹配的文件" : "No matching files") : (Files.chinese ? "此文件夹为空" : "This folder is empty")
                            color: Theme.colors.textSecondary
                        }
                    }
                    BusyIndicator {
                        anchors.centerIn: parent
                        running: root.folder.loading
                        visible: running && root.folder.count === 0
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: root.folder.count + (Files.chinese ? " 项" : root.folder.count === 1 ? " item" : " items") + (root.folder.selectedCount ? (Files.chinese ? " · 已选 " : " · Selected ") + root.folder.selectedCount : "")
                        color: Theme.colors.textSecondary
                        Layout.fillWidth: true
                    }
                    Label {
                        text: root.folder.operation
                        visible: root.folder.busy
                        color: Theme.colors.primary
                    }
                    ProgressBar {
                        visible: root.folder.busy
                        from: 0
                        to: 100
                        value: root.folder.progress
                        indeterminate: value === 0
                        Layout.preferredWidth: 100
                    }
                    ToolButton {
                        visible: root.folder.busy
                        text: Files.chinese ? "取消" : "Cancel"
                        onClicked: root.folder.cancel()
                    }
                }
            }
        }
    }
    Menu {
        id: placesMenu
        x: 16
        y: 102
        Instantiator {
            model: Files.places
            delegate: MenuItem {
                required property var modelData
                text: modelData.label
                onTriggered: root.folder.navigate(String(modelData.path))
            }
            onObjectAdded: (index, object) => placesMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => placesMenu.removeItem(object)
        }
    }
    Menu {
        id: optionsMenu
        x: root.width - width - 16
        y: 206
        MenuItem {
            text: Files.chinese ? "新标签页" : "New tab"
            onTriggered: Files.newTab()
        }
        MenuItem {
            text: Files.chinese ? "新建文本文件" : "New text file"
            enabled: !root.folder.isTrash && !root.folder.busy
            onTriggered: root.openNameDialog("newFile")
        }
        MenuItem {
            text: Files.chinese ? "在此处打开终端 (F4)" : "Open terminal here (F4)"
            enabled: !root.folder.isTrash
            onTriggered: Files.openTerminal()
        }
        MenuItem {
            text: Files.chinese ? "属性 (Alt+Enter)" : "Properties (Alt+Enter)"
            enabled: !root.folder.isTrash
            onTriggered: root.openProperties()
        }
        MenuItem {
            text: Files.chinese ? "粘贴" : "Paste"
            enabled: Files.canPaste && !root.folder.isTrash && !root.folder.busy
            onTriggered: root.folder.paste()
        }
        MenuItem {
            text: Files.chinese ? "上一级" : "Parent folder"
            enabled: root.folder.canGoUp
            onTriggered: root.folder.up()
        }
        Menu {
            title: Files.chinese ? "排序" : "Sort by"
            MenuItem {
                text: Files.chinese ? "名称" : "Name"
                checkable: true
                checked: root.folder.sortOrder === 0
                onTriggered: root.folder.sortBy(0)
            }
            MenuItem {
                text: Files.chinese ? "最近修改" : "Modified"
                checkable: true
                checked: root.folder.sortOrder === 1
                onTriggered: root.folder.sortBy(1)
            }
            MenuItem {
                text: Files.chinese ? "大小" : "Size"
                checkable: true
                checked: root.folder.sortOrder === 2
                onTriggered: root.folder.sortBy(2)
            }
        }
        MenuItem {
            text: Files.chinese ? "显示隐藏文件" : "Show hidden files"
            checkable: true
            checked: root.folder.showHidden
            onTriggered: root.folder.showHidden = checked
        }
        MenuItem {
            text: Files.chinese ? "复制当前位置" : "Copy current location"
            onTriggered: Files.copyLocation()
        }
        MenuItem {
            text: Files.chinese ? "在新标签页打开当前位置" : "Open location in new tab"
            onTriggered: Files.newTab()
        }
        MenuItem {
            text: Files.chinese ? "刷新" : "Refresh"
            onTriggered: root.folder.refresh()
        }
    }
    Menu {
        id: contextMenu
        MenuItem {
            text: Files.chinese ? "打开" : "Open"
            enabled: root.folder.selectedCount === 1
            onTriggered: root.folder.openSelection()
        }
        MenuItem {
            text: Files.chinese ? "在新标签页打开文件夹" : "Open folder in new tab"
            enabled: root.folder.selectedCount === 1
            onTriggered: root.folder.openSelectionInTab()
        }
        MenuItem {
            visible: root.folder.isTrash
            text: Files.chinese ? "恢复" : "Restore"
            enabled: !root.folder.busy
            onTriggered: root.folder.restoreSelection()
        }
        MenuSeparator {}
        MenuItem {
            text: Files.chinese ? "复制" : "Copy"
            enabled: !root.folder.isTrash
            onTriggered: root.folder.copy()
        }
        MenuItem {
            text: Files.chinese ? "剪切" : "Cut"
            enabled: !root.folder.isTrash && !root.folder.busy
            onTriggered: root.folder.copy(true)
        }
        MenuItem {
            text: Files.chinese ? "重命名" : "Rename"
            enabled: root.folder.selectedCount === 1 && !root.folder.isTrash && !root.folder.busy
            onTriggered: root.editName(true)
        }
        MenuItem {
            text: Files.chinese ? "移到回收站" : "Move to Trash"
            enabled: !root.folder.isTrash && !root.folder.busy
            onTriggered: trashDialog.open()
        }
        MenuSeparator {}
        MenuItem {
            text: Files.chinese ? "属性" : "Properties"
            enabled: !root.folder.isTrash
            onTriggered: root.openProperties()
        }
    }
    FileDialog {
        id: nameDialog
        anchors.centerIn: parent
        width: Math.min(420, root.width - 40)
        modal: true
        focus: true
        title: root.nameDialogMode === "rename" ? (Files.chinese ? "重命名" : "Rename")
               : root.nameDialogMode === "newFile" ? (Files.chinese ? "新建文本文件" : "New text file")
               : (Files.chinese ? "新建文件夹" : "New folder")
        contentItem: TextField {
            id: nameInput
            objectName: "filesNameInput"
            selectByMouse: true
            Accessible.name: nameDialog.title
            onAccepted: nameDialog.accept()
        }
        onAccepted: {
            if (root.nameDialogMode === "rename")
                root.folder.rename(nameInput.text);
            else if (root.nameDialogMode === "newFile")
                root.folder.newTextFile(nameInput.text);
            else
                root.folder.newFolder(nameInput.text);
            fileList.forceActiveFocus();
        }
    }
    FileDialog {
        id: propertiesDialog
        objectName: "filesPropertiesDialog"
        anchors.centerIn: parent
        width: Math.min(480, root.width - 40)
        modal: true
        focus: true
        title: Files.chinese ? "属性" : "Properties"
        cancelEnabled: false
        acceptText: Files.chinese ? "关闭" : "Close"
        contentItem: ColumnLayout {
            spacing: 8
            Label {
                Layout.fillWidth: true
                text: String(root.currentProps.name || "")
                font.pixelSize: 16
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
                color: Theme.colors.textPrimary
            }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 14
                rowSpacing: 6
                Label { text: Files.chinese ? "类型" : "Type"; color: Theme.colors.textSecondary }
                Label { Layout.fillWidth: true; text: String(root.currentProps.type || ""); wrapMode: Text.Wrap; color: Theme.colors.textPrimary }
                Label { text: Files.chinese ? "大小" : "Size"; color: Theme.colors.textSecondary }
                Label { Layout.fillWidth: true; text: String(root.currentProps.sizeText || ""); color: Theme.colors.textPrimary }
                Label { text: Files.chinese ? "修改时间" : "Modified"; color: Theme.colors.textSecondary }
                Label { Layout.fillWidth: true; text: String(root.currentProps.modified || ""); color: Theme.colors.textPrimary }
                Label { text: Files.chinese ? "权限" : "Permissions"; color: Theme.colors.textSecondary }
                Label { Layout.fillWidth: true; text: String(root.currentProps.permissions || ""); font.family: "monospace"; color: Theme.colors.textPrimary }
                Label { text: Files.chinese ? "位置" : "Path"; color: Theme.colors.textSecondary }
                Label { Layout.fillWidth: true; text: String(root.currentProps.path || ""); wrapMode: Text.WrapAnywhere; color: Theme.colors.textPrimary }
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: Files.chinese ? "复制路径" : "Copy path"
                    onClicked: Files.copyText(String(root.currentProps.path || ""))
                }
            }
        }
    }
    FileDialog {
        id: trashDialog
        anchors.centerIn: parent
        width: Math.min(420, root.width - 40)
        modal: true
        focus: true
        title: Files.chinese ? "移到回收站" : "Move to Trash"
        contentItem: Label {
            text: Files.chinese ? "将选中的 " + root.folder.selectedCount + " 项移到回收站？" : "Move " + root.folder.selectedCount + " selected items to Trash?"
            wrapMode: Text.WordWrap
            color: Theme.colors.textPrimary
        }
        onAccepted: root.folder.trashSelection()
    }
    FileDialog {
        id: quitDialog
        anchors.centerIn: parent
        width: Math.min(440, root.width - 40)
        modal: true
        focus: true
        title: Files.chinese ? "文件操作仍在进行" : "File operations are running"
        contentItem: Label {
            text: Files.chinese ? "取消操作并退出？已经传输的文件会保留。" : "Cancel operations and quit? Files already transferred will remain."
            wrapMode: Text.WordWrap
            color: Theme.colors.textPrimary
        }
        onAccepted: {
            Files.cancelAll();
            Qt.quit();
        }
    }
    FileDialog {
        id: about
        anchors.centerIn: parent
        width: Math.min(470, root.width - 40)
        modal: true
        focus: true
        title: Files.chinese ? "关于文件" : "About Files"
        contentItem: Label {
            text: (Files.chinese ? "owoDE 文件\n\nLingmo 导航历史模块移植，文件服务由 KDE KIO 提供，Qt Quick 界面适配 owoDE。\n\n" : "owoDE Files\n\nLingmo navigation history port, KDE KIO file services and an owoDE Qt Quick frontend.\n\n") + "Reion Wong · LingmoOS Contributors\nGPL-3.0-or-later · BSD-3-Clause notices\n/usr/share/doc/owode-files/source"
            wrapMode: Text.WordWrap
            color: Theme.colors.textPrimary
        }
        cancelEnabled: false
        acceptText: Files.chinese ? "关闭" : "Close"
    }
}
