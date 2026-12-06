# 安装、升级与恢复

首个集成目标为 Debian 13 amd64。将已校验的同一版本 Shell 和会话 DEB 放在单独目录，在该目录运行 `sudo apt install ./klde-shell-preview_*_amd64.deb ./owode-session_*_all.deb`。APT 处理依赖，登录管理器提供独立的 owoDE 选项。`klde-shell-preview` 是现有 Shell 包名。版本不匹配时，APT 会拒绝这组文件。见 [Shell 打包](../../../tools/package-deb.sh) 和 [Debian 会话包](../../../tools/package-deb-native-session.sh)。

首发使用产品版本 **0.0.1 Alpha · 云霜**。配套 DEB 版本为 `0.1.0-1`，APT 会将它识别为 `0.1.0-0.git…` 候选包的升级。

## Fedora 45

在 Fedora 45 x86_64 解压安装 ZIP，在解压目录校验并安装配套 RPM。

```bash
sha256sum -c SHA256SUMS
sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm
```

Alpha RPM 尚未签名。本命令中的 DNF 选项只影响这次安装的本地包。注销后在登录界面选择
**owoDE (Wayland)**。可在登录界面切回原有会话，或用 `sudo dnf remove owode-session`
移除 owoDE 登录项。

在 Fedora 45 的隔离 KWin 6.8.4 会话中，DNF 安装与升级、Wayland 和 XWayland
应用启动、Shell 恢复与注销已验证。物理显卡和 GDM/SDDM 的登录验收仍待完成。

## Debian 发版构建

在 CNB 的干净检出中构建对应提交，按 [验收门槛](ACCEPTANCE.md) 验证后生成配套包。

```bash
revision=$(git rev-parse HEAD)
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DOWODE_BUILD_NATIVE_TESTS=ON \
  -DOWODE_REQUIRE_NATIVE_SURFACES=ON -DOWODE_REQUIRE_SYSTEM_APPLICATIONS=ON \
  -DOWODE_RELEASE_REVISION="$revision"
cmake --build build/release --parallel "$(nproc)"
ctest --test-dir build/release --output-on-failure
CIRCLECI=true OWODE_DEB_NATIVE_SESSION=1 bash tools/package-deb.sh build/release --release
```

发布用 DEB、对应源码和校验清单输出到 `artifacts/release/<提交前 12 位>/`。用同一对包完成干净安装、候选版升级和注销测试，再整理签名与下载渠道。

常规 APT 安装会启用推荐依赖。系统已有 PulseAudio 时，会话包可以直接使用它。没有音频服务时，APT 首选 PipeWire 的兼容服务及 WirePlumber，由 Debian 的用户服务在登录时启动。使用 `--no-install-recommends` 的精简安装需要提供其一，音频服务缺失时快捷设置显示为不可用。

升级前退出 owoDE，在其他桌面或文本终端进入新版 DEB 目录，执行同一条安装命令。需要回退时，进入旧版配套文件的目录，执行 `sudo apt install --allow-downgrades ./klde-shell-preview_*_amd64.deb ./owode-session_*_all.deb`。如果新版本曾迁移用户配置，是否能由旧版读取须按该版本的迁移说明确认。

恢复时可在登录管理器选择已有会话，也可切换到文本终端。`sudo apt remove owode-session` 移除登录项。`sudo apt purge owode-session klde-shell-preview` 同时移除会话和 Shell 包，保留 `~/.config/owode`。共享的 KWin、LayerShellQt、Fcitx5 和桌面门户可以继续使用。

CNB 的 Debian 13 隔离环境已跑过 `5bf7b86` 安装、升级到 `be0df04`、显式回退和卸载。三个版本阶段均完成已安装会话的启动、崩溃恢复及注销。卸载后，普通用户仍可启动备用 Sway 合成器。正式发布还需签名下载渠道，以及物理设备上的显示管理器登录、原有桌面回退和长期使用验收。Fedora 的 RPM 入口见 [既有说明](../../development/fedora-login-session.md)。
