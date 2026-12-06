# owoDE · owo Desktop Environment

**正在准备 owoDE 0.0.1 Alpha · 云霜（YunShuang）。**

一个基于 Qt 6、QML 与 KWin 的 Linux / Wayland 桌面环境。浮动胶囊顶栏、
简洁的 Dock、随时间变化的山景时钟，以及跟随壁纸配色的深浅主题，共同组成 owoDE 的桌面体验。

[English](README.en.md) · [CNB](https://cnb.cool/ColoMovo-lab/owo_desktop_envirment_owoDE) ·
[GitHub](https://github.com/ColoMovo-Labs/klde)

![owoDE 实机桌面：胶囊顶栏、夜间山景与 Dock](docs/screenshots/owode-desktop-20261112.png)

*项目拥有者提供的实机截图，2026 年 11 月 12 日。*

[云霜浅色桌面](docs/screenshots/yunshuang-debian13-light.png) ·
[云霜深色桌面](docs/screenshots/yunshuang-debian13-dark.png)

## 桌面体验

- 原生 Wayland 顶栏与 Dock：应用启动、窗口切换、工作区、系统托盘与通知。
- Dock 保留最小化应用，单窗口点击恢复并置前，多窗口可选择要恢复的窗口；支持更换启动器 Logo。
- 时序胶囊：山景、太阳与月亮随本地时间变化；音乐、网络、音量、电源等系统状态集中展示。
- 自定义壁纸支持本地路径和网络图片地址，自动生成 Material You 深浅配色，提供 end-4 风格自动选色与多种方案；支持透明、模糊、动效和界面密度调整。
- 整体显示缩放，修改后可确认保留或自动恢复。
- 原生锁屏：日期位于时钟上方，默认安卓风格圆润粗体，保留多种时钟字体与本地字体导入。
- 在 owoDE 内管理工作区，手动切换浮动或平铺；浮动应用提供三个窗口按钮。
- 可独立构建的应用：高精度及程序员计算器、Files 文件管理器；另有离线手写公式计算器开发版。

云霜 Alpha 提供 Debian 13 amd64 和 Fedora 45 x86_64 两套配对安装包。
预发布前的剩余工作、测试记录和安装说明集中保存在下列文档中。

## 安装与应用

- [云霜安装、升级与恢复](docs/release/0.0.1/INSTALLATION.md)
- [GitHub Releases](https://github.com/ColoMovo-Labs/klde/releases)
- [预发布验收进度](docs/development/production-readiness.md)
- [云霜发布说明](docs/release/0.0.1/RELEASE_NOTES.md)
- [Files 文件管理器](apps/files/README.md)
- [高精度与程序员计算器](apps/calculator/README.md)
- [离线手写公式计算器](apps/formula-calculator/README.md)

预发布安装包通过 CNB 流水线生成，并附对应源码、提交编号、校验值与测试记录。
`KLDE`、`klde-shell` 和 `org.klde.*` 保留为源码与包的兼容标识。

## 设计与架构

QML 界面 → Qt 模型与控制器 → 系统服务与 KWin 适配。

[总体架构](ARCHITECTURE.md) · [设计语言](DESIGN.md) ·
[Monet 配色](docs/design/monet-palette.md) · [路线图](ROADMAP.md) ·
[窗口管理](docs/architecture/window-management.md) · [第三方来源](docs/legal/third-party.md)

## 开发

CircleCI 是权威环境；本地主要用于编辑、审阅和提交。云端构建使用 Ubuntu 26.04
和 Fedora 44 的系统 Qt，不把本地笔记本性能当作运行时性能指标。

```sh
# 这些命令用于已配置的云端构建环境
cmake --preset ci
cmake --build --preset ci
ctest --preset ci

# 使用云端构建出的安装文件运行普通预览
klde-shell

# Fedora / KWin 目标机上显式请求原生表面（缺少 LayerShellQt 时会安全失败）
klde-shell --native-shell-surfaces
```

普通预览不会注册登录会话，也不会替换现有面板。真实会话启动和清理说明见
[CircleCI 工作流](docs/development/circleci.md)、[Fedora 运行时](docs/development/fedora-runtime.md)
和 [Real Session 0.2](docs/development/real-session-02.md)。

### Fedora 开发制品

Fedora 44 的 CircleCI 构建仍提供开发快照和独立预览包。云霜的配对 RPM 在 Fedora 45
构建和验收，安装说明见 [云霜安装指南](docs/release/0.0.1/INSTALLATION.md#fedora-45)。

## 贡献与许可

请先阅读 [CONTRIBUTING.md](CONTRIBUTING.md)、[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)
和 [SECURITY.md](SECURITY.md)。代码和构建配置使用 **GPL-3.0-or-later**；原创
文档与艺术资源默认使用 **CC BY-SA 4.0**。第三方代码和资源保留其原始许可，
来源记录见 [docs/legal/third-party.md](docs/legal/third-party.md)。

owoDE 与 GitHub 上的 `ColoMovo-Labs/klde`、CNB 上的
`ColoMovo-lab/owo_desktop_envirment_owoDE` 是同一项目的两个公开代码托管位置。
GitHub 和 CircleCI 继续保留；CNB 镜像不会替换 CircleCI 的权威检查。

项目与 Canonical、Ubuntu Kylin、Kylinsoft、KDE、GNOME、Google、Apple、Microsoft
或其他灵感来源没有隶属、赞助或商标授权关系。

## Visual Workspace · 可视化工作区

首个计划版本为 **v0.0.1 Alpha · YunShuang（云霜）**。Debian 包沿用 `0.1.0` 版本系列，以便候选版用户升级。

在 Qt Design Studio 打开 [`design/owoDE.qmlproject`](design/owoDE.qmlproject)。
桌面、背景、Ribbon、Dock、启动器、快捷设置、通知、锁屏视觉、语言/欢迎页、设置与窗口/OSD 可分别选择。
[`中文操作与兼容性说明`](docs/development/visual-workspace.md)解释共享组件、保存与云端验收。

### WowType 输入法适配准备

系统会话通过 Fcitx5 控制器读取真实分组并回读确认切换；Visual Lab 保留模拟选择器。
WowType 作为可选的独立 Fcitx5 插件接入，提供设置入口与只读诊断，不会自动安装、
重启输入法或改动用户主题。详见 [WowType 接入与验收](docs/architecture/wowtype.md)。
