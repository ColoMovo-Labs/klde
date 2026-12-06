# 2026-12-05 · owoDE 0.0.1 云霜候选版总验收

**继续保留为候选版。** 当前版本仍有跨协议文件拖放失败、无线连接回归不稳定和待完成的实机及发行门槛。

验收固定 Shell 提交 `dd79de79322869b153195ced6c542e96628d3bd2`。CNB `main` 为 `ec95cae8a51aa1cb77886a2770d87ac8fb5bb821`。测试在 CNB 的 Debian 13 amd64 隔离系统进行，Qt 6.8.2、KF6 6.13、KWin 6.3.6、XWayland 24.1.6、Fcitx5 5.1.12。构建与包操作均在云端。原生交互使用真实 KWin Wayland，外层 Xvfb，KWin 使用软件合成。原始证据位于工作区 `outputs/owode-release-audit-dd79de7`，同提交的 Alt+Tab 证据位于 `outputs/owode-window-switcher-dd79de7`。

| 范围 | 状态及证据 |
| --- | --- |
| 安装、升级和恢复 | 两个同版本 DEB 通过 SHA-256、干净 APT 安装、回退至 `bbcae15`、混装拒绝、升级、卸载和重装。卸载保留 KWin、LayerShellQt、Fcitx5 及系统门户。已安装会话成功启动 Qt Wayland、Qt XWayland、GNOME Calculator 和 KCalc。原 Shell 被结束后重启，KWin 和两个应用进程保留。注销后私有会话正常退出。文件门户报告 FileChooser v4。证据在 `lifecycle/` 和 `installed-session/`。 |
| 窗口、Ribbon 和缩放 | 原生测试中验证 Launcher 方向键、Ribbon 编辑退出、原生弹窗圆角、Dock 溢出、工作区和混合协议平铺的最大化及恢复。窗口迁移在键盘取消后把指针移出再移入，重新进入并确认迁移通过。同提交的 Alt+Tab 已验证深浅主题、方向键和取消，三指处理函数已验证软件合成回退。双输出、Ribbon 排列和缓存检查通过，原生客户端跨屏 DPR 变为 1.5，XWayland Xft DPI 按 96、144、120、144、96 变化。 |
| 输入、锁屏和通知 | Qt Wayland 使用 KWin 启动的 Fcitx5 提交「你好」，切换后状态同步。锁屏主题及损坏主题的备用外观提交真实 Wayland 缓冲。使用单独的非 root 临时账号及系统 PAM，锁屏界面拒绝错误密码并接受正确密码。Freedesktop D-Bus 通知进入原生 Ribbon 后可关闭，保留顶部工作区占位。证据在 `fcitx/`、`locker-unlock/` 和 `final-retest/notification/`。 |
| 应用和景深 | 已安装的 owo Files、计算器、编辑器、图像查看器、终端和可选 MetroList 设置窗口在 KWin 中实际启动。可选应用源码与各自已打包版本一致。验证了 Shell 内嵌工作程序从空缓存下载并校验 Silueta、U²-Net 小模型，使用 ONNX Runtime 生成 420×280 带透明前景的 PNG。模型测试图是可复现的几何图案。证据在 `optional/` 和 `real-matting/`。 |
| 构建和回归 | CMake/Ninja 完整构建通过。CTest 两轮均为 34/35，Wi-Fi 隔离用例失败。独立复跑该用例 5 次通过，修正测试接入点初始化后的诊断复跑又在结束连接状态处超时。原生 QtTest 初次为 14 通过、1 失败、1 跳过。仅调整测试指针的实际移动后为 15 通过、0 失败、1 跳过。独立实际 Shell CLI 通过四个 LayerShell 表面检查。整套协议检查仍在交互日志的某个 Dock 生命周期缺少 configure acknowledgement 处失败。 |

## 发版门槛

1. **跨协议文件操作。** 完成欢迎引导后复测，双向文本及文件 URI 剪贴板通过，Wayland → XWayland 文件拖放通过，XWayland → Wayland 文件拖放超时。历史同版本独立 KWin 对照也复现。保留对应复现，以受支持合成器和目标应用重新验证。见 `retest/cross-protocol/data-exchange.json`。
2. **无线与截图。** 无线完整套件未稳定通过。需确认真实 WPA2/WPA3 接入点的密码判定和连接状态。当前嵌套会话里截屏快捷键已触发，Spectacle 实际取像仍失败。已安装会话在物理输出的首次区域截屏、待选区域坐标及屏幕共享待验收。
3. **授权与物理设备。** KScreenLocker 已通过隔离账号认证。独立 Polkit 代理及失败恢复仍是 Release 门槛。当前版本还需物理设备上验证从登录管理器进出、休眠唤醒、实体触控板、OpenGL 缩略图、真实 Wi-Fi/蓝牙及常用应用 DPI。连续日用和硬件性能另行记录。
4. **公开制品。** REUSE 3.3 检查通过，当前源码归档排除 Oasis Glass 原文件。公开 Git 历史仍需核对素材范围。Hello, owo 插画仍包含于候选制品，需记录允许公开发行的权利或替换。沿用里程碑名 `0.0.1 云霜` 和已定义的 DEB 版本系列 `0.1.0`，保持 APT 升级顺序。两份配套包和源码归档已核验，签名和公开下载渠道待批准。

保留上述失败、跳过和测试环境限制，待它们按 [验收门槛](ACCEPTANCE.md) 收口后再签核正式发布。

# 2026-11-28 云霜交接续作

