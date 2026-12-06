# Cutefish / Debian 包路径

owoDE 的 Debian 包目标是 **Debian 13 (trixie)**，对应当前 Cutefish 项目的
开发基础。Ubuntu 26.04 仍是 owoDE 的首要支持平台；这条路径用于验证在
Cutefish/Debian 系统上的 Qt 6 预览和可选 owoDE Wayland 会话。

## 云端构建

CNB 使用 `debian:trixie-slim` 任务镜像，安装 Debian 13 的 Qt 6、KDE
Frameworks 6、LayerShellQt 和图形运行时依赖，然后重新配置和编译 owoDE，
最后用 CPack 生成 `.deb`。构建结果会同时附带匹配提交的源码压缩包和
`SHA256SUMS`。

这个任务与 Fedora RPM 构建分开，避免把 Fedora 的 CMake 输出或库依赖带进
Debian 包。Ubuntu 的 CircleCI `packaging-check` 和 `deb-runtime` 仍保留，
继续负责 Ubuntu 26.04 的安装、运行和卸载验收。

## 安装和登录

请从同一次原生会话构建下载两个包，并在同一目录运行：

    sudo apt install ./klde-shell-preview_*.deb ./owode-session_*.deb
    start-owode --check

注销当前会话，在登录界面选择 **owoDE（Wayland，预发布）**。这个入口启动 Debian
自带的 KWin、LayerShellQt 和 Fcitx 5，并保留原有桌面的登录选项。只安装 shell 包
仍可使用普通窗口预览。

CNB 在 Debian 13 的隔离 KWin 中验证原生表面、应用窗口、Fcitx 控制器和注销。
双输出测试检查每个输出各有一张壁纸，顶栏和 Dock 默认位于同一输出。
显示管理器、物理显卡、多屏热插拔和锁屏解锁仍需要在目标机器上验收。遇到会话问题可在
登录界面选回原桌面，或运行 `sudo apt remove owode-session `删除 owoDE 登录项。

Cutefish 的应用和 FishUI 只作为兼容性参考；owoDE 不复制 Cutefish 源码，
也不把 Cutefish 运行时当作硬依赖。
