# DPI、窗口反馈与应用主题

本轮基于 `feat/desktop-feedback`；锁屏认证和 PAM 路径沿用已验证的实现。

显示设置通过 KScreen 读取真实输出并单独调整整体缩放，范围 75–300%，步长 25%。
写入前重新读取输出 ID，写入后确认实际值；15 秒内未保留会恢复原值。如果其他显示
设置工具已更改缩放，不覆盖它的新选择。启动和预览模式不写显示配置。

Dock 点击会选择同组中已聚焦的窗口，否则选择顶层可见窗口或恢复最小化窗口，并
显式请求 KWin 提升层级。最小化窗口保留运行指示，不显示为当前活动窗口；关闭窗口
的状态由 compositor 事件更新。不会用重复启动应用来代替激活窗口。

外观中的自动主题使用本地时间，默认 07:00 切换浅色、19:00 切换深色，时间可改。
原生受管会话会发布 KDE 调色板、GTK 深浅偏好与动画偏好，并为后续 Qt 应用设置
KDE platform theme。独立的无界面 `owode-settings-portal` 实现标准只读 Settings
后端，发布深浅、对比度与减少动态偏好，并在配置更新时发送变化信号。它不依赖
显示连接，避免 KWin 启动时提前读取偏好造成 GTK 后端启动失败。
遵循系统偏好的 Qt/KDE、GTK/Libadwaita 应用可以同步切换。
自行锁定主题的应用仍需在应用内选择“跟随系统”。预览不会改用户的应用偏好。
“轻缓”同时关闭弹性位移、悬停缩放和系统动画偏好。

锁屏的日期在时间上方，默认时钟使用 OFL 1.1 的 Google Sans Flex 圆润粗体（字重 800、圆角轴 100）。
日期仍在时钟上方，按实际字形边界留出间距。外观设置保留修长粗体、修长细体、几何粗体、圆润和等宽预设。自定义 TTF/OTF
先由 Qt 验证，再保存不超过 20 MiB 的私有副本；删除原文件不影响显示。预览与
系统 Greeter 共用 `LockLandscape`，同一字体选择写入外观快照。失效的自定义字体
退回内置字体，远程字体 URL 不会被载入。没有修改 Greeter 的认证或 PAM 路径。

