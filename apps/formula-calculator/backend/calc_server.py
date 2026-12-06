#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Loopback-only, offline formula service; each compute engine has a killable worker."""
import argparse
import hmac
import io
import json
import multiprocessing as mp
import os
from pathlib import Path
import re
import signal
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

MODEL_FILES = ("encoder.onnx", "decoder.onnx", "image_resizer.onnx", "tokenizer.json")
MAX_BODY = 65536
COMMANDS = set("frac dfrac tfrac sqrt sin cos tan cot sec csc arcsin arccos arctan sinh cosh tanh log ln exp int limits infty pi alpha beta gamma delta theta lambda mu sigma phi omega partial cdot times div left right le ge neq mathrm operatorname quad qquad sin cos tan abs".split())


def result(ok=False, latex="", exact="", approx="", error="", **extra):
    return dict(ok=ok, latex=latex, exact=exact, approx=approx, error=error, **extra)


def validate_latex(text):
    if not isinstance(text, str) or not text.strip():
        raise ValueError("请输入公式。")
    text = text.strip().strip("$").replace("−", "-").replace("×", r"\times ").replace("÷", r"\div ").replace("π", r"\pi ")
    if len(text) > 2048 or "__" in text or re.search(r"[^\w\s\\{}()[\]+*/^=.,|!-]", text):
        raise ValueError("公式过长，或含有不支持的字符。")
    depth = 0
    for char in text:
        if char in "({[": depth += 1
        elif char in ")}]": depth -= 1
        if depth < 0 or depth > 48: raise ValueError("括号不匹配或嵌套过深。")
    if depth: raise ValueError("请补全括号。")
    unknown = set(re.findall(r"\\([A-Za-z]+)", text)) - COMMANDS
    if unknown: raise ValueError("不支持的 LaTeX 命令：" + ", ".join(sorted(unknown)))
    if re.search(r"\d{257,}", text): raise ValueError("单个数字过长。")
    if re.search(r"\^\s*\{?\s*\d{6,}", text): raise ValueError("指数过大。")
    return text.replace(r"\dfrac", r"\frac").replace(r"\tfrac", r"\frac")


def evaluate_formula(text):
    import sympy as sp
    from latex2sympy2 import latex2sympy
    text = validate_latex(text)
    if text.count("=") > 1: raise ValueError("本阶段支持单个方程，请只保留一个等号。")
    if "=" in text:
        left, right = text.split("=", 1)
        lhs, rhs = latex2sympy(left), latex2sympy(right)
        symbols = sorted(lhs.free_symbols | rhs.free_symbols, key=str)
        if len(symbols) > 6: raise ValueError("未知数过多。")
        if lhs.has(sp.zoo, sp.nan) or rhs.has(sp.zoo, sp.nan): raise ValueError("方程中有未定义的值。")
        if not symbols or sp.simplify(lhs - rhs) == 0:
            answer = sp.simplify(lhs - rhs) == 0
            value = sp.true if answer else sp.false
        else:
            solutions = sp.solve(sp.Eq(lhs, rhs), symbols, dict=True)
            if len(symbols) == 1:
                value = sp.FiniteSet(*(s[symbols[0]] for s in solutions))
            else:
                exact = r"\left\{" + r",\;".join(sp.latex(s) for s in solutions) + r"\right\}"
                return result(True, text, exact, "", pretty=str(solutions))
    else:
        value = latex2sympy(text)
        if sp.count_ops(value) > 512 or len(value.free_symbols) > 12: raise ValueError("公式过于复杂，请分步计算。")
        value = sp.simplify(value.doit())
        if r"\int" in text and not re.search(r"\\int\s*(?:\\limits\s*)?[_^]", text):
            constant = sp.Symbol("C")
            index = 1
            while constant in value.free_symbols:
                constant = sp.Symbol("C_" + str(index)); index += 1
            value += constant
    if value.has(sp.zoo, sp.nan): raise ValueError("结果未定义，请检查除零或函数定义域。")
    exact = sp.latex(value)
    pretty = sp.pretty(value, use_unicode=True, wrap_line=False)
    try:
        approx = str(sp.N(value, 12)) if not value.free_symbols and value not in (sp.true, sp.false, sp.S.EmptySet) else ""
    except (AttributeError, TypeError):
        approx = ""
    approx = re.sub(r"[0-9]+\.[0-9]+", lambda m: m.group().rstrip("0").rstrip("."), approx)
    if len(exact) > 12000 or len(pretty) > 12000: raise ValueError("结果过长，请简化输入。")
    return result(True, text, exact, approx, pretty=pretty)


