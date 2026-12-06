# Ribbon wallpaper glass: shared cached strip

This is Wallpaper Glass. It samples only owoDE's selected wallpaper and its
existing soft-blur layer. It does not sample application windows. Ribbon layout,
icons, workspaces and Temporal Capsule's SVG composition remain unchanged.

## Existing implementations inspected

`Surface`, `OwnedBackdrop` and `MaterialBackdrop` already use public Qt Quick
effects with frozen source capture, but make a separate pipeline for each
surface. Native Ribbon windows deliberately have no cross-window backdrop item.
The archived Prism prototype is unaccepted and is not linked into this feature.

For static wallpaper, caching the final low-resolution blurred strip avoids a
blur pass in every capsule and every rendered frame. `RibbonWallpaperCache`
reads the owned local/resource image with the existing Qt image plugins,
applies the same aspect-fill placement and optional soft layer, then computes a
separable Gaussian in a QtConcurrent worker. No screenshot API is involved.
Results share a bounded LRU budget (16 MiB charged by decoded + encoded size).
The original selected wallpaper and its layers now share a source-selection
singleton; desktop composition and the import backend are retained.

Each Ribbon/output owns one shared frozen ShaderEffectSource of the completed
strip. The source is an already blurred image; `live: false` and event-driven
`scheduleUpdate()` avoid refresh on ordinary UI updates. A dedicated texture
also avoids per-consumer extraction from Qt's image atlas. The capsule shader
has one sample, rounded AA coverage, semantic tint and a restrained rim. It has
no blur loop, time input, refraction or grain. Text/icons are outside the cache.

Parameters reuse existing transparency, BlurBackend quality/rendering policy
and the power scenes. Off releases the texture and uses an opaque material.
Software/unsupported graphics and shader failure also retain an opaque fallback.
Initial work begins after the first real frame, once Flow positions are polished;
the first transient layout does not generate an obsolete strip.

True changes to wallpaper/soft layer, output size, DPR, band extent, quality or
the semantic base for transparent images invalidate the key. Position changes
inside an unchanged strip only update sampling coordinates. Hover, clock,
telemetry, audio/network state and workspace text are not cache inputs. The only
timer is a zero-delay event coalescer, not a periodic refresh timer.

