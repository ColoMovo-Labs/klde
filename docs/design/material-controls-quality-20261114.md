# 基础控件质量验收（2026-11-14）

本轮在 CNB 的 Debian 13 / Qt 6.8.2 隔离容器执行。用户认可的视觉参考是
`controls-quality-scaled.png` 的字体与块面比例。桌面的时间场景仍由 owoDE 维护。

## 实际来源

| 组件 | 实际实现 | 固定来源 / 许可证 |
| --- | --- | --- |
| Filled / Tonal / Outlined / Text | `OwoButton` → Dux `DButton` / `StyledButton`，保留渲染、状态层、Ripple、焦点和键盘处理 | Dux `7904bafc7869abf92575c8121924d4a67b8ee832`；MIT |
| Elevated | 同一 `OwoButton`，只在背景层使用 Qt 公共 `MultiEffect` 阴影；软件后端用边界区分 | Dux MIT + 系统 Qt 6.8 |
| Switch | `OwoSwitch` → Dux `DToggle`，`toggled(bool)` 为受控状态请求 | 同上；MIT |
| Select | Qt Material ComboBox 的模型、菜单、输入与无障碍；Dux `StyledRect/FocusRing` 只适配两块容器的圆角与焦点，Popup 仍为 Qt 原实现 | 系统 Qt 6.8 + Dux MIT |
| Morph 实验 | `M3Shapes.MaterialShape` 的 `fromShape/toShape/customFromShape/morphProgress`，由同一 Dux SpringMotion 驱动 | M3Shapes 1.0.0 `8a6fe8961749887d677700b6508e0c9249968b7e`；Apache-2.0 |

owoDE 自有适配代码遵循项目 GPL-3.0-or-later；上游代码保留原 MIT/Apache 许可证。
Dux 原始字节、适配差异和哈希在 `third_party/dux-qml-common/upstream.json`。
CMake 验证原始与适配文件，按本机 Qt Shader Tools 从上游原样 fragment source 生成 Ripple QSB。
没有引入 Quickshell。QmlMaterial 0.7.0 的真实插件与控件已隔离构建、渲染，
但其私有 Qt ABI 依赖仍不满足项目公开 API 边界，因此未链接进桌面。
qt-md3 Widgets 文件选择器原型仍单独保存，不混入本批控件。

## 定位与修复

- 暗色黑字：QML `on<Role>` 属性声明歧义，加上主题值表的一次性赋值，导致颜色未正确传入或不随切换更新。改为语义角色值表与持续绑定。
- 补充 MCU 已提供但前端缺少的 `surfaceContainerLow/High/Highest`、`onSurface/Variant` 与 Error 角色；保留原配色生成和旧预览回退。
- Fidelity/Content 部分前景在状态叠加后低于 4.5:1：仅对不足的角色，用现有 MCU `ForegroundTone` 求解更高对比度，保留 HCT 色相/色度；没有统一提高所有文字亮度。
- 按压时 Hover/Focus 与 Ripple 重复叠加：活动 Ripple 及其有限释放期间只保留一层状态色，避免合成后再次降低对比度。
- Elevated 复用同一按钮。阴影只作用于背景，标签保持直接渲染。
- Select 的 Qt 6.8 原容器不采用 `roundedScale`，因此仅替换公开背景槽位；模型、Delegate、Popup 和键盘逻辑保留 Qt 实现。减少动效禁用原 Popup 过渡。
- 软件渲染后端不创建不受支持的 Ripple Shader，改用同一上游的实色按压状态层，并检查实际 Alpha 输出。
- Dux SpringSolver 使用上游原有纯 JS 求解后备。Reduced Motion 会终止活动 Ripple 并立即稳定弹簧。忙碌演示由有限计时器结束，空闲不循环。
- Switch 只暴露一个具名、可勾选的无障碍对象，内部指针接收对象不重复暴露。

## 已执行的验证