def prepare_image(path, image_root=None):
    from PIL import Image, ImageChops, ImageOps
    Image.MAX_IMAGE_PIXELS = 4_000_000
    file = Path(path).resolve(strict=True)
    if image_root and not file.is_relative_to(Path(image_root).resolve()):
        raise ValueError("图片必须位于本次应用的临时目录。")
    if not file.is_file() or file.stat().st_size > 8 * 1024 * 1024: raise ValueError("图片无效或超过 8 MiB。")
    with Image.open(file) as original:
        if original.width * original.height > 4_000_000: raise ValueError("图片尺寸过大。")
        rgba = ImageOps.exif_transpose(original).convert("RGBA")
        white = Image.new("RGBA", rgba.size, "white")
        white.alpha_composite(rgba)
        rgb = white.convert("RGB")
    ink = ImageChops.difference(rgb.convert("L"), Image.new("L", rgb.size, 255)).point(lambda p: 255 if p > 28 else 0)
    bounds = ink.getbbox()
    if bounds is None: raise ValueError("手写板为空，请先写下公式。")
    cropped = rgb.crop(bounds)
    if max(cropped.size) > 1536: cropped.thumbnail((1536, 1536), Image.Resampling.LANCZOS)
    return ImageOps.expand(cropped, border=24, fill="white")


def worker_main(connection, kind, model_dir, image_root):
    try:
        # Linux terminates a worker even if its owning HTTP process is killed.
        import ctypes
        parent = os.getppid()
        ctypes.CDLL(None).prctl(1, signal.SIGTERM, 0, 0, 0)
        if parent == 1 or os.getppid() != parent: return
        import sys
        def offline(event, args):
            if event in ("socket.connect", "socket.getaddrinfo"):
                address = args[1] if event == "socket.connect" else args[0]
                if event == "socket.getaddrinfo" or isinstance(address, tuple):
                    raise OSError("离线计算进程不允许发起网络连接。")
        sys.addaudithook(offline)
        if kind == "math":
            import resource
            resource.setrlimit(resource.RLIMIT_AS, (2 * 1024**3, 2 * 1024**3))
            import sympy
            import latex2sympy2
            engine = None
        else:
            files = {name: Path(model_dir) / name for name in MODEL_FILES}
            missing = [name for name, p in files.items() if not p.is_file()]
            if missing: raise FileNotFoundError("缺少本地模型：" + ", ".join(missing) + "。请先运行 prepare_models.py。")
            import hashlib
            metadata = json.loads(Path(__file__).with_name("models.json").read_text())["files"]
            for name, file in files.items():
                if hashlib.sha256(file.read_bytes()).hexdigest() != metadata[name]["sha256"]:
                    raise ValueError("模型校验失败：" + name)
            import cv2
            cv2.setNumThreads(1)
            from rapid_latex_ocr import LaTeXOCR
            import rapid_latex_ocr.main as ocr_main
            import rapid_latex_ocr.models as ocr_models
            from rapid_latex_ocr.utils_load import OrtInferSession
            from functools import partial
            # The pinned adapter exposes a thread count on each public session constructor.
            session = partial(OrtInferSession, num_threads=2)
            ocr_main.OrtInferSession = session
            ocr_models.OrtInferSession = session
            engine = LaTeXOCR(encoder_path=files["encoder.onnx"], decoder_path=files["decoder.onnx"],
                               image_resizer_path=files["image_resizer.onnx"], tokenizer_json=files["tokenizer.json"])
            from PIL import Image, ImageDraw, ImageFont
            warm = Image.new("RGB", (180, 64), "white")
            try: font = ImageFont.truetype("DejaVuSans.ttf", 32)
            except OSError: font = ImageFont.load_default()
            ImageDraw.Draw(warm).text((16, 8), "1+1", fill="black", font=font)
            import numpy as np
            engine(np.asarray(warm))
        connection.send({"ready": True})
        while True:
            data = connection.recv()
            started = time.perf_counter()
            try:
                if kind == "math": answer = evaluate_formula(data)
                else:
                    import numpy as np
                    image = prepare_image(data, image_root)
                    latex, elapsed = engine(np.asarray(image))
                    answer = result(True, str(latex), ocr_ms=round(float(elapsed) * 1000, 1))
                answer["elapsed_ms"] = round((time.perf_counter() - started) * 1000, 1)
            except Exception as exc:
                answer = result(error=f"{type(exc).__name__}: {str(exc)[:400]}")
            connection.send(answer)
    except (EOFError, BrokenPipeError):
        pass
    except Exception as exc:
        try: connection.send({"ready": False, "error": f"{type(exc).__name__}: {str(exc)[:400]}"})
        except (EOFError, BrokenPipeError): pass
    finally:
        connection.close()


