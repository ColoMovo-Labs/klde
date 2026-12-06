// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    signal baseRequested(int base)
    spacing: 4
    RowLayout {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: [16, 10, 8, 2]
            delegate: Button {
                id: baseButton
                required property int modelData
                readonly property bool selected: Calculator.base === modelData
                objectName: "calculatorBase-" + modelData
                Layout.fillWidth: true
                implicitHeight: 32
                text: ({
                        16: "HEX",
                        10: "DEC",
                        8: "OCT",
                        2: "BIN"
                    })[modelData]
                Accessible.checkable: true
                Accessible.checked: selected
                Accessible.name: (Calculator.chinese ? "进制 " : "Base ") + modelData
                onClicked: root.baseRequested(modelData)
                background: Rectangle {
                    radius: Theme.keyRadius
                    color: baseButton.selected ? Theme.colors.primaryContainer : Theme.colors.surface
                    border.width: baseButton.visualFocus ? 2 : 0
                    border.color: Theme.colors.primary
                }
            }
        }
    }
    Label {
        Layout.fillWidth: true
        font.pixelSize: 12
        color: Theme.colors.textSecondary
        text: Calculator.chinese ? "无符号 64 位 · 超出按 2⁶⁴ 回绕" : "Unsigned 64-bit · arithmetic wraps at 2⁶⁴"
        wrapMode: Text.WordWrap
    }
    Repeater {
        model: ["HEX", "DEC", "OCT", "BIN"]
        delegate: RowLayout {
            id: conversionRow
            required property string modelData
            required property int index
            Layout.fillWidth: true
            spacing: Theme.space
            Label {
                text: conversionRow.modelData
                color: Theme.colors.textSecondary
                font.pixelSize: 12
                Layout.preferredWidth: 32
            }
            TextField {
                objectName: "calculatorConversion-" + conversionRow.modelData
                Layout.fillWidth: true
                implicitHeight: 24
                padding: 0
                readOnly: true
                selectByMouse: true
                font.family: "monospace"
                font.pixelSize: 12
                text: Calculator.conversions[conversionRow.index]
                placeholderText: "—"
                color: Theme.colors.textPrimary
                selectionColor: Theme.colors.primaryContainer
                selectedTextColor: Theme.colors.textPrimary
                Accessible.name: (Calculator.chinese ? "结果 " : "Result in ") + conversionRow.modelData
                background: Item {}
            }
        }
    }
}
