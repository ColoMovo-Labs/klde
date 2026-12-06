# 验收与发布清单

各项以 [功能矩阵](FEATURE_MATRIX.md) 的编号为准。记录提交或工作树差异、发行版、Qt/KF6/KWin、设备/驱动、输出分辨率、缩放、步骤、结果与日志。隔离会话覆盖真实协议和客户端交互。实机测试单独填写。

## 现有证据

- [2026-12-05 候选版总验收](WORK_REPORT.md) 固定 `dd79de7`。配套包生命周期、安装态会话恢复、隔离账号锁屏认证、原生通知、双屏缩放、套件启动及景深模型推理已复验。跨协议反向文件拖放、无线回归稳定性、原生协议全套检查、实机及公开分发门槛仍开放。

- [`28897ef` 的相应工作树](../../native-materials-20261115.md) 已通过 KWin 6.3.6 隔离原生九项、24 次弹窗几何检查、DPI 回退和缓存检查。运行在 Qt Quick 软件 OpenGL 与 KWin QPainter，未测跨应用模糊和真实 GPU 开销。
- [桌面兼容记录](../../architecture/application-compatibility.md)、[锁屏记录](../../architecture/lock-screen.md)、[输入法记录](../../architecture/input-methods.md) 与 [性能记录](../../development/performance.md) 中的结果按对应版本引用，不能替代新版本回归。
- `tests/session/installed-client.sh` 与 `tools/login-session-smoke.sh` 验证安装包的会话客户端、Wayland/XWayland、D-Bus 激活、实际 Qt/GTK 客户端、Fcitx、Shell 恢复和注销。DRM 登录与唤醒另测。
- `tools/native-session-smoke.sh`、`tools/multi-output-smoke.sh`、`tools/desktop-feedback-drm-smoke.sh`、`tools/fcitx-native-smoke.sh` 与 `tools/locker-theme-smoke.sh` 提供隔离测试入口。对照草图的具体步骤见 [Ribbon 布局](../../design/top-ribbon-layout.md)。

S07 在支持截图的 KWin Wayland 会话验收。从快捷设置和时序胶囊分别启动「截取区域」，确认打开框选之前面板已经关闭。框选已知内容，分别复制并粘贴到应用、另存为 PNG 后核对图像范围与尺寸。按 Esc 取消后核对剪贴板和输出目录。双屏混合缩放时重复框选，覆盖跨屏边界。屏幕共享通过 Portal 单独验收。

2026-11-28 从 Debian 13 的 SDDM 登录实际安装的 `bb79d29`，实测 Wayland 虚拟 DRM 绘制、音频设备枚举、注销返回 greeter，以及 Spectacle 矩形区域导出。登录和截屏结果见[工作报告](WORK_REPORT.md)。回归时保留登录前、桌面就绪后和注销后的截图。以 PAM 日志、logind seat0 状态和首帧缓冲作为登录证据。截屏应核对首次取像及选区尺寸与 PNG 是否一致。

本轮功能提交 `a6bd40e` 对应的代码差异在 CNB 通过 CMake/Ninja 构建与 31/31 CTest。原生会话 9/9，CLI 表面和 Wayland 协议检查通过。修正测试用 Debian 修订号后，常规 CPack 生成了 Shell DEB，用匹配的会话 DEB 安装并再次通过恢复和注销。安装后的 Wayland、XWayland 客户端经 Shell 故障仍保留原 PID，新的 Shell 重新取得窗口状态。正常注销和超过两次重试两个用例均清理了私有 KWin socket。这覆盖受控嵌套会话中的 Shell 故障恢复；KWin 自身崩溃后的显示管理器恢复、未持久化通知和真正硬件登录仍需另验。截图快捷键的回归只覆盖调用：同轮日志显示实际 Spectacle 退出，故截图/Screencast 的实际应用门槛仍开放。证据保存在工作区 `outputs/release-0.0.1-20261120`。

2026-11-21 的兼容验证见 [工作报告](WORK_REPORT.md)：普通客户端文件门户的打开、保存、取消，三次 Debian 冷启动与启动器环境隔离已通过。沙盒文件授权和实机显示管理器登录仍开放。

S06 跨显示协议验收使用已安装的 Debian 原生会话包及云端构建的测试客户端。CNB 内运行 `CIRCLECI=true OWODE_DEB_NATIVE_SESSION=1 OWODE_TEST_DATA_EXCHANGE=1 bash tools/login-session-smoke.sh build/cnb-deb artifacts/data-exchange`。检查输出的 `data-exchange.json` 和 Wayland 协议日志，确认每个方向的文本、文件 URI 剪贴板与文件拖放。Debian 13 的 KWin 6.3.6 上仍需解决 XWayland → Wayland 拖放，逐项结果见 [工作报告](WORK_REPORT.md)。

W02 的混合协议平铺在 CNB 运行 `OWODE_NATIVE_XWAYLAND=1 bash tools/native-session-smoke.sh build/cnb-deb artifacts/xwayland-tiling`。查看 `native-tests.xml` 的 `xwayland-and-wayland` 用例。确认两种 Qt 客户端的协议、平铺尺寸、最大化、还原、浮动几何、焦点与关闭。测试从 KWin 取得内层 X11 环境，截图使用外层隔离视口。Wine/Word 和物理多屏单独验收。

S08 的双屏缩放在 CNB 运行 `OWODE_NATIVE_SCALE_AUDIT=1 bash tools/native-session-smoke.sh build/cnb-deb artifacts/debian-mixed-scale`。查看 `mixed-scale.json` 和 `mixed-scale-tests.xml`，核对输出比例、原生窗口跨屏后的像素比及真实 XWayland 的 Xft DPI。生产发行验收仍需实体双屏和目标应用。

## RC 门槛

- [ ] S01–S11：干净系统可登录和恢复，真实文件门户、独立 Polkit、中文输入、应用启动和文件操作通过；屏幕共享、截图、缩放、休眠唤醒和外屏通过。任何导致无法使用基本桌面的故障需要解决。
- [ ] W01–W09：F/T 单模式、真实窗/对话框/全屏、Dock 与跨工作区迁移、重建及保存行为均有集成证据。
- [ ] V01–V06、T01–T06：草图与运行截图逐项核对通过，实际服务驱动时序事件。完成关键页面的 Light/Dark × 100/125/150% × 中英对照与 Reduced Motion；检查裁切、溢出、对比、焦点与 AT-SPI。
- [ ] N01–N07：通知、长任务、两侧手势和快速中文输入有实测。真实 NetworkManager、BlueZ、音频/麦克风、亮度、电源及无电池场景通过。
- [ ] R01–R02：公开发布前逐项核查素材许可；Oasis Glass 需明确再分发授权或从公开制品隔离。重新检查源码归档及运行时包。正常安装、升级、卸载及失败恢复不妨碍其他会话。
- [ ] R03–R04：目标硬件测空闲 CPU、RSS、GPU 资源和忙时帧时间、登录时长、壁纸与玻璃增量、长时内存变化。至少一周日常使用，记录崩溃、焦点、中文、服务、登录、图形、文件和兼容退化。记录负面结果与已知限制，签核后再由用户批准正式发布。

首个关键路径仍是会话恢复、文件选择门户、图形认证和应用兼容。正式发行存在任意关键阻断时只标记对应测试的实际等级。不会因为已有漂亮截图、一次构建或隔离沙盒通过而提升到正式支持。