- 时序面板复用 Qt 月历，按 locale 排列星期。中文月份按年、月显示，星期标签使用主题文字色，深浅色均在隔离 KWin 中拍摄。待办写入 owoDE 自己的 `todos.json`，重启后恢复。通知可将标题和来源加入待办。临时目录测试覆盖相邻实例写入、完成、删除和损坏文件保留。隔离 KWin 中用鼠标和键盘新建待办，重启 Shell 后再次看到同一条目。
- 时序面板使用 MPRIS 确认曲目及播放位置，背景渐变显示进度。私有 D-Bus 测试覆盖拒绝跳转的播放器和换歌后失效的拖动请求。真实 mpv 的暂停位置经鼠标拖动从 15.0 秒跳到 61.2 秒，播放、暂停和切歌生效。渐变取色使用播放器提供的本地封面。进度只在面板打开时轮询。
- 「电源与场景」读取 KScreenLocker 的现有设置，选择后保存并请求重新加载。界面标明与 Plasma 共享，启动时只读。隔离 KWin 中从「从不」改成 1 分钟，修改后的配置生效，`GetActive` 在 60 秒后确认锁定。
- Fcitx5 重启通过原生 Controller1 调用，服务所有者更换且状态恢复后才显示成功。Debian 13 的 Fcitx5 5.1.12 在普通私有 D-Bus 会话能自重启，从 KWin 私有输入通道启动后请求没有更换服务所有者。应用提示失败。Qt Wayland 拼音提交「你好」、快捷切换、菜单锚点及焦点回归通过。

CNB Debian 13，Qt 6.8.2 和 KWin 6.3.6，CMake/Ninja 构建通过，CTest 33/33。实拍和日志在工作区 `outputs/release-yunshuang-continuation-20261128`。Agent 的真实状态来源、原生鼠标边缘长按手势、完整飞行模式和真实密码解锁验收仍待完成。截屏按任务要求暂停。

# 2026-11-28 云霜锁屏胶囊交接

把 CNB 备份 `6922309` 的底部布局接到 `f240772`。原生锁屏和只读预览显示首字头像、用户名和底部密码胶囊。原生界面使用原 Plasma 密码控件，保留显示密码、输入法敏感文本标记、撤销限制与系统验证流程。解锁箭头采用可用 Tab 聚焦的 Plasma 按钮。修正 QtCore 返回的配置文件 URL，锁屏按已保存的外观读取深浅色和透明度。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6、KScreenLocker 6.3.5。启用原生桌面和系统应用要求的 CMake/Ninja 构建成功，CTest 33/33。隔离 KWin 运行通过浅色、深色、不透明和故障回退检查。输入测试字符时字段显示圆点，Esc 清空，Tab 可到达解锁箭头。实拍和日志在工作区 `outputs/release-yunshuang-lock-capsule-20261128`。容器的 `NoNewPrivs` 阻止一次性账号测试运行 PAM 助手，真实密码解锁及物理设备验收待补。

后续备份 `3b85c38` 需分项核对。当前分支已有通知真实进度和 Quick Settings 无线设备入口。备份中的会话自动锁屏、输入法重启、Agent 状态和媒体控制需要分别核对持久化、服务调用及真实数据源。截图按当前任务范围暂停。

# 2026-11-28 Debian SDDM 登录、注销与区域截屏

在 CNB 的 Debian 13 amd64 QEMU 客体安装已校验的 `bb79d29` Shell 和会话包。SDDM 0.21 的 X11 登录界面使用隔离账号和密码，选择 `owoDE (Wayland, prerelease)`。logind 确认 seat0 上的会话由 SDDM 建立且为 active Wayland；KWin 6.3.6 实际运行在虚拟 DRM 上，Mesa llvmpipe 提供 OpenGL，Qt 为 6.8.2。雪山背景、Ribbon 和 Dock 均提交真实缓冲并出现在输出上。调用 owoDE 注销后，原用户会话、KWin 和 Shell 退出，SDDM 登录界面重新激活。第二次登录复验了同一链路。

图形会话启动 PipeWire、PipeWire Pulse 和 WirePlumber，并识别 QEMU HDA 的模拟立体声输入和输出。初次安装在重建 initramfs 时超过测试时限。从同一磁盘重启后完成包配置，未另换应用包。运行的是此前 CMake/Ninja 构建且通过 33 项 CTest 的同一版本。

两次桌面首帧中的工作区胶囊一度空白。第二次等窗口状态同步后显示 `1F`，切到 Spectacle 时标题和 Dock 相应更新。KWin 日志另有 Overview 加载时缺少 `org.kde.kwin.private.effects` 的记录，三指手势仍待在可用的 Overview 和触控板上复验。

按 Print 后，Spectacle 的首次 `CaptureScreen` 请求超时。手动重试「矩形区域」后进入选区，可拖动并用保存按钮写出实际的 440×322 PNG。选区浮标显示 837×612，与导出尺寸不同。仍需定位超时和尺寸差异，补验复制、混合缩放、真实 GPU 和屏幕共享。实拍及日志保存在工作区 `outputs/release-debian-sddm-20261128`。实体机器、其他登录管理器、唤醒和锁屏认证仍单独验收。

# 2026-11-28 Debian 安装与音频服务启动

`bb79d29` 给 Debian 会话包添加音频服务推荐依赖，首选 `pipewire-pulse`，已有 PulseAudio 时可使用原服务。`5e0f0b1` 在 CNB 的精简运行测试之前新增普通安装的依赖解析校验。CMake/Ninja 实际构建通过，CTest 33/33。流水线 YAML 和新增安装检查的命令通过独立校验。

