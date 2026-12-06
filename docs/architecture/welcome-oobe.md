# Hello, owo

Hello, owo is the setup guide for an owoDE login session. A fresh owoDE
profile opens it on first login. Close the guide or finish it to stop
automatic opening. Existing profiles can find **Hello, owo** in the app
launcher.

The guide shares the session's live settings. The language page changes the
shell language immediately. Appearance settings apply to the active power
scene. The input page lists the methods configured in Fcitx when its
controller is reachable. Workspace choices use the current KWin workspace
and the layouts its controller reports as available.

The launcher runs `klde-shell --open-hello`, which asks the current owoDE
session over D-Bus to open a regular window. Reopening the guide reads the
current preferences. It uses the same QML flow as the visual preview, which
has its own temporary settings.

The welcome page reuses the existing guide illustration. The guide works
offline, and users can reach the desktop even when an input method or
workspace capability is unavailable.
