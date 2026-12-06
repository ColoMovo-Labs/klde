// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Controls
import Owo.Visuals

TestCase {
    id: test
    name: "ControlContrast"
    visible: true
    when: windowShown
    width: 720
    height: 420
    OwoButton {
        id: sample
        x: 60
        y: 60
        text: "Contrast sample"
    }
    OwoElevatedButton {
        id: elevated
        x: 350
        y: 60
        text: "Elevated"
    }
    function luminance(color) {
        const c = Qt.color(color);
        const linear = value => value <= 0.04045 ? value / 12.92 : Math.pow((value + 0.055) / 1.055, 2.4);
        return 0.2126 * linear(c.r) + 0.7152 * linear(c.g) + 0.0722 * linear(c.b);
    }
    function ratio(a, b) {
        const x = luminance(a), y = luminance(b);
        return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05);
    }
    function composite(foreground, background) {
        const f = Qt.color(foreground), b = Qt.color(background);
        return Qt.rgba(f.r * f.a + b.r * (1 - f.a), f.g * f.a + b.g * (1 - f.a), f.b * f.a + b.b * (1 - f.a), 1);
    }
    function stateLayer(item) {
        for (const child of item.children) {
            if (child.stateOpacity !== undefined && child.stateColor !== undefined)
                return child;
            const result = stateLayer(child);
            if (result)
                return result;
        }
        return null;
    }
    function actualBackground(control) {
        let background = composite(control.color, Tokens.surfaceContainer);
        const layer = stateLayer(control);
        if (layer) {
            const tint = layer.stateColor;
            background = composite(Qt.rgba(tint.r, tint.g, tint.b, layer.stateOpacity), background);
        }
        const shader = findChild(control, "duxRippleShader");
        if (shader && shader.visible) {
            const tint = shader.rippleCol;
            background = composite(Qt.rgba(tint.x, tint.y, tint.z, tint.w * shader.rippleOpacity), background);
        }
        return background;
    }
    function init() {
        failOnWarning(/.*/);
    }
    function cleanup() {
        Tokens.wallpaperPalette = null;
        Tokens.darkMode = false;
        Tokens.reducedMotion = false;
        Tokens.accentChoice = "auto";
    }
    function test_generatedRolesAndRealControlColors() {
        Tokens.reducedMotion = true;
        Tokens.accentChoice = "auto";
        let minimumText = 100, minimumIndicator = 100;
        for (const fixture of AuditPalettes.cases) {
            Tokens.darkMode = fixture.dark;
            Tokens.wallpaperPalette = fixture.palette;
            const label = fixture.seed + "/" + fixture.scheme + "/" + fixture.dark;
            for (const variant of ["filled", "tonal", "outlined", "text"]) {
                sample.variant = variant;
                sample.danger = false;
                const value = ratio(sample.contentColor, actualBackground(sample));
                minimumText = Math.min(minimumText, value);
                verify(value >= 4.5, label + "/" + variant + " text=" + value);
            }
            const raised = ratio(elevated.contentColor, actualBackground(elevated));
            minimumText = Math.min(minimumText, raised);
            verify(raised >= 4.5, label + "/elevated=" + raised);
            for (const pair of [[ControlTheme.roles.primary, ControlTheme.roles.onPrimary], [ControlTheme.roles.onSurfaceVariant, ControlTheme.roles.surfaceContainerHighest], [ControlTheme.roles.outline, ControlTheme.roles.surface], [sample.focusRingColor, Tokens.surfaceContainer]]) {
                const value = ratio(pair[0], pair[1]);
                minimumIndicator = Math.min(minimumIndicator, value);
                verify(value >= 3, label + "/indicator=" + value);
            }
        }
        console.info("CONTROL_CONTRAST_MINIMA", JSON.stringify({
            normalText: minimumText,
            criticalIndicators: minimumIndicator,
            palettes: AuditPalettes.cases.length
        }));
    }
    function test_gpuRippleCompositedContrast() {
        if (GraphicsInfo.api === GraphicsInfo.Software) {
            skip("Real ripple compositing is verified by material-controls-opengl");
            return;
        }
        Tokens.reducedMotion = false;
        for (const fixture of AuditPalettes.cases) {
            Tokens.darkMode = fixture.dark;
            Tokens.wallpaperPalette = fixture.palette;
            for (const variant of ["filled", "tonal", "outlined", "text"]) {
                sample.variant = variant;
                mouseMove(sample, sample.width / 2, sample.height / 2);
                mousePress(sample);
                wait(20);
                const pressed = ratio(sample.contentColor, actualBackground(sample));
                verify(pressed >= 4.5, fixture.seed + "/" + fixture.scheme + "/" + variant + " ripple=" + pressed);
                mouseRelease(sample);
                const released = ratio(sample.contentColor, actualBackground(sample));
                verify(released >= 4.5, "release=" + released);
            }
        }
    }
    function test_compositedInteractionStates() {
        Tokens.reducedMotion = true;
        for (const fixture of AuditPalettes.cases.filter(value => value.scheme === "tonal-spot" || value.scheme === "expressive")) {
            Tokens.darkMode = fixture.dark;
            Tokens.wallpaperPalette = fixture.palette;
            for (const variant of ["filled", "tonal", "outlined", "text"]) {
                sample.variant = variant;
                mouseMove(sample, sample.width / 2, sample.height / 2);
                tryCompare(sample, "hovered", true);
                verify(ratio(sample.contentColor, actualBackground(sample)) >= 4.5, "hover " + variant);
                mousePress(sample);
                verify(ratio(sample.contentColor, actualBackground(sample)) >= 4.5, "press " + variant);
                mouseRelease(sample);
                sample.forceActiveFocus(Qt.TabFocusReason);
                verify(ratio(sample.contentColor, actualBackground(sample)) >= 4.5, "focus " + variant);
                elevated.forceActiveFocus(Qt.TabFocusReason);
            }
        }
    }
}
