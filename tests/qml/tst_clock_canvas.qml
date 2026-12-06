// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import KLDE.Shell
import KLDE.Backends

Item {
    id: root
    width: 1280
    height: 820

    Component {
        id: canvasComponent
        ClockCanvasEditor {
            parent: root
        }
    }
    Component {
        id: depthControlsComponent
        WallpaperDepthControls { width: 440 }
    }

    TestCase {
        name: "ClockCanvasEditor"
        when: windowShown

        function cleanup(): void {
            Shell.settings.resetClockCanvas();
            Shell.settings.reset("wallpaper.depthModel");
        }

        function test_depthModelSelectionAndBrushOutline(): void {
            const controls = createTemporaryObject(depthControlsComponent, root);
            verify(controls !== null);
            const model = findChild(controls, "canvasModelSelect");
            const brush = findChild(controls, "wallpaperDepthBrush");
            const dialog = findChild(controls, "wallpaperDepthBrushDialog");
            const stroke = findChild(controls, "wallpaperDepthStroke");
            const generate = findChild(controls, "wallpaperDepthGenerateRegion");
            verify(model && brush && dialog && stroke && generate);
            model.forceActiveFocus();
            keyClick(Qt.Key_Space);
            tryVerify(() => model.popup.opened);
            keyClick(Qt.Key_End);
            keyClick(Qt.Key_Return);
            compare(Shell.settings.values["wallpaper.depthModel"], "isnet-general-use");
            tryCompare(model.popup, "visible", false);
            mouseClick(brush);
            tryVerify(() => dialog.opened && stroke.width > 50 && stroke.height > 50);
            compare(generate.enabled, false);
            mousePress(stroke, stroke.width * 0.25, stroke.height * 0.25);
            mouseMove(stroke, stroke.width * 0.75, stroke.height * 0.75);
            mouseRelease(stroke, stroke.width * 0.75, stroke.height * 0.75);
            tryCompare(generate, "enabled", true);
            verify(Math.abs(dialog.region.x - 0.25) < 0.02);
            verify(Math.abs(dialog.region.width - 0.5) < 0.02);
            dialog.close();
        }

        function test_freeLayoutMovesSingleDigitsAndDateParts(): void {
            const editor = createTemporaryObject(canvasComponent, root);
            verify(editor !== null);
            editor.open();
            tryCompare(editor, "opened", true);
            verify(Shell.settings.setValue("lockscreen.clockLayout", "free"));
            const stage = findChild(editor, "clockCanvasStage");
            const landscape = findChild(editor, "canvasLockLandscape");
            for (let i = 0; i < 9; ++i)
                tryVerify(() => landscape.children.some(child => child.objectName === "clockPart-" + i));
            const part = index => landscape.children.find(child => child.objectName === "clockPart-" + index);
            const before = part(0).x;
            const neighbour = part(1).x;
            const start = part(0).mapToItem(stage, part(0).width / 2, part(0).height / 2);
            mousePress(stage, start.x, start.y);
            mouseMove(stage, start.x - 30, start.y + 40);
            mouseRelease(stage, start.x - 30, start.y + 40);
            tryVerify(() => part(0).x < before - 20);
            compare(part(1).x, neighbour);
            const dateX = part(8).x;
            part(8).forceActiveFocus();
            keyClick(Qt.Key_Right);
            verify(part(8).x > dateX);
            const saved = JSON.parse(Shell.settings.values["lockscreen.clockParts"]);
            verify(saved[0][0] < 325 && saved[0][1] > 225);
            verify(saved[8][0] > 670);
            editor.close();
        }

        function test_interactiveCanvasDragSwitchesAndReset(): void {
            const editor = createTemporaryObject(canvasComponent, root);
            verify(editor !== null);
            editor.open();
            tryCompare(editor, "opened", true);

            const desktopToggle = findChild(editor, "canvasDesktopClockToggle");
            const lockToggle = findChild(editor, "canvasLockClockToggle");
            const dragArea = findChild(editor, "canvasDragArea");
            const stage = findChild(editor, "clockCanvasStage");
            const landscape = findChild(editor, "canvasLockLandscape");
            const snapToggle = findChild(editor, "canvasSnapToggle");
            const gridToggle = findChild(editor, "canvasGridToggle");
            const gridOverlay = findChild(editor, "canvasGridOverlay");
            const alignLeft = findChild(editor, "canvasAlignLeftBtn");
            const alignMiddle = findChild(editor, "canvasAlignMiddleBtn");
            const alignCenterX = findChild(editor, "canvasCenterX");
            verify(desktopToggle !== null && lockToggle !== null && dragArea !== null && stage !== null && landscape !== null);
            verify(snapToggle !== null && gridToggle !== null && gridOverlay !== null);
            verify(alignLeft !== null && alignMiddle !== null && alignCenterX !== null);

            compare(Shell.settings.values["desktop.clockEnabled"], true);
            mouseClick(desktopToggle, desktopToggle.width - 24, desktopToggle.height / 2);
            compare(Shell.settings.values["desktop.clockEnabled"], false);

            // Toggle composition grid
            compare(gridOverlay.visible, false);
            mouseClick(gridToggle);
            compare(gridOverlay.visible, true);

            // Free drag must move BOTH saved coordinates AND rendered clockHitRect even in center alignment
            const beforeX = Shell.settings.values["lockscreen.clockX"];
            const beforeY = Shell.settings.values["lockscreen.clockY"];
            const beforeRectX = landscape.clockHitRect.x;
            const beforeRectY = landscape.clockHitRect.y;
            const sx = dragArea.width * 0.5;
            const sy = dragArea.height * 0.3;
            mousePress(dragArea, sx, sy);
            mouseMove(dragArea, sx - dragArea.width * 0.25, sy + dragArea.height * 0.25);
            mouseRelease(dragArea, sx - dragArea.width * 0.25, sy + dragArea.height * 0.25);
            verify(Shell.settings.values["lockscreen.clockX"] < beforeX);
            verify(Shell.settings.values["lockscreen.clockY"] > beforeY);
            verify(landscape.clockHitRect.x < beforeRectX);
            verify(landscape.clockHitRect.y > beforeRectY);

            // Quick auto-alignment buttons
            mouseClick(alignLeft);
            compare(Shell.settings.values["lockscreen.clockAlign"], "left");
            compare(Shell.settings.values["lockscreen.clockX"], 160);
            mouseClick(alignMiddle);
            compare(Shell.settings.values["lockscreen.clockY"], 500);
            mouseClick(alignCenterX);
            compare(Shell.settings.values["lockscreen.clockAlign"], "center");
            compare(Shell.settings.values["lockscreen.clockX"], 500);

            // Magnetic snap guides engage near targets (e.g. X=500, Y=500)
            mouseClick(alignMiddle);
            const curS = Shell.settings.values["lockscreen.clockX"];
            compare(curS, 500);

            // Keyboard nudge works when canvas stage has focus
            mouseClick(dragArea, dragArea.width * 0.5, dragArea.height * 0.5);
            tryCompare(stage, "activeFocus", true);
            const nudgeStartX = Shell.settings.values["lockscreen.clockX"];
            keyClick(Qt.Key_Right);
            compare(Shell.settings.values["lockscreen.clockX"], nudgeStartX + 10);

            const lockModeBtn = findChild(editor, "canvasModeLock");
            verify(lockModeBtn !== null);
            mouseClick(lockModeBtn);
            compare(editor.lockPreviewMode, true);

            // Toggling lock clock off shows hidden-hint pill with quick re-enable button
            const hiddenHint = findChild(editor, "canvasHiddenHint");
            const hiddenEnable = findChild(editor, "canvasHiddenEnable");
            verify(hiddenHint !== null && hiddenEnable !== null);
            compare(hiddenHint.visible, false);
            mouseClick(lockToggle, lockToggle.width - 24, lockToggle.height / 2);
            compare(Shell.settings.values["lockscreen.clockEnabled"], false);
            compare(hiddenHint.visible, true);
            mouseClick(hiddenEnable);
            compare(Shell.settings.values["lockscreen.clockEnabled"], true);
            compare(hiddenHint.visible, false);

            // Custom clock opacity reveals Auto reset button
            const opacityAutoReset = findChild(editor, "canvasOpacityAutoReset");
            const inspectorScroll = findChild(editor, "canvasInspectorScroll");
            verify(opacityAutoReset !== null && inspectorScroll !== null);
            compare(opacityAutoReset.visible, false);
            Shell.settings.setValue("lockscreen.clockOpacity", 75);
            compare(opacityAutoReset.visible, true);
            const pt = opacityAutoReset.mapToItem(inspectorScroll.contentItem, 0, 0);
            inspectorScroll.contentItem.contentY = Math.max(0, pt.y - inspectorScroll.height / 2);
            tryVerify(() => opacityAutoReset.width > 0 && opacityAutoReset.height > 0);
            mouseClick(opacityAutoReset);
            compare(Shell.settings.values["lockscreen.clockOpacity"], -1);
            compare(opacityAutoReset.visible, false);

            const resetBtn = findChild(editor, "clockCanvasReset");
            verify(resetBtn !== null);
            mouseClick(resetBtn);
            compare(Shell.settings.values["desktop.clockEnabled"], true);
            compare(Shell.settings.values["lockscreen.clockX"], 500);
            compare(Shell.settings.values["lockscreen.clockY"], 225);

            editor.close();
        }
    }
}