- 全量 CMake 构建、CTest **32/32** 通过（含两个可选 M3Shapes 图形测试）。
- 4 个种子 × 10 个 MCU 方案 × 明暗主题，共 **80 组**角色与真实控件检查；正常文字最低 **4.88:1**，所测关键指示/边界角色最低 **4.24:1**。
- 320 组 GPU 按压/释放合成检查覆盖真实 Ripple 状态，均达到普通文本 **4.5:1** 目标。透明按钮合成到实际画廊卡片背景后计算；禁用状态单独验证，不套用正常文字阈值。
- 真实鼠标、Space/Enter、Tab 焦点、Escape 取消、菜单展开/完全关闭、禁用输入、外部状态回写、连续 20 次按钮与开关输入。
- OpenGL 下抓取 Ripple 自身像素并确认有效 Alpha；Qt 6.8 缓存命中路径不会更新 ShaderEffect manager 的 status，故不以该字段单独证明渲染。
- 三组真实 Morph：Circle ↔ Flower、Rounded rectangle ↔ Circle、Flower ↔ Heart；中断/反向保持当前进度，连续切换、收敛、边界、Reduced Motion、1×/1.5× 显示缩放通过，并保存起始/中间/结束帧。
- 真实 Linux AT-SPI 总线验证具名控件、角色、焦点、checked 状态与辅助动作；点击到达真实处理器，禁用动作无效果。测试仅操作新启动的隔离画廊进程。
- `all_qmllint` 完成；所改 C++ 的 clang-tidy 通过。项目既有 FileDialog 元数据告警仍在，未修改检查策略掩盖。

运行期意外警告在新控件测试内作为失败处理。所有图形执行在 CNB 完成。

## 可复现入口

```sh
cmake -S . -B build/feedback -DBUILD_TESTING=ON
cmake --build build/feedback --target owode-controls-gallery owode-controls-test
ctest --test-dir build/feedback -R material-controls --output-on-failure
build/feedback/bin/owode-controls-gallery --dark --english --large-text --dense --reduced-motion --capture /absolute/path.png
```

可选 Morph 验证需单独构建固定版本的 M3Shapes，然后指定其 QML 输出路径：

```sh
cmake -S . -B build/feedback -DOWODE_M3SHAPES_IMPORT_PATH=/absolute/m3-build/qml
ctest --test-dir build/feedback -R material-shapes-motion --output-on-failure
QML_IMPORT_PATH=/absolute/m3-build/qml build/feedback/bin/owode-controls-gallery --morph-scene "$PWD/experiments/material-controls/MorphPanel.qml"
dbus-run-session -- xvfb-run -a python3 experiments/material-controls/test_atspi.py "$PWD/build/feedback/bin/owode-controls-gallery"
```

图形测试使用 Xvfb、xcb、llvmpipe；AT-SPI 另需 `at-spi2-core/python3-pyatspi`。
画廊不导入 Shell 设置后端，主题切换只改变进程内状态。

## 已知边界

M3Shapes 原 Shader 在 Qt Quick 软件后端实际为空白，画廊会明确提示，未用于产品控件或场景。
自动 `shape` 切换中断会从上一个目标重新起算；本实验使用其公开手动 Morph API 和已有弹簧保留连续进度，没有改上游几何算法。

Qt 6.8.2 尚不提供可用的 `Accessible.id`。关键实例有稳定 `objectName` 供 Qt 测试定位；
本次 AT-SPI 验证使用单独进程及 role/name/state。没有声称已实现跨语言稳定 AT-SPI ID 或完整 Agent 框架。

现有 `.ui.qml` 设计场景保留，相关设计测试通过。新 Controls 模块包含 C++ 色彩辅助，
Qt Design Studio 对它的直接独立预览仍需相应构建插件；未把未验证的 QDS 支持列为已完成。


## Appearance 最小迁移

仅 `VisualSettingsContent.qml` 的基础 Switch、Select、Button 使用 `Owo.Controls`。
新开关显式消费 `toggled(bool)` 请求，继续调用原来的 `Shell.scenes.customize`
与 `Shell.settings.setValue`。页面结构、分类、导航和其他场景保留。
TextField、Slider 与文件选择器保持现有实现，按批次继续。

迁移后 CNB 全量 **32/32** 仍通过。新增 GUI 测试实际点击并经键盘操作开关、
选择器和重置按钮，验证外部状态更新后绑定仍有效；独立 C++ GUI 测试把点击结果
写入临时配置目录，再由全新设置/服务实例重新读取，并确认值一致，QML 警告为 0。
该持久化用例单独执行也通过。

原生 KWin 新截图及最新提交的格式复核尚待新 CNB：原 SSH 会话在测试通过后
失效，新的入口已向用户请求。上述测试不等同于已发布安装包。
