// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Owo.Formula 1.0

Item {
    id: root
    property string history: ""
    property bool completed: false
    property bool showError: false
    function focusInput() {
        display.forceActiveFocus();
    }
    function calculate() {
        var source = display.text;
        var value = CalcBridge.evalBasicExpression(source);
        showError = !value.length;
        if (value.length) {
            history = source + " =";
            display.text = value;
            display.cursorPosition = display.length;
            completed = true;
        }
    }
    function key(value) {
        if (value === "=") {
            calculate();
            return;
        }
        showError = false;
        if (value === "C") {
            display.text = "0";
            history = "";
            completed = false;
            CalcBridge.evalBasicExpression("0");
            return;
        }
        if (value === "⌫") {
            if (display.selectedText.length)
                display.remove(display.selectionStart, display.selectionEnd);
            else if (display.cursorPosition > 0)
                display.remove(display.cursorPosition - 1, display.cursorPosition);
            completed = false;
        } else {
            if ((completed || display.text === "0") && /^[0-9.]$/.test(value))
                display.clear();
            if (display.selectedText.length) {
                var start = display.selectionStart;
                display.remove(start, display.selectionEnd);
                display.cursorPosition = start;
            }
            display.insert(display.cursorPosition, value);
            completed = false;
        }
        display.forceActiveFocus();
    }
    Component.onCompleted: focusInput()
    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 130
            radius: 16
            color: Theme.surface
            border.color: Theme.outline
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 8
                Item {
                    Layout.fillHeight: true
                }
                Label {
                    Layout.fillWidth: true
                    text: root.history
                    textFormat: Text.PlainText
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideLeft
                    color: Theme.secondary
                    font.pixelSize: 16
                }
                TextField {
                    id: display
                    objectName: "basicExpression"
                    Layout.fillWidth: true
                    text: "0"
                    placeholderText: "0"
                    maximumLength: 256
                    font.pixelSize: 38
                    selectByMouse: true
                    horizontalAlignment: TextInput.AlignRight
                    color: Theme.text
                    placeholderTextColor: Theme.secondary
                    Accessible.name: Theme.t("Expression and result", "算式与结果")
                    background: Item {}
                    onTextEdited: {
                        root.completed = false;
                        root.showError = false;
                    }
                    Keys.onReturnPressed: root.calculate()
                    Keys.onEnterPressed: root.calculate()
                    Keys.onEscapePressed: root.key("C")
                    Keys.onPressed: function (event) {
                        if (event.key === Qt.Key_Equal) {
                            root.calculate();
                            event.accepted = true;
                        } else if (root.completed && !(event.modifiers & (Qt.ControlModifier | Qt.MetaModifier)) && /^[0-9.]$/.test(event.text)) {
                            display.clear();
                            root.completed = false;
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 20
                    text: root.showError ? CalcBridge.basicError : ""
                    color: Theme.error
                    wrapMode: Text.WordWrap
                    font.pixelSize: 12
                    Accessible.role: Accessible.AlertMessage
                }
            }
        }
        GridLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(280, root.height * 0.59)
            columns: 4
            rowSpacing: 10
            columnSpacing: 10
            Repeater {
                model: ["C", "⌫", "%", "÷", "7", "8", "9", "×", "4", "5", "6", "−", "1", "2", "3", "+", "0", ".", "="]
                delegate: CalcButton {
                    required property string modelData
                    objectName: "basicKey-" + modelData
                    text: modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.columnSpan: modelData === "0" ? 2 : 1
                    emphasis: modelData === "="
                    tonal: ["C", "⌫", "%", "÷", "×", "−", "+"].indexOf(modelData) >= 0
                    font.pixelSize: 22
                    Accessible.name: modelData === "⌫" ? Theme.t("Backspace", "退格") : modelData === "C" ? Theme.t("Clear", "清空") : modelData
                    onClicked: root.key(modelData)
                }
            }
        }
    }
}
