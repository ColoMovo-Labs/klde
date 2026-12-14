// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AppWindow {
    id: root
    width: 400
    height: Calculator.programmer ? 800 : 600
    minimumWidth: 360
    minimumHeight: 480
    visible: true
    title: Calculator.chinese ? "计算器 · owoDE" : "Calculator · owoDE"
    windowColors: Theme.colors
    chinese: Calculator.chinese
    floating: Calculator.floating
    reducedMotion: Calculator.reducedMotion
    palette.window: Theme.colors.surface
    palette.windowText: Theme.colors.textPrimary
    palette.text: Theme.colors.textPrimary
    palette.buttonText: Theme.colors.textPrimary
    palette.button: Theme.colors.surfaceContainer
    palette.base: Theme.colors.surface
    palette.highlight: Theme.colors.primary
    palette.highlightedText: Theme.colors.onPrimary
    font.pixelSize: Theme.textSize
    property string previous: ""
    property bool copiedFlash: false
    readonly property string livePreview: Calculator.error.length === 0 && expression.text.length > 0 && expression.text !== Calculator.result ? Calculator.preview(expression.text) : ""
    function copyWithFeedback(): void {
        if (!Calculator.result.length)
            return;
        Calculator.copyResult();
        copiedFlash = true;
        copyFlashTimer.restart();
    }
    Timer {
        id: copyFlashTimer
        interval: 1400
        onTriggered: root.copiedFlash = false
    }
    function switchMode(programmer: bool): void {
        Calculator.programmer = programmer;
        expression.clear();
        previous = "";
        expression.forceActiveFocus(Qt.TabFocusReason);
    }
    function changeBase(base: int): void {
        if (base === Calculator.base)
            return;
        // Evaluate unfinished input in its original base before converting. On
        // error, keep both the base and the user's expression for correction.
        if (expression.text.length && !Calculator.evaluate(expression.text))
            return;
        Calculator.base = base;
        if (expression.text.length)
            expression.text = Calculator.result;
        previous = "";
        expression.forceActiveFocus(Qt.TabFocusReason);
    }
    function calculate(): void {
        if (Calculator.evaluate(expression.text)) {
            previous = expression.text + " =";
            expression.text = Calculator.result;
            expression.cursorPosition = expression.length;
        }
    }
    function input(key: string): void {
        if (key === "=") {
            calculate();
        } else if (key === "AC" || (key === "C" && !Calculator.programmer)) {
            expression.clear();
            previous = "";
            Calculator.clear();
        } else if (key === "⌫") {
            Calculator.clear();
            if (expression.selectedText.length)
                expression.remove(expression.selectionStart, expression.selectionEnd);
            else if (expression.cursorPosition > 0)
                expression.remove(expression.cursorPosition - 1, expression.cursorPosition);
        } else {
            Calculator.clear();
            if (expression.selectedText.length)
                expression.remove(expression.selectionStart, expression.selectionEnd);
            expression.insert(expression.cursorPosition, key);
        }
    }
    Shortcut {
        sequence: "Ctrl+Shift+C"
        enabled: Calculator.result.length > 0
        onActivated: root.copyWithFeedback()
    }
    Shortcut {
        sequence: "Ctrl+H"
        onActivated: historyPopup.opened ? historyPopup.close() : historyPopup.open()
    }
    Flickable {
        id: scroller
        anchors.fill: parent
        contentWidth: width
        contentHeight: form.height + Theme.margin * 2
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        clip: true
        ColumnLayout {
            id: form
            x: Theme.margin
            y: Theme.margin
            width: scroller.width - Theme.margin * 2
            height: Math.max(implicitHeight, scroller.height - Theme.margin * 2)
            spacing: Theme.space
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: Calculator.chinese ? "计算器" : "Calculator"
                    color: Theme.colors.textPrimary
                    font.pixelSize: Theme.textSize * 1.5
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }
                ComboBox {
                    objectName: "calculatorMode"
                    model: Calculator.chinese ? ["普通", "程序员"] : ["Basic", "Programmer"]
                    currentIndex: Calculator.programmer ? 1 : 0
                    Accessible.name: Calculator.chinese ? "计算模式" : "Calculator mode"
                    onActivated: root.switchMode(currentIndex === 1)
                }
                ToolButton {
                    objectName: "calculatorHistoryButton"
                    text: Calculator.chinese ? "历史" : "History"
                    enabled: Calculator.history.length > 0
                    Accessible.name: Calculator.chinese ? "计算历史" : "Calculation history"
                    onClicked: historyPopup.open()
                }
                ToolButton {
                    text: "ⓘ"
                    Accessible.name: Calculator.chinese ? "关于与开源许可" : "About and open-source licenses"
                    onClicked: about.open()
                }
            }
            Item {
                Layout.fillHeight: true
                visible: !Calculator.programmer
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.space
                Label {
                    objectName: "calculatorPreview"
                    Layout.fillWidth: true
                    text: root.livePreview.length ? ("= " + root.livePreview) : root.previous
                    textFormat: Text.PlainText
                    color: root.livePreview.length ? Theme.colors.primary : Theme.colors.textSecondary
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideMiddle
                }
                Button {
                    objectName: "calculatorCopyResult"
                    visible: Calculator.result.length > 0
                    text: root.copiedFlash ? (Calculator.chinese ? "已复制 ✓" : "Copied ✓")
                                           : (Calculator.chinese ? "复制结果" : "Copy result")
                    onClicked: {
                        root.copyWithFeedback();
                        expression.forceActiveFocus();
                    }
                }
            }
            TextField {
                id: expression
                objectName: "calculatorExpression"
                Layout.fillWidth: true
                implicitHeight: Theme.margin * 3
                font.pixelSize: Theme.textSize * 2
                color: Theme.colors.textPrimary
                placeholderTextColor: Theme.colors.textSecondary
                leftPadding: Theme.space * 2
                rightPadding: Theme.space * 2
                selectionColor: Theme.colors.primaryContainer
                selectedTextColor: Theme.colors.textPrimary
                horizontalAlignment: TextInput.AlignRight
                placeholderText: "0"
                maximumLength: Calculator.programmer ? 512 : 256
                selectByMouse: true
                persistentSelection: true
                focus: true
                Accessible.name: Calculator.chinese ? "算式" : "Expression"
                onTextEdited: Calculator.clear()
                Keys.onReturnPressed: root.calculate()
                Keys.onEnterPressed: root.calculate()
                Keys.onEscapePressed: root.input("AC")
                background: Rectangle {
                    radius: Theme.keyRadius
                    color: Theme.colors.surface
                    border.width: expression.activeFocus ? 2 : 1
                    border.color: expression.activeFocus ? Theme.colors.primary : Theme.colors.outline
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.minimumHeight: Theme.margin
                text: Calculator.error
                color: Calculator.dark ? "#ffb4ab" : "#a92d2d"
                wrapMode: Text.WordWrap
                Accessible.role: Accessible.AlertMessage
            }
            ProgrammerPanel {
                visible: Calculator.programmer
                Layout.fillWidth: true
                onBaseRequested: base => root.changeBase(base)
            }
            GridLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 260
                Layout.preferredHeight: Calculator.programmer ? 320 : root.height * 0.53
                columns: Calculator.programmer ? 6 : 4
                rowSpacing: Theme.space
                columnSpacing: Theme.space
                Repeater {
                    model: Calculator.programmer ? ["A", "B", "C", "D", "E", "F", "AC", "⌫", "(", ")", "%", "÷", "7", "8", "9", "<<", ">>", "×", "4", "5", "6", "&", "|", "−", "1", "2", "3", "^", "~", "+", "0", "="] : ["C", "⌫", "%", "÷", "7", "8", "9", "×", "4", "5", "6", "−", "1", "2", "3", "+", "(", "0", ".", ")", "="]
                    delegate: Button {
                        id: keyButton
                        required property string modelData
                        objectName: "calculatorKey-" + modelData
                        readonly property bool primary: modelData === "="
                        readonly property bool operation: ["AC", "⌫", "%", "÷", "×", "−", "+", "(", ")", "<<", ">>", "&", "|", "^", "~"].indexOf(modelData) >= 0 || (!Calculator.programmer && modelData === "C")
                        readonly property int digit: "0123456789ABCDEF".indexOf(modelData)
                        enabled: !Calculator.programmer || digit < 0 || digit < Calculator.base
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.columnSpan: primary ? (Calculator.programmer ? 5 : 4) : 1
                        text: modelData
                        Accessible.name: modelData === "⌫" ? (Calculator.chinese ? "退格" : "Backspace") : modelData === "AC" || (!Calculator.programmer && modelData === "C") ? (Calculator.chinese ? "清空" : "Clear") : modelData === "<<" ? (Calculator.chinese ? "左移" : "Shift left") : modelData === ">>" ? (Calculator.chinese ? "逻辑右移" : "Logical shift right") : modelData
                        onClicked: {
                            root.input(modelData);
                            if (!visualFocus)
                                expression.forceActiveFocus(Qt.MouseFocusReason);
                        }
                        contentItem: Text {
                            text: keyButton.text
                            color: keyButton.primary ? Theme.colors.onPrimary : keyButton.operation ? Theme.colors.primary : Theme.colors.textPrimary
                            font.pixelSize: Theme.textSize * 1.25
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            opacity: keyButton.enabled ? 1 : 0.38
                        }
                        background: Rectangle {
                            color: keyButton.primary ? Theme.colors.primary : keyButton.down || keyButton.hovered ? Theme.colors.primaryContainer : keyButton.operation ? Theme.colors.surfaceContainer : Theme.colors.surface
                            radius: keyButton.down ? 12 : keyButton.primary || !keyButton.operation ? Math.min(width, height) / 2 : keyButton.hovered ? 22 : Theme.keyRadius
                            border.width: keyButton.visualFocus ? 2 : 0
                            border.color: Theme.colors.textPrimary
                            Behavior on radius {
                                NumberAnimation {
                                    duration: Theme.motion
                                    easing.type: Easing.OutCubic
                                }
                            }
                            Behavior on color {
                                ColorAnimation {
                                    duration: Theme.motion
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    Popup {
        id: historyPopup
        anchors.centerIn: parent
        width: root.width - Theme.margin * 2
        height: Math.min(380, root.height - Theme.margin * 4)
        padding: Theme.margin
        modal: true
        focus: true
        contentItem: ColumnLayout {
            spacing: Theme.space
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: Calculator.chinese ? "本次计算历史（仅存内存）" : "Session history (in memory only)"
                    font.weight: Font.DemiBold
                    color: Theme.colors.textPrimary
                }
                Button {
                    text: Calculator.chinese ? "清空" : "Clear"
                    enabled: Calculator.history.length > 0
                    onClicked: {
                        Calculator.clearHistory();
                        historyPopup.close();
                    }
                }
            }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 6
                model: Calculator.history
                ScrollBar.vertical: ScrollBar {}
                delegate: ItemDelegate {
                    id: historyItem
                    required property var modelData
                    width: ListView.view ? ListView.view.width : 280
                    contentItem: ColumnLayout {
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: String(historyItem.modelData.expression) + " ="
                            color: Theme.colors.textSecondary
                            elide: Text.ElideMiddle
                            font.pixelSize: Theme.textSize * 0.9
                        }
                        Label {
                            Layout.fillWidth: true
                            text: String(historyItem.modelData.result)
                            color: Theme.colors.textPrimary
                            font.weight: Font.DemiBold
                            font.pixelSize: Theme.textSize * 1.15
                            elide: Text.ElideRight
                        }
                    }
                    onClicked: {
                        const targetProg = Boolean(modelData.programmer);
                        if (Calculator.programmer !== targetProg)
                            root.switchMode(targetProg);
                        if (targetProg)
                            Calculator.base = Number(modelData.base);
                        expression.text = String(modelData.result);
                        expression.cursorPosition = expression.length;
                        root.previous = String(modelData.expression) + " =";
                        historyPopup.close();
                        expression.forceActiveFocus();
                    }
                }
            }
        }
    }
    Popup {
        id: about
        anchors.centerIn: parent
        width: root.width - Theme.margin * 2
        padding: Theme.margin
        modal: true
        focus: true
        contentItem: ColumnLayout {
            Accessible.role: Accessible.Dialog
            Accessible.name: Calculator.chinese ? "关于计算器" : "About Calculator"
            spacing: Theme.space * 2
            Label {
                text: Calculator.chinese ? "关于计算器" : "About Calculator"
                color: Theme.colors.textPrimary
                font.bold: true
            }
            Label {
                Layout.fillWidth: true
                text: (Calculator.chinese ? "owoDE 主题化的 Lingmo Calculator 引擎移植。\n\n" : "An owoDE-themed port of the Lingmo Calculator engine.\n\n") + "LingmoOS Contributors (programmer engine)\nLingmoOS / CuteOS · revenmartin\nSpeedCrunch · Ariya Hidayat\nGNU bc · Free Software Foundation / Philip A. Nelson\n\nGPL-3.0-or-later\n/usr/share/doc/owode-calculator/source"
                wrapMode: Text.WordWrap
                color: Theme.colors.textPrimary
            }
            Button {
                text: Calculator.chinese ? "关闭" : "Close"
                onClicked: about.close()
                Layout.alignment: Qt.AlignRight
            }
        }
        background: Rectangle {
            radius: Theme.keyRadius
            color: Theme.colors.surfaceElevated
            border.color: Theme.colors.outline
        }
    }
}
