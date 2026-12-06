// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import QtTest
import Owo.Visuals
import KLDE.Shell
import KLDE.Backends

TestCase {
    id: test
    // Match Main's live theme bindings while exercising the actual Ribbon.
    Binding {
        target: Tokens
        property: "wallpaperChoice"
        value: Shell.state.snapshot.appearance.wallpaper
    }
    Binding {
        target: Tokens
        property: "wallpaperPalette"
        value: Tokens.darkMode ? Shell.wallpaperTheme.dark : Shell.wallpaperTheme.light
    }
    Binding {
        target: Tokens
        property: "accentChoice"
        value: Shell.settings.values["appearance.accent"]
    }
    name: "RibbonWallpaperGlass"
    visible: true
    when: windowShown
    width: 1600
    height: 180
    Image {
        width: 1600
        height: 1000
        source: WallpaperSource.original
        fillMode: Image.PreserveAspectCrop
    }
    StatusRibbon {
        id: ribbon
        x: 16
        y: 16
        width: test.width - 32
        wallpaperSize: Qt.size(test.width, 1000)
    }
    function init() {
        failOnWarning(/.*/);
        Tokens.transparencyEnabled = false;
        Tokens.transparencyEnabled = true;
        Tokens.darkMode = false;
        Tokens.reducedMotion = true;
        Shell.blur.renderingAllowed = true;
        Shell.blur.quality = BlurBackend.Medium;
        Shell.state.requestValue("appearance.wallpaper", "snow");
        tryVerify(() => ribbon.wallpaperBackdrop.ready, 15000);
    }
    function test_allOrdinaryCapsulesShareTheSameTexture() {
        let count = 0;
        for (const name of ["workspaces", "notifications", "context", "input", "telemetry", "connectivity", "tray", "power"]) {
            const group = findChild(ribbon, "ribbonGroup-" + name);
            if (!group || group.entries.length === 0)
                continue;
            verify(group.cachedGlassActive, name);
            const shader = findChild(group, "cachedRibbonGlassShader");
            verify(shader !== null, name);
            compare(shader.source, ribbon.wallpaperBackdrop.texture);
            count++;
        }
        verify(count >= 4);
        compare(ribbon.wallpaperBackdrop.textureProviders, 1);
        const center = findChild(ribbon, "ribbonCenter");
        compare(findChild(center, "cachedRibbonGlassShader"), null);
    }
    function luminance(color) {
        const channel = v => v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
        return 0.2126 * channel(color.r) + 0.7152 * channel(color.g) + 0.0722 * channel(color.b);
    }
    function test_actualTextContrastAcrossWallpaperAndThemeVariants() {
        const provider = ribbon.wallpaperBackdrop;
        const cache = findChild(ribbon, "ribbonWallpaperCache");
        let minimum = 100;
        for (const choice of ["snow", "abstract", "quiet", "kemono"]) {
            for (const dark of [false, true]) {
                const old = provider.statistics.key;
                Shell.state.requestValue("appearance.wallpaper", choice);
                Tokens.darkMode = dark;
                tryVerify(() => !cache.busy && provider.ready && (provider.statistics.key !== old || (choice === "snow" && !dark)), 15000);
                wait(60);
                const shader = findChild(findChild(ribbon, "ribbonGroup-context"), "cachedRibbonGlassShader");
                verify(shader !== null);
                // QtTest grabs the window crop, including overlapping siblings.
                // Hide only existing foreground paint, retaining its geometry.
                const modules = findChild(findChild(ribbon, "ribbonGroup-context"), "ribbonGroupModules");
                modules.opacity = 0;
                wait(30);
                const image = grabImage(test);
                modules.opacity = 1;
                for (const x of [0.25, 0.5, 0.75]) {
                    for (const y of [0.25, 0.5, 0.75]) {
                        const point = shader.mapToItem(test, shader.width * x, shader.height * y);
                        const px = Math.floor(image.width * point.x / test.width);
                        const py = Math.floor(image.height * point.y / test.height);
                        const background = Qt.rgba(image.red(px, py) / 255, image.green(px, py) / 255, image.blue(px, py) / 255, 1);
                        const lum = luminance(background);
                        for (const foreground of [Tokens.textPrimary, Tokens.textSecondary, Tokens.primary]) {
                            const ink = luminance(foreground);
                            const contrast = (Math.max(ink, lum) + 0.05) / (Math.min(ink, lum) + 0.05);

                            minimum = Math.min(minimum, contrast);
                            verify(contrast >= 4.5, choice + " dark=" + dark + " contrast=" + contrast.toFixed(3) + " background=" + background + " foreground=" + foreground + " sample=" + x + "," + y);
                        }
                    }
                }
            }
        }
        console.log("RIBBON_MEASURED_MIN_CONTRAST", minimum);
    }
    function test_pilotUsesActualSharedPixelsAndOpaqueFallback() {
        const group = findChild(ribbon, "ribbonGroup-context");
        verify(group !== null && group.cachedGlassActive);
        compare(ribbon.wallpaperBackdrop.textureProviders, 1);
        verify(findChild(group, "cachedRibbonGlassShader") !== null);
        wait(80);
        const glass = grabImage(group);
        Tokens.transparencyEnabled = false;
        tryCompare(ribbon.wallpaperBackdrop, "textureProviders", 0);
        tryCompare(group, "cachedGlassActive", false);
        const opaque = grabImage(group);
        verify(!glass.equals(opaque));
        compare(opaque.alpha(opaque.width / 2, opaque.height / 2), 255);
    }
    function test_dataClockHoverAndLayoutDoNotReblur() {
        const provider = ribbon.wallpaperBackdrop;
        const cache = findChild(ribbon, "ribbonWallpaperCache");
        tryVerify(() => !cache.busy);
        const copies = provider.copyRequests;
        const requests = provider.statistics.requests;
        const key = provider.statistics.key;
        const context = findChild(ribbon, "statusModule-context");
        for (let i = 0; i < 12; i++) {
            Shell.system.volume = 40 + i;
            verify(Shell.state.advanceMinutes(1));
            Shell.state.requestValue("cpu.usage", 20 + i);
            verify(Shell.windowManager.activateWorkspace("workspace-" + (i % 2 + 1)));
            mouseMove(context, context.width / 2, context.height / 2);
            mouseMove(test, 700, 150);
            wait(8);
        }
        wait(100);
        compare(provider.statistics.requests, requests);
        compare(provider.statistics.key, key);
        compare(provider.copyRequests, copies);
        console.log("RIBBON_CACHE_MEASURE", JSON.stringify({
            cache: provider.statistics,
            copyRequests: provider.copyRequests,
            providers: provider.textureProviders
        }));
    }
    function test_shaderFailureReleasesTextureAndUsesOpaqueMaterial() {
        const provider = ribbon.wallpaperBackdrop;
        const group = findChild(ribbon, "ribbonGroup-context");
        provider.rejectShader();
        tryCompare(provider, "textureProviders", 0);
        tryCompare(group, "cachedGlassActive", false);
        const image = grabImage(group);
        compare(image.alpha(image.width / 2, image.height / 2), 255);
    }
    function test_wallpaperQualityAndGeometryInvalidate() {
        const provider = ribbon.wallpaperBackdrop;
        const cache = findChild(ribbon, "ribbonWallpaperCache");
        const before = provider.statistics.requests;
        Tokens.darkMode = true;
        tryVerify(() => !cache.busy && provider.statistics.requests > before);
        verify(provider.statistics.lastReasons.indexOf("wallpaper") >= 0);
        const normal = provider.cachedPixelSize.width;
        Shell.blur.quality = BlurBackend.Low;
        tryVerify(() => !cache.busy && provider.cachedPixelSize.width < normal);
        ribbon.wallpaperSize = Qt.size(1440, 900);
        tryVerify(() => !cache.busy && provider.cachedPixelSize.width === Math.ceil(1440 * 0.25 * ribbon.Screen.devicePixelRatio));
        ribbon.wallpaperSize = Qt.size(test.width, 1000);
        Shell.blur.quality = BlurBackend.High;
        tryVerify(() => !cache.busy && provider.cachedPixelSize.width > normal);
        Shell.blur.renderingAllowed = false;
        tryCompare(provider, "textureProviders", 0);
        Shell.blur.renderingAllowed = true;
        tryVerify(() => provider.ready);
        Shell.blur.quality = BlurBackend.Off;
        tryCompare(provider, "textureProviders", 0);
    }
}
