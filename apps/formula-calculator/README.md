# owoDE 手写公式计算器

独立的 Qt Quick 应用，提供标准四则计算、手写公式识别、可编辑的 LaTeX 输入，
以及精确和近似结果。原有高精度与程序员计算器仍在 `apps/calculator`。

## 构建与运行

前端支持 Qt 5.15 和 Qt 6，需要 Core、Gui、Qml、Quick、QuickControls2、Network；
测试另需 QtTest。后端使用 Python 3.10–3.12，依赖版本见 `backend/requirements.txt`。

```bash
python3.12 -m venv .venv
.venv/bin/python -m pip install -r backend/requirements.txt
.venv/bin/python backend/prepare_models.py
cmake -S . -B build6 -DOWODE_QT_MAJOR=6 -DBUILD_TESTING=ON
cmake --build build6 --parallel 2
./build6/bin/owode-formula-calculator --python "$PWD/.venv/bin/python"
```

首次显式准备依赖和模型后，运行及推理均在本机完成。四个模型约 179 MB，
固定来源、大小和 SHA-256 保存在 `backend/models.json`；准备脚本验证后原子保存。
应用自身不下载模型。`--no-ocr` 可使用手动公式计算，`--no-backend` 可单独运行标准计算界面。

后端由应用创建并随应用退出，仅监听 `127.0.0.1`，使用本次会话的随机 token；
图片保存在私有临时目录。公式和模型运算有超时，编辑后旧结果不会覆盖新输入。

## 验证

```bash
.venv/bin/python -m unittest discover -s tests -p test_backend.py -v
OWODE_TEST_PYTHON="$PWD/.venv/bin/python" \
OWODE_TEST_MODELS="$PWD/backend/models" \
ctest --test-dir build6 --output-on-failure
```

未设置测试解释器时，真实 HTTP/OCR 集成用例会跳过。完整云端验证入口为仓库根目录的
`tools/cloud-formula-calculator.sh`，同时构建 Qt 5 和 Qt 6，并保存测试记录与截图。

手写结果保留笔迹对照，可直接修正公式后重新计算。结果使用 Unicode 数学文本显示，
精确结果可复制为 LaTeX。识别质量和耗时取决于笔迹、公式与设备。

## 来源与许可

应用源码采用 GPL-3.0-or-later，完整许可证见仓库根目录 `LICENSE`。
运行依赖由 PyPI 安装，模型来自 [RapidLaTeXOCR](https://github.com/RapidAI/RapidLaTeXOCR/releases/tag/v0.0.0)，
各自保留上游许可。模型和 Python 环境单独准备，不进入 Git 源码或桌面 Shell 包。
