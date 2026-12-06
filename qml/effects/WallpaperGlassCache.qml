// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
pragma ComponentBehavior: Bound
import QtQuick

QtObject {
    id: root
    property var providers: new Map()
    property Component factory: Component {
        RibbonWallpaperBackdrop {
            property var ownerWindow
            cacheName: "wallpaperGlassSurfaceCache"
            outputSize: ownerWindow.materialOutputSize
            bandHeight: outputSize.height
            x: -ownerWindow.materialOrigin.x
            y: -ownerWindow.materialOrigin.y
            Component.onDestruction: root.providers.delete(ownerWindow)
        }
    }
    function acquire(window) {
        if (!window)
            return null;
        if (providers.has(window))
            return providers.get(window);
        const provider = factory.createObject(window.contentItem, {ownerWindow: window});
        if (!provider)
            return null;
        providers.set(window, provider);
        return provider;
    }
}
