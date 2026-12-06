# Production acceptance gates

The current release targets are Debian 13 and Ubuntu 26.04. Development uses
local editing and lightweight checks, with compilation and graphical acceptance
in an isolated CNB environment reached over SSH.

| Gate | Current boundary | Required acceptance |
| --- | --- | --- |
| Login/session lifecycle | Matching Debian shell/session packages, installed nested-client and upgrade checks | Real GDM/SDDM login, DRM output, repeat logout/login, crash return to greeter |
| Native shell roles | LayerShellQt 6.3+ roles and isolated two-output KWin tests | Debian/Ubuntu protocol/input tests and owner hardware acceptance |
| Applications | Real XDG catalog, KIO launch, persistent pins | Wayland/Xwayland, activation, multiple instances, failed starts, app updates |
| GNOME/KDE applications | Compatibility work in progress | Actual GNOME GTK/libadwaita and KDE Qt applications with correct dependencies and portals |
| Window/workspace state | Event-driven KWin 6.3/6.6/6.7 adapter for applications, workspace state and smart Dock overlap | State/activate/close/running indicators, global shortcuts, restart and multi-output acceptance |
| Clock/date | System time and a local mean-synodic lunar phase estimate; rise/set events require observer coordinates | Timezone/time changes, DST and suspend/resume acceptance |
| Telemetry/battery | Native mode reads CPU, memory and package temperature from the kernel and battery state from UPower; live values are pinned against mock fixtures | Sensor coverage on target hardware, suspend/resume and AC plug/unplug acceptance |
| Network/Bluetooth | Native mode follows NetworkManager (Wi-Fi radio, connection, SSID, signal, connectivity) and BlueZ (adapters, power, connected devices); switches act only after service confirmation | Captive portals, VPN, multiple Wi-Fi devices, pairing UI and rfkill hardware switches on target machines |
| Audio/power/media | Native mode follows the default PipeWire/PulseAudio output and input (pulseaudio-qt), the internal backlight (sysfs read, logind write), KWin Night Light, power-profiles-daemon and MPRIS players; Power Scenes drive the real profile | Volume/brightness keys, multiple outputs, external monitors' DDC brightness and player edge cases on target machines |
| Notifications/tray | Session D-Bus notification server, bounded System Island popups, DND and StatusNotifier | Real application actions, unread state, expiry and replacement |
| Security/session lock | System KScreenLocker with packaged Kirigami/Plasma imports, normal and fallback rendering, separate PAM policy checks | Unprivileged authenticated unlock and suspend/resume on the target system |
| Portals/input | Fcitx integration and Spectacle entry through Print and Quick Settings | Screenshot/screencast consent, IME and clipboard behavior on the target system |
| Hardware | Cloud software-rendered correctness | Intel GPU and target hardware, multi-output/hotplug/scaling, idle power and frame times |
| Reliability/recovery | Cloud checks and rollback instructions | Soak tests, shell/compositor crash handling, update/rollback, package removal |

Do not ship mocked indicators as live system state or call the lock preview a
secure screen locker. Preserve Visual Lab as an explicit mock mode. Production
release requires closing these gates with recorded source/package versions and
reproducible results, including tests outside a software-rendered container.

## Feedback work order

1. Restore basic desktop operations. Verify Debian KWin 6.3 window reporting,
   running/active applications, smart Dock overlap, global Print and Super,
   and KScreenLocker loading before producing the next Debian packages.
2. Repair direct interactions. Keep long Dock lists within their viewport,
   bound notification expansion, and edit the top bar in place with drag/drop,
   add/remove controls and persisted layout. Validate keyboard and pointer paths.
3. Finish the requested presentation and content changes. Import an owned copy
   of local wallpaper images, show the calculated lunar phase, provide session
   defaults for natural scrolling, and render the MD3 Quick Settings layout with
   finite state transitions. Keep unavailable services visibly unavailable.