- 干净 Debian 13.8 amd64 容器的旧包安装计划未选择音频服务。新包用普通 APT 安装后，`pipewire-pulse` 1.4.2 和 WirePlumber 0.5.8 已安装。
- 另一 Debian 容器预装 PulseAudio 17.0，实际安装两份新包后 PulseAudio 版本相同，`pipewire-pulse` 未被安装。
- Debian 13 虚拟机从无音频服务开始。为绕过测试中 `--no-download` 对本地 DEB 路径的报错，复用已校验的缓存，以常规 APT 安装完成。冷重启后普通 SSH 用户登录，PipeWire 的套接字在运行 `pactl` 前已就绪。连接成功，PipeWire、PipeWire Pulse 和 WirePlumber 均为 active。虚拟设备是 `auto_null`，显示管理器和物理音频硬件仍待验收。

两份测试包及对应源码归档通过 SHA-256 校验。工作区 `outputs/release-deb-audio-20261128` 保留安装计划、兼容安装日志、CTest 和虚拟机结果。CNB SSH 在测试结束后失效，虚拟机和干净容器的最终结果来自退出码为 0 的控制台，客体原始日志未能取回。

# 2026-11-28 快捷设置的真实音频控制

`19c4e09` 让快捷设置的麦克风按钮只改设备的静音状态。旧版在默认输入已被外部静音时，把 37% 的增益覆盖成 82%。修复版保持 37%。实测外部混音器把静音输入改为 29% 后，按 Space 解除静音仍是 29%。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6 和 PipeWire 1.4.2。原生快捷设置用键盘把输出从 42% 调到 43%，输入从 29% 调到 30%。切换两组默认设备后，面板读出新输出的 61% 和新输入的 23%。切换时保留第一组输入的增益和静音状态。实际 PipeWire 播放流正常结束。移除两路虚拟麦克风，仅保留输出监听源时，麦克风按钮禁用，增益滑块隐藏。CMake/Ninja、33 项 CTest 和新增的 QML 回归通过。工作区 `outputs/release-audio-20261128` 包含旧版及新版实测结果、实拍和测试记录。USB、蓝牙音频和实际硬件的播放与采集仍待验收。

同一个 Shell 进程在 `pipewire-pulse` 退出后禁用音量控件。服务重启并添加新输出后，控件恢复并读到 51%，用键盘调到 52% 后从 PipeWire 读回同样的值。两份 Debian 13 测试包通过 SHA-256 校验和联合安装依赖模拟。

# 2026-11-28 区域截屏入口

