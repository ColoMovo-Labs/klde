// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import QtTest
import Owo.Controls
import Owo.Visuals

TestCase {
    id: test
    name: "MaterialFieldAndSlider"
    visible: true
    when: windowShown
    width: 660
    height: 520
    property real backend: 40
    OwoTextField {
        id: field
        x: 40
        y: 30
        width: 500
        objectName: "materialAddress"
        Accessible.name: "Wallpaper address"
        placeholderText: "Local path or https://…"
    }
    OwoSlider {
        id: slider
        x: 40
        y: 130
        width: 500
        Accessible.name: "Volume"
        from: 0
        to: 100
        stepSize: 1
        value: test.backend
        onMoved: test.backend = value
    }
    ColumnLayout {
        id: rows
        x: 40
        y: 230
        width: 380
        spacing: 8
        OwoSwitch {
            id: descriptive
            Layout.fillWidth: true
            text: "A switch with a label that wraps over several lines"
            description: "The description must reserve its complete height, including at 150% text size."
        }
        OwoSwitch {
            id: following
            Layout.fillWidth: true
            text: "Next row"
        }
    }
    SignalSpy {
        id: accepted
        target: field
        signalName: "accepted"
    }
    function init() {
        failOnWarning(/.*/);
        Tokens.textScale = 1;
        Tokens.reducedMotion = true;
        field.enabled = true;
        field.readOnly = false;
        field.text = "";
        slider.enabled = true;
        test.backend = 40;
        accepted.clear();
    }
    function test_textEditingAcceptAndReadOnly() {
        mouseClick(field);
        verify(field.activeFocus);
        keyClick(Qt.Key_A);
        keyClick(Qt.Key_B);
        compare(field.text, "ab");
        keyClick(Qt.Key_Return);
        compare(accepted.count, 1);
        keyClick(Qt.Key_A, Qt.ControlModifier);
        keyClick(Qt.Key_Backspace);
        compare(field.text, "");
        field.readOnly = true;
        keyClick(Qt.Key_C);
        compare(field.text, "");
        compare(field.Accessible.name, "Wallpaper address");
        verify(field.Accessible.readOnly);
        field.enabled = false;
        mouseClick(field);
        keyClick(Qt.Key_D);
        compare(field.text, "");
    }
    function test_sliderPointerKeyboardAndBinding() {
        mouseClick(slider, slider.width * 0.7, slider.height / 2);
        verify(test.backend > 60 && test.backend < 80);
        slider.forceActiveFocus(Qt.TabFocusReason);
        test.backend = 0;
        keyClick(Qt.Key_Right);
        compare(test.backend, 1);
        keyClick(Qt.Key_Left);
        compare(test.backend, 0);
        test.backend = 25;
        compare(slider.value, 25);
        slider.enabled = false;
        mouseClick(slider, 490, 24);
        compare(test.backend, 25);
        compare(slider.Accessible.role, Accessible.Slider);
    }
    function test_descriptionRowsReserveScaledHeight() {
        for (const scale of [1, 1.25, 1.5]) {
            Tokens.textScale = scale;
            wait(30);
            const column = findChild(descriptive, "duxToggleTextColumn");
            verify(column !== null);
            verify(descriptive.implicitHeight >= column.implicitHeight);
            verify(following.y >= descriptive.y + descriptive.height + rows.spacing - 1);
            verify(field.height >= field.font.pixelSize + field.topPadding + field.bottomPadding);
        }
    }
}
