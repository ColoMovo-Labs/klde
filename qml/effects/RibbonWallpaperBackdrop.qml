// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import Owo.Visuals
import KLDE.Backends

// A single owned wallpaper strip per Ribbon/output, independent of its text.
// Gaussian blur is computed once in a worker, not in every capsule's GPU pass.
Item {
    id: root
    property size outputSize: Qt.size(width, 1000)
    property real bandHeight: 80
    property string cacheName: "ribbonWallpaperCache"
    readonly property real outputDpr: cachedBand.windowDpr
    property bool geometryReady: false
    property bool shaderFailure: false
    function rejectShader(): void {
        shaderFailure = true;
    }
    Connections {
        target: root.Window.window
        enabled: !root.geometryReady
        function onFrameSwapped(): void {
            root.geometryReady = true;
        }
    }
    Connections {
        target: Tokens
        function onDarkModeChanged(): void {
            root.shaderFailure = false;
        }
        function onWallpaperChoiceChanged(): void {
            root.shaderFailure = false;
        }
        function onTransparencyEnabledChanged(): void {
            root.shaderFailure = false;
        }
    }
    Connections {
        target: Shell.blur
        function onPolicyChanged(): void {
            root.shaderFailure = false;
        }
    }
    NativeBlurRegion {
        id: compositor
        target: root
        enabled: false
    }
    readonly property bool allowed: (Shell.surface.attachedSurfaceCount === 0 || !Shell.surface.hasRole("wallpaper") || !compositor.available) && geometryReady && !shaderFailure && visible && Tokens.transparencyEnabled && Shell.blur.renderingAllowed && Shell.blur.quality > BlurBackend.Off && GraphicsInfo.api === GraphicsInfo.OpenGL
    readonly property Item texture: imageLoader.item ? imageLoader.item.texture : null
    readonly property bool ready: imageLoader.item !== null && imageLoader.item.ready
    readonly property var statistics: cachedBand.statistics
    readonly property int textureProviders: imageLoader.item ? 1 : 0
    readonly property int copyRequests: imageLoader.item ? imageLoader.item.copyRequests : 0
    readonly property size cachedPixelSize: cachedBand.textureSize
    width: outputSize.width
    height: bandHeight
    RibbonWallpaperCache {
        id: cachedBand
        objectName: root.cacheName
        renderWindow: root.Window.window
        parameters: ({
                enabled: root.allowed,
                wallpaper: WallpaperSource.original,
                overlay: WallpaperSource.overlay,
                overlayOpacity: WallpaperSource.overlayOpacity,
                outputWidth: root.outputSize.width,
                outputHeight: root.outputSize.height,
                bandHeight: root.bandHeight,
                dpr: root.outputDpr,
                quality: Shell.blur.quality,
                baseColor: Tokens.background
            })
    }
    Loader {
        id: imageLoader
        anchors.fill: parent
        active: root.allowed && cachedBand.ready
        visible: false
        sourceComponent: Item {
            id: pipeline
            readonly property alias texture: frozen
            readonly property bool ready: decoded.status === Image.Ready
            property int copyRequests: 0
            function refresh(): void {
                if (ready) {
                    copyRequests++;
                    frozen.scheduleUpdate();
                }
            }
            Image {
                id: decoded
                anchors.fill: parent
                source: cachedBand.imageSource
                asynchronous: true
                cache: false
                smooth: true
                sourceSize: cachedBand.textureSize
                visible: false
                onStatusChanged: if (status === Image.Ready)
                    Qt.callLater(pipeline.refresh)
            }
            // One dedicated, frozen band texture avoids per-consumer atlas
            // extraction. This copies the already blurred owned PNG only on
            // an actual source/size change; it never captures the desktop.
            ShaderEffectSource {
                id: frozen
                objectName: "ribbonSharedTexture"
                anchors.fill: parent
                sourceItem: decoded
                sourceRect: Qt.rect(0, 0, width, height)
                textureSize: cachedBand.textureSize
                format: ShaderEffectSource.RGBA8
                live: false
                hideSource: true
                visible: false
                smooth: true
                onTextureSizeChanged: Qt.callLater(pipeline.refresh)
            }
        }
    }
}
