# Lingmo / Cutefish application ports

Updated 2026-11-10. The [October audit](component-audit.md) remains a record of
its pinned revisions, not a description of today's upstream main branches.
Delivered applications are the independent Calculator and Files adapters.
The default shell build does not depend on either optional application.

| Component and pinned revision | Inspection and result |
| --- | --- |
| [Lingmo Calculator `33d7ec8fa781`](https://github.com/LingmoOS/lingmo-calculator/tree/33d7ec8fa78181b02143aa63acea9326674722fd) | Reviewed CMake and `src/calculator.h`, `programmer.h`, `programmer.cpp`, plus upstream integer tests. Its current frontend requires LingmoSDK; its integer model is pure C++20. Three unchanged GPL-3.0-or-later files are ported into the existing independent Qt6 calculator. The older arbitrary-precision basic engine is retained. |
| [Lingmo File Manager `d1d7b91425d5`](https://github.com/LingmoOS/lingmo-filemanager/tree/d1d7b91425d529f79567685f7679f017667fc6cb) | CMake and selected models inspected. Only unchanged `src/model/pathhistory.{h,cpp}` and the original license notice are imported into `apps/files`; original Qt Quick presentation and distribution KIO provide browsing and file operations. No SDK, mount daemon, desktop widgets, polkit rule or activation files are shipped. The October Qt6 ref could not be retrieved. |
| [Cutefish File Manager `a386c2560eba`](https://github.com/cutefishos/filemanager/tree/a386c2560ebad0a892fb387c241947a8d7a11483) | CMake inspected: CutefishToolkit, CutefishFiles and a similar mount/file-operation stack, including APFS/disk-image support. Browser and desktop are in the same UI target. CMake carries Reion Wong's BSD-3-Clause notice; this is not a file-by-file license conclusion for the application or dependencies. No source imported. |

## Delivered port

`apps/calculator` builds and packages as its own process and desktop entry. The
shell's desktop application catalog can discover that entry after installation;
the default shell build remains independent of this optional app. App identity is
`org.owode.Calculator`; the desktop action opens programmer mode. Palette and
language are currently selected through existing command-line options; live
shell preference synchronization remains unfinished.

The imported file hashes, authors, license and exact revision are recorded in
`apps/calculator/vendor/lingmo-programmer/upstream.json`. Corresponding source
travels with binary packages, including the unchanged integer source, original
basic engine archive, frontend, shared palette and build/fetch instructions.
Cloud checks cover the model, real QML input and both mode/language/appearance
combinations. Target-host Wayland, accessibility and daily-use acceptance still
need interactive checks.

## Next application boundary

`apps/files` now provides local browsing, independent tabs/history, filtering,
sorting and asynchronous KIO copy/move/rename/mkdir/Trash/restore. It follows the
shell's persisted language/palette and published dark-mode snapshot read-only.
Jobs belong to the app and are canceled explicitly on exit, rather than running
in an imported upstream file-operation daemon. Its
[README](../../apps/files/README.md) and vendor manifest define exact reuse,
source distribution, tests and remaining features. The desktop entry can be
discovered by the existing catalog without changing default handlers.

Remote mounts, removable devices, recursive search, drag/drop, thumbnails,
archive operations and file properties remain separate milestones. If the
upstream file libraries or chooser/preview services are selected later, build
and audit their SDK dependencies first; the current adapter does not establish
their runtime behavior. Actual compositor, accessibility and clipboard
interoperability still require target-host acceptance.

After the browser boundary is proven, compare the editor and viewer as ordinary
external applications. Dock, task switching and window effects use owoDE's KWin
backend and need separate protocol/ABI checks. App adoption is not a reason to
install a second session manager, authenticator or global Qt platform plugin.
