# Prism materials: source audit and Qt experiment

## Source boundary

Inspected Prism UI **0.1.2**, commit
[`393bdf4e14c8af5def128cf307fd0d6c643beace`](https://github.com/chen08209/prism_ui/tree/393bdf4e14c8af5def128cf307fd0d6c643beace):
`lib/liquid_glass.dart`, `lib/liquid_glass_capture.dart`,
`shaders/liquid_glass.frag`, `lib/shape.dart`, `lib/shapes/material_shapes.dart`,
`lib/shapes/morph.dart`, `lib/motion.dart`, `lib/navigation_dock.dart`,
`lib/press_region.dart`, `lib/color.dart`, `lib/color_scheme.dart`,
`lib/hct/hct.dart`, `pubspec.yaml`, `LICENSE`, and `NOTICE`.

FlClash **0.9.3**, commit
[`be84736605527034689c95bf27828ff27d912c5e`](https://github.com/chen08209/FlClash/tree/be84736605527034689c95bf27828ff27d912c5e),
depends on the local `plugins/prism_ui` path (lock version 0.1.2). Its gitlink
is **63450c0ac0e8e1b2c0f3ed4ad7926dc94e083185**, not the newer Prism commit
audited here. The Qt experiment derives from the pinned Prism shader, rather
than claiming to reproduce FlClash's complete renderer or appearance.

The original shader, LICENSE and NOTICE are retained byte for byte in
`third_party/prism-ui`. `upstream.json` records SHA-256 values for those
files and the adapted shader. CMake verifies both groups when the experiment
is enabled. The original Prism shader is GPL-3.0-only (no additional
or-later grant was found); its adaptation retains that license. Prism's NOTICE
also identifies Apache-2.0 MCU, MIT shapes/list/navigation code and BSD-3-Clause
Flutter ink shader. Those implementations are not copied by this experiment.

## Renderer comparison

| Prism implementation | Qt 6.8 implementation / boundary |
| --- | --- |
| Flutter `FragmentProgram`, `FlutterFragCoord`, sequential Dart float uniforms | `ShaderEffect`, `qt_add_shaders`, reflected std140 uniform block, Qt-provided matrix/opacity and normalized texture coordinates |
| `uFrame`, atlas `uSample/uClamp`, texel and device-pixel mappings | Explicit panel-to-owned-item rectangle; logical coordinates map into one bounded RGBA8 `ShaderEffectSource` |
| Vogel-disc Gaussian frost; compile-time 16/32/64 samples; residual sigma after cached preblur | Adapted Vogel-disc frost with three baked quality variants; no cached preblur is claimed |
| Positive bevel inward refraction and negative-depth raised lens | Same limited optical model with Qt coordinate mapping |
| Premultiplied texture sampling, saturation, tint and rim lighting | Premultiplied Qt texture composited over semantic base; tint/rim from existing tokens; SDR/sRGB-style math, not HDR color management |
| Impeller continuous-corner parameters (`uCurves[12]`), custom outline profile, Goo/pills | First shader supports analytic rounded rectangle/pill distance and derivative AA only; these are not Impeller continuous corners |
| RenderObject/HostLayer scene capture, pane overlap levels, blur bands, reusable atlases and resource disposal | One explicitly shared source object per group, bounded resolution, event-driven live capture, Loader destruction on Off/failure; no Flutter scene capture or overlap atlas |

`ShaderEffect`/`ShaderEffectSource` are the smallest public Qt API fit. A custom
`QSGRenderNode` would require maintaining another render path and backend
integration before a benefit has been measured. No private QRhi or Qt headers
are needed. The first capability gate admits OpenGL only; other APIs use an
opaque semantic surface until independently verified. Software rendering uses
the same opaque fallback rather than an empty ShaderEffect.

The source item must be an owoDE-owned Qt Quick background in the same process,
separate from the panes that sample it. Recursive capture is disabled and an
ancestor-source guard avoids the simplest feedback loop. This is **not**
cross-client Wayland capture. Real application-window blur/refraction would
need supported KWin compositor integration and separate validation. No portal,
screen capture or KWin backend change is introduced here.

## Existing shapes and motion

Prism `shape.dart` delegates continuous geometry to Flutter's
`RoundedSuperellipseBorder`/`RSuperellipse`; its liquid shader expects the
engine's per-octant geometry parameters. Copying the shader without those
parameters would not port the shape. Existing audited M3Shapes already supplies
polygon morphing and superellipse/rounded geometry, so it remains the optional
shape research dependency; no second polygon morph engine is added.

Prism `motion.dart` samples a `SpringSimulation` inside a finite Curve, whereas
`navigation_dock.dart::_Spring` retargets a simulation with current value and
velocity using monotonic ticker time. owoDE's `Tokens.spring*` are finite Bezier
approximations; their value can be continuous on interruption, but their
velocity is not carried into a new animation. The already integrated Dux
`SpringMotion` uses an analytic state-transition matrix, actual frame delta,
velocity-preserving `retarget`, finite settling and reduced-motion snap. It
already provides the needed physical solver. Reuse it for the experiment and
compare it with Standard and existing Bezier motion; do not add an OutBack
wrapper and label that physical simulation. Existing production motion remains.

## Color study

Prism Soft is not just a name for stock MCU TonalSpot. `color.dart` uses a
TonalSpot basis with surface/paper chroma caps (3/1.5), container chroma cap 48,
and authored dark surface roles (card/block/inset tones 15/21/27, on-surface 97).
Vivid/Tinted use content-derived schemes; Monochrome uses MCU monochrome.
The existing pinned MCU C++ implementation, wallpaper extraction and public
configuration remain authoritative. Soft is a candidate for a later explicit
comparison, not a new default, and Dart HCT is not translated into QML JS.

## API and integration boundary

The optional `Owo.Materials` module exposes:

- `OwoBackdropGroup`: explicit `sourceItem`, quality 0/1/2/3, transparency,
  power saving, live/revision refresh, bounded texture dimensions and failure
  latch; a single shared capture for multiple panes.
- `OwoLiquidGlass`: group, material, radius, padding, blur, refraction, bevel,
  tint, saturation and rim controls; decorative rendering leaves child input
  and accessibility intact.
- `MaterialPresets`: Opaque/Acrylic/GlassLight/GlassRegular/GlassStrong scalar
  policies with semantic tint/base/rim colors. They are owoDE policy values,
  not copied iOS presets.

Configure with `-DOWODE_BUILD_PRISM_LAB=ON` and launch the existing
`owode-controls-gallery --glass`. The default build and actual Shell surfaces
do not enable this experiment. No Dock, Ribbon, Capsule, Landscape, SVG,
workspace policy or KWin backend is redesigned. Existing approved control
typography remains the reference. Transparent decoration is kept away from
dense labels; samples carry opaque semantic labels below them.

## Validation record

Audit is complete; source prototype and gallery are present. Build/render,
optical pixels, resource lifecycle and performance must be measured in the new
CNB Qt 6.8 environment. Prior basic-controls test results are not evidence for
the new shader. A follow-up validation record will state actual commands,
environment, images and measurements. No native Shell pilot is enabled before
the material itself and a real KWin Wayland session pass validation.
