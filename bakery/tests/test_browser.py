#!/usr/bin/env python3
"""Steps that draw in a browser, and indexes of a kit beside the checkout: python3 bakery/tests/test_browser.py (a second, no browser is started)"""
import json, os, struct, subprocess, sys, tempfile, unittest

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(BAKERY, "runner"))
import assets, browser


def font(name, weight):
    """no outlines, only what says which font it is"""
    text = name.encode("utf-16-be")
    parts = {b"OS/2": struct.pack(">HhHH", 0, 0, weight, 5), b"head": bytes(44) + struct.pack(">H", 0) + bytes(8),
             b"name": struct.pack(">HHH", 0, 1, 18) + struct.pack(">6H", 3, 1, 0x409, 1, len(text), 0) + text}
    head, body, at = struct.pack(">IHHHH", 0x10000, len(parts), 0, 0, 0), b"", 12 + 16 * len(parts)
    for tag, data in parts.items():
        head += tag + struct.pack(">III", 0, at + len(body), len(data))
        body += data + bytes(-len(data) % 4)
    return head + body


def collection(*fonts):
    at, places, moved = 12 + 4 * len(fonts), [], b""
    for f in fonts:
        places.append(at + len(moved))
        b, n = bytearray(f), struct.unpack(">H", f[4:6])[0]
        for i in range(n):
            o = 12 + 16 * i + 8
            b[o:o + 4] = struct.pack(">I", struct.unpack(">I", b[o:o + 4])[0] + places[-1])
        moved += b
    return b"ttcf" + struct.pack(">II", 0x10000, len(fonts)) + b"".join(struct.pack(">I", p) for p in places) + moved


class Browser(unittest.TestCase):
    def test_declared(self):
        self.assertIsNone(browser.faults({}))
        self.assertIsNone(browser.faults({"browser": "chromium-headless-shell", "packages": ["playwright"]}))
        self.assertIn("playwright", browser.faults({"browser": "chromium-headless-shell"}))
        self.assertIn("must be", browser.faults({"browser": "firefox", "packages": ["playwright"]}))

    def test_every_font_of_a_collection(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "two.ttc")
            with open(path, "wb") as f:
                f.write(collection(font("Thin One", 200), font("Fat One", 900)))
            code = "const {faces} = await import(process.argv[1]); const {readFileSync} = await import('node:fs'); console.log(JSON.stringify(faces(readFileSync(process.argv[2])).map((f) => [f.family, f.weight, f.stretch, faces(f.bytes)[0].family])))"
            said = subprocess.run(["node", "--input-type=module", "-e", code, os.path.join(BAKERY, "lib", "font-files.mjs"), path], capture_output=True, text=True)
        self.assertEqual(json.loads(said.stdout or said.stderr), [["Thin One", 200, "100%", "Thin One"], ["Fat One", 900, "100%", "Fat One"]])


class Kits(unittest.TestCase):
    def test_a_kit_beside_the_checkout(self):
        with tempfile.TemporaryDirectory() as d:
            repo, kit = os.path.join(d, "game"), os.path.join(d, "assetkit")
            os.makedirs(repo), os.makedirs(os.path.join(kit, "indexes"))
            with open(os.path.join(kit, "indexes", "asset-index-x.json"), "w", encoding="utf-8") as f:
                json.dump({"format": "assetmgr-index/1", "name": "x", "assets": [{"id": "a"}]}, f)
            before = os.environ.pop("ASSETKIT_DIR", None)
            try:
                found = assets.Assets(None, repo)
                self.assertEqual(found.index("x"), {"a": {"id": "a"}})
                with self.assertRaises(SystemExit):
                    found.index("y")
            finally:
                if before:
                    os.environ["ASSETKIT_DIR"] = before


if __name__ == "__main__":
    unittest.main()
