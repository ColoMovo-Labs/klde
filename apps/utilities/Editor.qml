// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

UtilityWindow {
    id: root
    objectName: "owodeEditor"
    property url initialFile
    property url pendingDropFile
    property string pendingAction: ""
    property bool allowClose: false
    property bool findOpen: false
    property bool matchCase: false
    property int editorFontSize: 16
    property var matchPositions: []
    property int matchIndex: -1
    property string statusToast: ""
    readonly property bool hasDocument: Utilities.document.toString().length > 0
    readonly property bool modified: editor.text !== Utilities.loadedText
    readonly property int cursorLine: {
        const prefix = editor.text.slice(0, editor.cursorPosition);
        let lines = 1;
        for (let i = 0; i < prefix.length; ++i)
            if (prefix.charAt(i) === "\n")
                ++lines;
        return lines;
    }
    readonly property int cursorColumn: {
        const pos = editor.cursorPosition;
        const lastBreak = editor.text.lastIndexOf("\n", pos - 1);
        return pos - lastBreak;
    }
    title: (modified ? "• " : "") + (hasDocument ? Utilities.fileName(Utilities.document)
            : (chinese ? "无标题" : "Untitled")) + (chinese ? " · owoDE 文本编辑器" : " · owoDE Text Editor")

    function flashStatus(msg: string): void {
        statusToast = msg;
        toastTimer.restart();
    }
    function loadFile(url: url): void {
        if (Utilities.openDocument(url)) {
            editor.clear();
            editor.text = Utilities.loadedText;
            editor.cursorPosition = 0;
            editor.forceActiveFocus();
            refreshMatches(false);
        }
    }
    function perform(action: string): void {
        if (action === "open") {
            openDialog.open();
        } else if (action === "drop" && pendingDropFile.toString().length) {
            const target = pendingDropFile;
            pendingDropFile = "";
            loadFile(target);
        } else if (action === "new") {
            Utilities.clearDocument();
            editor.clear();
            editor.forceActiveFocus();
            refreshMatches(false);
        } else {
            allowClose = true;
            close();
        }
    }
    function request(action: string): void {
        if (modified) {
            pendingAction = action;
            discardDialog.open();
        } else {
            perform(action);
        }
    }
    function save(saveAs: bool): bool {
        if (saveAs || !hasDocument) {
            saveDialog.selectedFile = hasDocument ? Utilities.document : "";
            saveDialog.open();
            return false;
        }
        const ok = Utilities.saveDocument(Utilities.document, editor.text);
        if (ok)
            flashStatus(chinese ? "已保存" : "Saved");
        return ok;
    }
    function refreshMatches(selectNearest: bool): void {
        const needle = findInput.text;
        if (!needle.length) {
            matchPositions = [];
            matchIndex = -1;
            return;
        }
        const hay = matchCase ? editor.text : editor.text.toLowerCase();
        const query = matchCase ? needle : needle.toLowerCase();
        const hits = [];
        let from = 0;
        while (hits.length < 5000) {
            const idx = hay.indexOf(query, from);
            if (idx < 0)
                break;
            hits.push(idx);
            from = idx + Math.max(1, query.length);
        }
        matchPositions = hits;
        if (!hits.length) {
            matchIndex = -1;
            return;
        }
        if (selectNearest) {
            let next = 0;
            for (let i = 0; i < hits.length; ++i) {
                if (hits[i] >= editor.cursorPosition) {
                    next = i;
                    break;
                }
            }
            jumpToMatch(next);
        } else if (matchIndex >= hits.length) {
            matchIndex = hits.length - 1;
        }
    }
    function jumpToMatch(index: int): void {
        if (!matchPositions.length)
            return;
        const wrapped = ((index % matchPositions.length) + matchPositions.length) % matchPositions.length;
        matchIndex = wrapped;
        const start = matchPositions[wrapped];
        editor.select(start, start + findInput.text.length);
    }
    function openFind(): void {
        findOpen = true;
        if (editor.selectedText.length && editor.selectedText.indexOf("\n") < 0)
            findInput.text = editor.selectedText;
        findInput.forceActiveFocus();
        findInput.selectAll();
        refreshMatches(true);
    }
    function closeFind(): void {
        findOpen = false;
        editor.forceActiveFocus();
    }
    function adjustFont(delta: int): void {
        editorFontSize = Math.max(12, Math.min(32, editorFontSize + delta));
    }

    Timer {
        id: toastTimer
        interval: 1800
        onTriggered: root.statusToast = ""
    }
    Component.onCompleted: {
        if (initialFile.toString().length)
            loadFile(initialFile);
    }
    onClosing: event => {
        if (!allowClose && modified) {
            event.accepted = false;
            request("close");
        }
    }
    Shortcut { sequence: StandardKey.New; onActivated: root.request("new") }
    Shortcut { sequence: StandardKey.Open; onActivated: root.request("open") }
    Shortcut { sequence: StandardKey.Save; onActivated: root.save(false) }
    Shortcut { sequence: StandardKey.SaveAs; onActivated: root.save(true) }
    Shortcut { sequence: StandardKey.Find; onActivated: root.openFind() }
    Shortcut { sequence: "F3"; enabled: root.findOpen && root.matchPositions.length > 0; onActivated: root.jumpToMatch(root.matchIndex + 1) }
    Shortcut { sequence: "Shift+F3"; enabled: root.findOpen && root.matchPositions.length > 0; onActivated: root.jumpToMatch(root.matchIndex - 1) }
    Shortcut { sequence: "Escape"; enabled: root.findOpen; onActivated: root.closeFind() }
    Shortcut { sequence: StandardKey.ZoomIn; onActivated: root.adjustFont(2) }
    Shortcut { sequence: StandardKey.ZoomOut; onActivated: root.adjustFont(-2) }
    Shortcut { sequence: "Ctrl+0"; onActivated: root.editorFontSize = 16 }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Button { text: root.chinese ? "新建" : "New"; onClicked: root.request("new") }
            Button { text: root.chinese ? "打开…" : "Open…"; onClicked: root.request("open") }
            Button {
                text: root.chinese ? "保存" : "Save"
                enabled: root.modified || !root.hasDocument
                highlighted: root.modified
                onClicked: root.save(false)
            }
            Button { text: root.chinese ? "另存为…" : "Save As…"; onClicked: root.save(true) }
            Button {
                objectName: "editorFindButton"
                text: root.chinese ? "查找" : "Find"
                checked: root.findOpen
                checkable: true
                onClicked: root.findOpen ? root.closeFind() : root.openFind()
            }
            Item { Layout.fillWidth: true }
            CheckBox {
                id: wrap
                text: root.chinese ? "自动换行" : "Wrap"
                checked: true
            }
        }
        Rectangle {
            id: findBar
            objectName: "editorFindBar"
            visible: root.findOpen
            Layout.fillWidth: true
            implicitHeight: findRow.implicitHeight + 14
            radius: 14
            color: root.windowColors.surfaceContainer
            border.color: root.windowColors.outline
            RowLayout {
                id: findRow
                anchors.fill: parent
                anchors.margins: 7
                spacing: 8
                TextField {
                    id: findInput
                    objectName: "editorFindInput"
                    Layout.fillWidth: true
                    placeholderText: root.chinese ? "查找文本 (Enter 下一个)" : "Find text (Enter for next)"
                    selectByMouse: true
                    onTextChanged: root.refreshMatches(true)
                    Keys.onReturnPressed: root.jumpToMatch(root.matchIndex + 1)
                    Keys.onEnterPressed: root.jumpToMatch(root.matchIndex + 1)
                    Keys.onEscapePressed: root.closeFind()
                }
                Label {
                    objectName: "editorFindCount"
                    text: findInput.text.length === 0 ? ""
                          : root.matchPositions.length === 0 ? (root.chinese ? "无匹配" : "No matches")
                          : (root.matchIndex + 1) + " / " + root.matchPositions.length
                    color: root.matchPositions.length === 0 && findInput.text.length > 0
                           ? root.windowColors.warning : root.windowColors.textSecondary
                }
                ToolButton {
                    text: "Aa"
                    checkable: true
                    checked: root.matchCase
                    Accessible.name: root.chinese ? "区分大小写" : "Match case"
                    onClicked: {
                        root.matchCase = checked;
                        root.refreshMatches(true);
                    }
                }
                ToolButton {
                    text: "↑"
                    enabled: root.matchPositions.length > 0
                    Accessible.name: root.chinese ? "上一个" : "Previous match"
                    onClicked: root.jumpToMatch(root.matchIndex - 1)
                }
                ToolButton {
                    text: "↓"
                    enabled: root.matchPositions.length > 0
                    Accessible.name: root.chinese ? "下一个" : "Next match"
                    onClicked: root.jumpToMatch(root.matchIndex + 1)
                }
                ToolButton {
                    text: "×"
                    Accessible.name: root.chinese ? "关闭查找" : "Close find bar"
                    onClicked: root.closeFind()
                }
            }
        }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ScrollView {
                anchors.fill: parent
                contentWidth: wrap.checked ? availableWidth : editor.implicitWidth
                clip: true
                background: Rectangle {
                    radius: 16
                    color: root.windowColors.surface
                    border.color: editor.activeFocus ? root.windowColors.primary : root.windowColors.outline
                }
                TextArea {
                    id: editor
                    objectName: "editorText"
                    focus: true
                    padding: 18
                    font.family: "monospace"
                    font.pixelSize: root.editorFontSize
                    textFormat: TextEdit.PlainText
                    selectByMouse: true
                    persistentSelection: true
                    wrapMode: wrap.checked ? TextEdit.Wrap : TextEdit.NoWrap
                    Accessible.name: root.chinese ? "文本内容" : "Document text"
                    onTextChanged: if (root.findOpen) root.refreshMatches(false)
                }
            }
            DropArea {
                anchors.fill: parent
                keys: ["text/uri-list"]
                onDropped: drop => {
                    if (drop.hasUrls && drop.urls.length > 0) {
                        root.pendingDropFile = drop.urls[0];
                        root.request("drop");
                        drop.acceptProposedAction();
                    }
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: Utilities.message
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            color: root.windowColors.warning
            Accessible.role: Accessible.AlertMessage
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Label {
                objectName: "editorStatusBar"
                text: root.chinese
                      ? "行 " + root.cursorLine + "，列 " + root.cursorColumn + "  ·  " + editor.length + " 字符  ·  UTF-8 (" + Utilities.lineEnding + ")"
                      : "Ln " + root.cursorLine + ", Col " + root.cursorColumn + "  ·  " + editor.length + " chars  ·  UTF-8 (" + Utilities.lineEnding + ")"
                color: root.windowColors.textSecondary
                font.pixelSize: 12
            }
            Label {
                visible: root.statusToast.length > 0
                text: "·  " + root.statusToast
                color: root.windowColors.primary
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            ToolButton {
                text: "−"
                Accessible.name: root.chinese ? "减小字号" : "Decrease font size"
                onClicked: root.adjustFont(-2)
            }
            Label {
                text: Math.round(root.editorFontSize / 16 * 100) + "%"
                color: root.windowColors.textSecondary
                font.pixelSize: 12
            }
            ToolButton {
                text: "+"
                Accessible.name: root.chinese ? "增大字号" : "Increase font size"
                onClicked: root.adjustFont(2)
            }
        }
    }

    FileDialog {
        id: openDialog
        title: root.chinese ? "打开文本" : "Open text file"
        nameFilters: [root.chinese ? "文本文件 (*.txt *.md *.log *.csv *.json *.ini *.conf *.sh)" : "Text files (*.txt *.md *.log *.csv *.json *.ini *.conf *.sh)", root.chinese ? "所有文件 (*)" : "All files (*)"]
        onAccepted: root.loadFile(selectedFile)
    }
    FileDialog {
        id: saveDialog
        title: root.chinese ? "保存文本" : "Save text file"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "txt"
        onAccepted: {
            if (Utilities.saveDocument(selectedFile, editor.text)) {
                root.flashStatus(root.chinese ? "已保存" : "Saved");
                if (root.pendingAction.length) {
                    const action = root.pendingAction;
                    root.pendingAction = "";
                    root.perform(action);
                }
            }
        }
    }
    Dialog {
        id: discardDialog
        anchors.centerIn: parent
        modal: true
        title: root.chinese ? "有未保存的更改" : "Unsaved changes"
        standardButtons: Dialog.Save | Dialog.Discard | Dialog.Cancel
        onAccepted: {
            const action = root.pendingAction;
            close();
            if (root.save(false)) {
                root.pendingAction = "";
                root.perform(action);
            }
        }
        onDiscarded: {
            const action = root.pendingAction;
            root.pendingAction = "";
            close();
            root.perform(action);
        }
        onRejected: root.pendingAction = ""
        Label {
            text: root.chinese ? "要保存对当前文档的更改吗？" : "Save changes to this document before continuing?"
            padding: 12
        }
    }
}
