// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import Owo.Controls
import Owo.Visuals

Item {
    id: root
    required property string label
    required property string glyph
    required property string detail
    required property bool available
    required property bool radioOn
    property bool showDetails: false
    property string detailsLabel: ""
    property alias toggleButton: toggle
    property alias detailsButton: details
    signal detailsRequested
    readonly property color ink: radioOn ? Tokens.glassTextOnPrimary : Tokens.glassTextPrimary
    implicitHeight: Math.round(76 * Tokens.densityScale)
    implicitWidth: 168

    Rectangle {
        anchors.fill: parent
        radius: Math.min(Tokens.radiusXL, height / 2)
        color: !root.available && !root.showDetails ? Qt.alpha(Tokens.glassTextPrimary, 0.12) : root.radioOn ? ControlTheme.roles.primary : ControlTheme.roles.secondaryContainer
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Tokens.space8
        anchors.rightMargin: root.showDetails ? Tokens.space4 : Tokens.space8
        anchors.topMargin: Tokens.space4
        anchors.bottomMargin: Tokens.space4
        spacing: 0
        OwoButton {
            id: toggle
            Layout.fillWidth: true
            Layout.fillHeight: true
            enabled: root.available
            variant: "text"
            textColor: root.ink
            horizontalPadding: Tokens.space12
            minimumWidth: 0
            useCustomContent: true
            checkable: true
            checked: root.radioOn
            Accessible.name: root.detail.length ? root.label + ", " + root.detail : root.label
            Accessible.role: Accessible.CheckBox
            Accessible.checkable: true
            Accessible.checked: root.radioOn
            contentItem: RowLayout {
                spacing: Tokens.space12
                Glyph {
                    name: root.glyph
                    lightInk: root.radioOn ? !Tokens.glassDark : Tokens.glassDark
                    tintColor: root.ink
                    Layout.preferredWidth: Tokens.iconM
                    Layout.preferredHeight: Tokens.iconM
                    Layout.alignment: Qt.AlignVCenter
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space2
                    Text {
                        Layout.fillWidth: true
                        text: root.label
                        font: Tokens.label
                        color: root.ink
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: root.detail
                        textFormat: Text.PlainText
                        font: Tokens.caption
                        color: root.radioOn ? Tokens.glassTextOnPrimary : Tokens.glassTextSecondary
                        elide: Text.ElideRight
                    }
                }
            }
        }
        Rectangle {
            visible: root.showDetails
            Layout.preferredWidth: 1
            Layout.preferredHeight: Tokens.space24
            color: Qt.alpha(root.ink, 0.28)
        }
        OwoButton {
            id: details
            visible: root.showDetails
            enabled: visible
            Layout.preferredWidth: 44
            Layout.fillHeight: true
            minimumWidth: 0
            horizontalPadding: 0
            variant: "text"
            textColor: root.ink
            useCustomContent: true
            Accessible.name: root.detailsLabel
            contentItem: Item {
                Glyph {
                    anchors.centerIn: parent
                    name: "chevron-down"
                    rotation: -90
                    width: Tokens.iconM
                    height: width
                    lightInk: root.radioOn ? !Tokens.darkMode : Tokens.darkMode
                    tintColor: root.ink
                    Accessible.ignored: true
                }
            }
            onClicked: root.detailsRequested()
        }
    }
}
