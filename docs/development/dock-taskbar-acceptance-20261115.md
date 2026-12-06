# Dock taskbar acceptance — 2026-11-15

The current task model tracks window lifetime, including minimized windows.
Unpinned applications remain in Dock while they own a task. A single minimized
window is restored and focused by its existing Dock button; a multi-window
application opens its existing window chooser. Activation raises the selected
instance rather than launching another process. Closed unpinned tasks disappear,
while pinned launchers retain their configured presence.

## Actual native verification

CNB Debian 13, Qt 6.8.2, KWin 6.3.6 and nested Xvfb/Mesa llvmpipe:

- Both windows of an unpinned application are minimized; its Dock entry remains.
- Actual Wayland pointer input clicks the Dock delegate, then a window choice.
  The selected window is restored and active; the other remains minimized.
- With one minimized window remaining, clicking the same Dock entry restores it
  immediately. The original launch count remains two: no duplicate process.
- Closing the last window clears running state; unpinning removes the launcher.
- A normal window without catalog metadata still gets a temporary task entry.
- The real `owode-files` and `owode-calculator` executables are built separately.
  Actual pointer clicks on their titlebar minimize buttons retain their tasks;
  Dock clicks restore and focus the same PID. Maximize/restore/close also pass.

The native suite passes 7/7 with `OWODE_NATIVE_APP_TESTS=1`. Each application's
two CTest jobs pass. Screenshots include `native-dock-minimized-windows.png`,
`native-files-dock-restored.png` and `native-calculator-dock-restored.png`.
`live-window-state.json` records confirmed compositor state and no pending
commands. The test runs entirely in the owned private compositor.

## Installed-version distinction

A read-only package check on the user's Lingmo OS 5.0 / Debian 13 installation
found Shell/session `c710029c4998`, Files 0.1.1 and Calculator 0.2.1. Those are
older than the tested source. The installed KWin 6.3.6 and Qt 6.8.2 match this
cloud validation environment. Package delivery is needed for the user to test
the current behavior; these checks do not modify their installed session.

## Reproduction

Build the Shell with native tests enabled, and build the two applications into
`build/files` and `build/calculator` as their CMake projects specify. Then run:

```sh
OWODE_NATIVE_QUICK_BACKEND= OWODE_NATIVE_APP_TESTS=1 \
  bash tools/native-session-smoke.sh build/continuation /workspace/dock-evidence
```
