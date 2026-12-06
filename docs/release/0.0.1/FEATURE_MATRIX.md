# 0.0.1 功能与证据矩阵

完整范围以最初 Release 基线为准；2026-11-21 更新会话、主题传播、文件门户和 Ribbon 的证据。证据等级 **I** = Implemented，**B** = Build Verified，**R** = Runtime Verified（注明环境），**T** = Integration Tested（注明链路），**RR** = Release Ready，**X** = Blocked。部分、缺失及待验证独立标记。已有测试或历史截图只覆盖所列场景，不能提升为 RR。本轮没有 RR 声明。源码路径相对仓库根目录；现有证据索引在 [验收表](ACCEPTANCE.md)。

## 会话与 Linux 兼容

| ID | 目标行为 | 当前状态及证据 | 源码 / 依赖 | 难度 / 主要兼容风险 | 验收方法 |
| --- | --- | --- | --- | --- | --- |
| S01 | 选登录项、启动原生桌面、注销 | T：Debian 13 QEMU 中两次通过 SDDM 密码登录、KWin Wayland 虚拟 DRM 首帧及 owoDE 注销返回 SDDM。实体设备和其他登录管理器待测 | `packaging/session/start-owode`、`owode-session-client`、`src/platform/common/SessionRuntimeBackend.cpp`；KWin、D-Bus、LayerShellQt | 高 / DRM、登录管理器、会话环境隔离 | 安装后的 `login-session-smoke.sh`；另用测试账户从显示管理器进出 |
| S02 | Shell 崩溃自动恢复，KWin 异常返回可用登录入口 | 原基线无 Shell 监督；本轮 T：两轮安装后 KWin 隔离实测恢复、注销与重试耗尽；KWin 崩溃不恢复旧图形客户端，需实机回到登录入口 | `owode-session-client`、`KWinWindowManagerBackend.cpp`；Bash、KWin Scripting、D-Bus | 高 / 残留快捷键、重试循环、已有应用丢失 | 注入隔离 Shell 异常，核对原窗口、新窗口状态、正常注销和次数上限；独立测 KWin 退出 |
| S03 | 应用发现和启动、URL/默认浏览器、文件关联 | T：真实启动器不再向应用继承强制 Qt Wayland 设置，D-Bus 激活与 Qt Wayland/XWayland 已通过安装态；关联/URL 仍部分 I | `src/applications/DesktopApplicationBackend.cpp`、`packaging/owode-run`；XDG Desktop Entry、KF6 Service/KIO | 中 / D-Bus activation、默认处理器、桌面 ID | 从 Launcher 启动真实 Qt、GTK 及其他目标应用；用文件关联和 URL 验证实际启动 |
| S04 | GTK、Qt、Electron、Chromium、XWayland、Flatpak 日常可用 | Qt Wayland/XWayland 与 GTK/KDE 示例有隔离测试；Electron、Chromium、Flatpak、Office 全体验待测 | `tests/session/installed-client.sh`、`docs/architecture/application-compatibility.md`；Qt、GTK、KIO、XWayland、portal | 高 / 工具包、沙盒、输入法和缩放差异 | 浏览器、终端、Office、媒体和文件管理器逐项执行窗口、输入、托盘、文件与通知用例 |
| S05 | 打开保存、筛选、多选、取消，沙盒文件选择可用 | 普通客户端 T：GTK 文件门户冷启动可用，打开/保存返回正确 URI，取消无 URI。Settings T：在 KWin 中实测选图、取消、重开与保存，备用选择器深色对比待改善。自有 Files 选择器、Flatpak 文档授权分别验收 | `qml/components/VisualSettingsContent.qml`、`apps/files/FileDialog.qml`、`packaging/session/owode-portals.conf`；Qt FileDialog、XDG Desktop Portal、GTK/KDE 后端 | 高 / 启动环境、portal 路由、沙盒文件授权 | 走前端 portal 发真实请求，选、取消、保存并校验 URI；再测 Chromium/Flatpak |
| S06 | 剪贴板、拖放、文件打开保存 | 部分 T：Qt Wayland/XWayland 双向 Unicode 文本和文件 URI 剪贴板通过；Wayland → XWayland 文件拖放通过，反方向在 Debian 13 KWin 6.3.6 失败，独立 KWin 对照复现。GTK、Flatpak、图片及新版 KWin 待验 | `tests/session/data-exchange.py`、`apps/files/FilesController.cpp`、Qt Wayland/XWayland、KIO | 高 / 沙盒、URI、X11/Wayland 剪贴板桥 | Qt↔GTK↔XWayland↔Flatpak 文本/图片/文件双向复制拖放，验证保存和权限错误 |
| S07 | 截图、选择屏幕/窗口、屏幕共享 | 部分 T。快捷设置和时序胶囊已验证收起面板并启动区域模式。Debian 13 虚拟 DRM 中 Print 打开 Spectacle，首次取像超时，矩形区域重试可框选和保存 PNG，选区浮标尺寸与导出尺寸不符。复制、混合缩放、真实 GPU 和 ScreenCast 待验 | `qml/Main.qml`、`src/ShellServices.cpp`、portal 配置。Spectacle、KDE Portal、PipeWire | 高 / KWin 后端能力、Portal 提示、媒体协商 | 验证选择和拒绝授权、区域截图、浏览器或会议应用选屏并传输实际画面 |
| S08 | 分屏、热插拔、确认/撤销缩放，旧应用跟随 DPI | T 隔离 KWin 实测 100% 与 150% 双屏、Wayland 跨屏、外部配置同步、缩放还原及 XWayland Xft DPI。实体显示器和 QQ/Codex/Chrome 应用表现待验 | `src/platform/common/ScreenModel.cpp`、`DisplayScaleController.cpp`；KScreen、XRDB、KWin | 高 / DPR、多屏混合、XWayland 共用比例、应用缓存 | 共屏/混合 DPI 100/125/150%，热插拔及超时回退；验收实际 QQ/Codex/Chrome |
| S09 | 锁定、解锁、休眠唤醒 | 锁屏主题和备用主题 R。Debian 13 隔离临时账号通过原生 KScreenLocker 测试界面和系统 PAM 的正确密码及错误密码检查。仍需实机锁定、解锁和休眠唤醒验证 | `packaging/lockscreen/org.owode.shell`、`tools/locker-theme-smoke.sh`、`tools/cloud-locker-unlock.py`。KScreenLocker、PAM、logind | 高 / 黑屏、解锁失败、休眠和 GPU 恢复 | 目标设备锁/解锁、失败口令、休眠/恢复、外屏变化及备用会话 |
| S10 | 独立 Polkit 与终端 sudo | Polkit 集成 X；终端 sudo 维持原机制，实机待测 | 无独立代理，见 [认证](AUTHENTICATION.md) | 高 / 重复代理、凭据、焦点 | 成熟代理、真实请求、允许/拒绝/取消、Shell/代理重启，终端正常认证 |

