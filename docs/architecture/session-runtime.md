# owoDE session runtime boundary

The production shell remains a Qt 6/QML application, but it now exposes a
read-only `Shell.session` capability probe. `SessionRuntimeBackend` observes the
current process environment and the session D-Bus service registry; it never
starts KWin, changes the display manager, or treats a preview window as a
desktop surface.

The probe reports four separate facts:

- Wayland session detection from `XDG_SESSION_TYPE` or `WAYLAND_DISPLAY`.
- Registration of `org.kde.KWin` on the session bus.
- Availability of the linked LayerShellQt C++ Interface at build time. The
  adapter does not use a LayerShellQt QML module.
- A human-readable diagnostic explaining which prerequisite is missing.

`realSessionReady` is true only when Wayland, KWin and LayerShellQt are all
observed. The result is intentionally conservative. The next adapter must
still validate the exact KWin version, supported layer roles, output selection,
exclusive zones and popup behavior before enabling live shell surfaces.

The mock window backend remains the default for Visual Lab and CircleCI. A real
KWin window/workspace adapter must be selected explicitly after a versioned
KWin protocol/API probe; no QML component is allowed to infer compositor state
from a mock workspace indicator.

## Managed login recovery

The KWin `--exit-with-session` child is `owode-session-client`. It imports the
owned compositor environment once and starts one `klde-shell` process at a
time. A clean logout releases the supervisor and KWin. An abnormal exit gets
at most two attempts with delays of one and two seconds. A run of at least
60 seconds resets the retry budget. Signal-driven supervisor shutdown forwards
termination to its current child. A changed or absent KWin D-Bus owner ends
recovery rather than binding the restarted Shell to another compositor.

The managed window reporter has a stable KWin script name, and the supervisor
unloads that script before retrying. The replacement still uses a fresh callback
path and private token. The same compositor retains already-open applications.
Active popups, unpersisted Shell-only state and notification history may be lost.
A KWin failure requires a new login. See the [release gates](../release/0.0.1/ACCEPTANCE.md)
for installed-session recovery, retry and logout coverage.
