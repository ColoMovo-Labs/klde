<div align="center">

<img src="docs/assets/owode-logo.png" alt="owoDE Logo" width="84" height="84" />

# owoDE · owo Desktop Environment

**Codename: YunShuang (云霜) · `v0.0.1 Alpha`**

*An alpine Linux / Wayland desktop environment crafted with Qt 6, Qt Quick, and KWin.*

<p>
  <a href="README.md">简体中文</a> ·
  <a href="README.cute.md">可爱版</a> ·
  <strong>English</strong> ·
  <a href="README.awww.md">awww～</a>
</p>

<p>
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><img src="https://img.shields.io/badge/Release-0.0.1%20Alpha%20YunShuang-3b6bd1?style=flat-square" alt="Release 0.0.1 Alpha YunShuang" /></a>
  <img src="https://img.shields.io/badge/Stack-Qt%206%20%7C%20Qt%20Quick%20%7C%20KWin-2e548e?style=flat-square" alt="Qt 6 KWin" />
  <img src="https://img.shields.io/badge/Session-Wayland%20%2B%20XWayland-415775?style=flat-square" alt="Wayland" />
  <img src="https://img.shields.io/badge/Distros-Debian%2013%20%7C%20Fedora%2045-2c6b4f?style=flat-square" alt="Debian 13 & Fedora 45" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-192f51?style=flat-square" alt="GPL-3.0-or-later" /></a>
</p>

<p>
  <a href="https://colomovo-labs.github.io/klde/?lang=en"><strong>🌐 Live Interactive Showcase</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><strong>📦 Download YunShuang Alpha</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde"><strong>GitHub</strong></a> ·
  <a href="https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE"><strong>CNB Mirror</strong></a>
</p>

<br />

<img src="docs/screenshots/owode-desktop-20261112.png" alt="owoDE live desktop showing the capsule top bar, night alpine wallpaper, and Dock" width="92%" />

<sub><em>Real owoDE desktop capture · Floating capsule top bar, alpine night wallpaper & Dock</em></sub>

</div>

---

## ✨ Highlights in 0.0.1 Alpha · YunShuang

| Feature | Details |
| :--- | :--- |
| **🏔️ Day / Night Alpine & Depth Clock** | The same mountain landscape shifts gracefully between crisp day and starry night, with a live depth clock tucked behind the peaks and custom/local font support. |
| **💊 Floating Time Capsule Top Bar** | Sun, moon, and mountain silhouettes evolve with local time; media, network, audio, power, notifications, and workspace indicators live cleanly in one place. |
| **🪟 Tiled & Floating Workspaces** | Switch per workspace between tiled and floating layouts; minimized windows tuck into the Dock and restore on click (with a picker for multi-window apps). |
| **🎨 Monet Palettes & Full Light / Dark** | Harmonious wallpaper-driven palettes with tunable translucency, blur, motion, and density; display scale changes offer confirm-or-auto-revert protection. |
| **🐾 Kemono / Furry Friendly Tones** | The `Hello, owo` onboarding wizard lets you freely switch between crisp standard phrasing and playful cute tones (**中文 / 可爱版 / English / awww～**). |
| **🔒 Local-First & Safe Session Install** | Appearance, pinned apps, and shortcuts stay strictly in `~/.config/owode`. Installing the login session never overwrites your existing desktop environment. |

> [!NOTE]
> `KLDE`, `klde-shell`, `KLDE.Shell`, and `org.klde.*` are retained as technical identifiers for source compatibility, packages, and CI. The user-facing desktop brand is **owoDE (owo Desktop Environment)**.

---

## 🧰 owo Optional App Suite

Alongside the desktop shell, owoDE ships a set of lightweight native Qt 6 / Qt Quick companion applications — verified with automated `CTest` suites and `qmllint`:

