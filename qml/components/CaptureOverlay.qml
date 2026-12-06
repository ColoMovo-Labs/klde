// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

Item {
    id: root
    objectName: "captureOverlay"
    property Item captureTarget: null
    property bool active: false
    property bool regionMode: true
    property bool hasUserSelection: false
    property real selX: 0
    property real selY: 0
    property real selW: 0
    property real selH: 0
    property bool selecting: false
    property bool movingSelection: false
    property real dragStartX: 0
    property real dragStartY: 0
    property real moveOffsetX: 0
    property real moveOffsetY: 0
    property bool capturingFrame: false
    visible: active
    anchors.fill: parent
    z: 95
    focus: active

    function resetDefaultSelection(): void {
        const hostW = root.width > 0 ? root.width : (parent && parent.width > 0 ? parent.width : Tokens.previewWidth);
        const hostH = root.height > 0 ? root.height : (parent && parent.height > 0 ? parent.height : Tokens.previewHeight);
        const w = Math.max(280, Math.round(hostW * 0.48));
        const h = Math.max(200, Math.round(hostH * 0.44));
        selX = Math.round((hostW - w) / 2);
        selY = Math.round((hostH - h) / 2);
        selW = w;
        selH = h;
    }

    function clampSelection(): void {
        const hostW = root.width > 0 ? root.width : Tokens.previewWidth;
        const hostH = root.height > 0 ? root.height : Tokens.previewHeight;
        selW = Math.max(24, Math.min(hostW, selW));
        selH = Math.max(24, Math.min(hostH, selH));
        selX = Math.max(0, Math.min(hostW - selW, selX));
        selY = Math.max(0, Math.min(hostH - selH, selY));
    }

    onWidthChanged: if (active && !hasUserSelection && width > 0)
        resetDefaultSelection()
    onHeightChanged: if (active && !hasUserSelection && height > 0)
        resetDefaultSelection()

    function openOverlay(): void {
        hasUserSelection = false;
        regionMode = true;
        active = true;
        resetDefaultSelection();
        Qt.callLater(() => {
            if (active && !hasUserSelection)
                resetDefaultSelection();
        });
        forceActiveFocus();
    }

    function closeOverlay(): void {
        active = false;
        selecting = false;
        movingSelection = false;
        capturingFrame = false;
        Shell.screenshot.clearFrozenFrame();
    }

    function commitCapture(copyClipboard: bool): void {
        const rx = regionMode ? Math.max(0, Math.round(selX)) : 0;
        const ry = regionMode ? Math.max(0, Math.round(selY)) : 0;
        const rw = regionMode ? Math.max(8, Math.round(selW)) : Math.round(root.width);
        const rh = regionMode ? Math.max(8, Math.round(selH)) : Math.round(root.height);

        if (Shell.screenshot.hasFrozenFrame) {
            const ok = Shell.screenshot.commitFrozenCapture(rx, ry, rw, rh, root.width, root.height, regionMode, copyClipboard);
            const saved = Shell.screenshot.lastSavedPath;
            closeOverlay();
            if (ok)
                Shell.showNotice(I18n.t(copyClipboard ? "yunshuang.screenshot.copied" : "yunshuang.screenshot.saved").arg(saved));
            return;
        }

        if (!captureTarget) {
            closeOverlay();
            return;
        }

        const rawDpr = root.Window.window ? root.Window.window.devicePixelRatio : 1.0;
        const dpr = Number.isFinite(rawDpr) && rawDpr > 0 ? rawDpr : 1.0;
        const finalPath = Shell.screenshotSavePath();
        const tmpPath = finalPath + ".tmp.png";
        capturingFrame = true;
        Qt.callLater(() => {
            captureTarget.grabToImage(result => {
                let ok = regionMode ? result.saveToFile(tmpPath) : result.saveToFile(finalPath);
                if (ok && regionMode)
                    ok = Shell.cropScreenshotFile(tmpPath, finalPath, rx, ry, rw, rh, dpr);
                if (ok && copyClipboard)
                    Shell.copyScreenshotFile(finalPath);
                capturingFrame = false;
                closeOverlay();
                if (ok)
                    Shell.showNotice(I18n.t(copyClipboard ? "yunshuang.screenshot.copied" : "yunshuang.screenshot.saved").arg(finalPath));
            });
        });
    }

    Keys.onEscapePressed: closeOverlay()
    Keys.onReturnPressed: commitCapture(false)
    Keys.onEnterPressed: commitCapture(false)
    Keys.onPressed: event => {
        if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_C) {
            commitCapture(true);
            event.accepted = true;
        } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_S) {
            commitCapture(false);
            event.accepted = true;
        } else if (regionMode && (event.key === Qt.Key_Left || event.key === Qt.Key_Right || event.key === Qt.Key_Up || event.key === Qt.Key_Down)) {
            const step = (event.modifiers & Qt.ShiftModifier) ? 10 : 1;
            hasUserSelection = true;
            if (event.key === Qt.Key_Left)
                selX -= step;
            else if (event.key === Qt.Key_Right)
                selX += step;
            else if (event.key === Qt.Key_Up)
                selY -= step;
            else if (event.key === Qt.Key_Down)
                selY += step;
            clampSelection();
            event.accepted = true;
        }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: root.closeOverlay()
    }

    // Frozen desktop backdrop from KWin 6 ScreenShot2 when running natively.
    Image {
        anchors.fill: parent
        visible: Shell.screenshot.hasFrozenFrame
        source: Shell.screenshot.frozenSource
        fillMode: Image.Stretch
        cache: false
        asynchronous: false
        smooth: true
        Accessible.ignored: true
    }

    Item {
        anchors.fill: parent
        visible: !root.capturingFrame

        // Four-quadrant dim scrim around the active selection rectangle.
        Rectangle {
            visible: root.regionMode
            x: 0
            y: 0
            width: parent.width
            height: Math.max(0, root.selY)
            color: Qt.rgba(0, 0, 0, 0.44)
        }
        Rectangle {
            visible: root.regionMode
            x: 0
            y: root.selY + root.selH
            width: parent.width
            height: Math.max(0, parent.height - y)
            color: Qt.rgba(0, 0, 0, 0.44)
        }
        Rectangle {
            visible: root.regionMode
            x: 0
            y: root.selY
            width: Math.max(0, root.selX)
            height: root.selH
            color: Qt.rgba(0, 0, 0, 0.44)
        }
        Rectangle {
            visible: root.regionMode
            x: root.selX + root.selW
            y: root.selY
            width: Math.max(0, parent.width - x)
            height: root.selH
            color: Qt.rgba(0, 0, 0, 0.44)
        }

        // Drag anywhere outside the toolbar to define a fresh selection rectangle.
        MouseArea {
            anchors.fill: parent
            enabled: root.regionMode
            cursorShape: Qt.CrossCursor
            onPressed: mouse => {
                root.hasUserSelection = true;
                root.selecting = true;
                root.dragStartX = mouse.x;
                root.dragStartY = mouse.y;
                root.selX = mouse.x;
                root.selY = mouse.y;
                root.selW = 0;
                root.selH = 0;
            }
            onPositionChanged: mouse => {
                if (!root.selecting)
                    return;
                const nx = Math.max(0, Math.min(root.width, mouse.x));
                const ny = Math.max(0, Math.min(root.height, mouse.y));
                root.selX = Math.min(root.dragStartX, nx);
                root.selY = Math.min(root.dragStartY, ny);
                root.selW = Math.abs(nx - root.dragStartX);
                root.selH = Math.abs(ny - root.dragStartY);
            }
            onReleased: {
                root.selecting = false;
                if (root.selW < 24 || root.selH < 24) {
                    root.hasUserSelection = false;
                    root.resetDefaultSelection();
                }
            }
        }

        // Active region frame with interior move drag + 8 resize handles.
        Rectangle {
            id: selectionBox
            visible: root.regionMode && root.selW > 4 && root.selH > 4
            x: root.selX
            y: root.selY
            width: root.selW
            height: root.selH
            color: "transparent"
            border.width: 2
            border.color: Tokens.primary

            MouseArea {
                anchors.fill: parent
                anchors.margins: 8
                cursorShape: Qt.SizeAllCursor
                onPressed: mouse => {
                    root.hasUserSelection = true;
                    root.movingSelection = true;
                    const p = mapToItem(root, mouse.x, mouse.y);
                    root.moveOffsetX = p.x - root.selX;
                    root.moveOffsetY = p.y - root.selY;
                }
                onPositionChanged: mouse => {
                    if (!root.movingSelection)
                        return;
                    const p = mapToItem(root, mouse.x, mouse.y);
                    root.selX = p.x - root.moveOffsetX;
                    root.selY = p.y - root.moveOffsetY;
                    root.clampSelection();
                }
                onReleased: root.movingSelection = false
                onDoubleClicked: root.commitCapture(true)
            }

            Repeater {
                model: [
                    {
                        fx: 0.0,
                        fy: 0.0,
                        dx: -1,
                        dy: -1,
                        cur: Qt.SizeFDiagCursor
                    },
                    {
                        fx: 0.5,
                        fy: 0.0,
                        dx: 0,
                        dy: -1,
                        cur: Qt.SizeVerCursor
                    },
                    {
                        fx: 1.0,
                        fy: 0.0,
                        dx: 1,
                        dy: -1,
                        cur: Qt.SizeBDiagCursor
                    },
                    {
                        fx: 1.0,
                        fy: 0.5,
                        dx: 1,
                        dy: 0,
                        cur: Qt.SizeHorCursor
                    },
                    {
                        fx: 1.0,
                        fy: 1.0,
                        dx: 1,
                        dy: 1,
                        cur: Qt.SizeFDiagCursor
                    },
                    {
                        fx: 0.5,
                        fy: 1.0,
                        dx: 0,
                        dy: 1,
                        cur: Qt.SizeVerCursor
                    },
                    {
                        fx: 0.0,
                        fy: 1.0,
                        dx: -1,
                        dy: 1,
                        cur: Qt.SizeBDiagCursor
                    },
                    {
                        fx: 0.0,
                        fy: 0.5,
                        dx: -1,
                        dy: 0,
                        cur: Qt.SizeHorCursor
                    }
                ]
                delegate: Item {
                    id: handleItem
                    required property var modelData
                    width: 18
                    height: 18
                    x: Math.round(selectionBox.width * modelData.fx - width / 2)
                    y: Math.round(selectionBox.height * modelData.fy - height / 2)
                    Rectangle {
                        anchors.centerIn: parent
                        width: 10
                        height: 10
                        radius: 5
                        color: "#ffffff"
                        border.width: 2
                        border.color: Tokens.primary
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: handleItem.modelData.cur
                        property real startX: 0
                        property real startY: 0
                        property real origX: 0
                        property real origY: 0
                        property real origW: 0
                        property real origH: 0
                        onPressed: mouse => {
                            root.hasUserSelection = true;
                            const p = mapToItem(root, mouse.x, mouse.y);
                            startX = p.x;
                            startY = p.y;
                            origX = root.selX;
                            origY = root.selY;
                            origW = root.selW;
                            origH = root.selH;
                        }
                        onPositionChanged: mouse => {
                            if (!pressed)
                                return;
                            const p = mapToItem(root, mouse.x, mouse.y);
                            const deltaX = p.x - startX;
                            const deltaY = p.y - startY;
                            const dx = handleItem.modelData.dx;
                            const dy = handleItem.modelData.dy;
                            let nx = origX;
                            let ny = origY;
                            let nw = origW;
                            let nh = origH;
                            if (dx < 0) {
                                const maxMove = origW - 24;
                                const shift = Math.min(maxMove, Math.max(-origX, deltaX));
                                nx = origX + shift;
                                nw = origW - shift;
                            } else if (dx > 0) {
                                nw = Math.max(24, Math.min(root.width - origX, origW + deltaX));
                            }
                            if (dy < 0) {
                                const maxMove = origH - 24;
                                const shift = Math.min(maxMove, Math.max(-origY, deltaY));
                                ny = origY + shift;
                                nh = origH - shift;
                            } else if (dy > 0) {
                                nh = Math.max(24, Math.min(root.height - origY, origH + deltaY));
                            }
                            root.selX = nx;
                            root.selY = ny;
                            root.selW = nw;
                            root.selH = nh;
                        }
                    }
                }
            }

            // Dimensions pill anchored cleanly above (or inside top of) selection box.
            Rectangle {
                anchors.left: parent.left
                anchors.bottom: selectionBox.y >= 32 ? parent.top : undefined
                anchors.top: selectionBox.y < 32 ? parent.top : undefined
                anchors.bottomMargin: selectionBox.y >= 32 ? Tokens.space6 : 0
                anchors.topMargin: selectionBox.y < 32 ? Tokens.space6 : 0
                anchors.leftMargin: selectionBox.y < 32 ? Tokens.space6 : 0
                width: dimLabel.implicitWidth + Tokens.space16
                height: dimLabel.implicitHeight + Tokens.space6
                radius: Tokens.radiusM
                color: Qt.rgba(0, 0, 0, 0.74)
                Label {
                    id: dimLabel
                    anchors.centerIn: parent
                    text: Math.round(root.selW) + " × " + Math.round(root.selH)
                    font: Tokens.caption
                    color: "#ffffff"
                }
            }
        }

        // Lingmo-5.0-inspired Frosted Capture Toolbar (48px tall, cornerRadius 18) with event shield.
        Surface {
            id: toolbar
            objectName: "captureToolbar"
            material: "acrylic"
            backdropSource: root.captureTarget
            cornerRadius: 18
            padding: Tokens.space6
            implicitHeight: 48
            implicitWidth: toolbarRow.implicitWidth + Tokens.space16
            x: Math.max(Tokens.space16, Math.min(parent.width - width - Tokens.space16, root.regionMode ? root.selX + (root.selW - width) / 2 : (parent.width - width) / 2))
            y: {
                if (!root.regionMode)
                    return Math.max(Tokens.space16, parent.height - height - Tokens.space24);
                if (root.selY + root.selH + height + 16 <= parent.height)
                    return root.selY + root.selH + 12;
                if (root.selY >= height + 24)
                    return root.selY - height - 12;
                return Math.max(Tokens.space16, parent.height - height - Tokens.space24);
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.AllButtons
            }

            RowLayout {
                id: toolbarRow
                anchors.centerIn: parent
                spacing: Tokens.space6
                OwoButton {
                    text: I18n.t("yunshuang.screenshot.region")
                    emphasized: root.regionMode
                    checkable: true
                    checked: root.regionMode
                    onClicked: root.regionMode = true
                }
                OwoButton {
                    text: I18n.t("yunshuang.screenshot.fullscreen")
                    emphasized: !root.regionMode
                    checkable: true
                    checked: !root.regionMode
                    onClicked: root.regionMode = false
                }
                OwoButton {
                    text: I18n.t("yunshuang.screenshot.copy")
                    onClicked: root.commitCapture(true)
                }
                OwoButton {
                    text: I18n.t("yunshuang.screenshot.save")
                    emphasized: true
                    onClicked: root.commitCapture(false)
                }
                ShellIconButton {
                    iconName: "close"
                    text: I18n.t("input.close")
                    onClicked: root.closeOverlay()
                }
            }
        }
    }
}
