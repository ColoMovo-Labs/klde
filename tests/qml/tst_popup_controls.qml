// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Visuals
import KLDE.Shell
import KLDE.Backends
import "qrc:/qt/qml/Owo/Vendor/Dux/Common/Contrast.js" as Contrast

Item {
    id: testRoot
    width: 960
    height: 760
    Component {
        id: sessionComponent
        SessionMenu {
            parent: testRoot
        }
    }
    Component {
        id: inputComponent
        InputPopup {
            parent: testRoot
        }
    }
    Component {
        id: inputTriggerComponent
        StatusModule {
            module: Shell.ribbon.modules.find(entry => entry.id === "input")
        }
    }
    Component {
        id: entryComponent
        TrayMenuEntry {
            width: 320
            property var actions: []
            onActivated: (entryId, submenu) => actions = actions.concat([[entryId, submenu]])
        }
    }
    TestCase {
        name: "RealPopupControls"
        when: windowShown
        function init(): void {
            failOnWarning(/.*/);
            Tokens.reducedMotion = true;
            Shell.language.setLocale("en");
        }
        function cleanup(): void {
            Tokens.darkMode = false;
            Tokens.reducedMotion = false;
            Tokens.accentChoice = "auto";
        }
        function test_logoutCancelHasInitialFocusAndCloses(): void {
            const popup = createTemporaryObject(sessionComponent, testRoot);
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);
            const cancel = findChild(popup, "cancelLogout");
            const confirm = findChild(popup, "confirmLogout");
            verify(cancel.themeReady && confirm.themeReady);
            tryCompare(cancel, "activeFocus", true);
            compare(confirm.enabled, Shell.session.managed);
            keyClick(Qt.Key_Space);
            tryCompare(popup, "opened", false);
        }
        function test_logoutEscapePreservesTheExistingClosePolicy(): void {
            const popup = createTemporaryObject(sessionComponent, testRoot);
            popup.open();
            tryCompare(popup, "opened", true);
            keyClick(Qt.Key_Escape);
            tryCompare(popup, "opened", false);
        }
        function test_logoutUsesAnOpaqueReadableSurface(): void {
            const popup = createTemporaryObject(sessionComponent, testRoot, { backdropSource: testRoot });
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);
            verify(popup.background.backdropSource === null);
            compare(popup.background.backgroundMode, "opaque");
            verify(!popup.background.nativeBlurDesired);

            const title = findChild(popup, "logoutDialogTitle");
            const detail = findChild(popup, "logoutDialogDetail");
            const cancel = findChild(popup, "cancelLogout");
            const confirm = findChild(popup, "confirmLogout");
            for (const dark of [false, true]) {
                Tokens.darkMode = dark;
                for (const accent of ["auto", "teal", "lilac", "apricot"]) {
                    Tokens.accentChoice = accent;
                    const surface = popup.background.fill;
                    compare(surface.a, 1);
                    verify(Contrast.ratio(title.color, surface) >= 4.5);
                    verify(Contrast.ratio(detail.color, surface) >= 4.5);
                    compare(cancel.backgroundColor.a, 1);
                    verify(Contrast.ratio(cancel.textColor, cancel.backgroundColor) >= 4.5);
                    verify(Contrast.ratio(confirm.textColor, confirm.backgroundColor) >= 4.5);
                }
            }
        }
        function test_inputPopupCentersOnItsTriggerAndClampsToTheOutput(): void {
            const popup = createTemporaryObject(inputComponent, testRoot);
            const trigger = createTemporaryObject(inputTriggerComponent, testRoot);
            verify(popup !== null);
            verify(trigger !== null);
            trigger.ribbonAnchorX = 480;
            popup.anchorControl = trigger;
            popup.open();
            tryCompare(popup, "opened", true);
            tryVerify(() => popup.x + popup.width / 2 === 480);
            trigger.ribbonAnchorX = 550;
            tryVerify(() => popup.x + popup.width / 2 === 550);
            trigger.ribbonAnchorX = 10;
            tryCompare(popup, "x", popup.edgeMargin);
            trigger.ribbonAnchorX = testRoot.width - 10;
            tryVerify(() => popup.x + popup.width + popup.edgeMargin === testRoot.width);
            popup.close();
        }
        function test_inputButtonsRequestTheExistingPreviewBackend(): void {
            verify(Shell.input.simulated);
            const popup = createTemporaryObject(inputComponent, testRoot);
            popup.open();
            tryCompare(popup, "opened", true);
            verify(Shell.input.methods.length > 1);
            for (const method of Shell.input.methods.slice(0, 2)) {
                tryVerify(() => {
                    const candidate = popup.contentItem.children.find(child => child.objectName === "inputMethod-" + method.id);
                    return candidate !== undefined && candidate.themeReady;
                });
                const button = popup.contentItem.children.find(child => child.objectName === "inputMethod-" + method.id);
                button.forceActiveFocus(Qt.TabFocusReason);
                keyClick(Qt.Key_Space);
                compare(Shell.input.currentId, method.id);
                // Fcitx's changed notification may rebuild the method model.
                tryVerify(() => {
                    const selected = popup.contentItem.children.find(child => child.objectName === "inputMethod-" + method.id);
                    return selected !== undefined && selected.Accessible.checked && selected.checked;
                });
                compare(popup.contentItem.children.find(child => child.objectName === "inputMethod-" + method.id).Accessible.role, Accessible.RadioButton);
            }
            mouseClick(findChild(popup, "closeInputPopup"));
            tryCompare(popup, "opened", false);
        }
        function test_trayEntryRequestsActionsAndWaitsForConfirmedState(): void {
            const entry = createTemporaryObject(entryComponent, testRoot, {
                entry: {
                    id: 7,
                    label: "<b>Literal menu label</b>",
                    enabled: true,
                    separator: false,
                    checkable: true,
                    checked: false,
                    submenu: false
                }
            });
            verify(entry !== null);
            const label = findChild(entry, "trayMenuEntryText");
            compare(label.textFormat, Text.PlainText);
            compare(entry.Accessible.name, "<b>Literal menu label</b>");
            mouseClick(entry);
            compare(entry.actions.length, 1);
            compare(entry.actions[0][0], 7);
            compare(entry.Accessible.checked, false);
            compare(entry.checked, false);
            entry.forceActiveFocus(Qt.TabFocusReason);
            keyClick(Qt.Key_Space);
            compare(entry.actions.length, 2);
            compare(entry.checked, false);
            entry.entry = {
                id: 7,
                label: "Confirmed",
                enabled: true,
                separator: false,
                checkable: true,
                checked: true,
                submenu: false
            };
            compare(entry.Accessible.checked, true);
            compare(entry.checked, true);
            compare(label.text, "Confirmed");
        }
        function test_traySubmenuRightKeyAndDisabledSeparators(): void {
            const entry = createTemporaryObject(entryComponent, testRoot, {
                entry: {
                    id: 11,
                    label: "Submenu",
                    enabled: true,
                    separator: false,
                    checkable: false,
                    checked: false,
                    submenu: true
                }
            });
            entry.forceActiveFocus(Qt.TabFocusReason);
            keyClick(Qt.Key_Right);
            compare(entry.actions.length, 1);
            compare(entry.actions[0][1], true);
            entry.entry = {
                id: 12,
                label: "",
                enabled: true,
                separator: true,
                checkable: false,
                checked: false,
                submenu: false
            };
            compare(entry.enabled, false);
            compare(entry.Accessible.ignored, true);
            compare(entry.implicitHeight, Tokens.space8);
            mouseClick(entry);
            compare(entry.actions.length, 1);
        }
    }
}
