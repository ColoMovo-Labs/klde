// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Visuals

Item {
    id: testRoot
    width: 1920
    height: 1080
    Component {
        id: landscapeComponent
        LockLandscape {
            wallpaperSource: Assets.root + "wallpapers/first-light.svg"
            foregroundSource: Assets.root + "wallpapers/snow-mountains.svg"
            clockFontsRoot: Assets.root + "fonts/"
            timeText: "08:30"
            dateText: "Saturday, October 17"
        }
    }
    TestCase {
        name: "LockLandscape"
        when: windowShown

        function test_mountainsOccludeOnlyPartOfTheClock_data() {
            return [
                {
                    tag: "laptop",
                    width: 1366,
                    height: 768
                },
                {
                    tag: "desktop",
                    width: 1920,
                    height: 1080
                },
                {
                    tag: "reference",
                    width: 1440,
                    height: 900
                }
            ];
        }
        function test_mountainsOccludeOnlyPartOfTheClock(data) {
            const scene = createTemporaryObject(landscapeComponent, testRoot, {
                width: data.width,
                height: data.height,
                depthEnabled: false
            });
            verify(scene !== null);
            tryCompare(findChild(scene, "lockLandscapeBackground"), "status", Image.Ready);
            waitForRendering(scene);
            const plain = grabImage(scene);
            scene.depthEnabled = true;
            tryCompare(scene, "depthActive", true);
            waitForRendering(scene);
            const depth = grabImage(scene);
            const clock = findChild(scene, "lockAmbientClock");
            const position = clock.mapToItem(scene, 0, 0);
            let ink = 0;
            let covered = 0;
            for (let y = Math.max(0, Math.ceil(position.y)); y < Math.min(scene.height, position.y + clock.height); y += 3) {
                for (let x = Math.max(0, Math.ceil(position.x)); x < Math.min(scene.width, position.x + clock.width); x += 3) {
                    if (Qt.colorEqual(plain.pixel(x, y), scene.clockColor)) {
                        ++ink;
                        if (!Qt.colorEqual(plain.pixel(x, y), depth.pixel(x, y)))
                            ++covered;
                    }
                }
            }
            verify(ink > 100, "Clock actually rendered");
            verify(covered > 0, "Mountain overlaps the clock, rather than sitting behind it");
            verify(covered / ink < 0.25, "At least 75% of the clock ink remains visible: " + covered / ink);
        }
        function test_plainFallbackAndNarrowLayout() {
            const scene = createTemporaryObject(landscapeComponent, testRoot, {
                width: 360,
                height: 640,
                foregroundSource: ""
            });
            verify(scene !== null);
            compare(scene.depthActive, false);
            const clock = findChild(scene, "lockAmbientClock");
            verify(clock.width <= scene.width);
            verify(clock.y >= 0);
            const date = findChild(scene, "lockLandscapeDate");
            verify(date.y + date.height < scene.clockInkTop);
            verify(date.y + date.height < scene.height);
        }
        function test_fontPresetsStayWithinTheScreen() {
            const scene = createTemporaryObject(landscapeComponent, testRoot, {
                width: 1366,
                height: 768
            });
            const clock = findChild(scene, "lockAmbientClock");
            const date = findChild(scene, "lockLandscapeDate");
            for (const style of ["android", "condensed", "slender", "geometric", "rounded", "mono"]) {
                scene.clockStyle = style;
                waitForRendering(scene);
                if (style !== "mono")
                    tryCompare(findChild(scene, "lockClockFontLoader"), "status", FontLoader.Ready);
                verify(clock.width <= scene.width);
                verify(scene.clockInkTop > date.y + date.height);
                compare(clock.font.weight, style === "android" ? Font.ExtraBold : style === "slender" ? Font.Light : Font.Bold);
            }
            scene.clockStyle = "custom";
            scene.clockFontSource = "https://example.com/font.ttf";
            compare(scene.customFontAllowed, false);
            verify(!String(scene.selectedFontSource).startsWith("https:"));
        }
        function test_clockHonorsEffectPolicy() {
            const scene = createTemporaryObject(landscapeComponent, testRoot, {
                width: 1440,
                height: 900,
                transparencyEnabled: true
            });
            verify(scene !== null);
            for (const quality of [1, 2, 3]) {
                scene.blurQuality = quality;
                verify(scene.clockOpacity >= 0.86 && scene.clockOpacity < 1);
            }
            scene.blurEnabled = false;
            compare(scene.clockOpacity, 1);
            scene.blurEnabled = true;
            scene.transparencyEnabled = false;
            compare(scene.clockOpacity, 1);
            scene.transparencyEnabled = true;
            scene.blurQuality = 999;
            verify(isFinite(scene.clockOpacity));
            verify(scene.clockOpacity >= 0.86);
        }
        function test_customCanvasLayoutsAndColors() {
            const scene = createTemporaryObject(landscapeComponent, testRoot, {
                width: 1280,
                height: 800,
                clockLayout: "stacked",
                clockAlign: "left",
                clockX: 250,
                clockY: 520,
                clockScale: 130,
                clockWeightOverride: 700,
                clockTracking: 6,
                clockOpacityPercent: 85,
                datePosition: "below",
                clockColorMode: "custom",
                clockCustomColor: "#ffaa33"
            });
            verify(scene !== null);
            const clock = findChild(scene, "lockAmbientClock");
            const date = findChild(scene, "lockLandscapeDate");
            verify(clock !== null && date !== null);
            compare(clock.text, "08\n30");
            compare(clock.font.weight, 700);
            compare(clock.font.letterSpacing, 6);
            compare(clock.opacity, 0.85);
            compare(clock.color, "#ffaa33");
            verify(date.y >= scene.clockInkBottom);
            scene.clockVisible = false;
            compare(clock.visible, false);
            compare(date.visible, false);
        }
    }
}
