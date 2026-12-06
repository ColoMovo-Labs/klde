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
    property string pendingAction: ""
    property bool allowClose: false
    readonly property bool hasDocument: Utilities.document.toString().length > 0
    readonly property bool modified: editor.text !== Utilities.loadedText
    title: (modified ? "• " : "") + (hasDocument ? Utilities.fileName(Utilities.document)
            : (chinese ? "无标题" : "Untitled")) + (chinese ? " · owoDE 文本编辑器" : " · owoDE Text Editor")

    function loadFile(url: url): void {
        if (Utilities.openDocument(url)) {
            editor.clear();
            editor.text = Utilities.loadedText;
            editor.cursorPosition = 0;
            editor.forceActiveFocus();
        }
    }
    function perform(action: string): void {
        if (action === "open") {
            openDialog.open();
        } else if (action === "new") {
            Utilities.clearDocument();
            editor.clear();
            editor.forceActiveFocus();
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
    function save(saveAs: bool): void {
        if (saveAs || !hasDocument) {
            saveDialog.selectedFile = hasDocument ? Utilities.document : "";
            saveDialog.open();
        } else {
            Utilities.saveDocument(Utilities.document, editor.text);
        }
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

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            Button { text: root.chinese ? "新建" : "New"; onClicked: root.request("new") }
            Button { text: root.chinese ? "打开…" : "Open…"; onClicked: root.request("open") }
            Button {
                text: root.chinese ? "保存" : "Save"
                enabled: root.modified || !root.hasDocument
                highlighted: root.modified
                onClicked: root.save(false)
            }
            Button { text: root.chinese ? "另存为…" : "Save As…"; onClicked: root.save(true) }
            Item { Layout.fillWidth: true }
            CheckBox {
                id: wrap
                text: root.chinese ? "自动换行" : "Wrap"
                checked: true
            }
        }
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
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
                font.pixelSize: 16
                textFormat: TextEdit.PlainText
                selectByMouse: true
                persistentSelection: true
                wrapMode: wrap.checked ? TextEdit.Wrap : TextEdit.NoWrap
                Accessible.name: root.chinese ? "文本内容" : "Document text"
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
    }

    FileDialog {
        id: openDialog
        title: root.chinese ? "打开文本" : "Open text file"
        nameFilters: [root.chinese ? "文本文件 (*.txt *.md *.log *.csv *.json *.ini)" : "Text files (*.txt *.md *.log *.csv *.json *.ini)", root.chinese ? "所有文件 (*)" : "All files (*)"]
        onAccepted: root.loadFile(selectedFile)
    }
    FileDialog {
        id: saveDialog
        title: root.chinese ? "保存文本" : "Save text file"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "txt"
        onAccepted: Utilities.saveDocument(selectedFile, editor.text)
    }
    Dialog {
        id: discardDialog
        anchors.centerIn: parent
        modal: true
        title: root.chinese ? "有未保存的更改" : "Unsaved changes"
        standardButtons: Dialog.Discard | Dialog.Cancel
        onDiscarded: {
            const action = root.pendingAction;
            close();
            root.perform(action);
        }
        Label {
            text: root.chinese ? "要放弃这次编辑吗？" : "Discard your edits to this document?"
            padding: 12
        }
    }
}
