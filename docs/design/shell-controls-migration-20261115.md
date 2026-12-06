# Real Shell control migration

The accepted basic-controls adapters are the production migration boundary.
The Gallery is a test fixture. Prism materials remain an optional, unaccepted
experiment and do not gate or replace working Shell surfaces.

## Batch 1: Appearance

`50cfd50` already moved the actual Appearance page to OwoButton, OwoSwitch and
OwoSelect. This batch also migrates the wallpaper address to OwoTextField and
the nested lock-clock style/import controls to OwoSelect/OwoButton. The address
still calls `Shell.importWallpaperAddress`; file imports still use Qt FileDialog
and the existing validated import backends. Window structure, navigation,
categories, scene selection, configuration keys and service calls are retained.

OwoTextField retains Qt Material's editing, input method, selection, clipboard,
validator and accepted behavior. Its only adaptations are semantic colors,
padding and a Dux container skin. OwoSlider similarly retains the real Qt
Material horizontal Slider's input/range/RTL/accessibility implementation and
uses a segmented Expressive visual track. It is prepared for the next Quick
Settings batch; Appearance has no direct slider to replace. These are Qt
Controls adapters, not a new text editor or custom input engine.

The upstream DToggle assigned `height` without `implicitHeight`. In a
ColumnLayout that allowed a description row to be allocated insufficient
space. The small adaptation now reports the actual label/description height
as its implicit size, including text scaling. Original upstream bytes remain
unchanged; the adaptation and its SHA-256 are in the Dux manifest.

### Actual cloud validation

New CNB workspace, Debian 13 container, Qt 6.8.2, KF 6.13, KWin 6.3.6,
Mesa llvmpipe / nested Xvfb. No owner desktop process was changed.

- Full CMake/Ninja build with native surfaces/system applications required,
  Prism lab OFF: passed.
- Existing full CTest suite: **30/30 passed**.
- Added field/slider/description-layout tests then passed both the software
  and OpenGL control-test jobs. Real mouse clicks, editing/accept/read-only,
  native arrow keys, disabled input, external value bindings and 100/125/150%
  description sizing are checked. Qt Slider's supported arrow behavior is
  tested; Home/End behavior is not invented by the adapter.
- Standalone `klde-startup-test appearanceControlClicksPersistAndReload`:
  **3/3 passed**, including actual GUI click, temporary configuration file and
  a fresh service instance restoring the selected value.
- `OWODE_WALLPAPER_PREVIEWS=1 tools/native-session-smoke.sh`: **7/7 passed**;
  native role/input/buffer protocol verification and shutdown passed. Initial
  run lacked the test's Spectacle executable; installed the distribution
  package and reran successfully. This does not certify Spectacle's own UI.
- Actual native Appearance light/dark screenshots were generated and visually
  inspected: normal readable text, rounded selectors and input, preserved
  navigation and scene composition, no visible overlap in the captured area.
- Real Shell `--smoke-test --view settings --audit-idle` with OpenGL:
  **0 extra frames** during the harness's settled idle interval. This is a
  container idle measurement, not a hardware frame-rate claim.
- `owode_controls_qmllint` and `klde_ui_qmllint` completed. Existing Qt 6.8
  FileDialog flag metadata warnings remain; actual Qt dialog runtime loads.

Screenshots and complete command logs are retained with the local task output
and CNB `/workspace/shell-migration-evidence`. New adapters are optional imports
for the compiled runtime; backend-free Qt Design Studio scenes retain their
existing source-only preview components.

## Accepted title spacing follow-up

The navigation title now has 32px top and left layout inset from the settings
window edge (12px popup padding plus 20px internal margins). Both title labels
use the same top alignment and font, with their visual baselines matching to
within one logical pixel in the actual runtime test. The right content/card top
is preserved by compensating the header spacing. Navigation row heights, close
button dimensions, card radii, palette and window dimensions are unchanged.

The title stays fixed while the navigation list scrolls. Both lists stop at
their bounds. The added real settings test reaches the last navigation item
with arrow keys, scrolls to the actual Appearance reset button and confirms
that changing pages resets the right scroll position. **13/13** settings tests
and the **7/7** KWin native suite passed after the change. Fresh native light
and dark screenshots were inspected; the user accepted the dark screenshot
(`settings-spacing-accepted-dark.png`) on 2026-11-15. Keep this geometry.

## Batch 2: real Quick Settings

The actual `QuickSettings.qml` now uses OwoButton-backed icon/toggle controls,
OwoSlider level controls and OwoSelect for the power scene. Its existing
Connections still call the same Wi-Fi, Bluetooth, night-light, volume,
brightness, microphone, notification, scene, screenshot and settings actions.
No NetworkManager, BlueZ, audio or power backend is changed.

`QuickSettingsContent.qml` preserves the original form's composition and alias
API. It is a runtime composition beside the backend-free `Owo.Visuals` design
form, avoiding a dependency cycle from Visuals back into Controls. The compact
level headers keep labels/value text outside the segmented tracks and still
fit at 720p. ShellIconButton keeps owoDE glyphs on Dux interaction behavior.
The Dux `useCustomContent` adaptation suppresses its direct default label row
when a runtime control supplies a Qt contentItem; this fixes the overlapping
labels found in the first real capture. Original upstream files are untouched,
and the adapted hash/description are updated.

Validation in the same CNB environment:

- Actual CMake/Ninja build and full **30/30 CTest** passed, including private
  D-Bus service regressions, new pointer/Space Wi-Fi and Bluetooth toggles,
  mouse/arrow volume input, external updates and scene selection.
- A real Quick Settings mouse click writes the motion policy, and a fresh
  service instance reloads it: standalone startup test **3/3 passed**.
- Native KWin suite **7/7 passed**, with real Quick Settings and native buffers.
- Fresh Light/Dark actual Shell OpenGL captures were visually checked after
  removing duplicated content. Both settled idle audits measured **0 extra
  frames**. These software-GPU observations do not certify hardware FPS.
- Real Linux AT-SPI against a newly launched isolated Shell passed: named DND
  check box activation changes its checked state; Volume is a focusable slider
  exposing value 77 and range 0–100; the power profile is a named combo box.
  This uncovered and fixed the missing generic Qt 6.8 minimumValue/maximumValue
  aliases. The test is `tests/accessibility/test_shell_controls.py`.

The interaction/persistence fixture uses the existing explicitly marked preview
backend; native protocol checks use a real KWin compositor. The container does
not provide physical Wi-Fi, Bluetooth or backlight hardware. Service protocol
regressions pass, but physical device operation is not claimed from screenshots.

After the accessibility-range correction, the four affected control/startup/QML
test jobs passed again. QML lint completed with the previously recorded metadata
warnings. A supplemental clang-tidy run over the whole startup test file reports
two existing findings outside the added test: adjacent QString parameters in
`WindowManagerBackend::renameWorkspace`, and a null-pointer path after a QtTest
macro in the older module-load test. They are recorded rather than suppressed
or described as a clean full-file tidy result.

## Batch 3: Launcher, shared menus, restrained Shell motion

The real Launcher search field, grid/list/close controls and application tiles
now use the same adapters. Application names/icons, grid/list geometry, search,
activation, pin actions and keyboard routing are retained. OwoMenu/OwoMenuItem
keep Qt Material menu behavior and only map semantic colors/container geometry.
The Ribbon editor reuses those menus and OwoButton without changing its lanes.
Backend-free design forms remain available for source-only preview.

Dock items and ordinary status modules reuse the audited Dux analytic spring
only for their existing press/hover scale targets. Current velocity survives
retargeting; colors, shapes, dimensions, materials and Temporal Landscape are
unchanged. Twenty-four fast reversals, finite settling, stable idle pixels and
reduced-motion interruption passed on the actual components (**9/9** motion
checks). The source-only design workspace and startup/QML tests also passed.
Native KWin tests passed again, including searching and launching a real
Wayland client; Launcher light/dark captures were inspected and both settled
idle checks measured zero extra frames. The next user-directed batch addresses
Ribbon wallpaper glass separately, beginning with one capsule.

## Batch 4: actual confirmation and tray/input popups

The existing logout confirmation and input-method popup now use OwoButton and
ShellIconButton. Labels, panel geometry, close policy, managed-session gating
and service calls are retained. The logout dialog initially focuses Cancel;
Space and Escape follow the existing actions. Input choices expose radio-button
semantics and continue to request the existing Fcitx backend.

Tray menu entries now use Qt Material OwoMenuItem. The existing SNI/DBusMenu
backend still supplies labels, enabled/checked state and submenus, and receives
the same deferred action after the popup closes. Up/Down skip disabled rows and
separators; Home/End reveal the focused row in long menus; Right/Left navigate
the existing submenu service. Menu refreshes retain focus on a surviving item.
Stable object names and literal text handling are retained or added.

Real AT-SPI testing found that setting attached `Accessible.checked` while
leaving the native MenuItem non-checkable did not publish the expected checked
state. The final entry uses Qt's real check indicator and native checked state.
After an interactive toggle, its binding is synchronously restored to the
application-confirmed state before dispatching the request. Tests verify that
clicking does not leave an optimistic check mark behind.

Cloud validation: the full 33-job suite passed, and affected startup/QML jobs
passed again after the final menu corrections. The new popup fixture covers
Cancel/Escape, input-method requests, literal menu labels, disabled separators,
submenu activation and controlled checked state. A separate private KWin/SNI
application fixture drives the actual Shell through AT-SPI and keyboard input
in both themes, including long-menu scrolling and an action received over
DBusMenu. It uses an explicitly synthetic tray application, not a mock Shell.
The new fixture's gear icon comes from the preferred Oasis Glass library.

Actual session/input light/dark captures and native tray captures are retained.
The capture runner waits for the finite presentation transition after protocol
state arrives so screenshots show the menu rather than a preceding spinner.
Existing native KWin tests passed 7/7, including Dock restoration; the separate
shipped Files/Calculator pass verifies their actual titlebar buttons and Dock
restoration. QML lint and REUSE checks complete. The CLI now accepts the already
implemented `session` and `tray` views for direct inspection.

### File Picker boundary retained

The three current Qt FileDialogs keep their existing filters, selected-file
handling, import services and DontUseNativeDialog option. Inspection of pinned
Qt 6.8.2 shows that its fallback
[FileDialog implementation](https://github.com/qt/qtdeclarative/blob/v6.8.2/src/quickdialogs/quickdialogsquickimpl/qml/FileDialog.qml)
explicitly imports Basic controls. Public FileDialog does not expose per-control
delegates. This batch does not replace that implementation through private Qt
APIs or introduce a new file-access backend. File Picker visual migration
remains outstanding; the working picker is preserved.
