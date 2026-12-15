<div align="center">

<img src="docs/assets/owode-logo.png" alt="owoDE Logo" width="84" height="84" />

# owoDE · owo Desktop Environment

**代号：云霜（YunShuang）· `v0.0.1 Alpha`**

*随昼夜变色的雪山工作区 · 基于 Qt 6、Qt Quick 与 KWin 的轻盈 Linux / Wayland 桌面环境*

<p>
  <strong>简体中文</strong> ·
  <a href="README.cute.md">可爱版</a> ·
  <a href="README.en.md">English</a> ·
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
  <a href="https://colomovo-labs.github.io/klde/?lang=zh"><strong>🌐 交互式展示官网</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><strong>📦 下载云霜 Alpha</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde"><strong>GitHub 主仓库</strong></a> ·
  <a href="https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE"><strong>CNB 镜像仓库</strong></a>
</p>

<br />

<img src="docs/screenshots/owode-desktop-20261112.png" alt="owoDE 实机桌面：胶囊顶栏、夜间山景与 Dock" width="92%" />

<sub><em>owoDE 实机运行截图 · 胶囊顶栏、时序雪山与 Dock</em></sub>

</div>

---

## ✨ 0.0.1 Alpha「云霜」核心亮点

| 特性 | 说明 |
| :--- | :--- |
| **🏔️ 昼夜雪山与景深时钟** | 同一片雪山在晴昼与雪夜之间自然过渡；景深时钟藏在山脊后方，随本机时间实时走动，支持多字体样式与本地字体导入。 |
| **💊 浮动时序胶囊顶栏** | 顶栏胶囊中的山景、太阳与月亮随本地时间变化；音乐、网络、音量、电源、通知与工作区状态集中呈现。 |
| **🪟 平铺 / 浮动双工作流** | 每个工作区支持平铺与浮动自由切换；最小化窗口自动收至 Dock，单窗口点击置前还原，多窗口支持预览选择。 |
| **🎨 Monet 壁纸配色与全套深浅色** | 跟随壁纸自动提取协调配色，支持调节透明、模糊、动效与界面密度；显示缩放改动后支持确认保留或自动回退。 |
| **🐾 Kemono / Furry 友好多语风** | 内置 `Hello, owo` 初次设置向导，支持在 **简体中文 / 可爱版 / English / awww～** 等语风间自由切换。 |
| **🔒 纯本地偏好，安全卸载** | 外观、固定应用与快捷键均保存在 `~/.config/owode`；独立登录会话不覆盖原桌面，卸载会话即可无痕恢复。 |

> [!NOTE]
> `KLDE`、`klde-shell`、`KLDE.Shell` 和 `org.klde.*` 保留作为底层源码、包名与 CI 兼容标识；面向用户的桌面品牌统一为 **owoDE（owo Desktop Environment）**。

---

## 🧰 owo 可选应用套件（App Suite）

除了核心桌面 Shell，我们还提供了一组以 Qt 6 / Qt Quick 打造的轻量原生应用，均已通过 `CTest` 与 `qmllint` 自动化检验：

