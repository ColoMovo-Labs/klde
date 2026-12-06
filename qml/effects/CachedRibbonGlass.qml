// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals

Item {
    id: root
    required property Item textureItem
    property real cornerRadius: height / 2
    property int mappingRevision: 0
    function luminance(color: color): real {
        const channel = value => value <= 0.04045 ? value / 12.92 : Math.pow((value + 0.055) / 1.055, 2.4);
        return 0.2126 * channel(color.r) + 0.7152 * channel(color.g) + 0.0722 * channel(color.b);
    }
    // Retain wallpaper colour wherever possible. Only constrain its luminance
    // when the current semantic foreground would fall below normal-text contrast.
    readonly property real contrastLimit: {
        const inks = [Tokens.textPrimary, Tokens.textSecondary, Tokens.primary].map(color => luminance(color));
        return Tokens.darkMode ? Math.max(0, (Math.min(...inks) + 0.05) / 4.6 - 0.05) : Math.min(1, (Math.max(...inks) + 0.05) * 4.6 - 0.05);
    }
    signal failed
    readonly property rect sampleRect: {
        mappingRevision;
        x;
        y;
        width;
        height;
        if (!textureItem)
            return Qt.rect(0, 0, 1, 1);
        return mapToItem(textureItem, 0, 0, width, height);
    }
    ShaderEffect {
        anchors.fill: parent
        objectName: "cachedRibbonGlassShader"
        property Item source: root.textureItem
        property size panelSize: Qt.size(width, height)
        property size atlasSize: root.textureItem ? Qt.size(root.textureItem.width, root.textureItem.height) : Qt.size(1, 1)
        property vector4d region: Qt.vector4d(root.sampleRect.x, root.sampleRect.y, root.sampleRect.width, root.sampleRect.height)
        property real radius: root.cornerRadius
        property color tint: Tokens.surfaceElevated
        property real tintAmount: Tokens.darkMode ? 0.18 : 0.24
        property real luminanceLimit: root.contrastLimit
        property real darkTheme: Tokens.darkMode ? 1 : 0
        property color rim: Tokens.darkMode ? Tokens.textPrimary : Tokens.surface
        property real rimAmount: Tokens.darkMode ? 0.28 : 0.36
        onStatusChanged: if (status === ShaderEffect.Error)
            Qt.callLater(root.failed)
        fragmentShader: "qrc:/shaders/ribbon-frost.frag.qsb"
    }
    Accessible.ignored: true
}