| S11 | 常用应用跟随系统深浅和保留应用个人设置 | Chrome 157 在 Wayland/XWayland 实时切换 T；QQ 登录窗随启动主题，两种后端实时行为不同；已登录 QQ、ChatGPT、Claude、LocalSend 未验收 | `AppearanceController.cpp`、`SettingsPortal.cpp`、GTK GSettings | 高 / 第三方主题实现和自身配置 | 既有配置/空白配置分别验证启动和双向实时切换，记录 Portal 值和窗口表现 |

## 窗口与工作区

| ID | 目标行为 | 当前状态及证据 | 源码 / 依赖 | 难度 / 主要兼容风险 | 验收方法 |
| --- | --- | --- | --- | --- | --- |
| W01 | KWin 管理桌面、浮动拖动、焦点与层级 | 原生 T，从隔离用例确认工作区和实窗聚焦；Wine 等真实客户仍需覆盖 | `KWinWindowManagerBackend.cpp`、`kwin-state.js`、`kwin-command.js`；KWin 6.3/6.6/6.7 接口 | 高 / 客户端装饰、窗口规则、版本差异 | 两种工具包与 Word/Wine 多窗口点击、拖动、升层，核对 KWin 状态 |
| W02 | T 传统平铺、隐形辅助窗排除、最大化和还原 | 单屏 T，实测 Qt Wayland 不等宽和不等高布局。混合 Wayland/XWayland 实测并排、XWayland 最大化、恢复位置与焦点、单独关闭。Wine/Word 和混合 DPI 多屏待验 | `kwin-state.js`、`tests/native/test_native_session.cpp`；KWin | 高 / 过宽窗口、工作区面积、应用 minSize | 循环新增/关闭/最大化/全屏/还原、临时对话框、混合 DPI |
| W03 | 旧滚动平铺配置 | 新版本读取旧 P 工作区时迁移为 T | `KWinWindowManagerBackend.cpp`；KWin | 低 / 旧配置格式 | 读取含 P 和 F 的配置，确认 P 迁移为 T，F 保持原布局 |
| W04 | Dock 运行态、最小化保留、恢复同窗口、关闭清理 | 原生 T，验证最小化保留、紧凑列表、右键恢复、悬停关闭、单窗口恢复。QQ 图片查看器的实际窗口归属待测 | `qml/components/Dock.qml`、`qml/components/DockWindowList.qml`、`src/models/ApplicationModel.cpp`、`src/ShellServices.cpp`；KWin、桌面 ID | 中 / 同进程多窗和 Wine 映射 | 验证多次最小化、切换工作区恢复、关闭后清除和真实 Files/计算器 |
| W05 | F/T 单一模式，必要特殊窗例外 | 单屏 T：`be0df04` 移除普通窗口的逐窗浮动覆盖。验证真实窗口切换、最大化保留、恢复浮动尺寸、全工作区窗口排除；认证、固定尺寸窗口和多屏待测。 | `KWinWindowManagerBackend.cpp`、`kwin-state.js`；KWin | 高 / 旧配置、最小尺寸与系统对话框 | 在多屏和不同缩放下验证临时、认证、固定尺寸窗口及工作区布局切换 |
| W06 | 切换、创建、改名、排序、Overview、Super+数字及可改键 | T 隔离 KWin 中验证真实 Qt 应用前台的切换、移窗及保存的自定义快捷键（美式布局）。Debian 13 虚拟 DRM 日志报告 Overview 加载缺少 QML 模块。其他键盘布局、排序和硬件手势待验 | `src/shortcuts/ShortcutRegistry.cpp`、`qml/components/WorkspaceIndicator.qml`、`WindowOverview.qml`、`packaging/kwin/owode-gestures`；KWin | 中/高 / 全局与窗口内冲突、多屏 | 锁定焦点在第三方应用时用热键、鼠标和三指；测试冲突后的恢复 |
| W07 | 五个完整工作区标记、收纳可访问、F/T 与 Agent 状态分开 | 部分 I；原生 indicator 有模式字样，Agent 标记缺失 | `WorkspaceIndicator.qml`、`StatusRibbonSection.qml` | 中 / 窄屏、中文名称、屏幕阅读器 | 1/5/6/20 个工作区、当前项在收纳区、Agent 可访问描述 |
| W08 | 改模式时迁到最近目标，平局右侧，缺目标可确认创建 | 单屏 T：`be0df04` 在真实 KWin 验证无目标时用键盘取消、确认创建、同距选右、焦点跟随、最小化状态及胶囊文字。动画和更多窗口类型待测。 | `WindowOverview.qml`、`SystemIsland.qml`、`KWinWindowManagerBackend.cpp`、`kwin-command.js`；KWin D-Bus | 高 / 目标消失、迁屏及全屏 | 实测目标竞争与取消、XWayland、全屏、多屏、完整及减少动效两种反馈 |
| W09 | 默认注销不恢复工作区；用户可选保存数量/顺序/名字/模式 | 部分 I；已经保存 `layouts.json`，现行为与默认要求不同，无应用会话恢复 | `KWinWindowManagerBackend.cpp`、`ShellSettings.cpp`、KWin 虚拟桌面 | 高 / 多用户、多输出重建、持久化边界 | 注销再登两组设置、预览退出、KWin 重建；配置恢复和应用恢复分开检查 |