For compositor blur, inspected KF6 WindowSystem **v6.13.0** public
[`enableBlurBehind(QWindow*, bool, QRegion)`](https://github.com/KDE/kwindowsystem/blob/v6.13.0/src/kwindoweffects.h)
and its [Wayland backend](https://github.com/KDE/kwindowsystem/blob/v6.13.0/src/platforms/wayland/windoweffects.cpp).
They request compositor-owned blur regions via the supported KDE blur protocol.
No private implementation is copied. The current owoDE BlurBackend reports no
native blur capability; this batch therefore uses explicit Wallpaper Glass.
No KWin window-management code or compositor scheduling is changed.

## Pilot validation before rollout

First enabled only for the existing Logo/Desktop capsule. Debian 13 CNB,
Qt 6.8.2, KWin 6.3.6, Mesa 25.0.7 llvmpipe and Xvfb.

- Real QImage convolution reduces a high-frequency owned fixture; global cache
  reuse, DPR invalidation, invalid-source and Off lifecycle tests pass.
- Actual OpenGL Ribbon tests at 1× and 1.5× pass. Real pixels differ between
  glass and opaque; Off/failure destroy the texture and preserve opaque center
  pixels. Twelve time/CPU/volume changes plus pointer motion leave both build
  and copy request counts unchanged.
- For 1600×1000: one **640×32 RGBA8** shared target at 1× (81,920 bytes), one
  **960×48** at 1.5× (184,320 bytes). Initial worker times in the recorded run
  were **11.51 ms / 24.07 ms**, with one build, one copy request and no discarded
  result. These are measured CPU worker times, not frame times or a GPU FPS claim.
- apitrace on the actual 1440×900 Shell records **one** 576×32 RGBA allocation
  for the frozen strip, matching the 73,728-byte target. This is GL allocation
  evidence, not a whole-process VRAM measurement. The settled idle audit records
  **0 extra frames**. The source image may also occupy Qt's shared image atlas.
- Real native KWin pilot: one 640×32 cache, one build, **14.99 ms** worker time;
  native roles/input/buffer/shutdown checks pass. The complete suite then passes
  **33/33**, including the new cache jobs and the existing backend regressions.

`OWODE_RIBBON_DIAGNOSTICS=1` logs completed work, cache key, refresh reasons,
times, dimensions, actual decoded/encoded image sizes, requests/hits/builds and
discarded results. No image payload is logged. GPU-call trace, actual images
and test logs are retained with the task evidence. Normal operation has no
diagnostic logging. Hardware GPU frame time and whole-process VRAM have not
been measured by this software-renderer pilot.

## Completed ordinary-capsule rollout

After the pilot passed, all existing `RibbonGroup` surfaces use the same frozen
texture on their output. This includes dynamic tray/notification groups when
present. Their old per-surface backdrop pipelines are disconnected. Temporal
Capsule is outside `RibbonGroup` and retains its original SVG, shape and layout.
No new setting, top-level slot, popup action or window-management rule is added.

The real OpenGL tests inspect every populated ordinary group and verify that
its shader references the identical texture object. The Temporal Capsule has
no such shader. The four built-in wallpaper choices in both themes pass sampled
background contrast checks against primary/secondary text and primary ink:
the measured minimum is **4.645:1** at both tested scale factors, with the same
live wallpaper, generated palette and accent bindings as Main. Foreground
paint is temporarily hidden for measurement because QtTest's window crop would
otherwise include the blue Logo; geometry is retained. This is a sample check,
not a claim about every possible imported image or user-authored palette.

Native KWin captures cover snow light/dark and imported warm/cool gradients in
both themes. Native mouse/keyboard, input regions, role and shutdown regressions
pass with the Qt Quick OpenGL backend. The complete suite passes **33/33**.
The production commit `5df5dfd` also passes a clean CNB worktree build, all
33 tests, the native OpenGL runner and the mixed-DPI audit.
New cache C++ passes the repository's clang-tidy warnings-as-errors policy;
all_qmllint completes with the existing unrelated metadata warnings, and REUSE
passes. Low, Standard, High, transparency Off, power-policy suppression and
shader-failure fallback are exercised with actual render objects.

### Mixed-DPI finding and fix

An isolated two-output KWin audit exposed a real fractional-scaling bug in the
pilot: `Screen.devicePixelRatio` stayed at 1 while Wayland sent a 150% preferred
window scale. The cache now observes its actual `QWindow::devicePixelRatio()`
and public `QEvent::DevicePixelRatioChange`, plus screen changes. It polls
nothing and changes no KWin policy. The accepted Settings geometry is untouched.

Recorded two-output run (1600×1000 physical outputs):

| Event | Observed cache work |
| --- | --- |
| Two outputs at 1× | One 640×32 build, **11.46 ms**; second output hits the same CPU key |
| Second output → 150% | `dpr`, `outputWidth`, `outputHeight`; one 640×48 build, **20.66 ms** |
| Move second output below first | Record count stays **8 → 8**; no cache request |
| Disable second output | Its native surfaces are removed |
| Re-enable at 150% | Existing 640×48 result reused, **0.169 ms** lookup, no convolution |

The mixed-DPI targets total **204,800 RGBA8 bytes** (81,920 + 122,880), one
frozen target per active output. Identical outputs share the CPU result while
each QQuickWindow owns its GPU texture. A disabled development geometry overlay
now creates no delegates; null guards also avoid teardown warnings when an
output disappears. The audit reports no QML type/reference/shader errors.

The full Ribbon apitrace repeats the pilot result: **one** 576×32 RGBA strip
allocation at 1440×900, irrespective of capsule count. Light and dark idle
audits each record **0 additional frames** in the one-second settled interval.
Twelve clock/CPU/volume/workspace changes and pointer movement leave cache
requests and texture copy counts unchanged. This measures correctness and idle
behavior on llvmpipe; hardware GPU timing and VRAM remain unmeasured.

A separate **10-second native two-output observation** keeps the real system
sources running: the primary Ribbon requests **3 UI frames**, the re-enabled
secondary Ribbon requests **0**, and there are **0 additional cache records**.
The Wayland surface/anchor trace identifies both Ribbon windows. This separates
normal data-driven redraws from background convolution; it does not claim that
a live desktop never redraws. The reproducible multi-output runner retains
per-surface frame-request counts before and after this observation.

### Reproduction and retained evidence

Run inside the CNB container with the built native targets:

```sh
ctest --test-dir build/prism --output-on-failure
OWODE_NATIVE_QUICK_BACKEND= OWODE_WALLPAPER_PREVIEWS=1 OWODE_RIBBON_DIAGNOSTICS=1 \
  bash tools/native-session-smoke.sh build/prism /workspace/ribbon-evidence/native
OWODE_RIBBON_MULTI_AUDIT=1 \
  bash tools/native-session-smoke.sh build/prism /workspace/ribbon-evidence/multi
```

The optional multi-output branch operates only in that runner's private KWin,
private D-Bus session and temporary configuration. `ribbon-multi-output.json`
retains each phase's actual KScreen output configuration and cache records;
`kscreen-commands.log` records the applied changes. Ordinary native-session
tests keep their original default backend and output count.

Task evidence also contains actual PNGs, cache diagnostics, complete test and
static-check logs, and the full Ribbon GL call trace. Images are test captures
of the isolated compositor, never a material source or a host-desktop capture.

## Single-row and visible-material correction

User acceptance exposed a right-lane overflow when the real tray became
populated. The former Flow silently wrapped telemetry below the main band.
RibbonForm and its live sections now use horizontal rows at every supported
width. Each section budgets the measured widths of actual populated groups,
reserves an overflow affordance when needed, and folds lower-priority groups
into the existing dashboard. The dashboard now dispatches the original module
actions and retains workspace selection. It does not change saved visibility,
order or group membership. The clock remains centered and the right lane stays
flush to its edge; ordinary groups never create a second row. Expanding a
notification or explicitly opening the Ribbon editor retains its existing
separate behavior.

The former 82% dark / 86% light semantic tint hid most wallpaper colour. The
corrected material starts at 30% / 48%, with a restrained top-weighted rim.
A per-pixel luminance bound uses the actual semantic foregrounds to retain
normal-text contrast on light/dark or complex imported backgrounds. It operates
in the existing one-sample shader; it adds no source capture, blur pass, timer
or texture. The Temporal Capsule is unchanged. This remains Wallpaper Glass,
not compositor blur or Liquid Glass.

CNB Qt 6.8.2 OpenGL checks cover 640–3440 logical widths and all three densities,
keyboard activation of the overflow control, all four built-in wallpapers in
both themes, Off/failure fallback, and unchanged cache/copy counts during clock,
telemetry and hover changes. Minimum sampled foreground contrast is **4.587:1**
at both 1× and 1.5×. The populated native SNI fixture confirms a single-row
Ribbon in both themes. The dark capture records one 640×32 RGBA8 target
(**81,920 bytes**), one CPU build, one request, and no discarded result;
that run's worker time is **22.42 ms**. A repeated mixed-DPI audit reports **zero
additional cache records** during ten seconds of real data updates (three
primary UI frames, zero on the other tracked surfaces). These are llvmpipe
measurements, not hardware-GPU timing. Actual native captures and original JSON
logs are retained under the task's `popup-migration-20261115` evidence folder.
