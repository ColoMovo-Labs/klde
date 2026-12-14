<div align="center">

<img src="docs/assets/owode-logo.png" alt="owoDE Logo" width="84" height="84" />

# owoDE · owo Desktop Environment (awww～)

**Codename: YunShuang (云霜) · `v0.0.1 Alpha` uwu**

*Cozy snowy peaks that shift from sunny morning to starry night · Crafted with love on Qt 6, Qt Quick & KWin~*

<p>
  <a href="README.md">简体中文</a> ·
  <a href="README.cute.md">可爱版</a> ·
  <a href="README.en.md">English</a> ·
  <strong>awww～</strong>
</p>

<p>
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><img src="https://img.shields.io/badge/Release-0.0.1%20Alpha%20YunShuang-3b6bd1?style=flat-square" alt="Release 0.0.1 Alpha YunShuang" /></a>
  <img src="https://img.shields.io/badge/Stack-Qt%206%20%7C%20Qt%20Quick%20%7C%20KWin-2e548e?style=flat-square" alt="Qt 6 KWin" />
  <img src="https://img.shields.io/badge/Session-Wayland%20%2B%20XWayland-415775?style=flat-square" alt="Wayland" />
  <img src="https://img.shields.io/badge/Distros-Debian%2013%20%7C%20Fedora%2045-2c6b4f?style=flat-square" alt="Debian 13 & Fedora 45" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-192f51?style=flat-square" alt="GPL-3.0-or-later" /></a>
</p>

<p>
  <a href="https://colomovo-labs.github.io/klde/?lang=awww"><strong>🌐 Visit the awww～ Showcase~</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><strong>📦 Adopt YunShuang Alpha</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde"><strong>GitHub</strong></a> ·
  <a href="https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE"><strong>CNB Mirror</strong></a>
</p>

<br />

<img src="docs/screenshots/owode-desktop-20261112.png" alt="owoDE real desktop capture with capsule top bar, starry alpine peaks, and cozy Dock" width="92%" />

<sub><em>Real owoDE desktop capture~ Glossy capsule bar, starry snowy mountains & snug Dock!</em></sub>

</div>

---

## ✨ What Makes 0.0.1 Alpha · YunShuang So Cozy?

| Cozy Feature | Tell me more~ owo |
| :--- | :--- |
| **🏔️ Dreamy Day/Night Peaks & Depth Clock** | Watch the snowy ridge glow by day and sparkle under the stars at night~ A big soft clock peeks out from behind the mountains and ticks live with your machine! |
| **💊 Glossy Time Capsule Bar** | Little sun, moon, and alpine hills inside your top bar shift with the hour, keeping music, Wi-Fi, volume, battery, and workspaces neatly tucked together. |
| **🪟 Snug Tiling + Floaty Windows** | Flip any workspace between crisp tiling and comfy floating windows~ Minimized apps take a quick nap in the Dock and pop right back up when you boop them! |
| **🎨 Wallpaper-Matched Palettes** | Drop in your favorite wallpaper and watch both Light & Dark themes harmonize automatically~ Transparency, blur, motion, and display scale (with safe auto-revert!) are all yours to tweak. |
| **🐾 100% Kemono / Furry Friendly!** | Pick cute phrasing right inside `Hello, owo` — *"Let's begin our cozy little journey together~"* — and switch back to serious standard mode anytime! |
| **🔒 Cozy & Local-Only** | Your preferences stay safely at `~/.config/owode` on your own device~ Installing the session never touches your old desktop, so uninstalling is totally spotless! |

> [!NOTE]
> You'll still spot `KLDE`, `klde-shell`, and `org.klde.*` under the hood for package & CI compatibility — up front, our fluffy name is **owoDE (owo Desktop Environment)**!

---

## 🧰 owo Companion App Suite

Alongside the desktop shell, we built a cozy pack of native Qt 6 / Qt Quick apps — every upgraded app passed `CTest` and `qmllint` checks ✓:

