// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property var actionTarget: null
    property var applications: []
    property url launcherLogoSource: ""
    property var appNames: ({})
    property alias launcherButton: launcherButton
    property alias row: dockRow
    property alias viewport: viewport
    property bool decorationVisible: true
    signal launcherRequested
    signal applicationRequested(string appId)
    implicitWidth: dockRow.implicitWidth + Tokens.space32
    width: implicitWidth
    height: Tokens.dockHeight
    SurfaceForm {
        anchors.fill: parent
        visible: root.decorationVisible
    }
    Flickable {
        id: viewport
        objectName: "dockViewport"
        x: Tokens.space16
        width: Math.max(0, root.width - Tokens.space32)
        height: root.height
        contentWidth: dockRow.implicitWidth
        contentHeight: height
        clip: true
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.horizontal: ScrollBar {
            policy: ScrollBar.AsNeeded
            height: Tokens.space4
        }
        Row {
            id: dockRow
            anchors.verticalCenter: parent.verticalCenter
            spacing: Tokens.space8
            add: Transition {
                enabled: !Tokens.reducedMotion
                NumberAnimation {
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: Tokens.springEffects.duration
                }
            }
            move: Transition {
                enabled: !Tokens.reducedMotion
                NumberAnimation {
                    properties: "x,y"
                    duration: Tokens.springSpatial.duration
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Tokens.springSpatial.curve
                }
            }
            SmallButton {
                id: launcherButton
                objectName: "launcherButton"
                width: Tokens.dockItem
                height: Tokens.dockItem
                iconName: "klde"
                imageSource: root.launcherLogoSource
                text: Tokens.locale === "zh_CN" ? "应用" : "Applications"
                selected: false
                iconSize: Tokens.dockIcon
                // The multicolor brand mark needs a neutral base, including
                // when the launcher action is emphasized.
                shapeColor: down ? Tokens.primaryContainer : hovered ? Tokens.surfaceContainerHigh : "transparent"
            }
            Rectangle {
                width: Tokens.space1
                height: Tokens.space24
                anchors.verticalCenter: parent.verticalCenter
                color: Tokens.outline
                opacity: Tokens.mutedOpacity
            }
            Repeater {
                model: root.applications
                delegate: DockItem {
                    required appId
                    required property string displayName
                    required property string iconName
                    required property bool running
                    required property bool active
                    required windowCount
                    width: Tokens.dockItem
                    height: Tokens.dockItem
                    label: root.appNames[appId] || displayName
                    actionTarget: root.actionTarget
                    glyph: iconName
                    runningState: running
                    activeState: active
                }
            }
        }
    }
}
