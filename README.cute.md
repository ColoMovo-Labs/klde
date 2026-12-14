<div align="center">

<img src="docs/assets/owode-logo.png" alt="owoDE Logo" width="84" height="84" />

# owoDE · owo 桌面环境（可爱版～）

**代号：云霜（YunShuang）· `v0.0.1 Alpha` uwu**

*会陪你从清晨走到星夜的雪山小桌面 · 基于 Qt 6、Qt Quick 与 KWin 的轻快 Linux / Wayland 桌面环境～*

<p>
  <a href="README.md">简体中文</a> ·
  <strong>可爱版</strong> ·
  <a href="README.en.md">English</a> ·
  <a href="README.awww.md">awww～</a>
</p>

<p>
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><img src="https://img.shields.io/badge/Release-0.0.1%20Alpha%20%E4%BA%91%E9%9C%9C-3b6bd1?style=flat-square" alt="Release 0.0.1 Alpha 云霜" /></a>
  <img src="https://img.shields.io/badge/Stack-Qt%206%20%7C%20Qt%20Quick%20%7C%20KWin-2e548e?style=flat-square" alt="Qt 6 KWin" />
  <img src="https://img.shields.io/badge/Session-Wayland%20%2B%20XWayland-415775?style=flat-square" alt="Wayland" />
  <img src="https://img.shields.io/badge/Distros-Debian%2013%20%7C%20Fedora%2045-2c6b4f?style=flat-square" alt="Debian 13 & Fedora 45" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-192f51?style=flat-square" alt="GPL-3.0-or-later" /></a>
</p>

<p>
  <a href="https://colomovo-labs.github.io/klde/?lang=cute"><strong>🌐 去逛逛可爱版官网～</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde/releases"><strong>📦 抱走云霜 Alpha</strong></a> ·
  <a href="https://github.com/ColoMovo-Labs/klde"><strong>GitHub 主仓库</strong></a> ·
  <a href="https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE"><strong>CNB 镜像仓库</strong></a>
</p>

<br />

<img src="docs/screenshots/owode-desktop-20261112.png" alt="owoDE 实机小桌面：胶囊顶栏、星空雪山与 Dock" width="92%" />

<sub><em>云霜实机运行截图哒 · 软乎乎的胶囊顶栏、星空雪山和乖巧的 Dock～</em></sub>

</div>

---

## ✨ 0.0.1 Alpha「云霜」有哪些好玩哒？

| 小亮点 | 云霜来介绍～ |
| :--- | :--- |
| **🏔️ 会变色的雪山 & 景深时钟** | 同一座雪山白天清爽、夜里安静～大时钟悄悄藏在雪山背后，跟着你电脑的时间滴答走动，还能换上喜欢的本地字体哦！ |
| **💊 顶栏时序胶囊** | 胶囊里的小雪山、太阳公公和小月亮会随着时间变化；音乐、Wi-Fi、音量、电量和通知都乖乖排好队。 |
| **🪟 乖巧平铺 + 自由浮动** | 每个工作区都能一键切换平铺或浮动～藏起来的窗口会缩进 Dock 睡一会儿，点一下就乖乖弹回来！ |
| **🎨 跟着壁纸换配色** | 换张新壁纸，整套浅色/深色主题都会跟着变得协调好看；透明度、模糊、动效和缩放都能随心调，不怕调坏（会自动恢复哒）。 |
| **🐾 Kemono / Furry 超友好** | 第一次登录会在 `Hello, owo` 里打招呼：「让我们开始接下来的旅行吧～」想要认真办公时也能随时切回正经普通中文哦！ |
| **🔒 小偏好全留本机，安心无痕** | 所有设置都老老实实存在 `~/.config/owode`，不乱上传；装完不覆盖原桌面，卸载会话也不会弄乱原来的系统～ |

> [!NOTE]
> 代码和软件包里还能看到 `KLDE`、`klde-shell`、`org.klde.*` 这些历史小名，用来保持兼容；面向大家的名字统一叫 **owoDE（owo 桌面环境）** 哟！

---

## 🧰 owo 配套小应用套件（App Suite）

除了桌面本身，我们还准备了一套用 Qt 6 / Qt Quick 写好的原生小工具，全部通过了 `CTest` 和 `qmllint` 自动小测验 ✓：