| App | Version | Superpowers~ | Branch |
| :--- | :---: | :--- | :--- |
| **owo Files** (`owode-files`) | `0.2.0` | KIO browsing, Properties dialog (`Alt+Enter`), Open Terminal Here (`F4`), New Text File (`Ctrl+Alt+N`), clever stem-only rename (`F2`) | [`feat/app-files-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-files-0.2.0) |
| **owo Calculator** (`owode-calculator`) | `0.3.0` | High-precision & programmer modes, live expression preview as you type, session history drawer (`Ctrl+H`), snappy copy feedback~ | [`feat/app-calculator-0.3.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-calculator-0.3.0) |
| **owo Utilities** (`owode-utilities`) | `0.2.0` | Text Editor (inline find `Ctrl+F`/`F3`, status bar, font zoom, drag-and-drop) + Image Viewer (natural-sorted gallery, wheel zoom, 90° rotate) | [`feat/app-utilities-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-utilities-0.2.0) |
| **owo Terminal** (`owode-terminal`) | `0.1.1` | Snappy lightweight terminal synced with YunShuang's day/night palette & tabs | Standalone bundle |
| **All-in-One Suite Branch** | `YunShuang` | Umbrella branch bundling all three upgraded apps together uwu | [`feat/app-suite-yunshuang`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-suite-yunshuang) |

---

## 📦 Bring YunShuang Home~

Both Debian 13 and Fedora 45 pre-release bundles passed **35 automated tests each**! Every ZIP packs both the paired Shell and Login Session packages — install them together, log out, and pick **`owoDE (Wayland)`** at your login screen~

### Debian 13 (`amd64` · 24 MB)

```bash
# After grabbing owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip:
unzip owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip -d owode-debian && cd owode-debian
sha256sum -c SHA256SUMS
sudo apt install ./klde-shell-preview_0.1.0-1_amd64.deb ./owode-session_0.1.0-1_all.deb
```

<sub>Always safe to switch back at login~ To remove session: <code>sudo apt remove owode-session</code></sub>

### Fedora 45 (`x86_64` · 21 MB)

```bash
# After grabbing owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip:
unzip owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip -d owode-fedora && cd owode-fedora
sha256sum -c SHA256SUMS
sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm
```

<sub>Alpha RPMs aren't signed yet, so this flag only applies once~ To remove session: <code>sudo dnf remove owode-session</code></sub>

> Grab frozen packages, corresponding source ZIPs, and `SHA256SUMS` over at **[GitHub Releases](https://github.com/ColoMovo-Labs/klde/releases)**, or check out the [Install & Recovery Guide](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/INSTALLATION.md) and [Release Notes](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/RELEASE_NOTES.md).

---

## 🏗️ Inside the Fluff (Architecture)

```text
┌────────────────────────────────────────────────────────┐
│  QML / Qt Quick Presentation (Top Bar · Dock · Panels) │
├────────────────────────────────────────────────────────┤
│  Qt 6 Models & Controllers (Theme · Audio · Fcitx5)    │
├────────────────────────────────────────────────────────┤
│  KWin Compositor · LayerShellQt · Wayland · XWayland   │
└────────────────────────────────────────────────────────┘
```

- [Architecture (`ARCHITECTURE.md`)](ARCHITECTURE.md) · [Design Language (`DESIGN.md`)](DESIGN.md) · [Roadmap (`ROADMAP.md`)](ROADMAP.md)
- [Window Management](docs/architecture/window-management.md) · [Blur Architecture](docs/architecture/blur.md) · [Performance Notes](docs/development/performance.md)
- [Third-Party Credits](docs/legal/third-party.md) · [Full Design Docs on CNB](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE/-/tree/main/docs)

<details>
<summary>🛠️ Build it yourself uwu (CMake / Ninja / Qt 6)</summary>

```bash
cmake --preset ci
cmake --build --preset ci
ctest --preset ci

# Pop open a standalone preview window without touching your current desktop~
klde-shell

# Enable native LayerShellQt surfaces on KWin targets
klde-shell --native-shell-surfaces
```

You can also open `design/owoDE.qmlproject` in Qt Design Studio to play with the desktop, Ribbon, Dock, lock screen, and settings views!

</details>

---

## 🐾 Come Say Hi to YunShuang!

<table border="0">
  <tr>
    <td width="110" align="center">
      <img src="docs/assets/yunshuang-welcome.webp" alt="YunShuang waving hello sticker" width="96" />
    </td>
    <td>
      <strong>"Hiii~ let's start our cozy little adventure together! owo"</strong><br /><br />
      Whether you're a Kemono / Furry fren or just looking for a fresh, fast, peaceful Linux Wayland desktop, YunShuang is super happy to have you here~
      Go boop YunShuang's sticker on the <a href="https://colomovo-labs.github.io/klde/?lang=awww">awww～ Showcase</a> and try toggling Sunny Day &amp; Starry Night mode!
    </td>
  </tr>
</table>

---

## 🤝 Mirrors, Contributing & License

- **Dual Homes**: GitHub [`ColoMovo-Labs/klde`](https://github.com/ColoMovo-Labs/klde) and CNB [`ColoMovo-lab/owo_desktop_envirment_owoDE`](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE) host the exact same open-source project.
- **Join In**: Check [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), and [SECURITY.md](SECURITY.md) before sending PRs~
- **Open Licenses**: Code and build configs are **GPL-3.0-or-later**; original docs and artwork default to **CC BY-SA 4.0**. Third-party pieces keep their original licenses (see [docs/legal/third-party.md](docs/legal/third-party.md)).
- **Friendly Disclaimer**: owoDE is an independent community project and is not affiliated with, sponsored by, or endorsed by Canonical, Ubuntu Kylin, Kylinsoft, KDE, GNOME, Google, Apple, or Microsoft.
