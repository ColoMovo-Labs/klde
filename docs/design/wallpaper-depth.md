# Wallpaper depth and cached backgrounds

Open **Settings → Desktop & Dock → Depth clock** to choose a background and a
transparent foreground. Use the same framing for both images. Importing or
generating a foreground selects **Depth clock** as the desktop mode, with the
clock drawn between the two images. If the foreground covers most of the clock,
use the Clock Canvas preview to move the clock or its individual parts. The
background remains the desktop wallpaper in the other desktop modes. Manually imported layers work offline.

**Generate foreground** uses the current background, including a built-in
wallpaper. **Outline subject** passes a padded selection to the model and returns
the transparent foreground to its original image coordinates. Both actions use
the selected model (Silueta, U²-Net-small, or IS-Net). An isolated Python process
checks existing model files or downloads and verifies them against pinned
SHA-256 digests. Inference uses the CPU, and the input image stays on the device. Replacing the background invalidates an automatically generated
foreground. A manual foreground can be retained when choosing a new background
with matching framing.

The foreground worker uses Python 3 with NumPy, ONNX Runtime and Pillow. The
Debian 13 package installs these dependencies. Fedora provides
`python3-onnxruntime` and `python3-pillow`. Clock Canvas and Desktop & Dock
use the same generation controls. The Canvas **Free layout** saves independent
positions and sizes for the four time digits, colon, year, month, day and
weekday. The desktop and installed lock screen read that same layout. The settings page reports a missing
runtime, download failure, timeout, and unsupported image. Imported or generated
layers are published only after successful preparation. Ordinary previews keep
their selected images in a temporary directory, and system sessions persist
their selections and managed image copies across launches.

The U²-Net model was developed by Xuebin Qin, Zichen Zhang, Chenyang Huang,
Masood Dehghan, Osmar Zaiane and Martin Jagersand under Apache 2.0. The ONNX
conversion is the release asset published by rembg.
[U²-Net project and license](https://github.com/xuebinqin/U-2-Net) ·
[rembg model releases](https://github.com/danielgatis/rembg/releases/tag/v0.0.0)

The visual lab keeps its original prepared resources for deterministic scenarios.
Soft Blur and the lock-screen cache are available as visual lab samples.