窗口圆角与聚焦描边由独立的 `owode-window-effects` 包提供，使用
[KDE Rounded Corners](https://github.com/matinlotfali/KDE-Rounded-Corners)
的 GPLv3 源码，固定提交 `66d7ce91a4f26062bba91bc7274ba85b6211391f`。
`tools/build-window-effects.sh` 在云端按实际 KWin SDK 构建，Debian 包精确依赖同版
KWin，并附带对应源码、许可证和补丁。补丁移除上游加载/卸载时修改 Breeze 配置的
两个调用。普通应用、对话框以及最大化/平铺/全屏应用使用同一圆角设置；桌面背景、
面板和弹出菜单不属于普通应用窗口。描边使用当前强调色，仅活动窗口显示。
没有兼容效果或 OpenGL 后端时，界面明确显示不可用。

## 验证

常规 CTest 包含显示读回、15 秒超时恢复、外部修改保护、主题时间边界、应用偏好发布、
最小化状态、通知字号、Ribbon 边缘位置与轻缓动效回归。嵌套 KWin 验证实际 Dock
层级和窗口生命周期。Xvfb 的 QPainter 不支持着色器效果，不能用于圆角验收。

`owode-desktop-feedback-test` 是独立的严格原生测试，不会因缺少渲染能力而跳过：
检查 KScreen 实际缩放、Qt 屏幕逻辑几何变化及恢复；检查 Qt 调色板和真实 Libadwaita
深浅偏好；加载实际窗口效果并通过私有 compositor 的 ScreenShot2 获取画面。

DRM 验证只在一次性的云端 Debian 13 QEMU/KVM 客体运行。使用官方 cloud 镜像与其
SHA512SUMS 校验，4 GiB 内存、virtio-vga，临时 SSH 仅绑定云端回环地址。客体使用
测试账号的 tty1 PAM/logind 会话，安装匹配的云端构建包和运行依赖。准备客体时写入
`/etc/owode-feedback-vm` 为 `cloud-only-disposable-feedback`，主机名设为
`owode-feedback-vm`。在该客体 tty1 调用：

```sh
OWODE_FEEDBACK_VM_CLOUD=1 OWODE_NATIVE_BINARY_REVISION=<完整源码提交> \
  bash tools/desktop-feedback-drm-smoke.sh <测试二进制目录> <证据目录>
```

脚本使用临时配置、独立 D-Bus、独立 Wayland socket 和受限截屏授权；不在维护者
桌面运行，也不加载宿主内核模块。证据保留 KWin 渲染器、logind、缩放读回、应用主题、
JUnit 和实际窗口截图。虚拟显卡结果不代表物理 GPU 的兼容性与性能。

WowType 0.3.10 的测试先通过真实 `nihao` → `你好` 确认异步词典就绪，再用 20、5、1、0
毫秒输入间隔各跑 12 次连续拼音，按回车提交原文并逐字比较，保存
`wowtype-rapid-input.json`。所有输入经过私有 X11 嵌套 KWin、Fcitx 和 Qt Wayland
text-input，不直接设置测试框文本。该测试不覆盖所有应用或物理键盘时序；未复现时
不能声称漏字已修复，也不收集用户输入历史或个人词典。

用户确认问题出现在 Codex 后，另加 Chromium 原生 text-input-v3 测试：

```sh
OWODE_CLOUD_FCITX_TEST=1 OWODE_INPUT_METHOD=wowtype OWODE_INPUT_CLIENT=chromium \
  bash tools/fcitx-native-smoke.sh build/feedback artifacts/chromium-wowtype
```

云端另需 `chromium` 和 `python3-websocket`。它使用空白临时浏览器资料、合成测试
页面和回环调试端口；等待 compositionend 后逐字比较 48 轮输入，保留实际 v3 协议
和组合输入事件。这是公开 Chromium 的兼容性检查，不等同于实际 Codex 客户端验收。

## 2026-11-14 后续修复

用户安装 c710029 后反馈 Dock 丢失最小化图标。只读实机检查发现，旧桌面留下的
活动 KWin 规则指定了 `wmclass=kcmshell5`，却缺少 `wmclassmatch`，同时强制
`skiptaskbar=true` 和 `noborder=true`。它实际匹配了 Files、计算器和其他普通窗口。
已备份原配置，仅补上该规则的精确类匹配；其他规则保持原样。产品的任务列表改用
KWin `windowList()` 枚举，堆叠顺序只负责排序；最小化不是删除窗口。原生测试改为
未固定的应用，覆盖最小化、真实 Dock 点击恢复与关闭后移除。

Files 0.1.2 和计算器 0.2.2 共用新的无边框标题栏。浮动时提供最小化、最大化/还原、
关闭与边缘缩放；读取 owoDE 发布的当前进程布局，普通/滚动平铺时隐藏标题栏。
计算器修正启动时强制浅色的问题，跟随共享外观，并通过滚动区域保留小窗口下的按键。
Files 按 FydeOS 文件应用的导航组织重排：固定左栏、可点击路径、搜索、文件列表和选择后操作。

工作区在 owoDE 设置中创建、改名、移除和手动选择布局。新工作区默认浮动，已有
选择按 KWin 桌面 UUID 私有保存。普通平铺按工作区域及窗口最小尺寸排布，滚动平铺
按当前聚焦窗口移动横向窗口带，切回浮动恢复原几何。滚动平铺目前只在单屏开放；
多屏需要额外的 compositor 裁剪以避免窗口进入邻屏，不能将单屏算法直接套用。

应用只读订阅 `owode/window-state.json`，版本 1，包含 PID、应用 ID 和布局标记，
不包含标题、输入内容或凭据；相同状态不反复写盘，后端失效/退出时清除。

输入回归扩展到按键重叠（下一键按下先于前一键松开）、空格连续选词、
保留旧桌面环境的 Fcitx 进程、XWayland 及原生 text-input-v3。选词使用该临时词库
慢速输入产生的候选作基准，避免把同音词差异误判成漏字。另在真实 owoDE 壳层中
边发通知边输入，检查通知展开是否抢焦点。测试资料、输入和词库均为隔离合成数据。
