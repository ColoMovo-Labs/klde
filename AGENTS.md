# owoDE 图标约定

- 用户指定的首选图标库是水生New / Oasis Glass，共 83 个独立 SVG，原始素材仅保存在内部工作区。[素材来源](docs/legal/third-party.md#user-provided-oasis-glass-icon-library)
- 可以访问内部图库时，新增或替换图标前先查阅其中的 `manifest.json` 和 `index.html`。公开构建使用已有界面字形或系统图标主题回退。
- 原始图层名称不一定描述真实用途，例如部分“指南针”实际是其他应用图标。结合目录预览选择，保留不同版本，不按名称盲目替换。
- 保留原图的渐变、蒙版、滤镜和比例；已有合适图标时不要另画一套。新增运行时引用时，将选中的文件加入对应 Qt 资源清单并验证渲染器支持，尤其是 `foreignObject` / CSS 玻璃效果。
- 图标选择应符合原有控件用途和尺寸。继续保留 owoDE 蝴蝶 Logo、Ribbon、Dock 和 Temporal 场景的设计边界。
