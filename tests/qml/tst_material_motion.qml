// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtTest
import KLDE.Shell
import KLDE.Backends

Item {
    id: testRoot
    width: 1440
    height: 900
    Component {
        id: studyComponent
        MaterialStudy {
            width: testRoot.width
            height: testRoot.height
        }
    }
    Component {
        id: surfaceComponent
        Surface {
            width: 200
            height: 80
        }
    }
    Component {
        id: dockItemComponent
        DockItem {
            width: 64
            height: 64
            label: "Application"
        }
    }
    Component {
        id: capsuleComponent
        StatusCapsule {
            width: 200
            height: 48
            label: "Network"
        }
    }

    TestCase {
        name: "MaterialMotion"
        when: windowShown

        function maxProgress(spring) {
            let peak = 0;
            for (let i = 1; i < spring.curve.length; i += 2)
                peak = Math.max(peak, spring.curve[i]);
            return peak;
        }

        function test_springsAreFiniteMonotonicSplines() {
            const springs = [Tokens.springSpatialFast, Tokens.springSpatialMicro, Tokens.springHover, Tokens.springPopup, Tokens.springSpatial, Tokens.springSpatialSlow, Tokens.springEffectsFast, Tokens.springEffects, Tokens.springEffectsSlow];
            for (const spring of springs) {
                verify(spring.duration > 0 && spring.duration < 1000, "spring duration " + spring.duration);
                compare(spring.curve.length % 6, 0);
                // QEasingCurve preallocates ten BezierSpline segments; more corrupts the heap.
                verify(spring.curve.length / 6 <= 10, "at most ten spline segments");
                compare(spring.curve[spring.curve.length - 2], 1);
                compare(spring.curve[spring.curve.length - 1], 1);
                let previous = 0;
                for (let i = 0; i < spring.curve.length; i += 2) {
                    verify(isFinite(spring.curve[i]) && isFinite(spring.curve[i + 1]), "finite spring control points");
                    verify(spring.curve[i] >= previous, "time must not run backwards");
                    previous = spring.curve[i];
                }
            }
        }

        function test_onlyExpressiveSpatialSpringsOvershoot() {
            const level = Tokens.motionLevel;
            Tokens.motionLevel = 2;
            verify(maxProgress(Tokens.springSpatialFast) > 1.02);
            verify(maxProgress(Tokens.springSpatialMicro) < 1.06);
            verify(maxProgress(Tokens.springHover) < 1.04);
            verify(maxProgress(Tokens.springEffects) <= 1.0001);
            Tokens.motionLevel = 1;
            verify(maxProgress(Tokens.springSpatialFast) < 1.01);
            Tokens.motionLevel = 3;
            verify(Tokens.springSpatial.duration < Tokens.springCurve(0.9, 700).duration);
            Tokens.motionLevel = level;
        }

        function test_reducedMotionCollapsesSprings() {
            const reduced = Tokens.reducedMotion;
            Tokens.reducedMotion = true;
            compare(Tokens.springSpatial.duration, 0);
            compare(Tokens.springEffects.duration, 0);
            compare(Tokens.springStagger, 0);
            compare(Tokens.pressScale, 1);
            compare(Tokens.hoverScale, 1);
            compare(Tokens.hoverLift, 0);
            Tokens.reducedMotion = reduced;
        }
        function test_actualDockAndRibbonRetargetAndSettle() {
            const reduced = Tokens.reducedMotion;
            Tokens.reducedMotion = false;
            for (const component of [dockItemComponent, capsuleComponent]) {
                const control = createTemporaryObject(component, testRoot, {
                    x: 100,
                    y: 100
                });
                verify(control !== null);
                mouseMove(testRoot, 1000, 800);
                for (let i = 0; i < 24; i++) {
                    const before = control.scale;
                    control.down = i % 2 === 0;
                    compare(control.scale, before); // Retarget preserves current position.
                    wait(12);
                    verify(control.scale > 0.94 && control.scale < 1.04);
                }
                control.down = false;
                tryCompare(control, "scale", 1, 2500);
                // Color/radius keep their existing finite token animations;
                // the physical scale can settle before those effects do.
                wait(Math.max(Tokens.springEffectsFast.duration, Tokens.springSpatialMicro.duration) + 30);
                const settled = grabImage(control);
                wait(150);
                verify(settled.equals(grabImage(control)));
                control.down = true;
                wait(30);
                Tokens.reducedMotion = true;
                compare(control.scale, 1);
                control.down = false;
                control.destroy();
                Tokens.reducedMotion = false;
            }
            Tokens.reducedMotion = reduced;
        }

        function test_ribbonOnlyTightensCornersOnConnectedSides() {
            const control = createTemporaryObject(capsuleComponent, testRoot, {
                grouped: true
            });
            verify(control !== null);
            const shape = control.background;
            for (const [before, after] of [[false, false], [true, false], [true, true], [false, true]]) {
                control.connectedBefore = before;
                control.connectedAfter = after;
                const left = before ? Tokens.ribbonJoinRadius : shape.radius;
                const right = after ? Tokens.ribbonJoinRadius : shape.radius;
                compare(shape.topLeftRadius, left);
                compare(shape.bottomLeftRadius, left);
                compare(shape.topRightRadius, right);
                compare(shape.bottomRightRadius, right);
            }
            control.down = true;
            tryCompare(shape, "topRightRadius", Tokens.space2);
            compare(shape.topLeftRadius, shape.radius);
            control.down = false;
        }

        function test_materialTiersAreComplete() {
            const keys = ["tint", "blurRadius", "tintOpacity", "saturation", "grain", "rim", "specular", "refraction", "edge", "dispersion", "shadow"];
            for (const tier of ["mica", "acrylic", "glass"]) {
                for (const key of keys)
                    verify(Tokens.materials[tier][key] !== undefined, tier + "." + key);
            }
            verify(Tokens.materials.glass.refraction > 0);
            compare(Tokens.materials.mica.refraction, 0);
            compare(Tokens.materials.acrylic.refraction, 0);
        }

        function test_tieredSurfacesFallBackWithoutGpuEffects() {
            const classic = createTemporaryObject(surfaceComponent, testRoot);
            verify(!classic.tiered);
            for (const tier of ["mica", "acrylic", "glass"]) {
                const surface = createTemporaryObject(surfaceComponent, testRoot, {
                    material: tier
                });
                verify(surface.tiered);
                // The software scene graph used by this test has no shader path.
                compare(surface.materialActive, Shell.blur.ownedContentAvailable && surface.hasBlur);
                verify(Qt.colorEqual(surface.fill, Tokens.materials[tier].tint));
            }
        }

        function test_studyReplaysAndControlsAreKeyboardReachable() {
            const study = createTemporaryObject(studyComponent, testRoot);
            verify(study !== null);
            compare(findChild(study, "materialGlass").material, "glass");
            compare(findChild(study, "materialAcrylic").material, "acrylic");
            compare(findChild(study, "materialMica").material, "mica");
            compare(findChild(study, "materialFallbackNotice").visible, !Shell.blur.ownedContentAvailable);
            const revision = study.revealRevision;
            mouseClick(findChild(study, "materialReplay"));
            compare(study.revealRevision, revision + 1);
            const toggle = findChild(study, "materialExpressiveSwitch");
            verify(toggle.checked);
            mouseClick(toggle);
            verify(!toggle.checked);
            // Re-enter from another control: forceActiveFocus on an already
            // mouse-focused item does not deliver a new keyboard focus event.
            findChild(study, "materialReplay").forceActiveFocus(Qt.TabFocusReason);
            toggle.forceActiveFocus(Qt.TabFocusReason);
            tryCompare(toggle, "activeFocus", true);
            tryCompare(toggle, "visualFocus", true);
            keyClick(Qt.Key_Space);
            verify(toggle.checked);
        }
    }
}
