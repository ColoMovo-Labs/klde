# owoDE Files: Lingmo navigation port with KIO

An optional, independent Qt6/Qt Quick file manager. This is a narrow source
adaptation: Lingmo's navigation-history module is reused unchanged; listing and
file operations use distribution KDE Frameworks 6 KIO. The frontend is authored
for owoDE and shares its Monet palette. This is not the complete upstream
Lingmo/Cutefish file manager or its SDK frontend.

## Workflows

- Independent tabs, back/forward/up, editable local paths and `~` expansion.
  History retains selection and scroll position. Tabs retain their own filter,
  hidden-file and sort settings.
- Live listings, folders first, natural name sorting, modification/size sorting
  and case-insensitive filtering of the current folder. Filtering is not a
  recursive search.
- Mouse/Ctrl/Shift selection and keyboard navigation. Files open through the
  system's existing applications. Home, XDG user folders, filesystem and Trash
  are accessible from the sidebar or the compact Places menu.
- New folders, rename, copy/cut/paste, move to Trash and restore from Trash.
  KIO runs asynchronously, with progress/cancel/errors in the window.
  Copy/move name conflicts automatically create another name. Rename conflicts
  return an error without overwriting. Canceled transfers can leave completed
  or partial files, as the cancellation message explains.
- Busy tabs stay open until their job finishes or is canceled. Application exit
  asks whether to cancel active jobs; jobs do not survive exit. There is no
  permanent-delete or empty-trash action.
- English/Chinese labels, keyboard focus and selection semantics, plus a compact
  layout with a Places menu when the sidebar is hidden.

Shortcuts: Ctrl+T/W tabs, Ctrl+L location, Ctrl+F filter, Alt+Left/Right/Up
navigation, F5 refresh, Ctrl+H hidden files, Ctrl+A/C/X/V selection/clipboard,
F2 rename, Ctrl+Shift+N new folder, Delete moves to Trash after confirmation.
Ctrl+Tab and Ctrl+Shift+Tab cycle through tabs. Middle-click a local folder to
open it in a new tab. Ctrl+Shift+C copies the current location as text. Text
fields retain their normal editing shortcuts.

Only local paths/file URLs and top-level `trash:/` are accepted. Remote URLs,
device mounting, recursive search, drag/drop, thumbnails, archive operations,
properties and background transfers across app restarts remain future work.

## Appearance and launch

Run `owode-files [folder …]`; each folder opens as a tab. Its desktop identity is
`org.owode.Files`. Installation makes it discoverable by owoDE's existing app
catalog and advertises `inode/directory`; it does not select a default handler.
No session config, global theme plugins, polkit rules or Lingmo service files
are installed.

The read-only `apps/common/AppAppearance` bridge follows
`$XDG_CONFIG_HOME/owode/shell.conf` (`appearance/wallpaper`, `language/locale`)
and the shell-published `lockscreen.conf` (`Appearance/darkMode`). It watches
files and parent directories, including atomic replacements. The shell needs
a persistent system/native session to publish those settings. Fallbacks use
Qt's system color scheme, the session language and the snow palette.
Explicit `--dark`/`--light`, `--locale en|zh_CN` and
`--wallpaper snow|abstract|quiet|kemono` override matching settings. The app never
writes shell preferences. Calculator appearance is unchanged by this port.

## Provenance and build

Upstream: <https://github.com/LingmoOS/lingmo-filemanager>, commit
`d1d7b91425d529f79567685f7679f017667fc6cb`, imported 2026-11-10.
`vendor/lingmo-filemanager/model/pathhistory.{h,cpp}` are unchanged. Reion Wong
and LingmoOS Contributors copyright/SPDX notices are preserved. The files carry
GPL-3.0-or-later; the original Reion Wong BSD-3-Clause notice from upstream
`LICENSE` is retained too. `upstream.json` records hashes checked by CMake.
Formatting excludes only these pinned imported files.

Current upstream uses LingmoSDK/LingmoFiles, its own event loop, mount and file
operation services and desktop widgets. Those components are not imported.
The October audit's historical Qt6 commit could not be retrieved during this
work. KIO is dynamically linked, not vendored. Original frontend, controllers
and appearance bridge are GPL-3.0-or-later. No upstream artwork is copied.
Papirus is the default external icon package. Explicit user KDE/GTK preferences
or `OWODE_ICON_THEME` take precedence; a host-theme/geometric fallback remains.
See [icon defaults](../../docs/architecture/icons.md).

Packages ship complete corresponding source, notices, shared appearance bridge,
shared palette and build files under `/usr/share/doc/owode-files/source`.
No network fetch is needed. Development dependencies: Qt6 >= 6.8
Core/Gui/Widgets/Qml/Quick/Controls/Test, KF6 KIO >= 6.5, CMake >= 3.25, Ninja,
C++20 and dbus-run-session.

```sh
cmake -S apps/files -B build/files -G Ninja
cmake --build build/files --parallel 2
ctest --test-dir build/files --output-on-failure
cmake --build build/files --target all_qmllint
build/files/bin/owode-files ~/Downloads
```

`tools/cloud-files.sh` builds/tests separately from the shell, captures both
languages and appearances plus a compact window, validates the desktop entry,
makes/installs a distro package and rebuilds/tests its installed source.
Tests use temporary fixtures and private D-Bus sessions. Headless checks do not
establish daily-use acceptance on the user's compositor, screen-reader behavior,
removable devices or interoperability with every clipboard application.
