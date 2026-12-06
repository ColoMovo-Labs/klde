// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtTest
import KLDE.Shell
import KLDE.Backends

Item {
    id: testRoot
    width: 1080
    height: 1000
    Component {
        id: centerComponent
        NotificationCenter {}
    }
    Component {
        id: candidateComponent
        CandidatePreview {}
    }
    Component {
        id: ambientComponent
        AmbientDesktop {
            width: 640
            height: 800
        }
    }
    Component {
        id: labComponent
        MockLab {}
    }
    Component {
        id: ribbonComponent
        StatusRibbon {
            width: testRoot.width
            height: implicitHeight
        }
    }
    Component {
        id: workspaceIndicatorComponent
        WorkspaceIndicator {
            compact: true
            grouped: true
            maximumMarkers: 2
        }
    }
    SignalSpy {
        id: ribbonActionSpy
        signalName: "action"
    }
    Component {
        id: temporalComponent
        TemporalCapsule {}
    }
    Component {
        id: wallpaperComponent
        SettingsCenter {
            page: "desktop"
        }
    }
    Component {
        id: temporalPanelComponent
        TemporalSettings {}
    }
    Component {
        id: lockSurfaceComponent
        LockScreenSurface {
            width: 1920
            height: 1080
            stateName: "ambient"
        }
    }
    Component {
        id: welcomeComponent
        WelcomeFlow {
            width: 1280
            height: 800
        }
    }
    Component {
        id: islandComponent
        SystemIsland {
            stateName: "notification"
        }
    }
    TestCase {
        name: "VisualLabInteraction"
        when: windowShown
        function init(): void {
            Shell.mockScenarios.apply("laptop-balanced");
            Tokens.reducedMotion = true;
            Tokens.densityMode = 1;
        }
        function cleanup(): void {
            Shell.mockScenarios.apply("laptop-balanced");
            Tokens.reducedMotion = false;
            Tokens.densityMode = 1;
        }
        function test_workspaceMarkersAndActionsShareCenterline(): void {
            const indicator = createTemporaryObject(workspaceIndicatorComponent, testRoot);
            verify(indicator !== null);
            const marker = findChild(indicator, "workspaceMarker-" + indicator.markers[0].name);
            const other = findChild(indicator, "workspaceMarker-" + indicator.markers[1].name);
            const overflow = findChild(indicator, "workspaceOverflow");
            const add = findChild(indicator, "workspaceAdd");
            verify(marker && other && overflow && add);
            // The mock has no create operation. Show this control to exercise
            // the same row geometry used by the native window manager.
            add.visible = true;
            for (const density of [0, 1, 2]) {
                Tokens.densityMode = density;
                tryCompare(marker, "height", Tokens.ribbonHeight - Tokens.space8);
                verify(overflow.visible);
                for (const control of [other, overflow, add]) {
                    compare(control.height, marker.height);
                    compare(control.mapToItem(indicator, 0, control.height / 2).y,
                        marker.mapToItem(indicator, 0, marker.height / 2).y);
                }
            }
        }
        function test_desktopClockCanBeDisabledFromTheKeyboard(): void {
            const panel = createTemporaryObject(temporalPanelComponent, testRoot, {
                parent: testRoot
            });
            panel.open();
            tryCompare(panel, "opened", true);
            const choice = findChild(panel, "desktopModeChoice");
            choice.forceActiveFocus();
            keyClick(Qt.Key_Space);
            tryCompare(choice.popup, "opened", true);
            keyClick(Qt.Key_End);
            keyClick(Qt.Key_Return);
            compare(Shell.state.snapshot.appearance.ambient, true);
            compare(Shell.state.snapshot.appearance.focus, true);
            choice.forceActiveFocus();
            keyClick(Qt.Key_Space);
            tryCompare(choice.popup, "opened", true);
            keyClick(Qt.Key_Home);
            keyClick(Qt.Key_Return);
            compare(Shell.state.snapshot.appearance.ambient, false);
            compare(Shell.state.snapshot.appearance.focus, false);
            panel.close();
        }
        function test_ambientCompositionFitsShortSurfaces(): void {
            const ambient = createTemporaryObject(ambientComponent, testRoot, {
                width: 1366
            });
            const composition = findChild(ambient, "ambientComposition");
            verify(composition !== null);
            for (const height of [320, 420, 600, 900]) {
                ambient.height = height;
                wait(0);
                verify(composition.height <= height + 1, "Ambient height: " + height);
                verify(composition.y >= -1);
                const media = findChild(ambient, "ambientMediaCard");
                verify(media !== null);
                if (height < Tokens.ambientMediaMinimumHeight) {
                    compare(media.visible, false);
                } else {
                    compare(media.visible, true);
                    const mediaPosition = media.mapToItem(ambient, 0, 0);
                    const compositionBottom = composition.y + composition.height;
                    verify(compositionBottom <= mediaPosition.y - Tokens.space8, "Central clock avoids media at height " + height);
                }
            }
        }
        function test_temporalStateAndCacheControls(): void {
            const capsule = createTemporaryObject(temporalComponent, testRoot);
            verify(capsule !== null);
            verify(Shell.mockScenarios.apply("rainy-evening"));
            compare(capsule.reading.phase, "rainy-evening");
            verify(capsule.rainy);
            verify(Shell.mockScenarios.apply("wallpaper-depth-enabled"));
            compare(Shell.wallpaperEffects.state.effectiveMode, "depth");
            Shell.wallpaperEffects.clearPreview();
            compare(Shell.wallpaperEffects.state.effectiveMode, "normal");
            const panel = createTemporaryObject(wallpaperComponent, testRoot, {
                parent: testRoot
            });
            verify(panel !== null);
            panel.open();
            tryCompare(panel, "opened", true);
            panel.close();
        }
        function test_lockSurfaceStatesKeepStableGeometry(): void {
            const surface = createTemporaryObject(lockSurfaceComponent, testRoot, {
                parent: testRoot,
                width: 1920,
                height: 1080
            });
            verify(surface !== null);
            const ambientClock = findChild(surface, "lockAmbientClock");
            verify(ambientClock !== null);
            surface.stateName = "auth";
            wait(0);
            const authPanel = findChild(surface, "lockAuthenticationPanel");
            verify(authPanel !== null);
            compare(authPanel.visible, true);
            const password = findChild(surface, "lockPasswordField");
            verify(password !== null);
            surface.stateName = "error";
            wait(0);
            const error = findChild(surface, "lockError");
            verify(error !== null);
            compare(error.visible, true);
            surface.stateName = "fallback";
            wait(0);
            compare(authPanel.visible, false);
            compare(ambientClock.visible, true);
        }
        function test_temporalCapsuleContentIsOpticallyCentered(): void {
            const capsule = createTemporaryObject(temporalComponent, testRoot, {
                parent: testRoot,
                sizeMode: "standard",
                width: Tokens.temporalWidth,
                height: Tokens.temporalHeight
            });
            verify(capsule !== null);
            const content = findChild(capsule, "temporalTextColumn");
            verify(content !== null);
            const position = content.mapToItem(capsule, 0, 0);
            compare(Math.round(position.x + content.width / 2), Math.round(capsule.width / 2));
            verify(Math.abs(position.x - (capsule.width - position.x - content.width)) <= 1, "Temporal text insets stay symmetric");
        }
        function test_ambientWeatherHonorsUnavailableState(): void {
            const ambient = createTemporaryObject(ambientComponent, testRoot);
            verify(Shell.mockScenarios.apply("weather-provider-error"));
            const label = findChild(ambient, "ambientWeather");
            verify(label !== null);
            compare(label.text, I18n.t("friendly.weather.unavailable"));
        }
        function test_layoutRequestsCrossTheQmlModelBoundary(): void {
            verify(Shell.state.requestValue("workspaces.layouts", [0, 1, 2, 3, 0]));
            compare(Shell.windowManager.workspaces[3].layout, 3);
            verify(!Shell.state.requestValue("workspaces.layouts", [false, 1, 2, 3, 0]));
            verify(!Shell.state.requestValue("workspaces.layouts", [null, 1, 2, 3, 0]));
            verify(!Shell.state.requestValue("workspaces.layouts", [0.5, 1, 2, 3, 0]));
            compare(Shell.windowManager.workspaces[0].layout, 0);
            verify(Shell.state.requestValue("workspaces.active", 4));
            compare(Shell.windowManager.activeWorkspace, "workspace-4");
        }
        function test_scenarioSelectorCanBeUsedFromTheKeyboard(): void {
            const panel = createTemporaryObject(labComponent, testRoot, {
                parent: testRoot
            });
            panel.open();
            tryCompare(panel, "opened", true);
            const selector = findChild(panel, "scenarioSelector");
            verify(selector !== null);
            selector.forceActiveFocus();
            keyClick(Qt.Key_Space);
            tryCompare(selector.popup, "opened", true);
            keyClick(Qt.Key_End);
            keyClick(Qt.Key_Return);
            tryCompare(selector.popup, "opened", false);
            compare(Shell.mockScenarios.activeId, "weather-extreme-cold");
            compare(Shell.state.snapshot.weather.temperature, -32);
            panel.close();
        }
        function test_dateUsesTheSelectedLocale(): void {
            Shell.language.setLocale("zh_CN");
            verify(I18n.date("2026-10-17T08:30:00", true).indexOf("周六") >= 0);
            Shell.language.setLocale("en");
            verify(I18n.date("2026-10-17T08:30:00", true).indexOf("Sat") >= 0);
        }
        function test_notificationClearPropagatesToState(): void {
            const panel = createTemporaryObject(centerComponent, testRoot, {
                parent: testRoot
            });
            verify(panel !== null);
            panel.open();
            tryCompare(panel, "opened", true);
            const clear = findChild(panel, "clearNotifications");
            verify(clear !== null);
            clear.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(Shell.notifications.count, 0);
            compare(Shell.state.snapshot.notifications.count, 0);
            panel.close();
        }
        function test_candidateIsKeyboardSelectableWithoutHostInput(): void {
            const panel = createTemporaryObject(candidateComponent, testRoot, {
                parent: testRoot
            });
            panel.open();
            tryCompare(panel, "opened", true);
            panel.focusCandidate(1);
            keyClick(Qt.Key_Space);
            compare(panel.selectedIndex, 1);
            verify(Shell.state.requestValue("input.simplified", false));
            compare(panel.simplified, false);
            panel.close();
        }
        function test_ribbonIsAlwaysOneRowAndRemainsBounded(): void {
            const ribbon = createTemporaryObject(ribbonComponent, testRoot);
            verify(ribbon !== null);
            for (const screenWidth of [640, 1024, 1366, 1600, 1920, 2560, 3440]) {
                const width = screenWidth - 2 * Shell.ribbon.margin;
                ribbon.x = Shell.ribbon.margin;
                ribbon.width = width;
                for (const density of [0, 1, 2]) {
                    Tokens.densityMode = density;
                    wait(0);
                    verify(ribbon.implicitHeight > 0);
                    compare(ribbon.stacked, false);
                    tryVerify(() => ribbon.implicitHeight <= Tokens.ribbonBandHeight + 1, 1000, "one band after density/layout polish");
                    const center = findChild(ribbon, "ribbonCenter");
                    verify(center !== null);
                    const left = findChild(ribbon, "ribbonLeft");
                    const right = findChild(ribbon, "ribbonRight");
                    verify(left !== null);
                    const leftPosition = left.mapToItem(ribbon, 0, 0);
                    const rightPosition = right.mapToItem(ribbon, 0, 0);
                    const centerPosition = center.mapToItem(ribbon, 0, 0);
                    verify(leftPosition.x + left.width <= centerPosition.x - Tokens.ribbonGroupGap + 1);
                    verify(rightPosition.x >= centerPosition.x + center.width + Tokens.ribbonGroupGap - 1);
                    compare(leftPosition.y, 0);
                    compare(rightPosition.y, 0);
                    for (const section of [left, right]) {
                        for (const id of ["workspaces", "notifications", "context", "input", "telemetry", "connectivity", "tray", "power"]) {
                            const group = findChild(section, "ribbonGroup-" + id);
                            if (group && group.parent.visible && group.entries.length > 0) {
                                tryVerify(() => {
                                    const position = group.mapToItem(ribbon, 0, 0);
                                    const start = section.mapToItem(ribbon, 0, 0).x;
                                    return Math.abs(position.y) < 1 && position.x >= start - 1 && position.x + group.width <= start + section.width + 1;
                                }, 1000, id + " stays inside lane after positioner polish");
                            }
                        }
                    }
                    verify(right !== null);
                    // Row polish may update a slot width while the per-group
                    // assertions yield. Read mapped positions after that polish;
                    // a saved QPointF describes the previous layout, not this one.
                    tryVerify(() => Math.abs(right.mapToItem(ribbon, 0, 0).x + right.width - ribbon.width) < 1, 1000, "right lane reaches the ribbon edge");
                    tryVerify(() => Math.abs(center.mapToItem(ribbon, center.width / 2, center.height / 2).x - ribbon.width / 2) < 1, 1000, "clock stays on the screen axis");
                    console.info("axis-geometry", screenWidth, density, ribbon.x + center.mapToItem(ribbon, center.width / 2, center.height / 2).x - screenWidth / 2, "right-edge", right.mapToItem(ribbon, right.width, 0).x);
                    for (const section of [ribbon.leftHost, ribbon.centerHost, ribbon.rightHost]) {
                        verify(section.x >= 0);
                        verify(section.x + section.width <= width + 1);
                    }
                }
            }
            const center = findChild(ribbon, "ribbonCenter");
            for (const id of ["bluetooth", "audio", "settings"]) {
                verify(Shell.ribbon.setVisible(id, false));
                wait(0);
                verify(Math.abs(center.mapToItem(ribbon, center.width / 2, center.height / 2).x - ribbon.width / 2) <= 1);
            }
            Shell.ribbon.reset();
            Shell.mockScenarios.apply("desktop-no-battery");
            compare(Shell.state.snapshot.capabilities.battery, false);
        }
        function test_foldedRibbonControlsRemainKeyboardAccessible(): void {
            const ribbon = createTemporaryObject(ribbonComponent, testRoot, {
                width: 608
            });
            ribbonActionSpy.target = ribbon;
            ribbonActionSpy.clear();
            const overflow = findChild(ribbon, "ribbonOverflow-2");
            const leftOverflow = findChild(ribbon, "ribbonOverflow-0");
            verify(!leftOverflow || !leftOverflow.visible);
            tryVerify(() => overflow.visible && overflow.parent.visible);
            overflow.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(ribbonActionSpy.count, 1);
            compare(ribbonActionSpy.signalArguments[0][0], "ribbon-overflow");
            ribbonActionSpy.target = null;
        }
        function test_ribbonShowsCanonicalGroupsAndOpensSettingsOnRightClick(): void {
            const ribbon = createTemporaryObject(ribbonComponent, testRoot, {
                width: 1568
            });
            ribbonActionSpy.target = ribbon;
            ribbonActionSpy.clear();
            const left = findChild(ribbon, "ribbonLeft");
            const right = findChild(ribbon, "ribbonRight");
            const ordered = (section, ids) => {
                let previous = -1;
                for (const id of ids) {
                    const group = findChild(section, "ribbonGroup-" + id);
                    if (!group || !group.visible || group.mapToItem(ribbon, 0, 0).x <= previous)
                        return false;
                    previous = group.mapToItem(ribbon, 0, 0).x;
                }
                return true;
            };
            tryVerify(() => ordered(left, ["workspaces", "notifications", "context"]));
            tryVerify(() => ordered(right, ["input", "telemetry", "connectivity", "power"]));
            mouseClick(ribbon, 40, 20, Qt.RightButton);
            tryCompare(ribbonActionSpy, "count", 1);
            compare(ribbonActionSpy.signalArguments[0][0], "ribbon-settings");
            verify(ribbon.implicitHeight <= Tokens.ribbonBandHeight + 1);
            // Toggling live edit mode shows toolbar without altering restingHeight
            const restBefore = ribbon.restingHeight;
            Shell.ribbon.editing = true;
            tryVerify(() => findChild(ribbon, "ribbonEditToolbar").visible);
            compare(ribbon.restingHeight, restBefore);
            verify(ribbon.implicitHeight > restBefore);
            mouseClick(findChild(ribbon, "ribbonEditDone"));
            compare(Shell.ribbon.editing, false);
            ribbonActionSpy.target = null;
        }
        function test_welcomeChineseSubtitlesMatchTheLanguageChoice() {
            const locale = Shell.language.locale;
            const voice = Shell.language.voice;
            const flow = createTemporaryObject(welcomeComponent, testRoot);
            const cute = findChild(flow, "welcomeCuteChinese");
            verify(cute !== null);
            cute.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(Shell.language.locale, "zh_CN");
            compare(Shell.language.voice, "cute");
            flow.next();
            compare(findChild(flow, "welcomeIntro").text, "让我们开始接下来的旅行吧～");
            flow.pageIndex = 0;
            const standard = findChild(flow, "welcomeChinese");
            standard.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(Shell.language.voice, "standard");
            flow.next();
            compare(findChild(flow, "welcomeIntro").text, "新的开始\n新的体验\n从这里出发\n奔向星辰大海");
            Shell.language.setLocale(locale);
            Shell.language.setVoice(voice);
        }
        function test_welcomeUsesLiveChoicesAndDoesNotRestoreDefaults() {
            const theme = Shell.scenes.current.visual.theme;
            const locale = Shell.language.locale;
            const flow = createTemporaryObject(welcomeComponent, testRoot);
            verify(flow !== null);
            compare(flow.pageCount, 6);
            compare(flow.pageId, "language");

            const english = findChild(flow, "welcomeEnglish");
            verify(english !== null);
            english.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(Shell.language.locale, "en");
            compare(findChild(flow, "welcomeLanguageTitle").text, "Choose your language");
            const continueButton = findChild(flow, "welcomeLanguageContinue");
            continueButton.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(flow.pageId, "welcome");

            flow.next();
            compare(flow.pageId, "appearance");
            const dark = findChild(flow, "welcomeTheme-dark");
            verify(dark !== null);
            dark.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(Shell.scenes.current.visual.theme, "dark");
            flow.next();
            compare(flow.pageId, "input");
            flow.next();
            compare(flow.pageId, "window");
            const floating = findChild(flow, "welcomeLayout-0");
            const tiled = findChild(flow, "welcomeLayout-1");
            verify(floating && tiled && !findChild(flow, "welcomeLayout-2"));
            tiled.forceActiveFocus();
            keyClick(Qt.Key_Space);
            tryCompare(tiled, "checked", true);
            flow.next();
            compare(flow.pageId, "ready");
            flow.pageIndex = 2;
            verify(findChild(flow, "welcomeTheme-dark").checked);
            Shell.scenes.customize("theme", theme);
            Shell.language.setLocale(locale);
        }
        function test_systemIslandHonorsEventPriority(): void {
            const island = createTemporaryObject(islandComponent, testRoot, {
                parent: testRoot
            });
            verify(island !== null);
            compare(island.stateName, "notification");
            verify(!island.requestState("progress", 1));
            compare(island.stateName, "notification");
            verify(island.requestState("authorization", 7));
            compare(island.stateName, "authorization");
            island.returnToIdle();
            compare(island.stateName, "idle");
        }
    }
}