## Ribbon、时序与视觉系统

| ID | 目标行为 | 当前状态及证据 | 源码 / 依赖 | 难度 / 主要兼容风险 | 验收方法 |
| --- | --- | --- | --- | --- | --- |
| V01 | 顶栏按原稿八组、单行、时序居中、明确收纳 | 原生 T：`6b58fef` 恢复八组语义顺序；单行、中央时序与收纳已实拍。仍需多分辨率、DPI 和自定义/辅助技术完整验收，见 [逐项对照](../../design/top-ribbon-layout.md) | `StatusRibbon.qml`、`StatusRibbonSection.qml`、`src/status/modules.json` | 中 / 已存布局迁移、窄屏、高 DPI | 真实截图和原稿并排，核对八组、左右语义排列、边界、间距、折叠与键盘 |
| V02 | 组内 Connected Shapes、保留组间分隔 | 同组连接边几何与按下状态 T，已拍摄浅色和深色的工作区及快捷控制组。完整三档 DPI、缩减动效和键盘焦点组合仍待验收 | `RibbonGroup.qml`、`design/Owo/Controls`、`Owo/Visuals/Tokens.qml`；Dux / Qt | 中 / 压下改变外形、焦点目标截断 | 明暗/三档 DPI/缩减动效对比，验证状态色和边缘几何自然连续 |
| V03 | 设置、快捷设置、Launcher、Dock、文件选择视觉适配 | 前几项共享适配层部分 T，文件选择和部分次级控件仍有 Qt 默认风格 | `design/Owo/Controls`、`design/Owo/Vendor/Dux`、`qml/components/`；Qt Quick Controls | 中 / 字号、禁用态、翻译、布局宽度 | 验证键鼠、AT-SPI、可读性和持久化；真实选择器保留后端行为 |
| V04 | 明暗、HCT 动态配色、图标、统一色/形/字体/动效 | Owo Tokens、HCT 和自定义壁纸 I/T，第三方主题仅尽力跟随；Oasis Glass 许可待核，公开发行 X | `src/theme/`、`AppearanceController.cpp`、`assets/icons/oasis-glass`、`third_party/`；Material Color Utilities | 中/高 / 主题应用范围和分发权 | 逐一验证 Qt/GTK/Electron、壁纸来源、色差、图标继承；审核授权和清单 |
| V05 | 低开销适度磨砂、关闭后完整 | T 隔离双屏验证 Ribbon 同缩放共享、混合缩放更新、重排、输出重新启用与静置 10 秒。KWin 跨窗口模糊和实机 GPU 开销待验。Prism 及 M3Shapes 状态见设计记录 | `WallpaperGlassCache.qml`、`RibbonWallpaperCache.cpp`、`NativeBlurRegion.cpp`；KWindowEffects / Qt Shader | 高 / RHI、驱动、空闲 GPU、窗口遮挡 | 分别截图对照缓存壁纸与跨窗口棋盘格；测缓存刷新、静止 GPU/帧时间及透明关闭 |
| V06 | 雪山、时间/天气、锁屏呼应与可选 Widget | 时序景观和锁屏造型 I/R，Native Desktop Widget 承载和真实天气/天文覆盖部分 | `TemporalCapsule.qml`、`WallpaperLayers.qml`、`WidgetHost.qml`、`src/weather/` | 中 / Native 与 Preview 宿主、无网络和 DPI | 确认正确表面身份、日夜天气、各分辨率、自定义壁纸、Widget 默认关闭；锁屏独立验收 |
| T01 | 默认景观、临时通知恢复与统一事件调度 | `SystemIsland` 支持临时通知，完整独占/并存/中断/重启模型缺失 | `qml/components/SystemIsland.qml`、`TemporalCapsule.qml`、`NotificationModel.cpp` | 高 / 竞争焦点、事件丢失、动画重入 | 并发通知/隐私/媒体与认证，检查顺序、静态状态、取消和重启 |
| T02 | 展开月历、日程、待办及任务状态 | 时序月历和本地待办已实现。历史隔离 KWin 测试通过待办创建、完成、重启恢复。外部日程和 Agent 状态接口仍待完成 | `qml/components/TemporalSettings.qml`、`src/settings/TodoStore.cpp` | 中/高 / 时区、空数据、权限 | 实际日历/待办建立、变化、无账户和时区切换 |
| T03 | 媒体封面、前后曲、播放暂停，封面渐变和横拖 Seek | 时序面板使用 MPRIS 播放、暂停、前后曲和封面渐变。历史隔离 KWin 搭配真实 mpv 验证横向拖动跳转，不可跳转及换歌竞态有测试。当前候选版未单独复跑真实播放器 | `src/live/MprisSource.cpp`、`qml/components/TemporalSettings.qml`。MPRIS | 中 / 多播放器、封面来源、不可 Seek | 两个实际播放器分别测试、有/无封面、拖动真实改变播放位置、禁用回退 |
| T04 | 摄像头/麦克风使用提示和真实应用归属 | 麦克风设备/音量与静音 I；无可靠摄像头/麦克风使用归属实现 | `PulseAudioSource.cpp`；后续依赖 PipeWire/Portal 证据 | 高 / 静音不等于未占用、应用不可识别 | 真实录音/会议开始结束、匿名来源、并发、瞬时断开、非颜色指示 |
| T05 | 独立图形认证状态、截图入口 | 时序面板截图入口 T，已验证键盘启动区域模式。独立认证状态机缺失 X | `qml/components/TemporalSettings.qml`、`SystemIsland.qml`。Spectacle、Polkit | 高 / 认证独占、截图权限 | 安全评审后按 [认证](AUTHENTICATION.md) 及 S07 执行 |
| T06 | 真实 Agent 工作区、灯、详情和提醒 | 缺失；规格与权限边界见 [Agent 接入](AGENT_INTEGRATION.md) | 暂无适配器；以后按每个产品的真实接口接入 | 高 / 接口可用性、误报、隐私、状态过期 | 用支持的真实 Agent 跑一项可观察任务，查看启动、进度、结束与撤销 |