class ComputeWorker:
    def __init__(self, kind, model_dir, image_root):
        self.kind, self.model_dir, self.image_root = kind, model_dir, image_root
        self.lock = threading.Lock()
        self.process = self.pipe = None
        self.ready, self.error, self.closed = False, "", False
        threading.Thread(target=self.load, daemon=True).start()

    def load(self):
        with self.lock:
            if self.closed: return
            self._stop()
            context = mp.get_context("spawn")
            parent, child = context.Pipe()
            self.pipe = parent
            self.process = context.Process(target=worker_main, args=(child, self.kind, self.model_dir, self.image_root), daemon=True)
            self.process.start(); child.close()
            try:
                if not parent.poll(60): raise TimeoutError("计算引擎加载超时。")
                status = parent.recv()
                self.ready = bool(status.get("ready"))
                self.error = status.get("error", "")
            except Exception as exc:
                self.error = str(exc)
            if not self.ready: self._stop()
            owned = self.process
        # PR_SET_PDEATHSIG follows the creating Linux thread, not just its
        # process. Keep that thread alive for exactly this worker lifetime.
        while self.ready and not self.closed and self.process is owned:
            time.sleep(0.5)

    def available(self):
        if self.ready and self.process and not self.process.is_alive():
            self.ready = False
            self.error = "计算进程意外退出，正在重新加载。"
            if not self.closed: threading.Thread(target=self.load, daemon=True).start()
        return self.ready

    def _stop(self):
        self.ready = False
        if self.process:
            if self.process.is_alive(): self.process.terminate()
            self.process.join(2)
            if self.process.is_alive(): self.process.kill(); self.process.join(2)
        if self.pipe: self.pipe.close()
        self.process = self.pipe = None

    def run(self, data):
        if not self.ready: return result(error=self.error or "引擎尚在加载，请稍候。")
        if not self.lock.acquire(timeout=0.1): return result(error="引擎正在计算，请稍后重试。")
        try:
            self.pipe.send(data)
            if not self.pipe.poll(15): raise TimeoutError("计算超时，已终止本次运算；引擎将重新加载。")
            answer = self.pipe.recv()
            if "ok" not in answer: raise RuntimeError(answer.get("error", "计算进程异常退出。"))
            return answer
        except Exception as exc:
            self._stop()
            self.error = str(exc) or "计算进程已退出，请简化公式后重试。"
            if not self.closed: threading.Thread(target=self.load, daemon=True).start()
            return result(error=self.error)
        finally: self.lock.release()

    def close(self):
        self.closed = True
        process = self.process
        if process and process.is_alive(): process.terminate()
        with self.lock: self._stop()


class CalcServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = False
    def __init__(self, port, token, model_dir, image_root, ocr_enabled=True):
        self.token = token
        super().__init__(("127.0.0.1", port), Handler)
        self.math = ComputeWorker("math", model_dir, image_root)
        self.ocr = ComputeWorker("ocr", model_dir, image_root) if ocr_enabled else None

    def server_close(self):
        super().server_close()
        for worker in (self.math, self.ocr):
            if worker: worker.close()


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.0"
    def log_message(self, *_): pass
    def _write(self, payload, status=200):
        body = json.dumps(payload, ensure_ascii=False, allow_nan=False).encode()
        try:
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers(); self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError): pass

    def authorized(self):
        self.connection.settimeout(10)
        allowed = {"127.0.0.1:" + str(self.server.server_port), "localhost:" + str(self.server.server_port)}
        if self.headers.get("Host") not in allowed or self.headers.get("Origin"):
            self._write(result(error="请求来源无效。"), 403); return False
        if self.server.token and not hmac.compare_digest(self.headers.get("Authorization", ""), "Bearer " + self.server.token):
            self._write(result(error="认证失败。"), 401); return False
        return True

    def do_GET(self):
        if not self.authorized(): return
        if self.path != "/health": self._write(result(error="接口不存在。"), 404); return
        ocr = self.server.ocr
        self._write(dict(service="owoDE.formula-calculator", eval_ready=self.server.math.available(),
                         ocr_ready=bool(ocr and ocr.available()), eval_error=self.server.math.error,
                         ocr_error=ocr.error if ocr else "OCR 已关闭，可继续手动输入公式。"))

    def do_POST(self):
        if not self.authorized(): return
        if self.path not in ("/eval_latex", "/recognize_and_eval"):
            self._write(result(error="接口不存在。"), 404); return
        if self.headers.get("Content-Type", "").split(";", 1)[0].strip() != "application/json":
            self._write(result(error="需要 application/json 请求。"), 415); return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= MAX_BODY: raise ValueError("请求大小无效。")
            payload = json.loads(self.rfile.read(length))
            if not isinstance(payload, dict): raise ValueError("请求必须是 JSON 对象。")
            latex, ocr_ms = payload.get("latex"), None
            if self.path == "/recognize_and_eval":
                path = payload.get("image_path")
                if not isinstance(path, str) or len(path) > 4096: raise ValueError("图片路径无效。")
                if not self.server.ocr: raise ValueError("OCR 已关闭。")
                recognized = self.server.ocr.run(path)
                if not recognized["ok"]: self._write(recognized); return
                latex, ocr_ms = recognized["latex"], recognized.get("ocr_ms")
            if not isinstance(latex, str): raise ValueError("latex 必须是字符串。")
            answer = self.server.math.run(latex)
            answer["latex"] = latex
            if ocr_ms is not None: answer["ocr_ms"] = ocr_ms
            self._write(answer)
        except (ValueError, UnicodeError, OSError) as exc:
            self._write(result(error=str(exc)[:400]), 400)
        except Exception as exc:
            self._write(result(error=f"计算失败：{type(exc).__name__}: {str(exc)[:300]}"), 500)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=18492)
    parser.add_argument("--model-dir", type=Path, default=Path(__file__).parent / "models")
    parser.add_argument("--image-root", type=Path)
    parser.add_argument("--no-ocr", action="store_true", help="Run manual formula evaluation without loading OCR")
    args = parser.parse_args()
    import sys
    if not (3, 10) <= sys.version_info[:2] < (3, 13):
        parser.error("Use Python 3.10–3.12: the pinned OCR/ANTLR packages do not support Python 3.13+.")
    if not 0 <= args.port <= 65535: parser.error("Invalid port")
    server = CalcServer(args.port, os.environ.get("OWODE_CALC_TOKEN", ""), args.model_dir, args.image_root, not args.no_ocr)
    def stop(*_): threading.Thread(target=server.shutdown, daemon=True).start()
    signal.signal(signal.SIGTERM, stop)
    signal.signal(signal.SIGINT, stop)
    print("OWODE_CALC " + json.dumps({"event": "listening", "port": server.server_port}), flush=True)
    try: server.serve_forever(poll_interval=0.1)
    finally: server.server_close()


if __name__ == "__main__":
    mp.freeze_support()
    main()