`79484ef` 采用 Cutefish 和 Lingmo 点开即框选的流程。快捷设置和时序胶囊提供「截取区域」，等来源面板关闭后启动 Spectacle 区域模式。屏幕取像与复制、保存交互由已安装的 Spectacle 提供。上游旧版通过 Qt 5 的 `QScreen::grabWindow(0)` 读取主屏。相关实现见 [Cutefish](https://github.com/cutefishs/screenshot) 和 [Lingmo](https://github.com/LingmoOS/LingmoOS-Release/tree/main/screenshot)。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6 的构建和 33 项 CTest 通过。1600×1000 隔离 Wayland 会话中，鼠标点击浅色及深色快捷设置里的英文按钮，Space 激活深色时序里的中文按钮，均关闭了面板并启动实际的 `spectacle --region --gui`。KWin 使用 QPainter 且没有可用的 ScreenShot2，图像导出、复制、保存和跨屏选区仍需在支持截图的 KWin 上验收。两份 Debian 测试包通过 SHA-256 校验和联合安装依赖模拟。工作区 `outputs/release-screenshot-20261128` 包含安装包、截图和运行记录。

# 2026-11-27 双屏缩放与 XWayland DPI

`64cd479` 让 Shell 在现有输出的几何或 DPI 改变时重新读取 KScreen 配置。旧版在隔离 KWin 已把第二块输出切到 150% 后，Shell 仍显示旧的 100%。刷新合并同一显示变更产生的事件。用户正在确认缩放时，刷新会等到确认或还原结束。

`053588a` 将双屏用例接入 CNB。Debian 13、Qt 6.8.2、KWin 6.3.6 和 XWayland 24.1.6 实测 100% 与 150% 同时生效。Qt Wayland 窗口跨屏后设备像素比从 1.0 变为 1.5，逻辑尺寸、焦点和工作区归属保持正确。实测 XWayland 根窗口的 Xft DPI 随第二块屏的缩放与还原依次为 96、144、120、144、96。构建、CTest 33/33、单屏原生回归 12 通过及独立双屏回归通过。单屏跳过的双屏用例在独立会话执行。对应 XML 和数值在工作区 `outputs/release-mixed-scale-20261127`。QQ、Codex 和实体显示器仍需实测。

`9393330` 在缓存诊断中记录所属组件和输出，分别统计 Ribbon 与其他面板。双屏审计通过了同缩放时共享缓存、混合缩放更新、调整输出位置、关闭后再次启用和静置 10 秒检查。最终提交重新构建，CTest 再次 33/33。工作区保留 `ribbon-mixed-audit-accepted.log`。这次在嵌套 KWin 上验证，真实 GPU 的空闲开销与实体热插拔仍待测。

# 2026-11-27 Wayland 与 XWayland 混合平铺

`d1e3c5e` 将混合窗口加入 CNB 的原生回归。测试从私有 KWin 获取内层 XWayland 连接，确认较宽的 Qt 窗口使用 X11，另一个 Qt 窗口使用原生 Wayland。两者在同一工作区按最小尺寸并排。XWayland 窗口成功最大化、还原至平铺位置，切回浮动后恢复原有尺寸和位置。测试也检查焦点、工作区归属及单独关闭 XWayland 窗口。

CNB Debian 13 上的 Qt 6.8.2、KWin 6.3.6 和 XWayland 24.1.6 验收通过。以 `548a896` 按流水线目录及选项复验，混合会话原生回归 12/12，Files 和计算器的原生窗口及 Dock 流程也通过。CTest 33/33，Wayland 表面协议检查通过。Qt Quick 测试默认使用 OpenGL，容器内由 Mesa 软件渲染。证据位于工作区 `outputs/release-xwayland-tiling-20261127`。Wine/Word、非 Qt 旧应用和实体多屏混合缩放仍待验证。

# 2026-11-27 传统平铺与回归测试

`a8904e1` 让传统平铺按各应用报告的最小尺寸分配行高和列宽。旧版在 1600×1000 的隔离 KWin 上将最小尺寸为 1050×580 的窗口排除在平铺之外，即使它能和另一个窗口并排。修复后，两个真实 Qt Wayland 客户端在最小宽度不同时并排，在最小高度不同时上下排列。两组窗口都位于输出范围内且没有重叠。原生套件也覆盖已有的最大化、关闭和工作区迁移。Wine/Word、实际混合 DPI 多屏和滚动平铺视口仍分别待验。

`e8d99c2` 让三项 D-Bus 集成测试使用 CMake 选定的 Python。CNB 的命令路径仍先找到 `/usr/local/bin/python3`，显式选用已安装 Debian 模块的 `/usr/bin/python3` 后，电源、网络和蓝牙用例均通过。构建、CTest 33/33、KWin 6.3.6 原生回归 11/11 和 Wayland 表面检查通过。证据位于工作区 `outputs/release-tiling-minimums-20261127`。

# 2026-11-27 输入法菜单对齐和工作区快捷键

`12b806f` 将菜单居中对齐到实际点击的输入法胶囊。`92cf427` 让打开的菜单跟随标签宽度变化后的胶囊位置。1600×1000 的嵌套 KWin 会话中，英文和拼音的菜单中心分别为 1063.5 和 1044 个逻辑像素，两次都与胶囊中心重合。实点切回英文、按 Esc 关闭后，焦点回到原应用。Qt Wayland 客户端成功输入「你好」。QML 用例覆盖打开期间移动和靠近两侧边缘。实体多屏的混合缩放仍待验收。

`0620528` 将工作区快捷键注册到 owoDE 登录会话的 KWin。使用美式键盘布局，在普通 Qt 应用前台通过 Super+数字切换工作区，通过 Super+Shift+数字移动当前窗口。测试覆盖目标工作区不存在、单按 Super 和按键冲突。隔离配置中的 Ctrl+Super+F10 覆盖了工作区 2 的默认绑定。其他键盘布局待验。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6 构建通过。CTest 33/33、原生回归 9/9、Fcitx5 原生用例和 Wayland 表面协议检查通过。成对的 Debian 测试包以 `92cf427` 为源码基线，已校验 SHA-256 并在 CNB 安装。隔离会话内通过启动、FileChooser 接口可用、Shell 崩溃恢复和注销检查。实拍、安装包和测试记录位于工作区 `outputs/release-workspace-keys-20261127`。

# 2026-11-27 Ribbon 的相邻连接边

`1122f79` 按用户确认的范围修改同组胶囊的连接侧。相接边的两个角使用 4 个逻辑像素的圆角，按下时过渡到 2 个。末个可见工作区和紧邻的收纳按钮也使用同一规则。组外边缘和时序山景沿用原有轮廓。

在 CNB Debian 13.7 的 KWin Wayland 会话中，用鼠标悬停第二个工作区及蓝牙控件，实拍浅色和深色的连接边。新增 QML 断言覆盖独立、左接、右接、双接与按下状态。CTest 33/33，原生套件 9/9，Wayland 表面协议检查通过。测试包含同日的 Wi-Fi、蓝牙和 Dock 改动。apt 依赖模拟、校验及解包启动检查通过。证据与配套包位于 `outputs/release-ribbon-connected-20261127`。

# 2026-11-27 快捷设置的 Wi-Fi 和蓝牙入口

`282b2f1` 把 Wi-Fi 和蓝牙的详情入口移到各自磁贴右侧，磁贴主体继续切换开关。Wi-Fi 箭头进入快捷设置内的网络列表。关闭无线时，详情页提供重新开启按钮。蓝牙箭头打开系统设备管理，优先使用 KDE BlueDevil，其次使用已安装的 GNOME 设置。Debian 会话包推荐安装 BlueDevil 和独立的 KDE 设置模块运行器。有适配器且管理程序可用时才显示蓝牙箭头。

在 CNB Debian 13.7、Qt 6.8.2、KWin 6.3.6 的 1600×1000 嵌套 Wayland 会话中，实测浅色和深色布局。逐个点击磁贴主体和箭头，以隔离 NetworkManager 和 BlueZ 的 D-Bus 状态确认开关独立。无线关闭后点击详情页的按钮成功重新开启。KDE 的蓝牙管理窗口成功打开，窗口显示没有可用适配器。真实无线连接、物理蓝牙配对及无推荐依赖的安装仍需对应环境验收。

CMake/Ninja 云端构建和 CTest 33/33 通过。QML 用例分别用键盘激活两个箭头，核对点击主体只切换开关。测试使用安装了 D-Bus 模块的 Debian 系统 Python。运行截图和交互日志在工作区 `outputs/release-radio-tiles-20261127`。

# 2026-11-27 Dock 的多窗口菜单与 Debian 测试包

`5d67192` 让同一个应用的多个窗口显示为紧凑列表。列表按窗口实际标题显示，最小化窗口留在组内。点击一行恢复和聚焦对应窗口，悬停可关闭，右键可切换或关闭。列表超过五行时滚动，应用的单窗口直接激活路径继续复用原有实现。

在同一 CNB 环境的 KWin Wayland 原生会话中启动同一应用的两个独立窗口并最小化。用 Dock 打开列表，右键选择「切换到窗口」，确认只恢复所选窗口。再从列表用悬停按钮关闭第一个，实测剩余窗口可以从 Dock 直接恢复。KWin 原生套件 9/9，Wayland 表面协议检查通过。用例覆盖同一应用的真实窗口生命周期，QQ 图片查看器的实际 app ID 和归属仍待复现。

CNB 生成配套的 Debian 13 amd64 Shell 包和会话包。对应提交为 `5d67192`，沿用仓库的 `0.1.0` 快照版本。SHA-256、apt 安装依赖模拟、解包后的 Shell 启动检查通过。证据和制品在 `outputs/release-radio-tiles-20261127`。本次云端验收覆盖嵌套会话，实体机的登录和设备兼容仍待验证。

# 2026-11-22 快捷设置的无线网络选择

`aa2b302` 增加了「Wi-Fi 网络」页。它读取 NetworkManager 提供的无线网络，显示已连接状态和可用信号，同名同安全类型的多个接入点合并。可以直接重连已保存网络、加入开放网络，或输入 WPA 个人网络的密码。密码字段在提交、离开或切换到其他网络时清空，连接配置交由 NetworkManager。已连接标记等待无线设备确认。需要企业证书或其他进阶配置时，使用系统 Wi-Fi 设置入口（前提是系统提供该入口）。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6。用鼠标在 KWin Wayland 打开无线列表，键盘输入验收密码并确认遮罩，然后点选开放热点，核对目标接入点和服务回传后的界面状态。测试使用独立的 NetworkManager D-Bus 模拟服务。它覆盖扫描请求、多个接入点、密码校验、WPA2 请求、已保存配置重连，以及关闭 Wi-Fi 后清空列表和拒绝旧请求。真实无线网卡、WPA3 实际关联、企业认证和门户登录还需实机验证。

CMake/Ninja 构建、CTest 33/33、KWin 原生套件 9/9 和表面协议检查通过。早期增量同步保留了源文件时间戳，导致 Qt 未重新生成一个 QML 属性；改用云端写入时间后复测通过。运行截图和原始测试结果位于工作区 `outputs/release-wifi-20261122`。

# 2026-11-22 设置选图、通知中心与快捷设置

在 CNB Debian 13、Qt 6.8.2、KWin 6.3.6 的 1600×1000 隔离 Wayland 桌面中，用鼠标和键盘操作 Shell。所有构建在 CNB 完成。实际截图和日志位于工作区 `outputs/release-batch-a-20261122`。

| 环节 | 结果 |
| --- | --- |
| Settings 选图 | 在基线上实际复现选择器被覆盖。修复后在浅色和深色会话打开；Esc 取消时没有保存壁纸，空格可重开。鼠标选图并确认后，配置写入本地壁纸路径，壁纸和配色更新，关闭再打开 Settings 后仍在。125% Qt 缩放下复测选择器在前，两列都可独立滚动到底。多屏路由和物理 DPI 待验证。 |
| 通知与天气 | 从 Ribbon 打开通知中心，只显示通知和任务。通过真实 Freedesktop D-Bus 接口发出 37% 验收通知，进度条和取消入口可见。Files 的真实复制及取消另见上一轮记录。天气入口在中央时序胶囊内，未配置地点时没有显示天气数值。 |
| Quick Settings | 没有无线、蓝牙或音频设备时显示不可用。隔离 NetworkManager 测试覆盖仅有线、添加无线设备、硬件禁用和拒绝权限。有线联网保持开启。通过鼠标操作 PulseAudio 虚拟输出，由 `pactl` 确认音量从 35% 调为 72%。外部设备管理入口复用现有系统设置桥接。内置网络列表、新加密网络、真实蓝牙配对和麦克风硬件还需验收。 |
| 回归 | CMake/Ninja 构建通过，CTest 33/33。独立 KWin 原生套件 9/9，Wayland 表面协议检查通过。原生套件首次使用 Qt Quick 软件后端且没有 Spectacle，改用软件 OpenGL 并安装 Spectacle 后复测通过。这些数据来自隔离环境。 |

按用户操作检查时发现，Qt Quick 的备用文件选择器在深色模式中路径和选中行对比偏低。CNB 设定 KDE 平台主题后仍使用该备用选择器。开发构建的 Ribbon 会显示 Settings 窗口的技术应用 ID。标题栏的上下箭头来自 KWin 的 Breeze 装饰，Wayland 协议记录了 `configure(2)`。统一这类标题栏需要独立的 owoDE 会话装饰。应用自绘标题栏仍遵循应用自身行为。

下一单元检查快捷设置的网络选择路径，并让 Dock 多窗口组按真实窗口标题紧凑显示。QQ 图片查看器归属留待带有两个实际窗口的 KWin 数据确认。Batch B、Batch C 和 Release 的兼容性门槛继续开放。

# 2026-11-21 Files 任务通知异常恢复

Files 异常退出后，通知服务按 D-Bus 实际发送者移除已声明与进程同生命周期的任务卡片。普通通知仍保留在当前 Shell 的历史中。Shell 重启时，仍在运行的 Files 使用新服务分配的通知 ID 重新上报 KIO 进度。任务在通知中心恢复，时序胶囊继续显示时钟。

在 CNB Debian 13、Qt 6.8.2、KWin 6.3.6 的 1600×1000 嵌套 Wayland 会话中验证。强制结束 Files 后只有进度卡片移除。强制重启 Shell 后，KWin 和 Files 的 PID 保持，卡片显示 7% 并继续更新，40,000 个文件复制完成，文件数和末个文件的内容核对通过。运行截图和 D-Bus 记录保存在工作区 `outputs/release-notification-recovery-20261121`。

另一次重启后在通知中心点击「取消」，80,000 个文件的任务停在 34,565 个已复制文件，随后文件数保持稳定。单独关闭卡片再重启 Shell 时，卡片保持关闭，原来的 40,000 个文件全部复制成功。CMake/Ninja 云端构建通过。将 CTest 改用 Debian 系统 Python 后，Shell 33/33 和 Files 2/2 全部通过，包含发送者断开、服务更换及取消动作回归。

恢复依赖原 Files 进程和会话总线继续运行。Shell 重启仍会失去普通通知历史，包管理器进度仍待接入。

# 2026-11-21 Files 长任务通知

Files 通过现有通知服务发布耗时复制和移动的 KIO 进度。通知中心在同一张卡片更新百分比并保留已读状态。短操作只在 Files 内反馈。点击「取消」会停止对应的 KIO 任务。关闭卡片会结束进度上报，文件操作继续。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6。Shell 和 Files 均通过 CMake/Ninja 构建，CTest 分别通过 33/33 和 2/2。在 1600×1000 KWin Wayland 嵌套会话，用 Files 的键盘操作复制 18,000 个文件。通知从 26% 起使用同一 ID 更新，截图显示 36%，文件数和末个文件内容核对通过，任务结束关闭通知。随后跨文件系统移动 9,000 个文件，通知显示实际百分比，源目录移除，目标文件数量及抽样内容正确。另一次复制从通知中心点击取消，D-Bus 记录了动作和关闭，最终保留 8,632 个已复制文件，数量不再增加。单独关闭卡片后，复制继续至全部 18,000 个文件，服务也没有收到新的进度更新。记录和实际运行截图在工作区 `outputs/release-transfer-progress-20261121`。

进程异常退出可能留下进度卡，Shell 重启后进行中的卡片尚不恢复。包管理器和其他任务来源的进度仍需各自提供真实数据。

# 2026-11-21 跨显示协议的剪贴板与拖放

在 Debian 13 CNB 环境安装 `be0df04` 的配套 DEB，在嵌套的 1600×1000 KWin 会话用真实按键与鼠标驱动两个 Qt 窗口。Qt 6.8.2、KWin 6.3.6、XWayland 24.1.6。六项中通过五项。双向剪贴板准确收到含中文和重音字符的文本及含空格与中文文件名的 URI。文件拖放的 Wayland → XWayland 方向通过，XWayland → Wayland 超时。

反向拖放进入接收窗时带有 `text/uri-list`，协议记录显示 `source_actions(0)`，随后离开且没有 drop。增加进入目标后的指针移动仍复现。只启动独立的同版本 KWin 和相同测试窗口，也观察到同样的失败。这将问题范围缩到当前工具包与合成器的跨协议链路，具体责任和不同版本的行为仍待验证。复制粘贴是本环境已通过的文件 URI 传递路径。

现有安装态检查增加了可选的六项实测，失败返回非零并保留逐项 JSON。关闭扩展检查后，常规安装态验收重新通过，覆盖原有的应用启动、Shell 崩溃恢复及正常注销。证据在工作区 `outputs/release-data-exchange-20261121`，见 [验收步骤](ACCEPTANCE.md)。接着对照 KWin 6.6/6.7，再覆盖 Qt 与 GTK、不同文件管理器及 Flatpak 的传递路径。

# 2026-11-21 Debian 安装生命周期

在新 CNB Debian 13 amd64 环境核对两代 DEB 的 SHA-256。从空环境安装 `5bf7b86`，确认 APT 拒绝不匹配的配套包，再升级到 `be0df04`、显式回退、重新升级并卸载。三个已安装会话的隔离 KWin 测试均通过，FileChooser 返回 v4，真实的 Wayland/XWayland 客户端在 Shell 崩溃恢复时保留原进程，随后正常注销。旧版首次启动尝试缺测试工具 `desktop-file-validate`，在临时环境中补齐 `desktop-file-utils` 后完成测试。

升级及卸载后，测试用户配置文件哈希一致。卸载移除 owoDE 登录项及专用门户，同时保留 KWin、Fcitx5、LayerShellQt 和通用门户。以非 root 用户启动备用 Sway，确认创建了活动的 `HEADLESS-1` 输出。安装包使用已有云端产物，仅在 CNB 编译测试客户端与截图工具。证据见工作区 `outputs/release-debian-lifecycle-20261121/evidence`，安装及回退步骤见 [安装说明](INSTALLATION.md)。

现有 Debian 包运行时检查增加了 Shell 与会话版本一致性、专用门户配置的安装和清理，以及五个共享包的卸载前后版本和状态对照。更新后的检查用 `be0df04` 配套包重新安装、运行、卸载并通过。

这轮覆盖隔离环境中的真实包操作和嵌套 Wayland 会话。签名发布渠道、物理机上 GDM/SDDM 登录及原会话回退、Fedora 升级矩阵仍是发布门槛。

# 2026-11-21：原生工作区迁移

`be0df04` 将改布局操作接到窗口总览的 F/T/P 按钮。同距优先右侧。缺少目标时先询问，确认后在新工作区的布局生效时移动窗口。原工作区和其他窗口不被改动。KWin 确认目标和窗口归属后，时序胶囊才显示短暂反馈。切回浮动会恢复平铺前的尺寸，恢复申请期间再次进入平铺会保留原尺寸记录。

CNB Debian 13、Qt 6.8.2、KWin 6.3.6，隔离单屏会话 1600×1000，Qt Quick 软件 OpenGL 和 KWin QPainter。CMake/Ninja 构建、33/33 CTest、9/9 原生测试和 Wayland 表面协议检查通过。原生测试在两个真实 Qt Wayland 应用窗口上覆盖键盘取消、鼠标确认、KWin 新建 T、同距切到 3F、焦点和尺寸恢复、最小化迁移不抢焦点、常驻所有工作区的窗口不迁移，以及时序反馈返回时钟。日志、源码差异校验和和三张运行截图保存在 `outputs/release-workspaces-20261121/evidence/cnb/final`。

跨显示器的 P 视口、Wine 等 XWayland 应用迁移、全屏和认证窗口、常规动效下的图标运动仍待验收。沙盒文件授权和真实硬件登录仍需具备相应设备的环境。

# 2026-11-21：应用启动、主题和文件门户

本轮完成两个独立修复：`3b932d2` 将 Qt 的 Wayland 指定限制于原生 Shell，不再传给经 KIO 直接启动的应用；`5bf7b86` 让旧版 KWin 跳过启动期的 Qt Portal 探测，避免 GTK 后端在没有显示器时启动失败。用于 KWin 的环境开关不会传给 Shell 或普通应用。未修改 Fcitx5 或用户的应用偏好，也未调整 Ribbon 结构。

| 环节 | 证据 | 未覆盖 |
| --- | --- | --- |
| 启动器与安装态 | 相同的临时桌面入口实际收到的 `QT_QPA_PLATFORM` 从 `wayland` 变为未设置；两个显示地址均保留。CNB 的安装态同时启动 Qt Wayland/XWayland、GNOME Calculator 和 KCalc，D-Bus 激活可用。 | 已有用户自定义启动器、Flatpak 应用矩阵和多显示器 DPI。 |
| 文件门户 | 无外层显示的冷启动中，修复前 GTK 后端报告无法打开显示，FileChooser 接口缺失；修复后普通客户端实际打开并读取文件、保存并写入文件、取消且没有返回 URI。CNB 新包三次冷启动均返回 FileChooser v4，Shell 崩溃后保留原客户端并正常注销。 | Flatpak 的文档授权、FUSE、KDE 后端选择与屏幕共享仍需实测。 |
| Chrome 157 | 实际外观设置从浅到深再到浅；公共 Portal 信号、GTK 偏好及本地网页的 `prefers-color-scheme` 一致。Wayland 和 XWayland 均通过。 | 固定应用主题、其他版本和浏览器截图/屏幕共享。 |
| QQ 3.2.35 | 空白配置的未登录窗口，两种后端冷启动均跟随。运行时浅→深在 XWayland 生效，原生 Wayland 上确认等待 6 秒仍保持浅色；反向切换两种后端均观察到浅色。QQ 运行中的这个差异与显示后端相关，QQ 内部实现和已登录界面尚无结论。 | 真实账号及既有 QQ 偏好；可先完全退出 QQ，再单独用 `qq --ozone-platform=x11`。 |
| ChatGPT Desktop/Codex | 该 Linux 构建在 XWayland 打开未登录窗口。强制 Wayland 的试验未在本次观察期内确认顶层窗口。 | 真实账号、系统主题实时跟随、缩放与自然启动的后端选择。Claude 和 LocalSend 未复测。 |
| 构建及回归 | CNB Debian 13.7、KWin 6.3.6、Qt 6.8.2：33/33 CTest、9/9 实际隔离 KWin 原生测试、Files 2/2、计算器 2/2，配套 DEB 在 CNB 构建并安装。首次原生试跑缺截图工具、应用独立构建且选择了软件后端，补齐后在软件 OpenGL 重跑通过。 | 真实 GDM/SDDM、DRM 与 GPU、休眠唤醒和长时间实机使用。 |

对旧 KWin 的处理与 [KWin 上游隔离合成器 Portal 依赖的实现](https://github.com/KDE/kwin/blob/master/src/main_wayland.cpp) 一致。Release 证据位置：工作区 `outputs/release-compat-20261121/evidence`。QQ 图只保留登录窗口顶部，不包含登录码。

## Material 3 Expressive 检查（待改项）

以 [Google 的组件分组](https://developer.android.com/develop/ui/compose/components/button-group) 和 [动效物理规范](https://m3.material.io/styles/motion) 为对照，保留 owoDE 草图的八组及独立时序胶囊。本轮仅审查正式页面和已有验收，没有替换视觉实现。

| 区域 | 已有实现及后续缺口 |
| --- | --- |
| Settings | `SettingsCenter.qml` 与 `Owo.Controls` 已统一导航、选择框与开关。明暗实拍可核对；选中及焦点、中文长标签、滚动与混合 DPI 的完整组合尚未验证。 |
| Quick Settings | `QuickSettingsContent.qml` 的 Wi-Fi/蓝牙按钮已暴露可切换状态，滑块和设备菜单仍要统一焦点、禁用和加载态；实机硬件变化不能用隔离服务结果代替。 |
| Ribbon | 草图分组、单行与中心保持；同组的选择按钮应协调形变和邻接边缘。异质的通知、系统信息、电源等仍是独立入口，不能为了视觉连形而合并功能组。 |
| Launcher / Dock | 搜索和菜单在共享控件层；下一次检查列表、运行态、弹出任务选择时的 Tab/焦点回退，以及减少动效时的连续状态。 |
| 通知中心 | 保留已有通知源、已读和清除语义，验证标题/正文层级、长文本、动作焦点和真实任务进度的排版。 |
| 文件选择 | 自有 Files 弹窗与 GTK/KDE 系统门户是两条链路。统一自有控件并保留系统后端行为，不用自制选择器替代门户。 |

## 后续顺序

1. 用实际沙盒客户端验证文件选择的文档授权、拒绝和取消；在真实系统验收截图和共享。
2. 继续 W05/W08 多屏、XWayland、特殊窗口和时序动效验收，再处理工作区可选持久化。
3. 用隔离的非管理员真实账号验证图形认证、登录恢复和应用兼容性；Polkit 代理继续独立于 Shell。
4. 以上列缺口作为视觉打磨队列，逐组件验收；随后继续实际通知进度、Temporal 事件、Agent、硬件控制、升级和卸载。所有发布门槛继续保留。

# 2026-11-20 工作报告

## 工程状态

[基线和技术版本](RELEASE_SPEC.md) 记录了源自 CNB 的分支谱系、实际构建环境、组件锁定版本和架构约束。[功能矩阵](FEATURE_MATRIX.md) 按目标、路径、依赖、难度、兼容性及验收规则标出证据。已有可运行原生会话与多项真实系统接入，仍处于 Release Engineering，当前各项没有正式发布就绪声明。

## 完成的功能

会话入口原先直接执行 Shell，异常退出会结束 KWin 登录会话。本轮 `a6bd40e` 让入口监督 Shell 子进程，在相同 KWin 会话最多重试两次。崩溃遗留的窗口/快捷键脚本会卸载，新 Shell 以新的 D-Bus 回调和令牌接回。成功注销结束会话，重试耗尽回到退出路径，KWin 服务变化时停止重试。保留已经打开的应用。Shell 正在展示的弹窗、尚未写入磁盘的状态和通知历史可能消失。

- 会话实现：`packaging/session/owode-session-client`。
- KWin 管理态：`src/shell/main.cpp`、`src/ShellServices.cpp`、`src/backends/KWinWindowManagerBackend.{h,cpp}`。
- 安装态回归：`tests/session/installed-client.sh`。
- 机制及限制：`docs/architecture/session-runtime.md`。
- 本报告所在的文档提交包含草图分组、Release 规格、功能矩阵、验收、认证/Agent、安装和授权清单。

## 结果和证据

- Debian 13 amd64 上构建通过，Qt 6.8.2、KF6 6.13.0、KWin 6.3.6、LayerShellQt 6.3.4。31/31 CTest。KWin 搭配 Qt Quick 软件 OpenGL 的原生测试 9/9，真实 CLI 的表面分类、Wayland 协议检查通过。不是 DRM/GPU 实机结果。
- 安装态异常恢复：Wayland、XWayland 真实应用保持进程，Shell 被结束后重新建立窗口馈送；正常注销退出，同一 KWin 进程持续到注销。另一次注入三次崩溃，前两次恢复成功，第三次退出，私有 Wayland socket 清理。常规 CPack 和匹配的会话 DEB 安装后重验正常恢复路径通过。中途使用的带连字符测试修订号导致临时打包失败，改成合法的 `0.recovery.audit` 后按原 CPack 路径成功。
- Ribbon 原稿和本轮 Native Session 实拍对齐展示，已逐项记下结构差异。基线当前七个可见组，草图定义八组；中心已对齐。图为基线差异对照，待完成结构迁移后再做设计签核。
- 证据留在 `outputs/release-0.0.1-20261120`。`cloud-build.log`、`ctest.log`、`release-native/native-tests.xml`、`recovery-cpack/recovery.txt`、`recovery-limit/lifecycle.txt` 与 `ribbon/ribbon-compare.png` 对应上述结果。

## 关键阻断与下一单元

1. 先搭实际文件选择门户用例。通过标准 Portal 发起文件打开/保存和取消请求，验证 Qt/GTK/沙盒客户端是否收到有效文件 URI；查明 KDE/GTK 路由与首次激活环境。ScreenCast 和 Spectacle 实际截图继续独立验证，本轮快捷键被调用但 Spectacle 在隔离会话内退出。
2. 并列基础阻断是独立 Polkit 代理、显示管理器/真实 DRM 登录和 KWin 崩溃恢复、休眠/锁屏解锁、多输入法与常用应用兼容性。Polkit 单独做安全设计和真实认证验收。
3. 窗口需补齐严格 F/T/P、就近迁移和多屏滚动。按草图迁移 Ribbon 后增加新的逐项实拍证据。Temporal 事件、媒体 Seek、隐私与 Agent 依真实系统来源逐步接入。
4. 公共发行前需要确认 Oasis Glass 再分发/衍生授权或隔离该素材，完成真实设备、性能、卸载回退和日常使用验收。公共分支与发行制品由后续批准决定。
