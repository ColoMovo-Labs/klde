// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick
import Owo.Visuals

QtObject {
    readonly property string sans: Tokens.fontFamily
    readonly property string mono: "monospace"
    readonly property string display: Tokens.display.family
    readonly property string system: Qt.application.font.family
    readonly property string systemMono: "monospace"
    readonly property FontLoader symbols: FontLoader {
        source: Assets.root + "fonts/material-symbols/MaterialSymbolsRounded-static.woff2"
    }
    readonly property string icons: symbols.status === FontLoader.Ready ? symbols.name : "Material Symbols Rounded"
    readonly property FontMetrics metrics: FontMetrics {}
    function textWidth(font, text): real {
        metrics.font = font;
        return metrics.advanceWidth(text);
    }
    function widestDigit(font): string {
        metrics.font = font;
        let widest = "0", width = 0;
        for (const digit of "0123456789") {
            const next = metrics.advanceWidth(digit);
            if (next > width) {
                widest = digit;
                width = next;
            }
        }
        return widest;
    }
}
