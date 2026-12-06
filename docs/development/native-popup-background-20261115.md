# Native popup background geometry correction

## Cause and scope

The native host is a transparent full-output ApplicationWindow. Its alpha
outside the panel/shadow is zero. LayerShellQt placement and the host size are
correct; the artifact is inside the shared Surface's acrylic shadow pipeline.

The shadow mask and MultiEffect were independently anchored to the same parent.
During a content-height change, the effect can receive its new size before the
mask. Qt 6.8.2 MultiEffect computes padded capture dimensions using both its own
geometry and the source's geometry. That ordering leaves the capture/blur chain
using the previous mask height. The effect also renders its source, producing
an opaque, stretched copy beneath the normal rounded SurfaceForm.

The fix binds the effect's x/y/width/height directly to the shadow mask. The
mask therefore has its new geometry before the effect recomputes padding.
The existing layer, blur radius, shadow colour, opacity, offset, acrylic fill,
corner radius and content remain unchanged. No new material, clipping, window
mask, layout or backend is introduced.

The relevant pinned Qt implementation is
[MultiEffect 6.8.2](https://github.com/qt/qtdeclarative/blob/v6.8.2/src/effects/qquickmultieffect.cpp),
particularly geometry handling, padded source dimensions and blur-chain sizing.
The fix uses only public QML geometry bindings.

## Real native verification

CNB Debian 13, Qt 6.8.2, KWin 6.3.6 Wayland, nested Xvfb and Mesa llvmpipe.
The new native test verifies the actual OpenGL scene-graph API and publishes the
same graphics capability as main.cpp before measuring the material. Embedded
engine tests previously left this capability unset and exercised opaque fallback.

The new case opens Tray, Quick Settings and Notification Center in both themes.
Each starts through Main's real initialView and uses real native/system mode.
Each panel is resized to its original height, 460, 180 and the original height:
**24 actual render/geometry cases**. It reads the owned QQuickWindow framebuffer
with alpha, records every background/effect child geometry, and retains PNGs.
The compositor screenshots are captured separately through the isolated native
runner. No captured pixels are used as a material source.

| Sample | Before | After |
| --- | --- | --- |
| 8 px below the rounded panel, light | Alpha **1.0** after resize | **0.106**, soft shadow only |
| Same point, dark | Visible solid rectangle in the native SNI capture | **0.227**, soft shadow only |
| Outer rounded corner | Visible regression around dynamic menus | Maximum **0.0314** across 24 cases |
| Outside shadow extent | Transparent host | Alpha **0** in every case |

The host stays full-output size throughout; outside-click dismissal passes.
The actual SNI/DBusMenu fixture also passes in both themes, including long-menu
scrolling, submenu growth/shrink, checked state and application activation.
Before/after actual images show the extra rectangular base is gone. Quick
Settings and Notification Center native light/dark screenshots are retained.

The complete existing CTest suite passes **33/33**. The extended native suite
passes **8/8**. QML lint completes with existing unrelated metadata warnings.
Tests operate only in the runner's private compositor, bus and temporary config.
The evidence folder is `outputs/popup-background-fix-20261115` in the task
workspace; its JSON contains original measurements and child geometry.

```sh
PATH=/usr/bin:/bin LC_ALL=C.UTF-8 OWODE_NATIVE_QUICK_BACKEND= \
  bash tools/native-session-smoke.sh build/native-bg /workspace/popup-bg-evidence
```
