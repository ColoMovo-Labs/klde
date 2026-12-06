// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import Owo.Visuals
import KLDE.Backends

RibbonForm {
    id: root
    showSamples: false
    signal action(string moduleId, StatusModule anchor)
    signal notificationRequested(string notificationId)
    property alias notificationSource: center.notificationSource
    leftWidth: left.naturalWidth
    rightWidth: right.naturalWidth
    centerWidth: center.restingWidth
    centerHeight: center.restingHeight
    property Item backdropSource: null
    property size wallpaperSize: parent ? Qt.size(parent.width, parent.height) : Qt.size(width, 1000)
    readonly property alias wallpaperBackdrop: cachedWallpaper
    RibbonWallpaperBackdrop {
        id: cachedWallpaper
        objectName: "ribbonWallpaperBackdrop"
        x: -root.x
        y: -root.y
        outputSize: root.wallpaperSize
        bandHeight: root.restingHeight + root.y * 2
    }
    property string islandState: "idle"
    visible: Shell.ribbon.enabled
    readonly property int degradation: width < Tokens.ribbonFoldThreshold ? 2 : width < Tokens.ribbonCondenseThreshold ? 1 : 0
    readonly property real baseHeight: !visible ? 0 : Math.max(centerHost.y + center.height, leftHost.y + left.height, rightHost.y + right.height)
    implicitHeight: !visible ? 0 : baseHeight + (Shell.ribbon.editing ? editToolbar.height + Tokens.space8 : 0)
    // Height without a temporarily expanded System Island; native sessions
    // reserve only this much so windows don't jump when the island grows.
    readonly property real restingHeight: !visible ? 0 : Math.max(centerHost.y + center.restingHeight, leftHost.y + left.height, rightHost.y + right.height)
    MouseArea {
        anchors.fill: parent
        z: 1
        acceptedButtons: Qt.RightButton
        onClicked: root.action("ribbon-settings", null)
    }
    StatusRibbonSection {
        id: left
        parent: root.leftHost
        objectName: "ribbonLeft"
        degradation: root.degradation
        section: 0
        backdropSource: root.backdropSource
        wallpaperCache: cachedWallpaper
        availableWidth: root.sideWidth
        width: Math.min(naturalWidth, availableWidth)
        y: 0
        height: implicitHeight
        onAction: (moduleId, anchor) => root.action(moduleId, anchor)
    }
    SystemIsland {
        id: center
        parent: root.centerHost
        objectName: "ribbonCenter"
        backdropSource: root.backdropSource
        stateName: root.islandState
        showMigrationFeedback: true
        sizeMode: root.degradation >= 2 ? "compact" : "standard"
        maximumWidth: root.width - Tokens.space32
        x: Math.round((root.centerHost.width - width) / 2)
        y: 0
        onClicked: root.action("time", null)
        onNotificationActivated: notificationId => root.notificationRequested(notificationId)
    }
    StatusRibbonSection {
        id: right
        parent: root.rightHost
        objectName: "ribbonRight"
        degradation: root.degradation
        section: 2
        externalOverflow: left.fit.hiddenGroups
        backdropSource: root.backdropSource
        wallpaperCache: cachedWallpaper
        x: 0
        y: 0
        availableWidth: root.sideWidth
        width: Math.min(naturalWidth, availableWidth)
        height: implicitHeight
        onAction: (moduleId, anchor) => root.action(moduleId, anchor)
    }
    Connections {
        target: root.leftHost
        function onXChanged(): void {
            Qt.callLater(left.refreshBackdrops);
        }
        function onYChanged(): void {
            Qt.callLater(left.refreshBackdrops);
        }
    }
    Connections {
        target: root.rightHost
        function onXChanged(): void {
            Qt.callLater(right.refreshBackdrops);
        }
        function onYChanged(): void {
            Qt.callLater(right.refreshBackdrops);
        }
    }
    Shortcut {
        sequence: "Escape"
        enabled: root.visible && Shell.ribbon.editing
        onActivated: Shell.ribbon.editing = false
    }
    Surface {
        id: editToolbar
        objectName: "ribbonEditToolbar"
        readonly property bool nativeInputSurface: true
        visible: Shell.ribbon.editing
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.baseHeight + Tokens.space8
        z: 10
        material: "acrylic"
        backdropSource: root.backdropSource
        allowWallpaperCacheFallback: false
        padding: Tokens.space6
        cornerRadius: height / 2
        width: editRow.implicitWidth + padding * 2
        height: Math.max(Tokens.controlHeight, editRow.implicitHeight + padding * 2)
        Row {
            id: editRow
            spacing: Tokens.space8
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: I18n.t("lab.ribbon.editing-bar")
                font: Tokens.label
                color: Tokens.textPrimary
                leftPadding: Tokens.space6
            }
            ActionButton {
                objectName: "ribbonEditOpenSettings"
                text: I18n.t("lab.ribbon.more-settings")
                onClicked: root.action("ribbon-settings", null)
            }
            ActionButton {
                text: I18n.t("lab.ribbon.reset")
                onClicked: Shell.ribbon.reset()
            }
            ActionButton {
                objectName: "ribbonEditDone"
                text: I18n.t("lab.ribbon.done")
                onClicked: Shell.ribbon.editing = false
            }
        }
    }
    GeometryDebugOverlay {
        anchors.fill: parent
        debugEnabled: Tokens.debugGeometry
        targetItems: [center, left, right]
        contentItems: [center.debugContentItem]
        textItems: [center.debugTextItem]
    }
}