| Application | Version | Highlights | Source Branch |
| :--- | :---: | :--- | :--- |
| **owo Files** (`owode-files`) | `0.2.0` | KIO browsing, Properties dialog (`Alt+Enter`), Open Terminal Here (`F4`), New Text File (`Ctrl+Alt+N`), smart stem-selecting rename (`F2`) | [`feat/app-files-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-files-0.2.0) |
| **owo Calculator** (`owode-calculator`) | `0.3.0` | Scientific/high-precision & programmer modes, live expression preview, session history drawer (`Ctrl+H`), copy feedback | [`feat/app-calculator-0.3.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-calculator-0.3.0) |
| **owo Utilities** (`owode-utilities`) | `0.2.0` | Text Editor (inline find `Ctrl+F`/`F3`, status bar, font zoom, drag-and-drop) + Image Viewer (natural-sorted gallery, wheel zoom, 90° rotation) | [`feat/app-utilities-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-utilities-0.2.0) |
| **owo Terminal** (`owode-terminal`) | `0.1.1` | Lightweight terminal synchronized with YunShuang's light/dark palette and tabbed workflow | Standalone bundle |
| **Combined Suite Branch** | `YunShuang` | Umbrella branch combining all three upgraded app suites | [`feat/app-suite-yunshuang`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-suite-yunshuang) |

---

## 📦 Try YunShuang (0.0.1 Alpha)

Both Debian 13 and Fedora 45 pre-release bundles passed **35 automated tests each**. Every ZIP contains the paired shell and login-session packages — install both, log out, and choose **`owoDE (Wayland)`** in your display manager.

### Debian 13 (`amd64` · 24 MB)

```bash
# After downloading owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip:
unzip owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip -d owode-debian && cd owode-debian
sha256sum -c SHA256SUMS
sudo apt install ./klde-shell-preview_0.1.0-1_amd64.deb ./owode-session_0.1.0-1_all.deb
```

<sub>Switch back at login anytime; remove login session entry: <code>sudo apt remove owode-session</code></sub>

### Fedora 45 (`x86_64` · 21 MB)

```bash
# After downloading owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip:
unzip owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip -d owode-fedora && cd owode-fedora
sha256sum -c SHA256SUMS
sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm
```

<sub>Alpha RPMs are unsigned; this option applies only to this install. Remove session entry: <code>sudo dnf remove owode-session</code></sub>

> Grab frozen packages, corresponding source archives, and `SHA256SUMS` from **[GitHub Releases](https://github.com/ColoMovo-Labs/klde/releases)**. See the [Installation & Recovery Guide](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/INSTALLATION.md) and [Release Notes](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/RELEASE_NOTES.md) for details.

---

## 🏗️ Architecture & Documentation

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
- [Third-Party Notices](docs/legal/third-party.md) · [Full Design Docs on CNB](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE/-/tree/main/docs)

<details>
<summary>🛠️ Build from Source (CMake / Ninja / Qt 6)</summary>

```bash
cmake --preset ci
cmake --build --preset ci
ctest --preset ci

# Launch standalone preview window without modifying your host session
klde-shell

# Enable native LayerShellQt surfaces on KWin targets
klde-shell --native-shell-surfaces
```

Open `design/owoDE.qmlproject` in Qt Design Studio to inspect the desktop, Ribbon, Dock, lock screen, and settings views interactively.

</details>

---

## 🐾 Kemono / Furry Friendly

<table border="0">
  <tr>
    <td width="110" align="center">
      <img src="docs/assets/yunshuang-welcome.webp" alt="YunShuang welcome mascot sticker" width="96" />
    </td>
    <td>
      <strong>"Let's begin our cozy little journey together~"</strong><br /><br />
      owoDE combines disciplined desktop engineering with an approachable, Kemono-friendly soul.
      Explore the live showcase in <a href="https://colomovo-labs.github.io/klde/?lang=en">English</a> or <a href="https://colomovo-labs.github.io/klde/?lang=awww">awww～</a> mode, and pick whichever tone suits your day inside <code>Hello, owo</code>.
    </td>
  </tr>
</table>

---

## 🤝 Mirrors, Contributing & License

- **Public Mirrors**: GitHub [`ColoMovo-Labs/klde`](https://github.com/ColoMovo-Labs/klde) and CNB [`ColoMovo-lab/owo_desktop_envirment_owoDE`](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE) host the same open-source project.
- **Contributing**: Please read [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), and [SECURITY.md](SECURITY.md).
- **Licensing**: Source code and build configurations are licensed under **GPL-3.0-or-later**; original documentation and artwork default to **CC BY-SA 4.0**. Third-party components retain their original licenses (see [docs/legal/third-party.md](docs/legal/third-party.md)).
- **Disclaimer**: owoDE is an independent project and is not affiliated with, sponsored by, or endorsed by Canonical, Ubuntu Kylin, Kylinsoft, KDE, GNOME, Google, Apple, or Microsoft.
