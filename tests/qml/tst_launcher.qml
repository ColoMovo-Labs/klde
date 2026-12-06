// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtTest
import KLDE.Shell
import KLDE.Backends

Item {
    id: testRoot
    width: 800
    height: 600
    Component {
        id: launcherComponent
        Launcher {}
    }
    TestCase {
        name: "LauncherInteraction"
        when: windowShown
        property var popup
        function init(): void {
            Tokens.reducedMotion = true;
            Shell.search.query = "";
            popup = createTemporaryObject(launcherComponent, testRoot, {
                "parent": testRoot
            });
            verify(popup !== null);
            popup.open();
            tryCompare(popup, "opened", true);
        }
        function cleanup(): void {
            popup.close();
            Shell.search.query = "";
            Tokens.reducedMotion = false;
        }
        function test_searchFocusTypingAndEnterActivation(): void {
            const search = findChild(popup, "launcherSearch");
            verify(search !== null);
            tryCompare(search, "activeFocus", true);
            keyClick(Qt.Key_T);
            compare(Shell.search.query, "t");
            Shell.search.query = "terminal";
            compare(Shell.search.count, 1);
            keyClick(Qt.Key_Return);
            tryCompare(popup, "opened", false);
            verify(Shell.message.indexOf("Terminal") >= 0);
        }
        function test_gridAndListKeepTheSearchAndKeyboardActivation(): void {
            const search = findChild(popup, "launcherSearch");
            const listButton = findChild(popup, "launcherListButton");
            const gridButton = findChild(popup, "launcherGridButton");
            verify(popup.gridMode);
            Shell.search.query = "terminal";
            listButton.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(popup.gridMode, false);
            compare(Shell.search.query, "terminal");
            gridButton.forceActiveFocus();
            keyClick(Qt.Key_Space);
            compare(popup.gridMode, true);
            compare(Shell.search.count, 1);
            search.forceActiveFocus();
            keyClick(Qt.Key_Return);
            tryCompare(popup, "opened", false);
        }
        function test_gridArrowsSelectAndLaunchAdjacentApplications(): void {
            popup.width = 400;
            const grid = findChild(popup, "launcherGridResults");
            const search = findChild(popup, "launcherSearch");
            tryVerify(() => popup.gridColumns >= 2 && popup.gridColumns < Shell.search.count);
            keyClick(Qt.Key_Left);
            compare(popup.currentIndex, 0);
            keyClick(Qt.Key_Down);
            tryCompare(grid, "currentIndex", popup.gridColumns);
            keyClick(Qt.Key_Up);
            compare(popup.currentIndex, 0);
            keyClick(Qt.Key_Right);
            tryCompare(grid, "currentIndex", 1);
            verify(grid.currentItem.selected);
            compare(search.activeFocus, true);
            compare(Shell.search.idAt(1), "web");
            keyClick(Qt.Key_Return);
            tryCompare(popup, "opened", false);
            verify(Shell.message.indexOf("Browser") >= 0);
        }
        function test_arrowsNavigateFilteredResultsWithoutChangingSearch(): void {
            const search = findChild(popup, "launcherSearch");
            const listButton = findChild(popup, "launcherListButton");
            const list = findChild(popup, "launcherResults");
            keyClick(Qt.Key_E);
            compare(Shell.search.query, "e");
            verify(Shell.search.count > 1);
            compare(search.cursorPosition, 1);
            keyClick(Qt.Key_Right);
            compare(search.cursorPosition, 1);
            compare(popup.currentIndex, 1);
            keyClick(Qt.Key_Left);
            compare(popup.currentIndex, 0);
            mouseClick(listButton);
            verify(!popup.gridMode);
            keyClick(Qt.Key_Down);
            tryCompare(list, "currentIndex", 1);
            verify(list.currentItem.selected);
            keyClick(Qt.Key_Up);
            tryCompare(list, "currentIndex", 0);
            Shell.search.query = "no-launcher-match-12345";
            compare(Shell.search.count, 0);
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            compare(popup.currentIndex, -1);
            verify(popup.opened);
        }
        function test_escapeClosesTheLauncher(): void {
            keyClick(Qt.Key_Escape);
            tryCompare(popup, "opened", false);
        }
        function test_clearSearchButtonClearsQueryAndKeepsFocus(): void {
            const search = findChild(popup, "launcherSearch");
            const clearBtn = findChild(popup, "launcherClearSearch");
            verify(search !== null && clearBtn !== null);
            compare(clearBtn.visible, false);
            Shell.search.query = "terminal";
            compare(clearBtn.visible, true);
            mouseClick(clearBtn);
            compare(Shell.search.query, "");
            compare(clearBtn.visible, false);
            tryCompare(search, "activeFocus", true);
        }
    }
}
