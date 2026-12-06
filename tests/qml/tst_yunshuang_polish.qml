// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Controls
import Owo.Visuals
import KLDE.Shell
import KLDE.Backends

Item {
    id: root
    width: 1280
    height: 720

    Component {
        id: checkBoxComponent
        OwoCheckBox {
            text: "Test check"
        }
    }

    Component {
        id: textAreaComponent
        OwoTextArea {
            width: 240
        }
    }

    Component {
        id: quickSettingsComponent
        QuickSettings {}
    }

    Component {
        id: captureComponent
        CaptureOverlay {
            anchors.fill: parent
        }
    }

    SignalSpy {
        id: quickViewSpy
        signalName: "viewRequested"
    }

    TestCase {
        name: "YunShuangPolish"
        when: windowShown

        function test_newOwoControlsAreThemeReadyAndCheckable(): void {
            const box = createTemporaryObject(checkBoxComponent, root);
            const area = createTemporaryObject(textAreaComponent, root);
            verify(box !== null && area !== null);
            verify(box.themeReady && area.themeReady);
            compare(box.Accessible.role, Accessible.CheckBox);
            verify(!box.checked);
            box.toggle();
            verify(box.checked);
        }

        function test_quickSettingsAutoLockReflectsBackendAvailability(): void {
            Tokens.reducedMotion = true;
            const popup = createTemporaryObject(quickSettingsComponent, root, {
                parent: root,
                y: 80
            });
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);

            const expand = findChild(popup, "quickExpand");
            const profile = findChild(popup, "quickPowerProfile");
            verify(expand !== null && profile !== null);
            compare(profile.Accessible.role, Accessible.ComboBox);

            mouseClick(expand);
            verify(popup.expanded);
            const autoLock = findChild(popup, "quickAutoLock");
            const clockCanvas = findChild(popup, "quickClockCanvas");
            verify(autoLock !== null && autoLock.visible);
            verify(clockCanvas !== null && clockCanvas.visible);
            tryVerify(() => autoLock.width > 0 && autoLock.height > 0 && autoLock.y > clockCanvas.y);
            quickViewSpy.target = popup;
            quickViewSpy.clear();
            const initialMins = Shell.session.autoLockMinutes;
            compare(autoLock.enabled, Shell.session.managed && initialMins >= 0);
            if (!autoLock.enabled) {
                mouseClick(autoLock);
                compare(quickViewSpy.count, 0);
            }
            compare(Shell.session.autoLockMinutes, initialMins);

            mouseClick(clockCanvas);
            compare(quickViewSpy.count, 1);
            compare(quickViewSpy.signalArguments[0][0], "clock-canvas");
            quickViewSpy.target = null;

            popup.close();
            Tokens.reducedMotion = false;
        }

        function test_quickThemeToggleSwitchesTheme(): void {
            Tokens.reducedMotion = true;
            const prevTheme = Shell.scenes.current.visual.theme;
            const popup = createTemporaryObject(quickSettingsComponent, root, {
                parent: root,
                y: 80
            });
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);
            const themeBtn = findChild(popup, "quickTheme");
            verify(themeBtn !== null && themeBtn.visible);
            const expectedFirst = (prevTheme === "auto" ? Tokens.darkMode : prevTheme === "dark") ? "light" : "dark";
            mouseClick(themeBtn);
            compare(Shell.scenes.current.visual.theme, expectedFirst);
            compare(themeBtn.selected, expectedFirst === "dark");
            mouseClick(themeBtn);
            compare(Shell.scenes.current.visual.theme, expectedFirst === "dark" ? "light" : "dark");
            Shell.scenes.customize("theme", prevTheme);
            popup.close();
            Tokens.reducedMotion = false;
        }

        function test_separateTrayGroupSingleOverflowAndScreenshotName(): void {
            const trayModule = Shell.ribbon.modules.find(m => m.id === "tray");
            verify(trayModule !== undefined);
            compare(trayModule.group, "tray");

            Shell.language.setLocale("zh_CN");
            compare(I18n.t("yunshuang.screenshot.title"), "截屏");
            Shell.language.setLocale("en");
            compare(I18n.t("yunshuang.screenshot.title"), "Screenshot");

            const popup = createTemporaryObject(quickSettingsComponent, root, {
                parent: root,
                y: 80
            });
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);
            const wifiBtn = findChild(popup, "quickWifi");
            verify(wifiBtn !== null);
            const tile = wifiBtn.parent.parent;
            verify(tile.implicitHeight < 88);
            const bg = tile.children[0];
            verify(bg.radius <= Tokens.radiusXL);
            verify(wifiBtn.mapToItem(tile, 0, 0).x + wifiBtn.leftPadding >= Tokens.space16);
            popup.close();
        }

        function test_notificationAppCountsAndEntryAt(): void {
            const counts = Shell.notifications.appCounts;
            verify(counts.length >= 0);
            if (Shell.notifications.count > 0) {
                const first = Shell.notifications.entryAt(0);
                verify(first.id !== undefined);
                verify(Shell.notifications.appCountAt(0).source !== undefined);
            }
            verify(Shell.notifications.entryAt(-1).id === undefined);
        }

        function test_captureOverlayOpensAndResetsSelection(): void {
            const overlay = createTemporaryObject(captureComponent, root);
            verify(overlay !== null);
            overlay.openOverlay();
            verify(overlay.active);
            verify(overlay.selW >= 280);
            verify(overlay.selH >= 200);
            overlay.closeOverlay();
            verify(!overlay.active);
        }

        function test_glyphFollowsMonetAccentAndPreservesBrandLogo(): void {
            const prevAccent = Tokens.accentChoice;
            const icon = Qt.createQmlObject('import QtQuick; import Owo.Visuals; Glyph { name: "wifi" }', root);
            const brand = Qt.createQmlObject('import QtQuick; import Owo.Visuals; Glyph { name: "klde" }', root);
            verify(icon !== null && brand !== null);
            Tokens.accentChoice = "teal";
            const tealColor = icon.color.toString();
            Tokens.accentChoice = "lilac";
            const lilacColor = icon.color.toString();
            verify(tealColor !== lilacColor);
            compare(brand.color.toString(), "#00000000");
            icon.destroy();
            brand.destroy();
            Tokens.accentChoice = prevAccent;
        }
    }
}