| 应用 | 当前版本 | 核心能力 | 源码分支 |
| :--- | :---: | :--- | :--- |
| **owo Files** (`owode-files`) | `0.2.0` | KIO 文件浏览、属性面板 (`Alt+Enter`)、在此打开终端 (`F4`)、新建文本 (`Ctrl+Alt+N`)、智能重命名 (`F2`) | [`feat/app-files-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-files-0.2.0) |
| **owo Calculator** (`owode-calculator`) | `0.3.0` | 科学/高精度与程序员模式、输入即算实时预览、会话历史面板 (`Ctrl+H`)、结果一键复制反馈 | [`feat/app-calculator-0.3.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-calculator-0.3.0) |
| **owo Utilities** (`owode-utilities`) | `0.2.0` | 文本编辑器（行内查找 `Ctrl+F`/`F3`、状态栏、字号缩放、拖放打开）+ 看图器（自然排序目录切换、滚轮缩放、左右旋转） | [`feat/app-utilities-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-utilities-0.2.0) |
| **owo Terminal** (`owode-terminal`) | `0.1.1` | 跟随云霜昼夜配色的轻量终端，支持多标签页与快捷键切换 | 独立套件包 |
| **套件整合分支** | `YunShuang` | 包含上述 3 项应用套件的完整增量提交 | [`feat/app-suite-yunshuang`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-suite-yunshuang) |

---

## 📦 快速试用云霜（0.0.1 Alpha）

Debian 13 与 Fedora 45 双平台发布包均已各通过 **35 项自动化测试**，每个 ZIP 内含配套的桌面 Shell 与登录会话包。安装后注销，在登录界面选择 **`owoDE (Wayland)`** 即可体验。

### Debian 13 (`amd64` · 24 MB)

```bash
# 下载 owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip 后执行：
unzip owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip -d owode-debian && cd owode-debian
sha256sum -c SHA256SUMS
sudo apt install ./klde-shell-preview_0.1.0-1_amd64.deb ./owode-session_0.1.0-1_all.deb
```

<sub>恢复原桌面：登录界面直接切回；卸载登录会话项：<code>sudo apt remove owode-session</code></sub>

### Fedora 45 (`x86_64` · 21 MB)

```bash
# 下载 owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip 后执行：
unzip owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip -d owode-fedora && cd owode-fedora
sha256sum -c SHA256SUMS
sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm
```

<sub>Alpha RPM 尚未签名，该参数仅作用于本次安装；卸载登录会话项：<code>sudo dnf remove owode-session</code></sub>

> 完整发布包、冻结源码与校验值请前往 **[GitHub Releases](https://github.com/ColoMovo-Labs/klde/releases)**，详细升级与回退指南见 [安装文档](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/INSTALLATION.md) 与 [发布说明](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/RELEASE_NOTES.md)。

---

## 🏗️ 架构与技术文档

```text
┌────────────────────────────────────────────────────────┐
│  QML / Qt Quick Presentation (Top Bar · Dock · Panels) │
├────────────────────────────────────────────────────────┤
│  Qt 6 Models & Controllers (Theme · Audio · Fcitx5)    │
├────────────────────────────────────────────────────────┤
│  KWin Compositor · LayerShellQt · Wayland · XWayland   │
└────────────────────────────────────────────────────────┘
```

- [总体架构 (`ARCHITECTURE.md`)](ARCHITECTURE.md) · [设计语言 (`DESIGN.md`)](DESIGN.md) · [路线图 (`ROADMAP.md`)](ROADMAP.md)
- [窗口管理设计](docs/architecture/window-management.md) · [模糊与视觉架构](docs/architecture/blur.md) · [性能与优化记录](docs/development/performance.md)
- [第三方来源与许可](docs/legal/third-party.md) · [CNB 完整设计文档库](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE/-/tree/main/docs)

<details>
<summary>🛠️ 从源码自行构建（CMake / Ninja / Qt 6）</summary>

```bash
# 配置、编译并运行自动化测试
cmake --preset ci
cmake --build --preset ci
ctest --preset ci

# 启动独立预览窗口（不会替换当前桌面会话）
klde-shell

# 在支持 LayerShellQt 的 KWin 目标机上启用原生表面
klde-shell --native-shell-surfaces
```

在 Qt Design Studio 中可直接打开 `design/owoDE.qmlproject` 预览桌面、Ribbon、Dock、锁屏与设置界面。

</details>

---

## 🐾 Kemono / Furry 友好社区

<table border="0">
  <tr>
    <td width="110" align="center">
      <img src="docs/assets/yunshuang-welcome.webp" alt="云霜欢迎贴纸" width="96" />
    </td>
    <td>
      <strong>「让我们开始接下来的旅行吧～」</strong><br /><br />
      owoDE 在保持现代桌面克制与高效的同时，也欢迎喜欢 Kemono / Furry 与轻松语风的小伙伴。
      你可以在 <a href="https://colomovo-labs.github.io/klde/?lang=cute">官网可爱版</a> 或桌面向导 <code>Hello, owo</code> 中自由切换语风，也可以随时切回标准中文或英文。
    </td>
  </tr>
</table>

---

## 🤝 镜像、贡献与开源许可

- **双平台公开托管**：GitHub [`ColoMovo-Labs/klde`](https://github.com/ColoMovo-Labs/klde) 与 CNB [`ColoMovo-lab/owo_desktop_envirment_owoDE`](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE) 为同一项目的公开代码托管地址。
- **参与贡献**：欢迎阅读 [CONTRIBUTING.md](CONTRIBUTING.md)、[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) 与 [SECURITY.md](SECURITY.md)。
- **开源许可**：源代码与构建配置采用 **GPL-3.0-or-later**，原创文档与艺术资源默认采用 **CC BY-SA 4.0**；第三方组件保留其原始许可（见 [docs/legal/third-party.md](docs/legal/third-party.md)）。
- **声明**：本项目与 Canonical、Ubuntu Kylin、Kylinsoft、KDE、GNOME、Google、Apple、Microsoft 等机构或项目无隶属、赞助或商标授权关系。
