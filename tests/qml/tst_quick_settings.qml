// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtTest
import KLDE.Shell
import KLDE.Backends

Item {
    id: testRoot
    width: 1280
    height: 720
    Component {
        id: popupComponent
        QuickSettings {}
    }
    Component {
        id: spyComponent
        SignalSpy {}
    }
    TestCase {
        name: "CompactQuickSettings"
        when: windowShown
        property var popup
        function init(): void {
            Tokens.reducedMotion = true;
            Shell.mockScenarios.apply("laptop-balanced");
            popup = createTemporaryObject(popupComponent, testRoot, {
                parent: testRoot,
                y: 80
            });
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);
        }
        function cleanup(): void {
            popup.close();
            Shell.scenes.select("balanced");
            Tokens.reducedMotion = false;
        }
        function test_dndIsKeyboardOperableAndRemainsInSync(): void {
            const dnd = findChild(popup, "quickDnd");
            verify(dnd !== null);
            const before = Shell.state.snapshot.notifications.dnd;
            dnd.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(Shell.state.snapshot.notifications.dnd, !before);
            compare(dnd.selected, !before);
            Shell.state.requestValue("notifications.dnd", before);
            compare(dnd.selected, before);
        }
        function test_everydayControlsFitAt720p(): void {
            const form = findChild(popup, "quickSettingsForm");
            verify(form !== null);
            verify(form.implicitHeight <= popup.availableHeight);
            verify(findChild(popup, "quickMicrophone") !== null);
            verify(findChild(popup, "quickPowerProfile") !== null);
        }
        function test_networkButtonsRemainBalancedAcrossLanguages(): void {
            const wifi = findChild(popup, "quickWifi");
            const bluetooth = findChild(popup, "quickBluetooth");
            for (const locale of ["zh_CN", "en"]) {
                Shell.language.setLocale(locale);
                tryVerify(() => Math.abs(wifi.width - bluetooth.width) <= 1);
                verify(wifi.width >= 120);
            }
        }
        function test_radioDetailsAndToggleAreSeparateTargets_data() {
            return [
                {
                    tag: "wifi",
                    toggleName: "quickWifi",
                    detailsName: "quickShowWifiNetworks",
                    detailsSignal: "wifiNetworksRequested",
                    stateKey: "wifi"
                },
                {
                    tag: "bluetooth",
                    toggleName: "quickBluetooth",
                    detailsName: "quickManageBluetooth",
                    detailsSignal: "manageBluetooth",
                    stateKey: "bluetooth"
                }
            ];
        }
        function test_radioDetailsAndToggleAreSeparateTargets(entry): void {
            const form = findChild(popup, "quickSettingsForm");
            form.canShowWifiNetworks = true;
            form.canManageBluetooth = true;
            form.wifiNetworksLabel = "Wi-Fi networks";
            form.manageBluetoothLabel = "Bluetooth devices";
            const toggle = findChild(form, entry.toggleName);
            const details = findChild(form, entry.detailsName);
            const spy = createTemporaryObject(spyComponent, testRoot, {
                target: form,
                signalName: entry.detailsSignal
            });
            verify(spy.valid);
            const before = Shell.system[entry.stateKey];
            tryVerify(() => details.visible && details.width > 0 && details.x >= toggle.x + toggle.width);
            mouseClick(toggle);
            compare(Shell.system[entry.stateKey], !before);
            compare(spy.count, 0);
            details.forceActiveFocus(Qt.TabFocusReason);
            verify(details.activeFocus);
            keyClick(Qt.Key_Space);
            compare(spy.count, 1);
            compare(Shell.system[entry.stateKey], !before);
        }
        function test_networkClicksKeepBackendStateAndSemantics(): void {
            const wifi = findChild(popup, "quickWifi");
            const bluetooth = findChild(popup, "quickBluetooth");
            verify(wifi.themeReady && bluetooth.themeReady);
            for (const entry of [[wifi, "wifi"], [bluetooth, "bluetooth"]]) {
                const control = entry[0];
                const key = entry[1];
                const before = Shell.system[key];
                mouseClick(control);
                compare(Shell.system[key], !before);
                compare(control.checked, !before);
                control.forceActiveFocus(Qt.TabFocusReason);
                keyClick(Qt.Key_Space);
                compare(Shell.system[key], before);
                compare(control.Accessible.checked, before);
                compare(control.Accessible.role, Accessible.CheckBox);
            }
        }
        function test_volumePointerKeyboardAndExternalUpdates(): void {
            const volume = findChild(popup, "quickVolume");
            verify(volume !== null && volume.enabled);
            mouseClick(volume, volume.width * 0.6, volume.height - 16);
            verify(Shell.system.volume >= 50 && Shell.system.volume <= 70);
            volume.forceActiveFocus(Qt.TabFocusReason);
            const before = Shell.system.volume;
            keyClick(Qt.Key_Right);
            compare(Shell.system.volume, before + 1);
            Shell.system.volume = 37;
            compare(volume.value, 37);
            compare(volume.Accessible.name, I18n.t("shell.effects.volume"));
        }
        function test_wheelAndTrackpadScrollAdjustVolume(): void {
            const volume = findChild(popup, "quickVolume");
            const form = findChild(popup, "quickSettingsForm");
            verify(volume !== null && form !== null);
            Shell.system.volume = 40;
            mouseWheel(volume, volume.width / 2, volume.height / 2, 0, 120);
            compare(Shell.system.volume, 45);
            mouseWheel(volume, volume.width / 2, volume.height / 2, 0, -120);
            compare(Shell.system.volume, 40);
            if (form.allowBackgroundWheelVolume) {
                mouseWheel(form, form.width - 10, 12, 0, 120);
                compare(Shell.system.volume, 45);
            }
        }
        function test_microphoneMuteKeepsTheDeviceGain(): void {
            const microphone = findChild(popup, "quickMicrophone");
            const level = findChild(popup, "quickMicrophoneLevel");
            verify(microphone !== null && microphone.enabled && level !== null);
            verify(Shell.state.requestValue("audio.microphone", 37));
            verify(Shell.state.requestValue("audio.microphoneMuted", true));
            verify(!microphone.checked);
            compare(level.value, 0);
            mouseClick(microphone);
            verify(!Shell.state.snapshot.audio.microphoneMuted);
            compare(Shell.state.snapshot.audio.microphone, 37);
            compare(level.value, 37);

            microphone.forceActiveFocus(Qt.TabFocusReason);
            keyClick(Qt.Key_Space);
            verify(Shell.state.snapshot.audio.microphoneMuted);
            verify(Shell.state.requestValue("audio.microphone", 29));
            keyClick(Qt.Key_Space);
            verify(microphone.Accessible.checked);
            compare(level.value, 29);
        }
        function test_profileSelectionKeepsScenePolicy(): void {
            const profile = findChild(popup, "quickPowerProfile");
            verify(profile !== null && profile.enabled);
            profile.forceActiveFocus(Qt.TabFocusReason);
            keyClick(Qt.Key_End);
            compare(Shell.scenes.activeId, "power-saver");
            Shell.scenes.select("balanced");
            compare(profile.currentIndex, 1);
        }
    }
}
