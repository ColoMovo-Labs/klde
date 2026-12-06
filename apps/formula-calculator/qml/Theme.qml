// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick 2.15

QtObject {
    readonly property bool dark: CalcBridge.dark
    readonly property color background: dark ? "#0c1924" : "#edf5ff"
    readonly property color surface: dark ? "#172735" : "#ffffff"
    readonly property color container: dark ? "#203448" : "#e1edf9"
    readonly property color text: dark ? "#e6eff7" : "#17202a"
    readonly property color secondary: dark ? "#b6c5d4" : "#526171"
    readonly property color outline: dark ? "#405568" : "#d8e3ed"
    readonly property color primary: CalcBridge.wallpaper === "abstract" ? (dark ? "#c5bfff" : "#5147c9") : CalcBridge.wallpaper === "quiet" ? (dark ? "#a1d5c0" : "#316b58") : CalcBridge.wallpaper === "kemono" ? (dark ? "#efb7cc" : "#9c4b6b") : (dark ? "#9fcdff" : "#1769a8")
    readonly property color onPrimary: dark ? "#102b42" : "#ffffff"
    readonly property color primaryContainer: dark ? "#154461" : "#cbe7ff"
    readonly property color error: dark ? "#ffb4ab" : "#a92d2d"
    function t(en, zh) {
        return CalcBridge.chinese ? zh : en;
    }
}
