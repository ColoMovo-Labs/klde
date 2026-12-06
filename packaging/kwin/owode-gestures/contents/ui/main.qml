// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.kwin 3.0

Item {
    id: root

    property bool openingOverview: false

    DBusCall {
        id: effectsState
        service: "org.kde.KWin"
        path: "/Effects"
        dbusInterface: "org.freedesktop.DBus.Properties"
        method: "GetAll"
        arguments: ["org.kde.kwin.Effects"]
        onFinished: reply => {
            const effects = reply[0]
            if (Array.from(effects.activeEffects).includes("overview"))
                root.openingOverview = false
            else if (Array.from(effects.loadedEffects).includes("overview"))
                overview.call()
            else
                shellOverview.call()
        }
        onFailed: shellOverview.call()
    }

    DBusCall {
        id: overview
        service: "org.kde.kglobalaccel"
        path: "/component/kwin"
        dbusInterface: "org.kde.kglobalaccel.Component"
        method: "invokeShortcut"
        arguments: ["Overview"]
        onFinished: root.openingOverview = false
        onFailed: shellOverview.call()
    }

    DBusCall {
        id: shellOverview
        service: "org.owode.Session"
        path: "/org/owode/Session"
        dbusInterface: "org.owode.Session1"
        method: "openWindowOverview"
        onFinished: root.openingOverview = false
        onFailed: root.openingOverview = false
    }

    SwipeGestureHandler {
        id: swipeUp
        direction: SwipeGestureHandler.Direction.Up
        fingerCount: 3
        deviceType: SwipeGestureHandler.Device.Touchpad
        onActivated: {
            // The KWin shortcut toggles Overview. Repeating an upward swipe only opens it.
            if (root.openingOverview)
                return
            root.openingOverview = true
            effectsState.call()
        }
    }
}
