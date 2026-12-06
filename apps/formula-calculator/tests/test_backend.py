# SPDX-License-Identifier: GPL-3.0-or-later
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest
import urllib.error
import urllib.request

BACKEND = Path(__file__).resolve().parents[1] / "backend"
sys.path.insert(0, str(BACKEND))
from calc_server import evaluate_formula, prepare_image


class FormulaTests(unittest.TestCase):
    def test_exact_decimal_algebra_and_calculus(self):
        cases = [(r"\frac{1}{2}+\sqrt{9}", r"\frac{7}{2}"),
                 (r"x+x", "2 x"), (r"\int_0^1 x^2 dx", r"\frac{1}{3}"),
                 (r"\frac{d}{dx}x^3", "3 x^{2}")]
        for expression, exact in cases:
            with self.subTest(expression=expression):
                answer = evaluate_formula(expression)
                self.assertTrue(answer["ok"])
                self.assertEqual(answer["exact"], exact)
        self.assertEqual(evaluate_formula(cases[0][0])["approx"], "3.5")
        self.assertIn("C", evaluate_formula(r"\int x^2 dx")["exact"])
        self.assertIn("2, 3", evaluate_formula("x^2-5x+6=0")["exact"])
        self.assertEqual(evaluate_formula("x^2+1=0")["pretty"], "{-ⅈ, ⅈ}")

    def test_invalid_and_resource_bounds(self):
        for expression in ("2+", "", "1/0", "x=1=2", "2^999999", "9" * 257, r"\unknown{x}", "__import__('os')"):
            with self.subTest(expression=expression[:30]):
                with self.assertRaises(Exception): evaluate_formula(expression)
        self.assertEqual(evaluate_formula("6*7")["exact"], "42")

    def test_image_white_flatten_crop_and_padding(self):
        from PIL import Image, ImageDraw
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "ink.png"
            image = Image.new("RGBA", (220, 140), (0, 0, 0, 0))
            ImageDraw.Draw(image).rectangle((70, 50, 109, 69), fill="black")
            image.save(file)
            processed = prepare_image(file, directory)
            self.assertEqual(processed.size, (88, 68))
            self.assertEqual(processed.getpixel((0, 0)), (255, 255, 255))
            self.assertEqual(processed.getpixel((24, 24)), (0, 0, 0))
            Image.new("RGB", (30, 30), "white").save(file)
            with self.assertRaises(ValueError): prepare_image(file, directory)
            with self.assertRaises(ValueError): prepare_image(file, Path(directory) / "other")


class HttpTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.token = "test-owned-calculator-session"
        cls.process = subprocess.Popen([sys.executable, str(BACKEND / "calc_server.py"), "--port", "0", "--no-ocr"],
                                       env=dict(os.environ, OWODE_CALC_TOKEN=cls.token), stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        line = cls.process.stdout.readline()
        cls.port = json.loads(line.split(" ", 1)[1])["port"]
        deadline = time.monotonic() + 20
        while time.monotonic() < deadline:
            if cls.request("/health")[1]["eval_ready"]: return
            time.sleep(.1)
        raise RuntimeError("Math worker did not start")

    @classmethod
    def tearDownClass(cls):
        cls.process.terminate()
        cls.process.wait(timeout=8)
        cls.process.stdout.close(); cls.process.stderr.close()

    @classmethod
    def request(cls, path, data=None, token=True, origin=None, raw=None):
        headers = {"Content-Type": "application/json"}
        if token: headers["Authorization"] = "Bearer " + cls.token
        if origin: headers["Origin"] = origin
        request = urllib.request.Request(f"http://127.0.0.1:{cls.port}{path}",
                                         data=raw if raw is not None else json.dumps(data).encode() if data is not None else None,
                                         headers=headers)
        try: response = urllib.request.urlopen(request, timeout=20)
        except urllib.error.HTTPError as error: response = error
        with response: return response.status, json.load(response)

    def test_auth_origin_validation_and_recovery(self):
        self.assertEqual(self.request("/health", token=False)[0], 401)
        self.assertEqual(self.request("/health", origin="https://example.org")[0], 403)
        self.assertEqual(self.request("/eval_latex", raw=b"not-json")[0], 400)
        self.assertFalse(self.request("/eval_latex", {"latex": "2+"})[1]["ok"])
        answer = self.request("/eval_latex", {"latex": r"\frac{1}{2}+\sqrt{9}"})[1]
        self.assertTrue(answer["ok"], answer)
        self.assertEqual((answer["exact"], answer["approx"]), (r"\frac{7}{2}", "3.5"))
        self.assertFalse(self.request("/recognize_and_eval", {"image_path": "/tmp/not-existing.png"})[1]["ok"])
        self.assertTrue(self.request("/eval_latex", {"latex": "6*7"})[1]["ok"])


if __name__ == "__main__": unittest.main()
