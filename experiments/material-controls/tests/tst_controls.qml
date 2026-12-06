// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Controls
import Owo.Visuals
import Owo.Vendor.Dux.Common as Dux

TestCase {
    id: test
    name: "MaterialControls"
    when: windowShown
    visible: true
    width: 700
    height: 500
    property int clicks: 0
    property int requests: 0
    property bool backend: false
    OwoButton {
        id: button
        x: 40
        y: 40
        text: "Apply"
        onClicked: test.clicks++
    }
    OwoSwitch {
        id: toggle
        x: 40
        y: 130
        width: 320
        text: "Sample"
        checked: test.backend
        onToggled: checked => {
            test.requests++;
            test.backend = checked;
        }
    }
    OwoSelect {
        id: select
        x: 40
        y: 230
        width: 300
        model: ["Snow", "Custom", "Quiet"]
    }
    SignalSpy {
        id: activated
        target: select
        signalName: "activated"
    }
    function init() {
        failOnWarning(/.*/);
        button.enabled = true;
        toggle.enabled = true;
        test.clicks = 0;
        test.requests = 0;
        test.backend = false;
        Tokens.wallpaperPalette = null;
        Tokens.darkMode = false;
        Tokens.reducedMotion = false;
        Tokens.textScale = 1;
        select.currentIndex = 0;
        activated.clear();
        select.popup.close();
        tryCompare(select.popup, "visible", false);
    }
    function test_buttonPointerAndDisabled() {
        mouseClick(button);
        compare(test.clicks, 1);
        button.enabled = false;
        mouseClick(button);
        compare(test.clicks, 1);
    }
    function test_hoverAndPressed() {
        mouseMove(button, button.width / 2, button.height / 2);
        tryCompare(button, "hovered", true);
        mousePress(button);
        compare(button.pressed, true);
        tryCompare(button, "pressProgress", 1);
        mouseRelease(button);
        tryCompare(button, "pressProgress", 0);
        compare(test.clicks, 1);
    }
    function test_focusAndInterruptedInput() {
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        toggle.forceActiveFocus(Qt.TabFocusReason);
        verify(!button.activeFocus);
        for (let i = 0; i < 20; i++) {
            mousePress(button);
            wait(4);
            mouseRelease(button);
        }
        compare(test.clicks, 20);
        tryCompare(button, "pressProgress", 0);
        tryCompare(button, "radius", button.restRadius);
        for (let i = 0; i < 20; i++)
            mouseClick(toggle, toggle.width - 28, toggle.height / 2);
        compare(test.requests, 20);
        compare(toggle.checked, false);
        // The spring must stop; a stable shape is required at idle.
        wait(800);
        const before = grabImage(toggle);
        wait(150);
        const after = grabImage(toggle);
        verify(before.equals(after));
    }
    function test_accessibleSemantics() {
        compare(button.Accessible.role, Accessible.Button);
        verify(button.Accessible.focusable);
        compare(toggle.Accessible.role, Accessible.CheckBox);
        compare(toggle.Accessible.name, "Sample");
        compare(toggle.Accessible.checked, false);
        test.backend = true;
        compare(toggle.Accessible.checked, true);
        toggle.enabled = false;
        verify(!toggle.Accessible.focusable);
    }
    function test_softwarePressedStateRemainsVisible() {
        if (GraphicsInfo.api !== GraphicsInfo.Software) {
            skip("Software fallback is verified by material-controls-interaction");
            return;
        }
        mousePress(button);
        const layer = findChild(button, "duxStateLayer");
        const rectangle = findChild(button, "duxStateLayerRect");
        verify(layer !== null && rectangle !== null);
        compare(layer.rippleDrawsPress, false);
        compare(layer.stateOpacity, 0.1);
        tryVerify(() => rectangle.color.a > 0.09);
        const image = grabImage(rectangle);
        verify(image.alpha(Math.floor(image.width / 2), Math.floor(image.height / 2)) > 0);
        compare(findChild(button, "duxRippleShader"), null);
        mouseRelease(button);
    }
    function test_shaderRippleAndReducedInterrupt() {
        if (GraphicsInfo.api === GraphicsInfo.Software) {
            skip("Real shader is verified in material-controls-opengl");
            return;
        }
        mousePress(button);
        compare(button.pressed, true);
        wait(80);
        const ripple = findChild(button, "duxRipple");
        const shader = findChild(button, "duxRippleShader");
        verify(ripple !== null);
        verify(shader !== null);
        // Qt 6.8's shader-info cache hit does not update manager status.
        // Validate actual shader output rather than trusting that metadata.
        verify(shader.status !== ShaderEffect.Error);
        const pixels = grabImage(shader);
        verify(pixels.width > 0 && pixels.height > 0);
        verify(pixels.alpha(Math.floor(pixels.width / 2), Math.floor(pixels.height / 2)) > 0);
        if (AuditOutputDirectory.length)
            pixels.save(AuditOutputDirectory + "/ripple-shader-output.png");
        Tokens.reducedMotion = true;
        compare(ripple.animating, false);
        mouseRelease(button);
        tryCompare(button, "pressProgress", 0);
        wait(50);
        const still = grabImage(button);
        wait(150);
        verify(still.equals(grabImage(button)));
    }
    function test_buttonKeyboard() {
        button.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(test.clicks, 1);
        keyClick(Qt.Key_Return);
        compare(test.clicks, 2);
    }
    function test_controlledSwitch() {
        mouseClick(toggle, toggle.width - 28, toggle.height / 2);
        compare(test.requests, 1);
        compare(test.backend, true);
        compare(toggle.checked, true);
        test.backend = false;
        compare(toggle.checked, false);
        toggle.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(test.requests, 2);
        compare(test.backend, true);
        toggle.enabled = false;
        mouseClick(toggle);
        compare(test.requests, 2);
    }
    function test_selectKeyboardActivation() {
        select.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Down);
        compare(select.currentIndex, 1);
        compare(activated.count, 1);
        keyClick(Qt.Key_Space);
        tryCompare(select.popup, "opened", true);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Return);
        tryCompare(select.popup, "opened", false);
        compare(select.currentIndex, 2);
        compare(activated.count, 2);
    }
    function test_selectEscapePreservesState() {
        select.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        tryCompare(select.popup, "opened", true);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Escape);
        tryCompare(select.popup, "visible", false);
        compare(select.currentIndex, 0);
        compare(activated.count, 0);
    }
    function test_liveThemeAndReducedMotion() {
        compare(Dux.Style.primary.toString(), Tokens.primary.toString());
        compare(Dux.Style.onPrimary.toString(), Tokens.textOnPrimary.toString());
        compare(Dux.Style.onSecondaryContainer.toString(), (Tokens.monetPalette.onSecondaryContainer || Tokens.textPrimary).toString());
        compare(Dux.Style.onSurface.toString(), Tokens.textPrimary.toString());
        Tokens.darkMode = true;
        compare(Dux.Style.primary.toString(), Tokens.primary.toString());
        compare(Dux.Style.onPrimary.toString(), Tokens.textOnPrimary.toString());
        compare(Dux.Style.onSecondaryContainer.toString(), (Tokens.monetPalette.onSecondaryContainer || Tokens.textPrimary).toString());
        Tokens.reducedMotion = true;
        compare(Dux.Style.reduceMotion, true);
        compare(Dux.Style.springMotionDisabled, true);
        compare(Dux.Style.enableRippleEffects, false);
        compare(select.popup.enter.enabled, false);
        compare(select.popup.exit.enabled, false);
        mouseClick(toggle, toggle.width - 28, toggle.height / 2);
        compare(toggle.checked, true);
        // External settings changes still flow into the same control after input.
        test.backend = false;
        compare(toggle.checked, false);
        Tokens.textScale = 1.5;
        compare(button.labelSize, Tokens.body.pixelSize);
    }
}
