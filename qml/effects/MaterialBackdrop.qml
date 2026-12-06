// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import Owo.Visuals
import KLDE.Backends

// Capture a padded region of the owned wallpaper once, filter it in two
// passes, then apply the material and rounded mask to the inset output.
Item {
    id: root
    required property Item sourceItem
    required property var spec
    property real cornerRadius: Tokens.radiusXL
    property int revision: 0
    property real press: 0
    readonly property real captureScale: Shell.blur.quality === BlurBackend.Low ? 0.4 : Shell.blur.quality === BlurBackend.High ? 0.7 : 0.55
    readonly property real blurRadius: root.spec.blurRadius * (Shell.blur.quality === BlurBackend.Low ? 0.7 : Shell.blur.quality === BlurBackend.High ? 1.25 : 1)
    property point sampleOrigin: Qt.point(0, 0)
    readonly property rect paddedRegion: {
        const x = Math.max(0, sampleOrigin.x - blurRadius);
        const y = Math.max(0, sampleOrigin.y - blurRadius);
        const right = Math.min(sourceItem ? sourceItem.width : width, sampleOrigin.x + width + blurRadius);
        const bottom = Math.min(sourceItem ? sourceItem.height : height, sampleOrigin.y + height + blurRadius);
        return Qt.rect(x, y, Math.max(1, right - x), Math.max(1, bottom - y));
    }
    function textureSize(w: real, h: real): size {
        return Qt.size(Math.min(Tokens.blurTextureLimit, Math.max(1, Math.ceil(w * captureScale))), Math.min(Tokens.blurTextureLimit, Math.max(1, Math.ceil(h * captureScale))));
    }
    function refresh(): void {
        if (!sourceItem)
            return;
        sampleOrigin = mapToItem(sourceItem, 0, 0);
        capture.scheduleUpdate();
    }
    Component.onCompleted: Qt.callLater(refresh)
    onWidthChanged: Qt.callLater(refresh)
    onHeightChanged: Qt.callLater(refresh)
    onRevisionChanged: Qt.callLater(refresh)
    Connections {
        target: root.sourceItem
        ignoreUnknownSignals: true
        function onBackdropKeyChanged(): void {
            Qt.callLater(root.refresh);
        }
    }
    ShaderEffectSource {
        id: capture
        sourceItem: root.sourceItem
        sourceRect: root.paddedRegion
        textureSize: root.textureSize(sourceRect.width, sourceRect.height)
        live: false
        smooth: true
        visible: false
        onSourceRectChanged: scheduleUpdate()
        onTextureSizeChanged: scheduleUpdate()
    }
    ShaderEffect {
        id: horizontal
        width: capture.textureSize.width
        height: capture.textureSize.height
        visible: false
        layer.enabled: true
        layer.textureSize: capture.textureSize
        layer.smooth: true
        property Item source: capture
        property vector4d sampleRegion: Qt.vector4d(0, 0, 1, 1)
        property point sampleStep: Qt.point(root.blurRadius / (4 * root.paddedRegion.width), 0)
        fragmentShader: "qrc:/shaders/wallpaper-blur.frag.qsb"
    }
    ShaderEffect {
        id: blurred
        anchors.fill: parent
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: root.textureSize(width, height)
        property Item source: horizontal
        property vector4d sampleRegion: {
            const region = root.paddedRegion;
            return Qt.vector4d((root.sampleOrigin.x - region.x) / region.width, (root.sampleOrigin.y - region.y) / region.height, width / region.width, height / region.height);
        }
        property point sampleStep: Qt.point(0, root.blurRadius / (4 * root.paddedRegion.height))
        fragmentShader: "qrc:/shaders/wallpaper-blur.frag.qsb"
    }
    ShaderEffect {
        anchors.fill: parent
        property Item source: blurred
        property size size: Qt.size(width, height)
        property real radius: root.cornerRadius
        property real refraction: root.spec.refraction
        property real edge: root.spec.edge
        property real dispersion: root.spec.dispersion
        property color tint: root.spec.tint
        property real tintOpacity: root.spec.tintOpacity
        property real saturation: root.spec.saturation
        property real grain: root.spec.grain
        property real rim: root.spec.rim
        property real specular: root.spec.specular
        property point lightDir: Tokens.materialLight
        property real press: root.press
        fragmentShader: "qrc:/shaders/material.frag.qsb"
    }
}
