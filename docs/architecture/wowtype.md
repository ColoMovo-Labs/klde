# WowType integration preparation

Upstream reference: https://github.com/Gloridust/WowType at
`dfdaf7ff7c4798a4704fbbd52e806edf6a727cca` (2026-11-10).
This is an optional Fcitx5 engine, not another input-method framework.

## Verified upstream contract

- Input method and addon ID: `wowtype` (`fcitx5-addon/conf/*.conf.in`).
- Framework: Fcitx5 5.1+; engine: Rust core linked into a C++ addon.
- Configuration executable: `wowtype-config --page general`, with GTK4,
  libadwaita and PyGObject dependencies. Desktop ID:
  `io.github.Gloridust.WowType.Config.desktop`.
- Fcitx session D-Bus name: `org.fcitx.Fcitx5`, path `/controller`, interface
  `org.fcitx.Fcitx.Controller1`.
- `AvailableInputMethods` returns `a(ssssssb)` for engine discovery.
  The shell retains `FullInputMethodGroupInfo` for configured methods and their
  labels. If the controller does not expose it, the shell reads
  `CurrentInputMethodGroup` and `InputMethodGroupInfo` and filters the catalog
  by group membership. `CurrentInputMethod` returns `s`, and `SetCurrentIM` accepts `s`.
- User configuration: `$XDG_CONFIG_HOME/fcitx5/conf/wowtype.conf`, managed by
  WowType/Fcitx. User dictionaries and learned text are not read by owoDE.

## owoDE behavior

Native/system-application sessions enable the real Fcitx controller adapter.
Visual Lab remains deterministic and never starts a host settings program.
The adapter queries the existing service without D-Bus autostart, uses its
unique owner for requests, and invalidates callbacks on owner or mode changes.
Only methods in the current group are selectable. Being installed/available is
separate from being configured. A switch request does not update the current
method optimistically: the effective method is read back, and a mismatch is
reported. Errors and disconnects do not invent a successful switch.

The existing Fcitx tray and group events refresh controller state. Opening
Input or Language & Input also refreshes it, and Settings offers a manual
refresh. The indicator reflects the last successful controller read. WowType's
own Shift-to-English mode does not change its Fcitx ID; `W` identifies WowType,
not an assertion about its internal Chinese/English mode.

The settings entry launches only the fixed executable `wowtype-config` with
`--page general`, using an argument array. It does not download/install WowType,
run a shell, modify input groups, restart Fcitx, enable a GNOME extension or select
a theme. WowType's candidate UI, preedit, dictionary and ranking remain upstream.

## Packages and opt-in setup

Keep WowType a separately installed optional package. The shell does not link its
Rust core or bundle dictionaries/models. Install an official WowType RPM built
for the target Fedora release, or the matching Ubuntu/Debian deb; verify the
upstream release checksums before installing. Fcitx must be version 5.1+.

Fedora runtime components to evaluate: `fcitx5`, `fcitx5-configtool`,
`fcitx5-gtk`, `fcitx5-qt`, `fcitx5-autostart`; WowType settings additionally need
`python3-gobject`, `gtk4`, `libadwaita`, and a cairo typelib. Ubuntu 26.04:
`fcitx5`, `fcitx5-config-qt`, GTK3/GTK4 frontends and a matching Qt6 frontend;
settings need `python3-gi`, `gir1.2-gtk-4.0`, `gir1.2-adw-1`.
Distribution package names/versions must be checked on the actual host.

Once explicitly installed, add WowType to the desired group in its own settings
or Fcitx configuration. Upstream also provides `wowtype-config --add-to-group`;
that is a user-requested configuration change, never an automatic shell action.
In the managed session, KWin uses the distribution's Fcitx Wayland launcher.
Confirm Fcitx is running in the logged-in session. Do not copy GNOME
or X11 QT_IM_MODULE/GTK_IM_MODULE recipes into a KWin Wayland session. Preserve
normal Qt/GTK input contexts and check the compositor's supported protocols.

## Voice, network, shortcuts and lock screen

Upstream's default voice trigger is right Alt, with alternate right Ctrl/Menu/
F8–F10 choices. Its emoji default is Super+period. owoDE does not register or
consume these keys. Test composition before assuming application-local shell
shortcuts and IM shortcuts coexist on every toolkit.

The upstream voice model is downloaded from Tencent on first use and is not
bundled here. The optional updater may contact GitHub. Neither feature is enabled
or downloaded by owoDE. Microphone use is owned by WowType; an unrelated shell
microphone widget does not prove it can control the addon. Its GNOME voice overlay
requires GNOME Shell and is not a KWin overlay; retain the upstream candidate-text
fallback in owoDE. Do not run the experimental X11 voice-daemon as a Wayland fix.

Keep KScreenLocker and its system authenticator. Do not route password fields
through the shell's input test or read/store password preedit. Verify keyboard
layout, Caps Lock and the locker's own input behavior independently. Text entry
working in a preview does not establish successful password authentication.

## Candidate appearance and provenance

Preserve the selected Fcitx theme. WowType upstream may select its green theme
on first activation; its own setting controls that behavior. owoDE does not toggle
it or overwrite classicui configuration. Existing owoDE Fcitx themes remain
optional and manually selectable. GNOME kimpanel CSS is not used in owoDE.

No WowType source, icons, engine, voice weights or dictionaries are imported.
Upstream describes MIT/Apache-2.0 code, GPL-3.0 rime-ice data, CC BY-SA 4.0 language
model data and Unicode CLDR material. Those are separate distribution obligations;
future packaging must check each exact release and its notices, including voice
model redistribution terms. This preparation makes no redistribution claim.

## Acceptance

Automated tests use a private D-Bus fixture with the real controller signatures:
existing-owner discovery, configured-group selection, no optimistic state,
an ignored switch, explicit rejection and service loss. The no-service/preview
contracts remain tested. No actual user daemon or input profile is modified.

Manual target-host rows (not marked passed by this patch):

| Context | Required evidence |
| --- | --- |
| owoDE launcher, settings TextArea | nihao preedit, candidate selection, Enter/Esc/Backspace, cursor position |
| Qt6, GTK3/4, Firefox, Chromium/Electron | Chinese/English, punctuation, clipboard, restart/reconnect |
| KWin Wayland, XWayland | text input/frontend selection, focus changes, per-app state |
| 100/125/150/200%, mixed-DPI outputs | candidate caret anchoring and output hotplug |
| WowType defaults and user theme | no theme override, horizontal/expanded candidates, emoji |
| Right Alt / Super+period | shell does not steal voice/emoji keys, AltGr keyboard test |
| Optional voice | explicit model download, microphone permission, text fallback under KWin |
| KScreenLocker | normal layout/password authentication, no shell-owned password handling |

Run `python3 tools/diagnose-wowtype.py` for bounded read-only installation and
controller metadata. It does not dump environment values, user dictionaries,
learned phrases, audio, authentication state or logs.
