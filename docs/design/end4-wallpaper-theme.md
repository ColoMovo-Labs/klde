# 自定义壁纸与 Material You 配色

用户可在 owoDE 外观设置中选择本地图片、输入本地路径（包括 `~/`）或 HTTP(S) 图片地址。
用户操作触发下载，图片归一化为私有 PNG；之后从本地副本启动，不重复访问网络。
顶栏、Dock、窗口聚焦色、Files、计算器、系统应用偏好和锁屏共同使用当前配色。

## end-4 参考范围

固定参考 [end-4/dots-hyprland](https://github.com/end-4/dots-hyprland/tree/cb1c428bf841dabccff1b126904047c28e89ba8c)：

- `modules/common/Config.qml` 的自动和具名 Material 方案选择。
- `scripts/colors/generate_colors_material.py` 的 Celebi 量化、Score 排序与 HCT 方案流程。
- `scripts/colors/scheme_for_image.py` 在 128 像素样本上计算 Hasler/Süsstrunk 彩度，
  自动选择低彩度 Neutral 或彩色 Tonal Spot。owoDE 使用原作 C++ 实现相同选择策略。
- `GroupButton.qml` 与 `RippleButton.qml` 的层次和按压形态作为控件设计参考。

owoDE 直接使用 Google 官方 Material Color Utilities 的 C++ 实现，而非在桌面运行
Python/OpenCV 或调用一组外部配色脚本。固定提交
`194144d75ed7d34f06264a625e086db81a7ab9aa`，Apache 2.0；原文件、许可证及逐文件
哈希在 `third_party/material-color-utilities/`。构建通过预编译 `<optional>` 提供上游头文件
所需上下文，未改动上游文件。Abseil 由系统开发/运行包提供。

可选方案：自动、Tonal Spot、Expressive、Neutral、Vibrant、Monochrome、Fidelity、
Content、Fruit Salad、Rainbow。固定强调色仍由共享策略覆盖，使应用和桌面保持一致。

## 执行与缓存

网络下载异步执行，32 MiB 上限、15 秒传输空闲超时及 30 秒总时限，最多 5 次重定向，
HTTPS 不降级；网络导入限独立光栅图片。读取和归一化图片、Celebi 量化、HCT 生成、
缓存写入在工作线程完成。尺寸限 6400 万像素，取色样本最多 128×128。

结果按图片内容哈希、方案与算法版本缓存。旧请求完成后不覆盖更新的选择；取消或失败
不替换已生效图片和主题。私有 `theme.json` 发布两个主题的语义色值供应用只读订阅。
主题变化通过事件更新，无逐帧取色或闲时扫描。预览模式不导入用户图片、不下载网络图片。

测试覆盖多种种子/方案的文本对比度、最新请求优先、本地副本独立于原文件、HTTP 重定向、
离线复用、取消和失败保留现有主题，以及应用订阅深浅配色。

交互流畅度和兼容性是产品验收目标；后续按输入延迟、掉帧、CPU/内存与真实应用矩阵
测量。本文不将软件渲染截图或构建成功当作与 Hyprland 的性能对比结果。

## 外观设置交互

参考 [Material 3 Expressive](https://m3.material.io/blog/building-with-m3-expressive)
的组件、字体、形状与动效系统：分组色调容器、直接选择的主题卡片、相邻选择按钮、
带按压形变的开关、独立键盘焦点。页面使用明晰的标题与内容层次；英文使用 Google Sans Flex，
中文保留 Glow Sans。形状和位置动画使用现有有限弹簧参数，轻缓模式不播放形变。

壁纸“Expressive”是 Google 的一种具名配色算法；它与整个界面是否遵循 Material 3
Expressive 设计语言是不同维度。选择配色方案不会替代布局和组件设计。