## 通知、输入和其他系统服务

| ID | 目标行为 | 当前状态及证据 | 源码 / 依赖 | 难度 / 主要兼容风险 | 验收方法 |
| --- | --- | --- | --- | --- | --- |
| N01 | 独立通知入口、悬停未读、分组、动作、读/清除/隐私 | Freedesktop 服务、动作、未读、清除 I/T。原稿第二组只展示通知和任务，真实 KWin 面板已验证 D-Bus 进度。悬停、完整分组及隐私策略仍待验收 | `src/notifications/NotificationServer.cpp`、`src/models/NotificationModel.cpp`、`NotificationCenter.qml` | 中 / 通知权限、锁屏泄露、应用图标 | 真实双应用通知、动作、读/清除分别确认、锁屏隐私、多语言 |
| N02 | 实际长任务进度 | 部分 T。Files 的长复制和移动使用 KIO 进度。嵌套 KWin 已验证复制、跨文件系统移动、原位更新、取消、进程异常退出清理及 Shell 重启后仍在运行的任务恢复。包管理器等其他任务来源待接入 | `apps/files/TransferNotification.cpp`、`src/notifications/NotificationServer.cpp`、`src/models/NotificationModel.cpp`、`qml/components/NotificationCenter.qml`；KIO、Freedesktop Notifications | 中 / 进度来源、客户端退出、服务重启 | 用真实长任务确认进度、完成、取消和异常路径；未知进度只显示进行中 |
| N03 | 三秒边缘长按加拖动，按键替代 | 无该组合手势，现有三指 KWin Overview 为独立功能 | `packaging/kwin/owode-gestures`、`ShortcutRegistry.cpp`；KWin 可维护接口 | 高 / 全屏误触、窗口边缘缩放、多 DPI | 左右组合、短按/反向不触发、可禁用、全屏不抢占，键盘可达 |
| N04 | Fcitx5／WowType／其他输入引擎、当前状态与切换 | T 隔离 KWin 中点击菜单切换 Fcitx5、切换期间菜单跟随胶囊、关闭后恢复焦点，并在 Qt Wayland 应用提交拼音。此前漏字由用户确认属于个人配置。GTK/Electron/Chrome/XWayland/Flatpak 与混合缩放矩阵待补 | `src/input/Fcitx5Backend.cpp`、`packaging/session/owode-input-method`、`InputPopup.qml`；Fcitx5/Wayland 文本输入 | 高 / 兼容协议、候选框、焦点与多屏 | 多工具包连续输入同一语料并快切窗口/显示器，验候选位置、Rime 可选和中英切换 |
| N05 | 真实 Wi-Fi、蓝牙和托盘 | NetworkManager、BlueZ 和 SNI 有隔离服务测试及历史 KWin 操作证据。当前候选版 Wi-Fi 用例独立运行 5 次通过，但两轮完整 CTest 在密码判定处失败。诊断还发现连接完成状态有时未被测试收到。真实 WPA2/WPA3 接入点、蓝牙配对和企业网络待验 | `qml/components/QuickRadioTile.qml`、`qml/components/QuickWifiNetworks.qml`、`src/live/NetworkManagerSource.cpp`、`BluetoothSource.cpp`、`src/status/StatusNotifierHost.cpp`；KF6、NetworkManager、BlueZ | 高 / Polkit、掉线/重连、无硬件 | 实机连接/断开、失败密码、托盘左右键、子菜单、应用退出 |
| N06 | 音量、亮度、麦克风、电源与电池 | 音频 T。隔离 PipeWire 实测音量和增益、静音保留增益、切换默认设备、播放、无麦克风状态和 Pulse 服务重启恢复。亮度、UPower 和电源模式部分 I/T，物理设备覆盖待测 | `PulseAudioSource.cpp`、`QuickSettings.qml`、`BrightnessSource.cpp`、`UPowerBatterySource.cpp`、`PowerProfilesSource.cpp`。PipeWire、UPower、KWin 和电源服务 | 高 / 设备权限、权限失败和不存在 | 用实际设备验证播放、静音和切换，测试亮度、电源和无电池场景 |
| N07 | CPU、内存、GPU、温度、网络遥测及用户配置 | CPU/温度/内存、电池与 `RibbonEditor` 已有；GPU 指标覆盖及无硬件时 UI 策略待完成 | `HostTelemetrySource.cpp`、`modules.json`、`RibbonEditor.qml` | 中 / 高频轮询、缺传感器、布局与草图冲突 | 真实数据、设备缺席、空闲轮询；自定义只作用于草图允许的组内位置 |

