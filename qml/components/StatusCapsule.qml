// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Vendor.Dux.Common as Dux

StatusCapsuleForm {
    id: root
    Behavior on joinRadius {
        NumberAnimation {
            duration: Tokens.springSpatialMicro.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springSpatialMicro.curve
        }
    }
    Behavior on shapeRadius {
        NumberAnimation {
            duration: Tokens.springSpatialMicro.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springSpatialMicro.curve
        }
    }
    Behavior on shapeColor {
        ColorAnimation {
            duration: Tokens.springEffectsFast.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springEffectsFast.curve
        }
    }
    unavailableText: I18n.t("lab.unavailable")
    // Reuse the audited analytic solver: retarget without resetting velocity.
    readonly property real interactionScale: connectedBefore || connectedAfter ? 1 : down ? Tokens.pressScale : hovered ? Tokens.hoverScale : 1
    scale: interactionSpring.value
    onInteractionScaleChanged: interactionSpring.retarget(interactionScale)
    Component.onCompleted: interactionSpring.snapTo(interactionScale)
    Dux.SpringMotion {
        id: interactionSpring
        value: 1
        target: 1
        stiffness: 1600
        damping: 72
        positionEpsilon: 0.0001
        velocityEpsilon: 0.001
        reducedMotion: Tokens.reducedMotion
        enabled: root.visible
    }
    Canvas {
        id: ring
        parent: root.meterHost
        anchors.fill: parent
        visible: root.meter >= 0
        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            ctx.lineWidth = Tokens.space3;
            ctx.strokeStyle = Tokens.outline;
            ctx.globalAlpha = Tokens.outlineOpacity;
            ctx.beginPath();
            ctx.arc(width / 2, height / 2, width / 2 - Tokens.space2, 0, 2 * Math.PI);
            ctx.stroke();
            ctx.globalAlpha = 1;
            ctx.strokeStyle = root.ink;
            ctx.beginPath();
            ctx.arc(width / 2, height / 2, width / 2 - Tokens.space2, -Math.PI / 2, -Math.PI / 2 + 2 * Math.PI * root.meter / 100);
            ctx.stroke();
        }
        Connections {
            target: root
            function onMeterChanged(): void {
                ring.requestPaint();
            }
            function onInkChanged(): void {
                ring.requestPaint();
            }
        }
    }
}
