/*
SPDX-FileCopyrightText: 2011 Martin Gräßlin <mgraesslin@kde.org>
SPDX-FileCopyrightText: 2023 Nate Graham <nate@kde.org>
SPDX-FileCopyrightText: 2026 KLDE contributors

SPDX-License-Identifier: GPL-2.0-or-later
*/

// Modified 2026-11-01: defer a secret response until KScreenLocker has installed
// its pending PAM/DBus prompt; ignore prompt-clear notifications. Authentication
// and authenticated exit remain entirely owned by the system authenticator.
// Modified 2026-11-28: optional bottom password capsule.

import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.kde.kirigami 2.20 as Kirigami
import org.kde.plasma.extras 2.0 as PlasmaExtras
import org.kde.plasma.components 3.0 as PlasmaComponents3
import org.kde.kscreenlocker 1.0 as ScreenLocker

Item {
    id: root

    signal switchUserClicked()

    property alias notification: message.text
    property bool switchUserEnabled
    property bool capsLockOn
    property bool authSucceeded: false
    property bool capsuleAppearance: false
    property color capsuleFill: Kirigami.Theme.backgroundColor
    property color capsuleInk: Kirigami.Theme.textColor
    property color capsuleAccent: Kirigami.Theme.highlightColor
    property color accountInk: capsuleInk
    readonly property string accountName: kscreenlocker_userName

    function resetFocus() {
        password.forceActiveFocus();
    }

    implicitWidth: capsuleAppearance ? Kirigami.Units.gridUnit * 15
                                     : layoutItem.implicitWidth + Kirigami.Units.largeSpacing * 2
    implicitHeight: layoutItem.implicitHeight + (capsuleAppearance ? 0 : Kirigami.Units.largeSpacing * 2)

    ColumnLayout {
        id: layoutItem
        anchors.centerIn: parent
        width: root.capsuleAppearance ? root.width : implicitWidth
        spacing: Kirigami.Units.largeSpacing

        PlasmaComponents3.Label {
            id: message
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: ""
            font.bold: true
            color: root.capsuleAppearance ? root.accountInk : Kirigami.Theme.textColor

            visible: opacity > 0
            opacity: text == "" ? 0 : 1
            Behavior on opacity {
                NumberAnimation {
                    duration: Kirigami.Units.longDuration
                }
            }
        }

        PlasmaComponents3.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: i18n("Warning: Caps Lock on")
            font.bold: true
            color: root.capsuleAppearance ? root.accountInk : Kirigami.Theme.textColor

            visible: opacity > 0
            opacity: root.capsLockOn ? 1 : 0
            Behavior on opacity {
                NumberAnimation {
                    duration: Kirigami.Units.longDuration
                }
            }
        }

        PlasmaComponents3.Label {
            Layout.fillWidth: true
            visible: !root.capsuleAppearance || root.accountName.length === 0
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: kscreenlocker_userName.length == 0 ? i18nd("kscreenlocker_greet", "The session is locked") :
                                                       i18nd("kscreenlocker_greet", "The session has been locked by %1", kscreenlocker_userName)
        }
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 46
            implicitHeight: implicitWidth
            radius: width / 2
            visible: root.capsuleAppearance && root.accountName.length > 0
            color: root.capsuleFill
            border.color: Qt.alpha(root.capsuleAccent, 0.6)

            Text {
                anchors.centerIn: parent
                text: root.accountName.slice(0, 1).toLocaleUpperCase()
                color: root.capsuleInk
                font.pixelSize: 20
                font.weight: Font.DemiBold
                Accessible.ignored: true
            }
        }

        PlasmaComponents3.Label {
            Layout.fillWidth: true
            visible: root.capsuleAppearance && root.accountName.length > 0
            text: root.accountName
            textFormat: Text.PlainText
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            color: root.accountInk
            font.weight: Font.DemiBold
        }

        Item {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: root.capsuleAppearance
            implicitWidth: password.implicitWidth
            implicitHeight: passwordRow.implicitHeight + (root.capsuleAppearance ? 8 : 0)

            Rectangle {
                visible: root.capsuleAppearance
                anchors.fill: parent
                radius: height / 2
                color: root.capsuleFill
                border.width: password.activeFocus || capsuleUnlock.visualFocus ? 2 : 1
                border.color: Qt.alpha(root.capsuleAccent, border.width === 2 ? 1 : 0.48)
            }

            RowLayout {
                id: passwordRow
                anchors.fill: parent
                anchors.margins: root.capsuleAppearance ? 4 : 0
                spacing: root.capsuleAppearance ? 4 : 0

                PlasmaExtras.PasswordField {
                    id: password
                    objectName: "lockerPasswordField"
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.capsuleAppearance ? 34 : implicitHeight
                    implicitWidth: Kirigami.Units.gridUnit * 15
                    enabled: !authenticator.busy
                    placeholderText: authenticator.promptForSecret || i18nd("kscreenlocker_greet", "Password")
                    text: PasswordSync.password
                    Kirigami.Theme.inherit: root.capsuleAppearance || !background || !background.visible
                    Keys.onEnterPressed: authenticator.startAuthenticating()
                    Keys.onReturnPressed: authenticator.startAuthenticating()
                    Keys.onEscapePressed: {
                        password.text = ""
                        password.text = Qt.binding(() => PasswordSync.password)
                    }
                }

                PlasmaComponents3.ToolButton {
                    id: capsuleUnlock
                    objectName: "lockerCapsuleUnlock"
                    visible: root.capsuleAppearance
                    enabled: !authenticator.graceLocked && !authenticator.busy
                    text: i18nd("kscreenlocker_greet", "Un&lock")
                    display: PlasmaComponents3.ToolButton.IconOnly
                    icon.name: Qt.application.layoutDirection === Qt.RightToLeft ? "go-previous" : "go-next"
                    onClicked: authenticator.startAuthenticating()
                }
            }
        }

        Binding {
            target: PasswordSync
            property: "password"
            value: password.text
        }

        PlasmaComponents3.Label {
            visible: authenticator.authenticatorTypes & ScreenLocker.Authenticator.Fingerprint
            text: i18nd("kscreenlocker_greet", "(or place your fingerprint on the reader)")
            Layout.fillWidth: true
        }

        PlasmaComponents3.Label {
            visible: authenticator.authenticatorTypes & ScreenLocker.Authenticator.Smartcard
            text: i18nd("kscreenlocker_greet", "(or use your smartcard)")
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: Kirigami.Units.largeSpacing

            PlasmaComponents3.Button {
                text: i18nd("kscreenlocker_greet", "&Switch Users")
                icon.name: "system-switch-user"
                visible: root.switchUserEnabled
                onClicked: switchUserClicked()
            }

            PlasmaComponents3.Button {
                visible: !root.capsuleAppearance
                text: i18nd("kscreenlocker_greet", "Un&lock")
                icon.name: "unlock"
                enabled: !authenticator.graceLocked
                onClicked: authenticator.startAuthenticating()
            }
        }
    }

    Connections {
        target: authenticator

        function onFailed() {
            root.notification = i18nd("kscreenlocker_greet", "Unlocking failed");
        }
        function onBusyChanged() {
            if (!authenticator.busy && !root.authSucceeded) {
                root.notification = "";
                password.selectAll();
                root.resetFocus();
            }
        }
        function onInfoMessageChanged() {
            root.notification = Qt.binding(() => authenticator.infoMessage);
        }
        function onErrorMessageChanged() {
            root.notification = Qt.binding(() => authenticator.errorMessage);
        }
        function onPromptForSecretChanged() {
            Qt.callLater(function() {
                if (!root.authSucceeded && authenticator.promptForSecret.length > 0)
                    authenticator.respond(password.text);
            });
        }
        function onSucceeded() {
            root.authSucceeded = true
            Qt.quit()
        }
    }

    Component {
        id: capsuleInputBackground
        Item {
            readonly property var margins: ({left: 9, right: 0, top: 0, bottom: 0})
        }
    }

    Component.onCompleted: {
        if (root.capsuleAppearance)
            password.background = capsuleInputBackground.createObject(password);
        root.resetFocus();
    }
}