## 发布、安装、质量

| ID | 目标行为 | 当前状态及证据 | 源码 / 依赖 | 难度 / 主要兼容风险 | 验收方法 |
| --- | --- | --- | --- | --- | --- |
| R01 | 一行安装、依赖、会话、升级、恢复、卸载 | Debian 13 amd64 隔离 T。当前 `dd79de7` 完成干净安装、回退、混装拒绝、升级、删除和重装。共享 KWin、LayerShellQt、Fcitx5 及门户保持安装。旧 `bb79d29` 已在虚拟 DRM 测 SDDM。当前版本的实机登录、签名分发和其他发行版待验 | `tools/package-deb*.sh`、`tools/check-deb-runtime.sh`、`tools/package-fedora-bundle.sh`。APT/RPM | 高 / 版本分发、PAM/portal/依赖、其他桌面保留 | 独立系统安装、升级、回退及删除，物理设备重启后分别进入 owoDE 和原会话 |
| R02 | 独立 Freedesktop 图标主题、许可与回退 | Papirus 和原应用图标回退 I。当前源码归档排除 Oasis Glass 原文件。公开 Git 历史范围与 Hello, owo 插画权利仍待核对 | `assets/icons/oasis-glass`、`docs/legal/third-party.md`、`packaging/` | 高 / 再分发、衍生许可、品牌、SVG Qt 兼容 | 授权清单逐项查验，审核 source archive 与 DEB/RPM 任意携带方式 |
| R03 | 视觉回归、无障碍、Reduced Motion | 现有 `visual-matrix.py`、控件测试、AT-SPI 子集 T；全页面明暗/100/125/150%/中英矩阵缺失 | `tools/visual-matrix.py`、`tests/accessibility/`、`design/Owo/Controls` | 中 / 可访问状态缺失、低对比和缩放裁切 | 完整组合，验证 Tab/Name/Role/State、焦点、颜色及静态动效回退 |
| R04 | 性能报告、真实设备稳定性、RC 和发布说明 | 缓存与隔离帧采样部分 T，硬件 GPU/日用/完整 RC X | `docs/development/performance.md`、`tools/ribbon-multi-output-audit.sh`、`tests/native/` | 高 / 驱动、热功耗、长时泄漏、失败路径 | 按 [验收表](ACCEPTANCE.md) 留确切环境、数据、证据和严重缺陷，审核通过后由用户决定发布 |
