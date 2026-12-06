// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Vendor.Dux.Common as Dux

DockItemForm {
    id: root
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

    // Reuse the audited analytic solver: retarget without resetting velocity.
    readonly property real interactionScale: down ? Tokens.pressScale : hovered ? Tokens.hoverScale : 1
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
    property string appId: ""
    property var actionTarget: null
    onClicked: if (actionTarget)
        actionTarget.activateApp(appId, -1)
}
