#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Explicit one-time download of pinned OCR artifacts; never invoked by the app."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import tempfile
import urllib.request

BASE = "https://github.com/RapidAI/RapidLaTeXOCR/releases/download/v0.0.0/"
SIZES = {"encoder.onnx": 89008136, "decoder.onnx": 50952726,
         "image_resizer.onnx": 38967751, "tokenizer.json": 24174}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).parent / "models")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest_path = Path(__file__).with_name("models.json")
    manifest = json.loads(manifest_path.read_text())
    def fetch(name):
        destination = args.output / name
        expected = manifest.get("files", {}).get(name, {}).get("sha256")
        if destination.is_file() and destination.stat().st_size == SIZES[name]:
            digest = hashlib.sha256(destination.read_bytes()).hexdigest()
            if expected and digest == expected:
                return name, digest
        with tempfile.NamedTemporaryFile(dir=args.output, delete=False) as temporary:
            temp = Path(temporary.name)
            try:
                with urllib.request.urlopen(BASE + name, timeout=60) as response:
                    digest = hashlib.sha256()
                    size = 0
                    while True:
                        chunk = response.read(1024 * 1024)
                        if not chunk: break
                        size += len(chunk)
                        if size > SIZES[name]: raise ValueError("Unexpected model size: " + name)
                        temporary.write(chunk); digest.update(chunk)
                temporary.flush()
                if size != SIZES[name] or (expected and digest.hexdigest() != expected):
                    raise ValueError("Model size or SHA256 mismatch: " + name)
                temp.replace(destination)
                print("Prepared " + name, flush=True)
                return name, digest.hexdigest()
            finally:
                temp.unlink(missing_ok=True)
    with ThreadPoolExecutor(max_workers=3) as pool:
        hashes = dict(pool.map(fetch, SIZES))
    (args.output / "SHA256SUMS").write_text("".join(f"{hashes[n]}  {n}\n" for n in SIZES))
    print("Local models ready. Runtime recognition does not use the network.")


if __name__ == "__main__": main()
