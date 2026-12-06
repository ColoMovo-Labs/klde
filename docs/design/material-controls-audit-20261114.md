# Material 基础控件审计（2026-11-14）

范围：只替换基础交互控件。Ribbon、Temporal Capsule、Temporal Landscape、Dock 的构图和场景控制继续属于 owoDE。
KWin、LayerShellQt、应用发现、系统服务、输入法及设置存储保持现有接口。

## 当前实现与业务边界

| 控件 | 当前真实实现 | 调用位置与接口 | 候选与状态 |
| --- | --- | --- | --- |
| Button | `ActionButton.qml` → `AnimatedAction.qml` → `ActionForm.ui.qml`，Qt Button 加自定义背景和形变 | Appearance 等页；`text/enabled/emphasized/clicked` | Dux `DButton` 的四种基础变体先做隔离画廊；Elevated 复用同一 Dux DButton，加 Qt 公共 MultiEffect 表面阴影，不另造交互 |
| Switch | `PreferenceSwitch.qml`，Qt Switch 加自定义轨道/滑块 | Appearance 的 `checked/toggled`；调用 `Shell.scenes.customize` | Dux `DToggle`；注意其 `toggled(bool)` 是状态请求，必须保留原设置回写 |
| Select | `ChoiceBox.qml` → `PreferenceChoice.qml`，Qt ComboBox 自绘菜单 | `model/currentIndex/count/activated`；壁纸方案、圆角等 | Qt Material ComboBox 保留模型、菜单、键盘和无障碍，Dux StyledRect/FocusRing 只适配圆角容器；Dux Dropdown 的 Quickshell 窗口逻辑不接入 |
| TextField | Appearance 内联 Qt TextField，自定义背景 | 地址输入、回车与应用按钮调用 `Shell.importWallpaperAddress` | 第一批验收后再迁移；本轮不改输入协议 |
| Slider | `StateSlider.qml` → `SliderCard.qml`，Qt Slider 加自绘轨道/滑块 | `path/valueRequested` → `Shell.state.requestValue` | 后续批次；保留数值请求与设备能力判断 |
| Compact Slider | `CompactSliderForm.ui.qml`，Qt Slider 自绘 | QuickSettingsForm 暴露 brightness/volume/microphone 控件 | 后续批次；本轮保留组合布局 |
| Toggle Tile | `ToggleTile.qml`，Qt Button 的专用组合视觉 | `selected/toggleRequested` | 不随基础 Button 批量替换 |
| Theme/Density Group | `SelectionGroup.qml`，Qt AbstractButton 组 | `model/currentIndex/activated` | 第二批 Segmented Button 验收后再评估 |
| Surface | `Surface.qml` + `SurfaceForm.ui.qml`，自有材质/背景采样 | BlurBackend、已有 Surface padding/contentData | 属于 owoDE 视觉体系，不由库接管 |
| Theme | `Tokens.qml` + `MonetPalette.qml` | 原偏好和语义色；原生模式已使用验证过的 Google MCU，旧算法保留为预览/回退 | 本次组件工作不再迁移配色算法 |
| Settings Form | `SettingsForm.ui.qml` 为设计预览，`VisualSettingsContent.qml` 为业务绑定 | 原有 `Shell.scenes/settings/state` 调用 | 首批只迁移 Appearance 的基础控件，逐组验证 |
| File Picker | 现有 QML Dialog；qt-md3 原生 Widgets 原型单独保存 | 壁纸、字体、Logo 的导入与取消 | 第三批；原型不作为首批迁移成果发布 |

## 固定上游与源码结论

