// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

ColorImage {
    id: root
    property string name: "klde"
    property bool lightInk: Tokens.darkMode
    readonly property bool isMonochromeAsset: root.name !== "klde" && !root.name.startsWith("oasis-glass/") && !root.name.startsWith("image://applications/") && !root.name.startsWith("image://notifications/") && !root.name.startsWith("image://tray/")
    property color tintColor: root.lightInk === Tokens.darkMode ? Tokens.iconTint : Tokens.textOnPrimary
    color: root.isMonochromeAsset ? root.tintColor : "transparent"
    width: Tokens.iconM
    height: Tokens.iconM
    source: root.name === "klde" ? Assets.root + "branding/owode-logo.png" : root.name.startsWith("oasis-glass/") ? Assets.root + "icons/" + root.name : root.name.startsWith("image://applications/") || root.name.startsWith("image://notifications/") || root.name.startsWith("image://tray/") ? root.name : Assets.root + "icons/" + root.name + (root.lightInk ? "-light" : "") + ".svg"
    asynchronous: false
    sourceSize.width: width
    sourceSize.height: height
    fillMode: Image.PreserveAspectFit
}
