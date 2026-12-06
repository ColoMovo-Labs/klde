// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Visuals
import ".."

TestCase {
    id: test
    name: "M3ShapesMotion"
    visible: true
    when: windowShown
    width: 1000
    height: 460
    MorphPanel {
        id: panel
        width: test.width
        y: 20
    }
    function init() {
        failOnWarning(/.*/);
        Tokens.reducedMotion = false;
        panel.reset();
    }
    function capture(name) {
        if (AuditOutputDirectory.length)
            grabImage(panel).save(AuditOutputDirectory + "/" + name + ".png");
    }
    function test_continuousInterruptAndReverse() {
        verify(panel.rendererSupported);
        const initial = grabImage(panel);
        capture("morph-start");
        panel.goToEnd(true);
        wait(90);
        verify(panel.progress > 0 && panel.progress < 1);
        const middle = panel.progress;
        const intermediate = grabImage(panel);
        verify(!initial.equals(intermediate));
        capture("morph-middle");
        panel.goToEnd(false);
        compare(panel.progress, middle);
        tryCompare(panel, "settled", true, 3000);
        compare(panel.progress, 0);
        panel.goToEnd(true);
        tryCompare(panel, "settled", true, 3000);
        compare(panel.progress, 1);
        const finalImage = grabImage(panel);
        verify(!initial.equals(finalImage));
        capture("morph-end");
        wait(150);
        verify(finalImage.equals(grabImage(panel)));
    }
    function test_frequentSwitchesAndBounds() {
        for (let i = 0; i < 30; i++) {
            const before = panel.progress;
            panel.goToEnd(i % 2 === 0);
            compare(panel.progress, before);
            wait(12);
            verify(panel.progress >= 0 && panel.progress <= 1);
            for (const shape of panel.samples) {
                const bounds = shape.pathBounds();
                verify(bounds.x >= -1 && bounds.y >= -1);
                verify(bounds.x + bounds.width <= shape.width + 1);
                verify(bounds.y + bounds.height <= shape.height + 1);
            }
        }
        panel.goToEnd(true);
        tryCompare(panel, "settled", true, 3000);
        compare(panel.progress, 1);
    }
    function test_reducedMotionDuringTransition() {
        panel.goToEnd(true);
        wait(60);
        Tokens.reducedMotion = true;
        compare(panel.settled, true);
        compare(panel.progress, 1);
        panel.goToEnd(false);
        compare(panel.progress, 0);
        compare(panel.settled, true);
        const still = grabImage(panel);
        wait(150);
        verify(still.equals(grabImage(panel)));
    }
}