| 小应用 | 版本 | 拿手本领 | 源码分支 |
| :--- | :---: | :--- | :--- |
| **owo Files** (`owode-files`) | `0.2.0` | KIO 文件浏览、属性小窗 (`Alt+Enter`)、一键开终端 (`F4`)、新建文本 (`Ctrl+Alt+N`)、只选文件名的聪明重命名 (`F2`) | [`feat/app-files-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-files-0.2.0) |
| **owo Calculator** (`owode-calculator`) | `0.3.0` | 高精度 & 程序员双模式、边打字边出实时预览、历史记录抽屉 (`Ctrl+H`)、复制结果亮起确认反馈～ | [`feat/app-calculator-0.3.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-calculator-0.3.0) |
| **owo Utilities** (`owode-utilities`) | `0.2.0` | 文本编辑器（行内查找 `Ctrl+F`/`F3`、状态栏、缩放、拖文件进来打开）+ 看图器（自然排序翻相册、滚轮缩放、左右旋转） | [`feat/app-utilities-0.2.0`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-utilities-0.2.0) |
| **owo Terminal** (`owode-terminal`) | `0.1.1` | 跟着云霜晴昼/雪夜变色的轻量小终端，多标签顺手好用 | 独立套件包 |
| **全家桶整合分支** | `YunShuang` | 把上面 3 个升级好的应用合在一起的完整分支 uwu | [`feat/app-suite-yunshuang`](https://github.com/ColoMovo-Labs/klde/tree/feat/app-suite-yunshuang) |

---

## 📦 把云霜带回家试试～

Debian 13 和 Fedora 45 两个平台的安装包都各自通过了 **35 项自动化测试**！每个 ZIP 里都包好了 Shell 和登录会话两份安装包，装完注销后，在登录界面挑 **`owoDE (Wayland)`** 就能和云霜见面咯～

### Debian 13 (`amd64` · 24 MB)

```bash
# 下载 owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip 后执行：
unzip owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip -d owode-debian && cd owode-debian
sha256sum -c SHA256SUMS
sudo apt install ./klde-shell-preview_0.1.0-1_amd64.deb ./owode-session_0.1.0-1_all.deb
```

<sub>想回原桌面直接在登录界面切回去就好～卸载登录项：<code>sudo apt remove owode-session</code></sub>

### Fedora 45 (`x86_64` · 21 MB)

```bash
# 下载 owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip 后执行：
unzip owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip -d owode-fedora && cd owode-fedora
sha256sum -c SHA256SUMS
sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm
```

<sub>Alpha RPM 还没来得及签名，该选项只影响这一次安装哦～卸载登录项：<code>sudo dnf remove owode-session</code></sub>

> 安装包、冻结源码和 SHA256SUMS 都在 **[GitHub Releases](https://github.com/ColoMovo-Labs/klde/releases)**，也可以翻翻 [安装与恢复指南](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/INSTALLATION.md) 和 [详细发布小本本](https://github.com/ColoMovo-Labs/klde/blob/release/yunshuang-0.0.1-alpha/docs/release/0.0.1/RELEASE_NOTES.md)。

---

## 🏗️ 轻快又稳稳的底层结构

```text
┌────────────────────────────────────────────────────────┐
│  QML / Qt Quick 界面层（软乎乎顶栏 · Dock · 快捷面板） │
├────────────────────────────────────────────────────────┤
│  Qt 6 模型与控制器（主题配色 · 音量 · Fcitx5 输入法）  │
├────────────────────────────────────────────────────────┤
│  KWin 合成器 · LayerShellQt · Wayland · XWayland 桥梁  │
└────────────────────────────────────────────────────────┘
```

- [总体架构 (`ARCHITECTURE.md`)](ARCHITECTURE.md) · [设计语言 (`DESIGN.md`)](DESIGN.md) · [未来路线图 (`ROADMAP.md`)](ROADMAP.md)
- [窗口管理愿景](docs/architecture/window-management.md) · [模糊与视觉秘密](docs/architecture/blur.md) · [性能小本本](docs/development/performance.md)
- [第三方鸣谢](docs/legal/third-party.md) · [CNB 完整设计文档库](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE/-/tree/main/docs)

<details>
<summary>🛠️ 想自己动手编译？点这里展开 uwu</summary>

```bash
cmake --preset ci
cmake --build --preset ci
ctest --preset ci

# 只开一个独立预览窗口，不会动到你现在的桌面～
klde-shell

# 在支持 LayerShellQt 的 KWin 机器上体验原生表面
klde-shell --native-shell-surfaces
```

用 Qt Design Studio 打开 `design/owoDE.qmlproject` 就可以把玩桌面、顶栏、Dock、锁屏和设置页啦！

</details>

---

## 🐾 和云霜贴贴！

<table border="0">
  <tr>
    <td width="110" align="center">
      <img src="docs/assets/yunshuang-welcome.webp" alt="云霜伸出爪子欢迎贴纸" width="96" />
    </td>
    <td>
      <strong>「呀呼～让我们开始接下来的旅行吧！」</strong><br /><br />
      不管你是喜欢 Kemono / Furry 的小伙伴，还是只想找一个清爽、轻快、好看的 Linux Wayland 桌面，云霜都很欢迎你来玩～
      去 <a href="https://colomovo-labs.github.io/klde/?lang=cute">官网可爱版</a> 戳戳云霜贴纸，还能解锁晴昼和星空雪夜两套彩蛋哦！
    </td>
  </tr>
</table>

---

## 🤝 镜像、参与贡献与开源协议

- **双仓库同步**：GitHub [`ColoMovo-Labs/klde`](https://github.com/ColoMovo-Labs/klde) 与 CNB [`ColoMovo-lab/owo_desktop_envirment_owoDE`](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE) 都是云霜的家。
- **一起来建雪山**：欢迎先看看 [CONTRIBUTING.md](CONTRIBUTING.md)、[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) 和 [SECURITY.md](SECURITY.md)。
- **开源协议**：代码与构建配置使用 **GPL-3.0-or-later**，原创文档与美术资源默认采用 **CC BY-SA 4.0**；第三方组件沿用各自原许可（见 [docs/legal/third-party.md](docs/legal/third-party.md)）。
- **友好声明**：本项目与 Canonical、Ubuntu Kylin、Kylinsoft、KDE、GNOME、Google、Apple、Microsoft 等机构或项目无隶属、赞助或商标授权关系。
