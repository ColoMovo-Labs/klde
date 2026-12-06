// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

WheelHandler {
    id: root
    property bool handleHorizontal: false
    property real pixelsPerStep: 6.0
    property real stepsPerNotch: 5.0
    property real yCarry: 0
    property real xCarry: 0
    signal stepY(int delta)
    signal stepX(int delta)

    function consumeStep(vertical: bool, pixelDelta: real, angleDelta: real): int {
        const delta = pixelDelta !== 0 ? pixelDelta / pixelsPerStep : (angleDelta / 120.0) * stepsPerNotch;
        let nextCarry = (vertical ? yCarry : xCarry) + delta;
        let step = Math.trunc(nextCarry);
        nextCarry -= step;
        if (step === 0 && pixelDelta === 0 && angleDelta !== 0)
            step = angleDelta > 0 ? 1 : -1;
        if (vertical)
            yCarry = nextCarry;
        else
            xCarry = nextCarry;
        return step;
    }

    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    onWheel: event => {
        const dy = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y;
        const dx = event.pixelDelta.x !== 0 ? event.pixelDelta.x : event.angleDelta.x;
        if (Math.abs(dy) >= Math.abs(dx) && dy !== 0) {
            const d = consumeStep(true, event.pixelDelta.y, event.angleDelta.y);
            if (d !== 0)
                root.stepY(d);
            event.accepted = true;
        } else if (root.handleHorizontal && dx !== 0) {
            const d = consumeStep(false, event.pixelDelta.x, event.angleDelta.x);
            if (d !== 0)
                root.stepX(d);
            event.accepted = true;
        }
    }
}
