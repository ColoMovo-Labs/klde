// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Owo.Visuals
import KLDE.Shell
import KLDE.Backends

Item {
    id: testRoot
    width: 1000
    height: 700
    Component {
        id: overviewComponent
        WindowOverview {
            parent: testRoot
        }
    }
    TestCase {
        name: "WindowOverview"
        when: windowShown
        function test_keyboardOverviewActivates(): void {
            const overview = createTemporaryObject(overviewComponent, testRoot);
            verify(overview !== null);
            overview.open();
            tryCompare(overview, "opened", true);
            compare(overview.visibleWindows.length, 1);
            const grid = findChild(overview, "windowOverviewGrid");
            verify(grid !== null);
            tryCompare(grid, "activeFocus", true);
            keyClick(Qt.Key_Return);
            tryCompare(overview, "opened", false);
        }
        function test_deleteUsesBackendCloseRequest(): void {
            const overview = createTemporaryObject(overviewComponent, testRoot);
            verify(overview !== null);
            compare(overview.visibleWindows.length, 1);
            overview.closeWindow(0);
            compare(overview.visibleWindows.length, 1);
        }
        function test_closeButtonAndWorkspaceChipsWork(): void {
            const overview = createTemporaryObject(overviewComponent, testRoot);
            verify(overview !== null);
            overview.open();
            tryCompare(overview, "opened", true);
            const ws2 = findChild(overview, "overviewWorkspace-2");
            if (ws2) {
                mouseClick(ws2);
                compare(Shell.windowManager.activeWorkspace, "workspace-2");
                Shell.windowManager.activateWorkspace("workspace-1");
            }
            const closeBtn = findChild(overview, "closeWindowOverview");
            verify(closeBtn !== null && closeBtn.enabled);
            mouseClick(closeBtn);
            tryCompare(overview, "opened", false);
        }
        function test_keyboardAndMoveToWorkspaceWork(): void {
            verify(Shell.mockScenarios.apply("laptop-balanced"));
            const overview = createTemporaryObject(overviewComponent, testRoot);
            verify(overview !== null);
            overview.open();
            tryCompare(overview, "opened", true);
            Shell.windowManager.activateWorkspace("workspace-1");
            keyClick(Qt.Key_BracketRight);
            compare(Shell.windowManager.activeWorkspace, "workspace-2");
            keyClick(Qt.Key_BracketLeft);
            compare(Shell.windowManager.activeWorkspace, "workspace-1");

            tryCompare(overview.visibleWindows[0], "id", "demo-terminal");
            const moveTargets = findChild(overview, "overviewMoveTargets");
            verify(moveTargets !== null);
            const nextWorkspace = Shell.windowManager.workspaces.findIndex(space => space.id === "workspace-2");
            verify(nextWorkspace >= 0);
            tryVerify(() => moveTargets.itemAt(nextWorkspace)?.enabled === true);
            const moveBtn = moveTargets.itemAt(nextWorkspace);
            mouseClick(moveBtn);
            compare(Shell.windowManager.windows[0].workspaceId, "workspace-2");
            Shell.windowManager.moveWindow("demo-terminal", "workspace-1");
            overview.close();
        }
    }
}
