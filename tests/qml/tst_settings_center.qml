// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtTest
import KLDE.Shell
import KLDE.Backends

Item {
    id: testRoot
    width: 1280
    height: 800
    Component {
        id: centerComponent
        SettingsCenter {}
    }
    TestCase {
        name: "SettingsCenter"
        when: windowShown
        property var center
        function init(): void {
            Tokens.reducedMotion = true;
            Shell.mockScenarios.apply("laptop-balanced");
            Shell.language.setLocale("en");
            center = createTemporaryObject(centerComponent, testRoot, {
                parent: testRoot
            });
            verify(center !== null);
            center.open();
            tryCompare(center, "opened", true);
        }
        function cleanup(): void {
            center.close();
            Shell.settings.reset("appearance.accent");
            Tokens.reducedMotion = false;
        }
        function test_everyPageLoadsAndHasAHeadline(): void {
            const loader = findChild(center, "settingsPageLoader");
            const headline = findChild(center, "settingsHeadline");
            verify(loader !== null && headline !== null);
            compare(center.pages.length, 15);
            verify(center.pages.some(entry => entry.id === "extensions"));
            for (const entry of center.pages) {
                center.openPage(entry.id);
                compare(center.page, entry.id);
                tryVerify(() => loader.status === Loader.Ready && loader.item !== null);
                compare(headline.text, I18n.t("settings.page." + entry.id));
                verify(loader.item.implicitHeight > 0);
            }
        }
        function test_wallpaperAndClockSettingsHaveOneHome(): void {
            center.openPage("appearance");
            const loader = findChild(center, "settingsPageLoader");
            tryCompare(loader, "status", Loader.Ready);
            // Repeater delegates are visual children of the grid.
            function findControl(item, name) {
                if (item.objectName === name)
                    return item;
                for (const child of item.children) {
                    const control = findControl(child, name);
                    if (control !== null)
                        return control;
                }
                return null;
            }
            for (const name of ["backgroundImport", "foregroundImport", "settingsDepthGenerate"]) {
                const button = findControl(loader.item, name);
                verify(button !== null, name);
                verify(button.enabled, name);
            }

            const canvas = findControl(loader.item, "openClockCanvasFromEffects");
            verify(canvas !== null && canvas.enabled);
            verify(findControl(loader.item, "openClockCanvasFromFonts") === null);
            verify(findControl(loader.item, "settingsAmbient") === null);
            verify(findControl(loader.item, "settingsDockMode") === null);
            let requestedView = "";
            center.viewRequested.connect(view => requestedView = view);
            revealControl(canvas);
            mouseClick(canvas);
            compare(requestedView, "clock-canvas");

            center.openPage("desktop");
            tryCompare(loader, "status", Loader.Ready);
            for (const name of ["settingsDockMode", "settingsAmbient"])
                verify(findControl(loader.item, name) !== null, name);
            for (const name of ["wallpaperAddress", "settingsDepthGenerate", "openClockCanvasFromFonts",
                                "desktopOpenClockCanvas", "openClockCanvasFromEffects"])
                verify(findControl(loader.item, name) === null, name);
        }
        function test_keyboardNavigatesCategoriesAndCloses(): void {
            const navigation = findChild(center, "settingsNavigation");
            verify(navigation !== null);
            tryVerify(() => navigation.activeFocus);
            compare(center.page, "appearance");
            keyClick(Qt.Key_Down);
            compare(center.page, "desktop");
            keyClick(Qt.Key_Down);
            compare(center.page, "ribbon");
            keyClick(Qt.Key_Up);
            compare(center.page, "desktop");
            keyClick(Qt.Key_Tab, Qt.ControlModifier);
            compare(center.page, "ribbon");
            keyClick(Qt.Key_Right);
            verify(!navigation.activeFocus);
            keyClick(Qt.Key_Escape);
            tryCompare(center, "opened", false);
        }
        function test_enterMovesFocusIntoThePage(): void {
            center.openPage("network");
            const navigation = findChild(center, "settingsNavigation");
            navigation.forceActiveFocus();
            keyClick(Qt.Key_Return);
            const wifi = findChild(center, "settingsWifi");
            verify(wifi !== null);
            tryVerify(() => wifi.activeFocus);
        }
        function test_displaysListEveryScreen(): void {
            verify(Shell.screens.count >= 1);
            center.openPage("displays");
            const first = Shell.screens.get(0);
            tryCompare(findChild(center, "settingsScreens"), "count", Shell.screens.count);
            verify(first.geometry.width > 0);
            verify(first.pixelRatio > 0);
            verify(findChild(center, "settingsDockAllScreens") !== null);
        }
        function test_aboutSummarizesSimulatedSources(): void {
            center.openPage("about");
            tryVerify(() => findChild(center, "settingsSources") !== null);
            compare(findChild(center, "settingsSources").count, 16);
            const loader = findChild(center, "settingsPageLoader");
            const network = loader.item.sources.find(source => source.id === "network");
            compare(network.live, Shell.state.livePaths.indexOf("network.enabled") >= 0);
            verify(!loader.item.sources.find(source => source.id === "android").live);
        }
        function test_wallpaperControlsSupportAddressesAndPaletteChoices(): void {
            center.openPage("appearance");
            tryVerify(() => findChild(center, "wallpaperAddress") !== null);
            const address = findChild(center, "wallpaperAddress");
            verify(!address.enabled); // previews cannot import onto the host
            const choice = findChild(center, "wallpaperPaletteStyle");
            verify(choice !== null);
            compare(choice.count, 10);
        }
        function test_themeCardsFollowMouseKeyboardAndExternalChanges(): void {
            center.openPage("appearance");
            const group = findChild(center, "appearanceThemeChoice");
            verify(group !== null);
            const scroll = findChild(center, "settingsPageScroll");
            const point = group.mapToItem(scroll.contentItem, 0, 0);
            scroll.contentItem.contentY = Math.max(0, point.y - 50);
            mouseClick(findChild(group, "appearanceThemeChoice-1"));
            compare(Shell.scenes.current.visual.theme, "dark");
            Shell.scenes.customize("theme", "light");
            tryCompare(group, "currentIndex", 0);
            group.forceActiveFocus();
            keyClick(Qt.Key_End);
            compare(Shell.scenes.current.visual.theme, "auto");
            keyClick(Qt.Key_Left);
            compare(Shell.scenes.current.visual.theme, "dark");
            Shell.scenes.customize("theme", "light");
        }
        function revealControl(control): void {
            const scroll = findChild(center, "settingsPageScroll");
            const point = control.mapToItem(scroll.contentItem, 0, 0);
            scroll.contentItem.contentY = Math.max(0, scroll.contentItem.contentY + point.y - 50);
            wait(20);
        }
        function test_materialControlsKeepSettingsBindings(): void {
            center.openPage("appearance");
            const toggle = findChild(center, "appearanceTransparency");
            verify(toggle !== null && toggle.themeReady);
            revealControl(toggle);
            const before = Shell.scenes.current.visual.transparency;
            mouseClick(toggle, toggle.width - 28, toggle.height / 2);
            compare(Shell.scenes.current.visual.transparency, !before);
            compare(toggle.checked, !before);
            Shell.scenes.customize("transparency", before);
            compare(toggle.checked, before);
            toggle.forceActiveFocus(Qt.TabFocusReason);
            keyClick(Qt.Key_Space);
            compare(Shell.scenes.current.visual.transparency, !before);
            Shell.scenes.customize("transparency", before);
            compare(toggle.checked, before);
            const select = findChild(center, "appearanceBlurQuality");
            verify(select !== null);
            revealControl(select);
            select.forceActiveFocus(Qt.TabFocusReason);
            keyClick(Qt.Key_End);
            compare(Shell.scenes.current.visual.blurQuality, 3);
            keyClick(Qt.Key_Home);
            compare(Shell.scenes.current.visual.blurEnabled, false);
            compare(select.currentIndex, 0);
            compare(Shell.scenes.current.visual.blurQuality, 3);
            Shell.scenes.setBlurQuality(1);
            compare(select.currentIndex, 1);
            compare(Shell.scenes.current.visual.blurEnabled, true);
            const reset = findChild(center, "appearanceResetScene");
            verify(reset !== null && reset.themeReady);
            revealControl(reset);
            mouseClick(reset);
            compare(Shell.scenes.current.customized, false);
        }
        function test_titleBaselinesAndIndependentScrollBounds(): void {
            const title = findChild(center, "settingsNavigationTitle");
            const headline = findChild(center, "settingsHeadline");
            const navigation = findChild(center, "settingsNavigation");
            const scroll = findChild(center, "settingsPageScroll");
            verify(title !== null && headline !== null && navigation !== null);
            const left = title.mapToItem(center.contentItem, 0, title.baselineOffset);
            const right = headline.mapToItem(center.contentItem, 0, headline.baselineOffset);
            // Content starts 12px inside the popup, so both title tops are 32px.
            compare(Math.round(title.mapToItem(center.contentItem, 0, 0).x), 20);
            compare(Math.round(title.mapToItem(center.contentItem, 0, 0).y), 20);
            verify(Math.abs(left.y - right.y) <= 1);
            compare(navigation.boundsBehavior, Flickable.StopAtBounds);
            const flickable = scroll.contentItem;
            compare(flickable.boundsBehavior, Flickable.StopAtBounds);
            const end = Math.max(0, flickable.contentHeight - flickable.height);
            verify(end > 0);
            flickable.contentY = end;
            const reset = findChild(center, "appearanceResetScene");
            verify(reset !== null);
            const bottom = reset.mapToItem(flickable, 0, reset.height);
            verify(bottom.y <= flickable.height + 1 && bottom.y > 0);
            navigation.forceActiveFocus();
            for (let i = 1; i < center.pages.length; i++)
                keyClick(Qt.Key_Down);
            tryCompare(center, "page", "about");
            verify(navigation.currentItem.y - navigation.contentY >= -1);
            verify(navigation.currentItem.y + navigation.currentItem.height - navigation.contentY <= navigation.height + 1);
            for (let i = 1; i < center.pages.length; i++)
                keyClick(Qt.Key_Up);
            tryCompare(center, "page", "appearance");
            tryCompare(flickable, "contentY", 0);
            compare(Math.round(title.mapToItem(center.contentItem, 0, 0).y), 20);
        }
        function test_accentIsStoredInSettings(): void {
            Shell.settings.setValue("appearance.accent", "lilac");
            compare(Shell.settings.values["appearance.accent"], "lilac");
            verify(!Shell.settings.persistent);
        }
        function test_systemSettingsRemainDisabledInPreview(): void {
            verify(!Shell.systemSettings.enabled);
            for (const page of ["network", "sound", "displays", "workspaces", "language", "about"]) {
                center.openPage(page);
                const loader = findChild(center, "settingsPageLoader");
                tryVerify(() => loader.status === Loader.Ready && loader.item !== null);
                if (page === "workspaces") {
                    verify(!findChild(center, "workspaceCreate").enabled);
                    continue;
                }
                const panel = page === "network" ? "network" : page === "sound" ? "sound" : page === "displays" ? "kcm_kscreen" : page === "workspaces" ? "kcm_kwin_virtualdesktops" : "system";
                const button = findChild(loader.item, "systemSettings-" + panel);
                verify(button !== null);
                verify(!button.enabled);
            }
        }
        function test_everySettingsSwitchRespondsToClicks(): void {
            // Desktop page switches + Dock logo controls
            center.openPage("desktop");
            const loader = findChild(center, "settingsPageLoader");
            tryVerify(() => loader.status === Loader.Ready && loader.item !== null);
            verify(findChild(loader.item, "importDockLogo") !== null);
            verify(findChild(loader.item, "resetDockLogo") !== null);
            const desktopSwitches = [
                {
                    name: "settingsAmbient",
                    read: () => Shell.state.snapshot.appearance.ambient
                }
            ];
            for (const entry of desktopSwitches) {
                const sw = findChild(loader.item, entry.name);
                verify(sw !== null && sw.enabled);
                revealControl(sw);
                const before = entry.read();
                mouseClick(sw, sw.width - 28, sw.height / 2);
                compare(entry.read(), !before);
                mouseClick(sw, 24, sw.height / 2);
                compare(entry.read(), before);
            }
            // Ribbon switches
            center.openPage("ribbon");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsRibbonCompact") !== null);
            const compact = findChild(loader.item, "settingsRibbonCompact");
            const beforeCompact = Shell.ribbon.compact;
            mouseClick(compact, compact.width - 28, compact.height / 2);
            compare(Shell.ribbon.compact, !beforeCompact);
            Shell.ribbon.compact = beforeCompact;
            const tempToggle = findChild(loader.item, "ribbonModuleToggle-temperature");
            verify(tempToggle !== null && tempToggle.enabled);
            tryVerify(() => tempToggle.parent.width <= loader.item.width - 60);
            const tempBefore = tempToggle.checked;
            revealControl(tempToggle);
            mouseClick(tempToggle, tempToggle.width - 28, tempToggle.height / 2);
            tryVerify(() => Shell.ribbon.modules.find(m => m.id === "temperature").enabled === !tempBefore);
            tryVerify(() => findChild(loader.item, "ribbonModuleToggle-temperature").checked === !tempBefore);
            Shell.ribbon.setVisible("temperature", tempBefore);
            // Displays switches
            center.openPage("displays");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsNightMode") !== null);
            const night = findChild(loader.item, "settingsNightMode");
            const nightBefore = Shell.system.nightMode;
            mouseClick(night, night.width - 28, night.height / 2);
            compare(Shell.system.nightMode, !nightBefore);
            Shell.system.nightMode = nightBefore;
            for (const key of [["settingsRibbonAllScreens", "ribbon.allScreens"], ["settingsDockAllScreens", "dock.allScreens"]]) {
                const sw = findChild(loader.item, key[0]);
                const before = Shell.settings.values[key[1]] === true;
                revealControl(sw);
                mouseClick(sw, sw.width - 28, sw.height / 2);
                compare(Shell.settings.values[key[1]] === true, !before);
                Shell.settings.setValue(key[1], before);
            }
            // Network switches (inside RowLayout with MockBadge)
            center.openPage("network");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsWifi") !== null);
            for (const pair of [["settingsWifi", "wifi"], ["settingsBluetooth", "bluetooth"]]) {
                const sw = findChild(loader.item, pair[0]);
                verify(sw !== null && sw.enabled);
                verify(sw.width < loader.item.width);
                const before = Shell.system[pair[1]];
                mouseClick(sw, sw.width - 28, sw.height / 2);
                compare(Shell.system[pair[1]], !before);
                mouseClick(sw, 24, sw.height / 2);
                compare(Shell.system[pair[1]], before);
            }
            // Android & Language switches
            center.openPage("android");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsWaydroidAvailable") !== null);
            const androidSw = findChild(loader.item, "settingsWaydroidAvailable");
            const androidBefore = Shell.waydroid.state.available;
            mouseClick(androidSw, androidSw.width - 28, androidSw.height / 2);
            compare(Shell.waydroid.state.available, !androidBefore);
            Shell.state.requestValue("waydroid.available", androidBefore);
            center.openPage("language");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsInputSimplified") !== null);
            const simp = findChild(loader.item, "settingsInputSimplified");
            const simpBefore = Shell.state.snapshot.input.simplified;
            revealControl(simp);
            mouseClick(simp, simp.width - 28, simp.height / 2);
            compare(Shell.state.snapshot.input.simplified, !simpBefore);
            Shell.state.requestValue("input.simplified", simpBefore);
        }
        function test_aboutOpensUpdatesAndAndroidMultiWindowToggles(): void {
            center.openPage("about");
            const loader = findChild(center, "settingsPageLoader");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "aboutOpenUpdates") !== null);
            verify(findChild(loader.item, "aboutCopyDiagnostics") !== null);
            const openUpdates = findChild(loader.item, "aboutOpenUpdates");
            revealControl(openUpdates);
            mouseClick(openUpdates);
            compare(center.page, "updates");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsUpdatesHeadline") !== null);

            center.openPage("android");
            tryVerify(() => loader.status === Loader.Ready && findChild(loader.item, "settingsWaydroidMultiWindow") !== null);
            Shell.state.requestValue("waydroid.available", true);
            const mw = findChild(loader.item, "settingsWaydroidMultiWindow");
            revealControl(mw);
            verify(mw.enabled);
            const beforeMw = Shell.waydroid.state.multiWindow;
            mouseClick(mw, mw.width - 28, mw.height / 2);
            compare(Shell.waydroid.state.multiWindow, !beforeMw);
            Shell.waydroid.setMultiWindow(beforeMw);
            Shell.state.requestValue("waydroid.available", false);
        }
    }
}
