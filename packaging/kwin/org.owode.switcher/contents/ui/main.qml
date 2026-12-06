// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtCore
import org.kde.kirigami as Kirigami
import org.kde.kwin 3.0 as KWin
import org.kde.plasma.core as PlasmaCore

KWin.TabBoxSwitcher {
    id: switcher

    Instantiator {
        active: switcher.visible

        delegate: PlasmaCore.Dialog {
            location: PlasmaCore.Types.Floating
            backgroundHints: PlasmaCore.Dialog.NoBackground
            flags: Qt.Popup | Qt.X11BypassWindowManagerHint
            visible: true
            x: switcher.screenGeometry.x + Math.round((switcher.screenGeometry.width - width) / 2)
            y: switcher.screenGeometry.y + Math.round((switcher.screenGeometry.height - height) / 2)

            mainItem: FocusScope {
                id: panel

                readonly property int inset: 12
                readonly property int gap: 8
                readonly property int availableWidth: Math.max(1, Math.floor(switcher.screenGeometry.width * 0.9) - inset * 2)
                readonly property int cardWidth: Math.min(216, availableWidth)
                readonly property int cardHeight: Math.min(164, Math.max(64, Math.floor(switcher.screenGeometry.height * 0.48)))
                readonly property int columns: Math.max(1, Math.floor((availableWidth + gap) / (cardWidth + gap)))
                readonly property int visibleCards: Math.max(1, Math.min(columns, windows.count))
                readonly property color surfaceColor: windowColor("BackgroundNormal", Kirigami.Theme.backgroundColor)
                readonly property color labelColor: windowColor("ForegroundNormal", Kirigami.Theme.textColor)
                readonly property color accentColor: windowColor("DecorationFocus", Kirigami.Theme.highlightColor)

                focus: true
                width: visibleCards * cardWidth + (visibleCards - 1) * gap + inset * 2
                height: cardHeight + inset * 2

                Keys.onLeftPressed: event => moveSelection(LayoutMirroring.enabled ? 1 : -1, event)
                Keys.onRightPressed: event => moveSelection(LayoutMirroring.enabled ? -1 : 1, event)

                // The login compositor uses the generic Qt platform theme.
                // Read the colors that owoDE already publishes for KDE apps.
                Settings {
                    id: windowColors
                    category: "Colors:Window"
                    location: Qt.resolvedUrl(StandardPaths.writableLocation(StandardPaths.GenericConfigLocation) + "/kdeglobals")
                }

                function windowColor(key, fallback) {
                    const channels = String(windowColors.value(key, "")).split(",")
                    if (channels.length !== 3 || !channels.every(value => /^\d{1,3}$/.test(value) && Number(value) <= 255))
                        return fallback
                    return Qt.rgba(Number(channels[0]) / 255, Number(channels[1]) / 255, Number(channels[2]) / 255, 1)
                }

                function moveSelection(step, event) {
                    if (windows.count === 0)
                        return
                    switcher.currentIndex = (switcher.currentIndex + step + windows.count) % windows.count
                    event.accepted = true
                }

                Rectangle {
                    anchors.fill: parent
                    radius: 26
                    color: panel.surfaceColor
                    border.color: Qt.tint(color, Qt.alpha(panel.labelColor, 0.20))
                }

                ListView {
                    id: windows

                    anchors.fill: parent
                    anchors.margins: panel.inset
                    orientation: ListView.Horizontal
                    spacing: panel.gap
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    keyNavigationEnabled: false
                    currentIndex: switcher.currentIndex
                    highlightMoveDuration: 0
                    highlightResizeDuration: 0
                    model: switcher.model

                    Accessible.role: Accessible.List
                    Accessible.name: i18n("Switch windows")

                    delegate: MouseArea {
                        id: card

                        required property int index
                        required property string caption
                        required property var icon
                        required property var windowId

                        readonly property bool selected: ListView.isCurrentItem
                        width: panel.cardWidth
                        height: panel.cardHeight
                        hoverEnabled: true
                        onClicked: switcher.model.activate(index)

                        Accessible.role: Accessible.ListItem
                        Accessible.name: caption
                        Accessible.selected: selected
                        Accessible.onPressAction: switcher.model.activate(index)

                        Rectangle {
                            anchors.fill: parent
                            radius: 17
                            color: Qt.tint(panel.surfaceColor,
                                           Qt.alpha(panel.accentColor, card.selected ? 0.24 : card.containsMouse ? 0.13 : 0.06))
                            border.width: card.selected ? 2 : 1
                            border.color: Qt.alpha(panel.accentColor, card.selected ? 1 : 0.20)
                        }

                        Item {
                            anchors.fill: parent
                            anchors.margins: 8
                            anchors.bottomMargin: 40

                            Kirigami.Icon {
                                // The icon is visible when the compositor cannot supply a texture.
                                anchors.centerIn: parent
                                width: Math.min(48, parent.width)
                                height: width
                                source: card.icon
                                fallback: "application-x-executable"
                            }

                            KWin.WindowThumbnail {
                                anchors.fill: parent
                                wId: card.windowId
                            }
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 12
                            text: card.caption
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter
                            color: panel.labelColor
                            font.weight: card.selected ? Font.DemiBold : Font.Normal
                        }
                    }
                }
            }
        }
    }
}
