// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "quickSettings"
    signal blurRequested
    signal settingsRequested
    signal viewRequested(string view)
    signal screenshotRequested
    property bool expanded: false
    readonly property var snapshot: Shell.state.snapshot
    readonly property QtObject wifiBackend: Shell.wifiNetworks
    property bool wifiOpen: false
    onWifiOpenChanged: {
        if (wifiBackend)
            wifiBackend.setNetworkListVisible(wifiOpen);
        if (!wifiOpen && opened)
            Qt.callLater(form.wifiNetworksButton.forceActiveFocus);
    }
    onClosed: wifiOpen = false
    padding: parent && parent.height < 720 ? Tokens.space16 : Tokens.space24
    width: Math.min(Tokens.panelWidth + Tokens.space16, parent ? parent.width - Tokens.space32 : Tokens.panelWidth)
    height: Math.min((wifiOpen && wifiPane.item ? wifiPane.item.implicitHeight : form.implicitHeight) + topPadding + bottomPadding, parent ? Math.max(240, parent.height - y - Tokens.space16) : Tokens.previewHeight)
    contentItem: StackLayout {
        currentIndex: root.wifiOpen ? 1 : 0
        ScrollView {
            id: scroller
            contentWidth: availableWidth
            clip: true
            QuickSettingsContent {
                id: form
                width: scroller.availableWidth
                height: implicitHeight
                wifiOn: root.snapshot.network.enabled
                wifiAvailable: root.snapshot.capabilities.wifi
                volumeAvailable: root.snapshot.capabilities.audioOutput
                nightAvailable: Shell.applications.preview || Shell.state.livePaths.indexOf("nightMode") >= 0
                profileAvailable: Shell.applications.preview || root.snapshot.capabilities.powerProfiles
                bluetoothOn: root.snapshot.bluetooth.enabled
                bluetoothAvailable: root.snapshot.capabilities.bluetooth
                brightnessAvailable: root.snapshot.capabilities.brightness
                microphoneAvailable: root.snapshot.capabilities.microphone
                microphoneOn: microphoneAvailable && !root.snapshot.audio.microphoneMuted
                darkThemeOn: Shell.scenes.current.visual.theme === "auto" ? Tokens.darkMode : Shell.scenes.current.visual.theme === "dark"
                nightOn: Shell.system.nightMode
                quietOn: Shell.scenes.current.visual.motion === 0
                dndOn: root.snapshot.notifications.dnd
                expandedControls: root.expanded
                allowBackgroundWheelVolume: scroller.contentHeight <= scroller.availableHeight
                onVolumeScrolled: delta => {
                    Shell.system.volume = Math.max(0, Math.min(100, Shell.system.volume + delta));
                }
                expandLabel: I18n.t(root.expanded ? "yunshuang.quick.collapse" : "yunshuang.quick.expand")
                clockCanvasLabel: I18n.t("clock.canvas.open")
                autoLockLabel: I18n.t("yunshuang.quick.auto-lock")
                autoLockAvailable: Shell.session.managed && Shell.session.autoLockMinutes >= 0
                autoLockDetail: !autoLockAvailable ? I18n.t("lab.unavailable") : Shell.session.autoLockMinutes === 0 ? I18n.t("settings.autolock.never") : I18n.t("settings.autolock.minutes").arg(Shell.session.autoLockMinutes)
                wifiDetail: !wifiAvailable ? I18n.t("lab.unavailable") : !wifiOn ? I18n.t("settings.network.off") : (Shell.applications.preview ? root.snapshot.network.ssid : root.snapshot.network.wifiSsid) || I18n.t("lab.network.offline")
                bluetoothDetail: bluetoothAvailable ? "" : I18n.t("lab.unavailable")
                canManageBluetooth: bluetoothAvailable && Shell.systemSettings.enabled && Shell.systemSettings.entries.some(entry => entry.id === "bluetooth" && entry.available)
                manageBluetoothLabel: I18n.t("settings.bridge.bluetooth")
                canShowWifiNetworks: root.wifiBackend !== null && (wifiAvailable || wifiOn)
                wifiNetworksLabel: I18n.t("quick.wifi.networks")
                screenshotLabel: I18n.t("yunshuang.screenshot.title")
                onManageBluetooth: {
                    if (Shell.systemSettings.open("bluetooth"))
                        root.close();
                }
                onWifiNetworksRequested: root.wifiOpen = true
                // The panel title; a quiet marker joins it while any control here is simulated.
                provenance: I18n.t("shell.quick.title") + (Shell.applications.preview ? "  ·  " + I18n.t("settings.mock.badge") : "")
                clockText: Shell.time.reading.timeText
                dateText: I18n.date(Shell.time.reading.dateTime, true) + (Shell.applications.preview ? " · " + I18n.t("settings.mock.badge") : "")
                wifiLabel: I18n.t("shell.network.wifi")
                bluetoothLabel: I18n.t("shell.network.bluetooth")
                themeLabel: I18n.t("quick.theme.toggle")
                dndLabel: I18n.t("lab.dnd")
                nightLabel: I18n.t("shell.effects.night")
                motionLabel: I18n.t("shell.effects.quiet")
                microphoneLabel: I18n.t("lab.module.microphone")
                brightnessLabel: I18n.t("shell.effects.brightness")
                volumeLabel: I18n.t("shell.effects.volume")
                unavailableLabel: I18n.t("lab.unavailable")
                settingsLabel: I18n.t("shell.settings.open")
                moreLabel: I18n.t("settings.open")
                closeLabel: I18n.t("shell.quick.close")
                profileAccessibleLabel: I18n.t("quick.power-profile")
                editLabel: I18n.t("yunshuang.ribbon.edit")
                powerLabel: Shell.session.managed ? I18n.t("session.logout.confirm") : I18n.t("destructive.session.preview")
                brightnessSlider.value: Shell.system.brightness
                volumeSlider.value: Shell.system.volume
                microphoneSlider.value: root.snapshot.audio.microphoneMuted ? 0 : root.snapshot.audio.microphone
                profileLabels: [I18n.t("shell.scene.performance"), I18n.t("shell.scene.balanced"), I18n.t("shell.scene.saver")]
                profileChoice.currentIndex: Shell.scenes.activeId === "performance" ? 0 : Shell.scenes.activeId === "balanced" ? 1 : 2
            }
        }
        ScrollView {
            id: wifiScroll
            contentWidth: availableWidth
            clip: true
            Loader {
                id: wifiPane
                width: wifiScroll.availableWidth
                active: root.wifiOpen && root.wifiBackend !== null
                onLoaded: item.focusBack()
                sourceComponent: QuickWifiNetworks {
                    backend: root.wifiBackend
                    wifiOn: root.snapshot.network.enabled
                    wifiAvailable: root.snapshot.capabilities.wifi
                    onBackRequested: root.wifiOpen = false
                    onSettingsRequested: {
                        if (Shell.systemSettings.open("wifi"))
                            root.close();
                    }
                }
            }
        }
    }
    Connections {
        target: form.screenshotButton
        function onClicked(): void {
            root.screenshotRequested();
        }
    }
    Connections {
        target: form.editButton
        function onClicked(): void {
            root.close();
            root.viewRequested("ribbon-settings");
        }
    }
    Connections {
        target: form.expandButton
        function onClicked(): void {
            root.expanded = !root.expanded;
        }
    }
    Connections {
        target: form.clockCanvasButton
        function onClicked(): void {
            root.close();
            root.viewRequested("clock-canvas");
        }
    }
    Connections {
        target: form.autoLockButton
        function onClicked(): void {
            root.close();
            root.viewRequested("power-scenes");
        }
    }
    Connections {
        target: form.themeButton
        function onClicked(): void {
            const currentlyDark = Shell.scenes.current.visual.theme === "auto" ? Tokens.darkMode : Shell.scenes.current.visual.theme === "dark";
            Shell.scenes.customize("theme", currentlyDark ? "light" : "dark");
        }
    }
    Connections {
        target: form.closeButton
        function onClicked(): void {
            root.close();
        }
    }
    Connections {
        target: form.settingsButton
        function onClicked(): void {
            root.close();
            root.settingsRequested();
        }
    }
    Connections {
        target: form.powerButton
        function onClicked(): void {
            if (Shell.session.managed)
                root.viewRequested("session");
            else
                Shell.system.requestSessionAction("shutdown");
        }
    }
    Connections {
        target: form.wifiButton
        function onClicked(): void {
            Shell.system.wifi = !Shell.system.wifi;
        }
    }
    Connections {
        target: form.bluetoothButton
        function onClicked(): void {
            Shell.system.bluetooth = !Shell.system.bluetooth;
        }
    }
    Connections {
        target: form.nightButton
        function onClicked(): void {
            Shell.system.nightMode = !Shell.system.nightMode;
        }
    }
    Connections {
        target: form.motionButton
        function onClicked(): void {
            Shell.scenes.customize("motion", Tokens.reducedMotion ? 1 : 0);
        }
    }
    Connections {
        target: form.dndButton
        function onClicked(): void {
            Shell.state.requestValue("notifications.dnd", !root.snapshot.notifications.dnd);
        }
    }
    Connections {
        target: form.microphoneButton
        function onClicked(): void {
            Shell.state.requestValue("audio.microphoneMuted", !root.snapshot.audio.microphoneMuted);
        }
    }
    Connections {
        target: form.brightnessSlider
        function onMoved(): void {
            Shell.system.brightness = Math.round(form.brightnessSlider.value);
        }
    }
    Connections {
        target: form.volumeSlider
        function onMoved(): void {
            Shell.system.volume = Math.round(form.volumeSlider.value);
        }
    }
    Connections {
        target: form.microphoneSlider
        function onMoved(): void {
            Shell.state.requestValue("audio.microphone", Math.round(form.microphoneSlider.value));
        }
    }
    Connections {
        target: form.profileChoice
        function onActivated(index: int): void {
            Shell.scenes.select(["performance", "balanced", "power-saver"][index]);
        }
    }
    Connections {
        target: form.moreButton
        function onClicked(): void {
            root.close();
            root.settingsRequested();
        }
    }
}
