# Licenses and provenance

## User-provided Oasis Glass icon library

ColoMovo supplied the Pixso export `Oasis Glass.svg` and designated its extracted
icons as owoDE's primary icon library on 2026-11-15. The 83 editable SVGs are
stored in `assets/icons/oasis-glass` in the internal worktree. The library's `manifest.json` records the
source export SHA-256, original layer names and bounds, and each extracted
file's checksum. Extraction normalizes canvases, closes definition references
and renames duplicate XML IDs while preserving paths, gradients, masks,
filters and embedded images. The collection was supplied by the user;
no separate upstream repository is asserted. The prior designation documents
use as a project design reference. Written permission for public redistribution
and derivative use still needs to be recorded. Public repositories, source
archives and release packages exclude the collection while permission is pending.

## Optional Prism materials experiment

Prism UI 0.1.2 commit
[`393bdf4e14c8af5def128cf307fd0d6c643beace`](https://github.com/chen08209/prism_ui/tree/393bdf4e14c8af5def128cf307fd0d6c643beace)
is the source of the limited optical shader adaptation in `design/Owo/Materials`.
The unmodified source shader, LICENSE and NOTICE are in `third_party/prism-ui`;
its manifest identifies exact hashes and adaptations. The shader and its
derivative are GPL-3.0-only; the full text is in `LICENSES/GPL-3.0-only.txt`.
This optional combined experiment consequently uses GPL version 3, preserving
the separate or-later grants of other project files. The QML capture/policy
layer is newly authored; Flutter Layer/capture, Dart HCT, navigation and shape
implementations are not copied. No Flutter runtime or Quickshell dependency is
added. See the [source/API audit](../design/prism-materials-audit-20261115.md)
for precise renderer differences, FlClash's different pin, capability limits
and the upstream's separately licensed components.

## Original material

The original shell baseline was newly authored for KLDE. No UKUI, KWin, GNOME,
Quickshell, end-4 or Lingmo shell implementation is embedded in that baseline.
The optional Lingmo Calculator engine port is documented separately below. No third-party
artwork, icons, mascot or concept image is included. The separately licensed
Glow Sans font evaluation is documented below.

## Native KScreenLocker presentation

`packaging/lockscreen/org.owode.shell/contents/lockscreen/{Greeter.qml,PasswordSync.qml,qmldir}`
originate from [KDE KScreenLocker 6.7.5](https://github.com/KDE/kscreenlocker/tree/057b3774d9ad322cfccc2683ea057aed87e0f878/greeter/fallbacktheme),
commit `057b3774d9ad322cfccc2683ea057aed87e0f878`. Their original Martin
Gräßlin, Nate Graham and Yifan Zhu copyright/SPDX notices are retained.
They are GPL-2.0-or-later, compatible with the project's GPL-3.0-or-later
combination. On 2026-11-01 owoDE adapted `Greeter.qml` to defer the secret reply
until the asynchronous system PAM worker has registered its pending prompt,
and to ignore prompt-clear notifications. Authentication decisions and successful
exit remain with the system authenticator. `PasswordSync.qml` and `qmldir` are
unchanged. Original and installed hashes and modifications are recorded
in [the manifest](../../packaging/lockscreen/upstream.json); the complete GPL
text is in `LICENSES/GPL-2.0-or-later.txt`. Both are installed with the package.

The surrounding `LockScreen.qml`, metadata and layout/default stubs are newly
authored GPL-3.0-or-later presentation. The wallpaper and shared theme values
reuse existing owoDE assets. No PAM implementation, KScreenLocker security
engine, Plasma Shell implementation or Lingmo authentication code is copied.
KWin and the distribution's KScreenLocker retain lock ownership and authentication.
The matching source archive contains every copied file and notice.

| Material | License | Attribution |
| --- | --- | --- |
| Original C++/QML, CMake, CI, tooling and metadata | GPL-3.0-or-later | KLDE contributors; preserve individual notices |
| Original documentation | CC-BY-SA-4.0 | KLDE contributors, file path and revision; identify modifications |
| Original icons and First Light wallpaper | CC-BY-SA-4.0 | KLDE contributors; [asset manifest](../../assets/README.md) and source revision |

`REUSE.toml` supplies per-path SPDX metadata. Full license texts live in
`LICENSES`; `LICENSE` repeats the project code license for repository discovery.
These license texts are legal notices, not imported implementation code.

## External runtime and build dependencies

### Optional KF6 application integration

`DesktopApplicationBackend` dynamically links distribution KService, KConfig and
KIOGui. No implementation code, application branding or icons are copied from
those projects. Plasma Shell is not a runtime prerequisite.
The inspected [KService public header](https://github.com/KDE/kservice/blob/master/src/services/kservice.h)
is LGPL-2.0-or-later; the inspected
[ApplicationLauncherJob header](https://github.com/KDE/kio/blob/master/src/gui/applicationlauncherjob.h)
offers LGPL-2.0-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL.
The LGPL-3.0 option is compatible with the project's GPL-3.0-or-later combination.
The distribution libraries retain their own notices/licenses; our SPDX metadata
does not relicense them. Record the exact package versions and notices from cloud
artifacts for each binary distribution. These header observations are not a claim
that every file in all KDE Frameworks has the same license.

### Optional Lingmo Calculator engine

The [calculator provenance record](../../apps/calculator/README.md) identifies
LingmoOS `lingmo-calculator` commit `c2fdb5c80049ce6ffb02571e4bbc64fca1c2366e`,
the archive hash, original CuteOS/revenmartin, Ariya Hidayat/SpeedCrunch and GNU bc
notices, and the exact adaptation. The cloud-only fetch script preserves all
headers, corrects two allocator mismatches, and compiles only its engine into
an independent owoDE application. GPL-2.0-or-later engine files are combined
under GPL-3.0-or-later; the original GPL terms/notices remain in corresponding
source. Packages carry the original source archive and complete reproducible
adaptation; no Lingmo artwork, Qt platform plugin or session component is copied.
Compilation and runtime acceptance are tracked by the dedicated Ubuntu/Fedora
cloud jobs, not inferred from this source/license inspection.

Qt Core, Gui, DBus, Network, Qml, Quick, Quick Controls and their plugins are consumed as Ubuntu
packages. Qt Test and Quick Test are development dependencies. Qt libraries and
plugins retain their upstream licenses and third-party notices; KLDE's license
does not relicense them. We dynamically link distribution Qt. Our own QML module
is embedded; this does not statically bundle Qt itself.

Check the license files of the exact packages before distributing binaries.
[Qt's licensing overview](https://doc.qt.io/qt-6/licensing.html) distinguishes
module licensing and tool exceptions; its
[third-party inventory](https://doc.qt.io/qt-6.8/licenses-used-in-qt.html) describes
additional components. Preserve relevant notices and provide source obligations
for the actual distributed combination. A CMake install archive is not yet a
complete redistribution/compliance package.

CMake, Ninja, GCC/Clang, Python, CircleCI, Weston, Mesa, Xvfb, ccache and REUSE
are build or test tools/services, not copied into the shell. Record their versions
in CI artifacts. Future distribution or code vendoring requires its own review.

## New reuse checklist

### Test-only KWin input protocol

`tests/native/protocols/fake-input.xml` is copied without modification from
[KDE plasma-wayland-protocols](https://github.com/KDE/plasma-wayland-protocols/blob/1db07441870d54157e937674b99380a7dcc0fb32/src/protocols/fake-input.xml),
commit `1db07441870d54157e937674b99380a7dcc0fb32`. Copyright 2015 Martin
Gräßlin, LGPL-2.1-or-later; original notices and the full license are retained.
Wayland-scanner generates its client binding in the cloud build directory.
Only the isolated native test executable links this protocol. It is neither a
production input backend nor installed with the shell. KWin/LayerShellQt source
was inspected to understand public APIs; no compositor implementation was copied.

The [application assessment](../architecture/apps.md) and
[shortcut study](../architecture/shortcuts.md) record pinned research references;
they import no implementation or assets. Qt Network is used for the optional
[uapis.cn adapter](../architecture/weather.md). Provider observations and data
rights are separate from KLDE's code and artwork licenses; no real responses
are included in test fixtures. Distribution of an enabled service still requires
review of the current provider terms and source-data rights.

For each reused file or asset, record upstream URL, exact revision, author,
SPDX license, modifications and notice location. Confirm compatibility with
GPL-3.0-or-later before adding derived code. GPL-2.0-only code needs particular
care; do not assume “GPL” alone means compatible. For fonts, images and icons,
inspect their own license rather than the repository's headline license.

Project inspiration grants no trademark or artwork rights. KLDE has no affiliation
with Canonical, Ubuntu Kylin, Kylinsoft, Google, KDE, GNOME, Apple or Microsoft.
The KLDE name is a working project identity; this document does not claim a
trademark clearance search has been completed.

## Language and input additions

The embedded English/Chinese catalogs are original GPL-licensed UI data. Sparse
Cute catalogs contain no executable code. Original Fcitx light/dark theme assets
are CC BY-SA 4.0 under the asset metadata; theme syntax was studied from upstream
documentation/schema without copying its implementation or artwork. See
[the theme manifest](../../assets/fcitx5/README.md). The theme is installed with
the preview but not automatically enabled. Fcitx itself is not vendored or linked;
only read-only session-bus service availability is observed.

Ubuntu/Fedora runtime font dependencies remain separate distribution packages:
Noto CJK (OFL-1.1) and Noto Color Emoji (upstream notices include OFL-1.1 and
Apache-2.0). Those fallback files are not bundled. Glow Sans is embedded separately under
OFL-1.1 as described below. Record exact
package notices when producing a complete distribution image.

## Wêlai Glow Sans SC

The Visual Lab embeds unmodified Normal Regular and Medium from v0.93,
copyright 2020 Celestial Phineas, licensed under SIL OFL 1.1. The complete
notice is in `assets/fonts/glow-sans/OFL.txt`, also installed with the application.
See [font provenance](../../assets/fonts/README.md) for source commit and hashes.
No MIT-licensed upstream font-building code is copied. No MiSans is bundled.

Comfortaa Bold: unmodified Fedora 3.105 package asset, OFL-1.1; original notices,
reserved name and FONTLOG retained. See [font provenance](../../assets/fonts/README.md).
The project bundles no proprietary Google display font. New wallpaper layer
studies are original vectors, not output copied from a segmentation model.

## Rubik display correction

The unmodified `Rubik[wght].ttf` is from Google Fonts commit
`8b0a1d0f5983c89bc2b93f1b5fb55f9e252744b5`, copyright 2015 The Rubik Project Authors,
SIL OFL 1.1. [Exact provenance and SHA-256](../../assets/fonts/rubik/README.md),
original OFL, upstream metadata and source history are retained. Its notice is
installed as `Rubik-OFL.txt` and verified in the clean runtime packaging job.
This is an open font distribution, not permission to distribute Google Sans or
use Google's marks. New landscape and night assets are original CC BY-SA 4.0
vectors. No reference screenshot pixels or third-party illustration is copied.

## Welcome guide reference

`assets/welcome/klde-guide-wave.png` and its neutral fallback are transparent
guide illustrations derived from a user-provided mint fox character reference
for the KLDE Welcome mock. They are replaceable artwork for the visual phase.
Before a public release,
record the final character author's permission and asset license here; do not
assume that the reference screenshot alone grants redistribution rights.

`assets/welcome/klde-guide-hero-v2.png` is an original transparent character
variant generated from the same user-provided reference for the KLDE OOBE hero
composition. It is kept as a separate versioned asset until the project owner
records the final authorship and redistribution terms.

Hello, owo and the welcome preview now use the [owoDE butterfly mark](../../assets/branding/README.md).
The reference illustrations are retained in the internal worktree.
The three earlier guide PNGs are excluded from the Qt resource list and Git source archives.

`assets/welcome/klde-wordmark.svg` contains editable vector paths. The path
shapes were developed from the SIL Open Font License 1.1 Iansui reference and
then adjusted into a KLDE slanted, heavier treatment; the source font is not
shipped. Preserve the OFL attribution when redistributing derived artwork.

## GNOME/KDE runtime compatibility checks

Fedora compatibility jobs install distribution GNOME Calculator and KCalc
packages with their unmodified dependency and license metadata. Their code and
branding are not copied into owoDE. Running them alongside the shell is a
compatibility test, not an application port or an affiliation claim. The new
logo is generated at the owner request; provenance and prompt are recorded in
assets/branding/README.md and logo-prompt.md.

## Optional WowType adapter

WowType is discovered as an external Fcitx5 addon. This change redistributes no
WowType code, icon, dictionary, language model or voice model. The pinned source
inspection is recorded in `docs/reuse/wowtype-upstream.json`; public controller
signatures are implemented in original owoDE C++ code. Optional installation,
network/voice behavior and release-level licensing are described in
`docs/architecture/wowtype.md`. WowType retains its upstream name and identity.

## Optional KWin window effect

The separate `owode-window-effects` package builds KDE Rounded Corners from
<https://github.com/matinlotfali/KDE-Rounded-Corners>, pinned at
`66d7ce91a4f26062bba91bc7274ba85b6211391f`, under upstream's GPLv3 license.
The upstream authors' notices and complete modified source accompany the
binary. `tools/build-window-effects.sh` records the source revision, exact KWin
ABI/package version, checksums and the patch removing automatic Breeze
preference changes on load/unload. This is a compatibility integration of an
independent third-party effect, not an affiliation with KDE or the upstream
project. It is not bundled into the shell executable.

## Roboto Condensed clock font

The unmodified Roboto Condensed variable font is from Google Fonts commit
`69d0549e8fc7ad72e1531734c81237be401ec4fd`, copyright 2011 The Roboto Project
Authors, SIL OFL 1.1. The original license, metadata, exact source URL and SHA-256
are retained in `assets/fonts/roboto-condensed/`. User-imported clock fonts are
local private copies and are not included in redistributed packages.

### Papirus icon theme

Papirus is an external runtime dependency (`papirus-icon-theme` on Ubuntu and
Fedora), not artwork copied into this repository. The distribution package keeps
its original author, license notices and updates. The original owoDE theme
selection helper, session defaults and fallback behavior are described in
[icon defaults](../architecture/icons.md). This dependency does not relicense
Papirus or imply endorsement by its authors.

The optional programmer mode additionally includes unchanged `programmer.cpp`,
`programmer.h` and `calculator.h` from Lingmo commit
`33d7ec8fa78181b02143aa63acea9326674722fd`, copyright 2026 LingmoOS Contributors,
GPL-3.0-or-later. Their headers and GPL text are retained under
`apps/calculator/vendor/lingmo-programmer`; `upstream.json` records per-file
hashes. Only the integer implementation is linked. No current Lingmo SDK UI,
floating-point engine, Cutefish application code or artwork is copied by this
port. The new frontend/controller adaptations are original owoDE code.


## Optional Files application

The independent `apps/files` application imports only
`src/model/pathhistory.{h,cpp}` from Lingmo File Manager commit
`d1d7b91425d529f79567685f7679f017667fc6cb`, unchanged. Reion Wong and LingmoOS
Contributors GPL-3.0-or-later file notices are retained, together with the
original Reion Wong BSD-3-Clause license from upstream. Its `vendor` manifest
and [README](../../apps/files/README.md) record hashes, dependencies and source
boundaries. Notices and full corresponding source ship with binary packages.

The app dynamically links distribution KF6 KIOWidgets/Core and Qt6 Widgets/Quick.
No KIO implementation, Lingmo SDK, file-operation/mount daemon, Cutefish UI or
artwork is vendored. The frontend, KIO adapter, read-only preference bridge and
geometric icon fallback are original owoDE code. Host icon-theme assets remain
external dependencies with their own notices.

## Rounded bold clock font and visual studies

Google Sans Flex is bundled unmodified from Google Fonts commit
`29b4ec6df2522a8aee279414b78a07910b065874`, copyright 2025 The Google Sans Flex
Project Authors, under SIL OFL 1.1. The original OFL, metadata and trademark
notice accompany the font in `assets/fonts/google-sans-flex/`. The font hash
and default variable axes are recorded in its README. It is privately loaded,
not installed as a system-wide typeface. Existing presets remain available.

The Files layout studies FydeOS Files' two-pane navigation and the
[end-4 dotfiles](https://github.com/end-4/dots-hyprland/tree/cb1c428bf841dabccff1b126904047c28e89ba8c)
for expressive control shapes. No FydeOS/end-4 code, branding or artwork is copied.
The shared window header, resizing controls and toolbar symbols are original owoDE code.

## Material Color Utilities

The wallpaper palette backend statically links unchanged C++ sources from
[Google Material Color Utilities](https://github.com/material-foundation/material-color-utilities)
commit `194144d75ed7d34f06264a625e086db81a7ab9aa`, under Apache 2.0. Google
copyright headers, the complete license and hashes accompany the selected
non-test C++ source. Abseil is linked from the distribution. No matugen,
Quickshell, end-4 shell code or Python palette runtime is embedded. The source
flow and original C++ auto-selection policy are recorded in
[wallpaper theming](../design/end4-wallpaper-theme.md).


## Dux basic controls

The independent `Owo.Controls` module reuses Dux QML Common commit
`7904bafc7869abf92575c8121924d4a67b8ee832`, copyright 2025–2026 Avenge Media
LLC, under MIT. Only the DButton/DToggle rendering dependency closure is included.
Original bytes and hashes live in `third_party/dux-qml-common`; standard-module
adaptations live in `design/Owo/Vendor/Dux`. The manifest identifies each change:
module imports, QtObject metadata singletons, owoDE font/theme adapters, the
upstream JavaScript spring fallback, and reduced-motion guards. CMake checks both
original and adapted source hashes. No Quickshell runtime or Dux shell services
are imported. Auxiliary JavaScript files stay private to avoid type collisions.
Dux's bundled HCT helper remains unused by the supplied theme (`accents: []`);
owoDE's existing palette backend remains authoritative.

The small Material Symbols Rounded static font is the unchanged verified LFS
object from QmlMaterial commit `bdb63fb3e61ae03923c484c58183cf17f68cbae4`,
under Apache 2.0. Its SHA-256, source and license accompany the font. It is loaded
privately for control icons. Qt's Material ComboBox and public MultiEffect remain linked from the distribution
with their original Qt licenses. Elevated reuses Dux DButton with a background-only
Qt shadow; its interaction is the same button implementation.

QmlMaterial and M3Shapes are isolated research builds only. Their code is not
linked into the desktop. QmlMaterial's private Qt ABI dependencies and
M3Shapes' renderer requirements are recorded in the component audit.