| 来源 | 固定提交 | 许可证/构建 | 结论 |
| --- | --- | --- | --- |
| [QmlMaterial](https://github.com/hypengw/QmlMaterial) | `bdb63fb3e61ae03923c484c58183cf17f68cbae4`（0.7.0，2026-11-08） | MIT、Apache-2.0；C++20；Qt 6.8+；直接 QML API `Qcm.Material` | 有 Button/Switch/ComboBox/TextField/Slider、状态层和弹簧等实际实现；不能据 README 宣称完整 Expressive。源码依赖 `QuickPrivate/QmlModelsPrivate/QuickShapesPrivate`，且自建 Control/Action 接口，需单独验证 ABI 与业务兼容性。只在隔离验证目标试用，尚未作为产品依赖。 |
| [Dux QML Common](https://github.com/duxlabs-dev/dux-qml-common) | `7904bafc7869abf92575c8121924d4a67b8ee832`（2026-11-14） | MIT，部分字体/形状各有原许可证；根目录无 CMake，以 Quickshell 配置运行 | 整套库不能直接引入。DButton/DToggle 的渲染闭包主要使用标准 QtQuick/Templates；共用单例要适配标准 QML Module。DDropdown 使用 `QsWindow`、Wayland popup/focus grab，不作为纯 QML 直接复用成果。 |
| [M3Shapes](https://github.com/soramanew/m3shapes) | `8a6fe8961749887d677700b6508e0c9249968b7e`（2026-09-18） | Apache-2.0；C++20；Qt 6.8 的 Core/Quick/Qml/ShaderTools | 提供 `M3Shapes.MaterialShape` 与形变，不提供 Button/Switch 等。渲染使用自定义 QSG shader，必须分别验证 OpenGL 和软件回退；不会用它重画 Temporal 场景。 |
| [qt-md3](https://github.com/sorrowfeng/qt-md3) | `012ad33348518f969894a3617edc7989d6644024` | MIT，含 Apache-2.0 资源；Qt Widgets/QPainter | 是 C++ Widgets 库，不是可 import 的 QML 控件。已在上一工作区完成 99 项上游测试及原生选择窗口原型；原型在本地独立保存，尚未通过完整原生窗口验收，按分批顺序后置。 |

QmlMaterial 的五个字体 LFS 对象已按原仓库指针中的 SHA-256 和长度下载校验。不会把 LFS 文本指针当作字体资源。

## 画廊验收记录

构建及图形执行只在用户提供的 CNB 隔离 Debian 13 容器中进行；不会安装或运行候选库到用户桌面。
维护状态采用实际固定提交与日期记录，不用星数代表成熟度。

- M3Shapes：Qt 6.8.2 隔离构建通过，OpenGL/llvmpipe 下心形、花形、Cookie 实际渲染通过；Qt Quick 软件后端实际为空白。形变仍待验证，不作为产品依赖。
- QmlMaterial：完整 QML 与 Layouts 插件构建通过，Button/Switch/ComboBox 的 OpenGL 实际渲染通过；Qt 私有 ABI 风险仍在，不作为产品依赖。
- Dux 子集：标准 Qt 模块、独立画廊、真实鼠标/键盘/禁用状态/持续设置绑定/深浅切换/减少动效测试通过。SpringSolver 直接采用上游自带 SpringMath.js；无 Quickshell 导入或全局访问。
- 产品迁移：P0/P1 的语义色对比度、统一 Elevated、连续交互/Morph 与 AT-SPI 已验证。进入 Appearance 的最小范围迁移，记录见质量报告。


### 第一阶段证据

CNB `owode-controls-debian`（Debian 13、Qt 6.8.2）完成全量构建，CTest
29/29 通过。独立画廊使用真实 `Owo.Controls` 类型，首次交互套件覆盖
鼠标/键盘、Hover/Pressed/Released、禁用、受控开关、Select 弹出与关闭、
深浅语义色持续绑定及 Reduced Motion；不是调用业务方法冒充鼠标测试。
实际抓图使用 Xvfb + xcb + llvmpipe，另验 Qt Quick 软件后端。

暗色黑字的原因是 QML `on<Role>` 声明歧义及主题值映射被一次性赋值；
适配层改用角色值表与持续 `Qt.binding`。后续将扩展到完整角色和对比度矩阵。

运行：`build/feedback/bin/owode-controls-gallery [--dark] [--english]
[--reduced-motion] [--capture /absolute/path.png]`。画廊不导入 Shell 后端，
不读写用户设置；所有控件交互只改变画廊自己的 Tokens 和内存示例状态。

质量修复与完整验收：[Material controls quality](material-controls-quality-20261114.md)。
