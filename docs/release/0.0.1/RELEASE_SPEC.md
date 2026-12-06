# owoDE 0.0.1 · 云霜

首版要让用户通过发行版包安装 owoDE，在登录界面选择会话，稳定地打开应用、处理文件、输入中文、管理窗口和使用系统服务。正式发版以 [验收门槛](ACCEPTANCE.md) 为准。技术包版本 `0.1.0` 来自现有项目元数据，与首版产品里程碑 `0.0.1` 分开追踪。

## 工程基线

2026-11-20 核对 CNB，`main` 为 `432dcb40`，`feat/desktop-feedback` 为 `f60b2575`。本地 `work/owode-dpi` 分支 `feat/desktop-feedback` 干净，`28897ef70b9e` 含 CNB 开发分支全部历史，并领先 24 个提交。保留这个 Git 提交作为可恢复基线。CNB 的新开发工作区默认检出 `main`，在另一个目录载入 `28897ef` 后开始构建。GitHub 公共镜像用于对外协作，未用于覆盖开发源码。

首轮集成平台选 Debian 13 amd64。2026-11-15 的材料基线通过 Debian 13、Qt 6.8.2、KWin 6.3.6 的隔离会话测试，使用 QPainter 合成与 Qt Quick 软件 OpenGL。该记录只支持对应场景的结论。当前宿主是 Lingmo OS 5，Qt 6.8.2、KWin 6.3.6、KF6 6.13.0、LayerShellQt 6.3.4。其他发行版继续保留历史测试记录，各自的正式支持需独立过门槛。

CNB 本轮构建使用 CMake 3.31.6、Ninja 1.12.1、GCC 14.2，Qt 6.8.2、KF6 6.13.0、LayerShellQt 6.3.4、KWin 6.3.6 和 XWayland 24.1.6。原生表面、系统应用和原生测试开关开启，独立控件 Gallery 关闭。已确认的集成版本：Dux `7904baf`、Material Color Utilities `194144d`，均由仓库引入。M3Shapes `8a6fe89` 是隔离研究；Prism `393bdf4` 的有限着色器移植属实验，不是正式 Shell 的模糊实现。来源和许可见 [第三方记录](../../legal/third-party.md)。

## 职责与边界

- [总体架构](../../../ARCHITECTURE.md) 与 [会话运行](../../architecture/session-runtime.md)：KWin 负责合成、虚拟桌面和窗口协议；LayerShellQt 负责原生表面；独立会话入口管理生命周期。现有 C++20 控制器通过公开接口和 D-Bus 驱动 Qt 6/QML。保留现有 KWin、KF6 和系统服务，Flutter、Quickshell 和 Qt 私有 API 不进入正式路径。
- [视觉系统](../../../DESIGN.md)、[Ribbon 布局](../../design/top-ribbon-layout.md) 与 [材质现状](../../native-materials-20261115.md)：保留蝴蝶标志、雪山、时序胶囊、浮动顶栏和 Dock；由 `Owo.Controls` 统一交互。Dux、HCT 已落地，M3Shapes 和 Prism 的实验状态见功能矩阵。普通内容优先不透明，玻璃缓存与 KWin 真模糊分别验证。
- [窗口与工作区](../../architecture/workspace-layouts.md)：每个工作区使用 F/T 之一，临时对话框、认证及显式最大化按协议和用户操作处理。普通窗口请求改变布局时迁至同模式最近工作区，同距优先右，找不到时提供确认创建；成功后用文字及可减少动效的时序胶囊反馈。工作区配置可选持久化，默认注销重置，应用会话恢复独立验收。
- [时序胶囊](../../design/temporal-capsule.md)：统一事件所有权。图形认证独占，其他真实通知、任务、媒体和隐私状态可并存。日历、待办和 Agent/媒体扩展使用真实可选接口，所有进度必须有来源。
- [认证](AUTHENTICATION.md) 和 [Agent 接入](AGENT_INTEGRATION.md)：采用独立 Polkit Agent；终端 sudo 与 Shell 分开。Agent 集成只展示明确接入的状态并遵循现有权限。
- [兼容性实践](../../architecture/application-compatibility.md)、[登录安装](INSTALLATION.md)、[许可证清单](../../legal/third-party.md)：安装和兼容先过 Debian 13 真机；每项第三方资产须能追踪来源和许可。

## 推进阶段

0. 基线与可追踪清单。1. 登录、恢复、窗口、文件选择、输入、通知和门户。2. 在现有视觉系统内统一正式控件和草图结构。3. 完成单模式工作区和迁移。4. 时序事件、日历、媒体、Agent 与隐私。5. 认证、截图、边缘手势。6. 安装、兼容、卸载与恢复。7. 候选版的真实设备、性能、无障碍和许可验收。

关键路径是「可靠登录/恢复 → 原生窗口和输入/文件门户 → 安装、兼容及实机使用」。第一轮实现 Shell 崩溃恢复。同时检查 Polkit 独立代理与文件选择门户，二者会影响后续所有需要授权或打开文件的功能。Ribbon 已取得原稿，结构验收单独推进，不阻塞这些基础修复。
