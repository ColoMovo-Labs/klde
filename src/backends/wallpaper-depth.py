# SPDX-License-Identifier: GPL-3.0-or-later
"""Build a transparent foreground from a local wallpaper."""
import hashlib
import math
import os
from pathlib import Path
import sys
import tempfile
from urllib.request import urlopen

RELEASE = "https://github.com/danielgatis/rembg/releases/download/v0.0.0/"
MODELS = {
    "u2netp": (4_574_861, "309c8469258dda742793dce0ebea8e6dd393174f89934733ecc8b14c76f4ddd8", 320),
    "silueta": (44_173_029, "75da6c8d2f8096ec743d071951be73b4a8bc7b3e51d9a6625d63644f90ffeedb", 320),
    "isnet-general-use": (178_648_008, "60920e99c45464f2ba57bee2ad08c919a52bbf852739e96947fbb4358c0d964a", 1024),
}


def verified(path, size, digest):
    try:
        with path.open("rb") as stored:
            return (
                os.fstat(stored.fileno()).st_size == size
                and hashlib.file_digest(stored, "sha256").hexdigest() == digest
            )
    except OSError:
        return False


def load_model(cache, installed, name):
    size, digest, _ = MODELS[name]
    filename = name + ".onnx"
    target = cache / filename
    for path in (installed / filename, target):
        if verified(path, size, digest):
            return path

    urls = [RELEASE + filename]
    if name == "u2netp":
        urls.append("https://huggingface.co/edgetools/u2netp/resolve/25dee37ab19c5b6ad64ba6578eba63f1ae07720c/u2netp.onnx")
    cache.mkdir(parents=True, exist_ok=True)
    for url in urls:
        with tempfile.NamedTemporaryFile(dir=cache, delete=False) as staged:
            path = Path(staged.name)
            try:
                remaining = size
                checksum = hashlib.sha256()
                with urlopen(url, timeout=25) as response:
                    while remaining and (chunk := response.read(min(1024 * 1024, remaining))):
                        staged.write(chunk)
                        checksum.update(chunk)
                        remaining -= len(chunk)
                    extra = response.read(1)
                if not remaining and not extra and checksum.hexdigest() == digest:
                    staged.close()
                    path.replace(target)
                    return target
            except OSError:
                pass
            finally:
                path.unlink(missing_ok=True)
    raise ValueError(f"Could not download verified model {name}")


def subject_box(size, region):
    width, height = size
    if not region:
        return (0, 0, width, height)
    left, top, right, bottom = map(float, region)
    pad_x = (right - left) * 0.2
    pad_y = (bottom - top) * 0.2
    return (
        max(0, math.floor((left - pad_x) * width)),
        max(0, math.floor((top - pad_y) * height)),
        min(width, math.ceil((right + pad_x) * width)),
        min(height, math.ceil((bottom + pad_y) * height)),
    )


def main(cache, installed, name, source, target, *region):
    try:
        import numpy as np
        import onnxruntime as ort
        from PIL import Image
    except ImportError as error:
        print(error, file=sys.stderr)
        return 2

    if name not in MODELS:
        name = "u2netp"
    try:
        model = load_model(Path(cache), Path(installed), name)
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 3

    print("inference", flush=True)
    options = ort.SessionOptions()
    options.intra_op_num_threads = min(os.cpu_count() or 1, 4)
    options.inter_op_num_threads = 1
    session = ort.InferenceSession(str(model), sess_options=options, providers=["CPUExecutionProvider"])
    with Image.open(source) as image:
        original = image.convert("RGBA")
    box = subject_box(original.size, region)
    subject = original.crop(box)
    resolution = MODELS[name][2]
    resized = subject.convert("RGB").resize((resolution, resolution), Image.Resampling.BILINEAR)
    pixels = np.array(resized, dtype=np.float32) / 255.0
    if name == "isnet-general-use":
        pixels -= 0.5
    else:
        mean = np.array([0.485, 0.456, 0.406], dtype=np.float32)
        deviation = np.array([0.229, 0.224, 0.225], dtype=np.float32)
        pixels = (pixels - mean) / deviation
    tensor = np.ascontiguousarray(pixels.transpose(2, 0, 1)[None])
    mask = session.run([session.get_outputs()[0].name], {session.get_inputs()[0].name: tensor})[0][0, 0]
    low, high = np.min(mask), np.max(mask)
    if not np.isfinite(mask).all() or high - low < 1e-5:
        print("The model did not find a usable foreground", file=sys.stderr)
        return 4
    matte = Image.fromarray(np.uint8(np.clip((mask - low) / (high - low), 0, 1) * 255))
    matte = matte.resize(subject.size, Image.Resampling.BILINEAR)
    alpha = np.asarray(matte, dtype=np.uint16) * np.asarray(subject.getchannel("A"), dtype=np.uint16)
    subject.putalpha(Image.fromarray((alpha // 255).astype(np.uint8)))
    foreground = Image.new("RGBA", original.size)
    foreground.paste(subject, box[:2])
    foreground.save(target, format="PNG")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
