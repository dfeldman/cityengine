#!/usr/bin/env python3
"""Tests of `bake source fetch`, with a folder as the bucket: python3 bakery/tests/test_fetch.py"""
import gzip, hashlib, io, json, os, shutil, sys, tarfile, tempfile, unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "runner"))
import fetch, sources, store

TEST_KEY = "ab" * 32   # of this test only
SECRET, SEALED = b"a secret\n", bytes.fromhex(   # sealed by assetmgr with that key
    "414d534c016b5701f2b7afe495d4c10770b7ade8bfd9f53482299e6858909d688b6f6f37af90e24f1a3d17b09a6a")


def sha(b):
    return hashlib.sha256(b).hexdigest()


class Bucket(unittest.TestCase):
    """a checkout whose source `things` was pinned on another machine: only its list came along"""

    def setUp(self):
        self.repo = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.repo)
        quiet = mock.patch.dict(os.environ, {"ASSETMGR_ENV_FILE": ""})
        quiet.start()
        self.addCleanup(quiet.stop)
        os.environ.pop(fetch.KEY, None)
        for d in ("bucket", "indexes", "bakery/sources"):
            os.makedirs(os.path.join(self.repo, d))
        self.write("assetmgr.config.json", {"store": {"type": "fs", "path": "bucket"}})
        self.write("bakery/sources/things.json", {"name": "things", "maker": "A", "license": "CC0-1.0", "url": "https://a.org", "redistribute": True})
        self.contents = {"a.txt": b"alpha", "deep/b.txt": b"beta", "c.txt": SECRET}
        for p, b in self.contents.items():
            self.write("elsewhere/" + p, b)
        there = self.shop("first")
        sources.Sources(there, self.repo).add("things", "1", [self.repo + "/elsewhere/" + p for p in ("a.txt", "deep", "c.txt")])
        self.contents = {"a.txt": b"alpha", "b.txt": b"beta", "c.txt": SECRET}
        self.store, self.lines = self.shop("second"), []

    def shop(self, name):
        s = store.Store(os.path.join(self.repo, name))
        self.addCleanup(s.db.close)
        return s

    def write(self, path, o):
        full = os.path.join(self.repo, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as f:
            f.write(o if isinstance(o, bytes) else json.dumps(o).encode())

    def file(self, content, stored=None, **more):
        name = more.get("sealedName") or f"asset-{sha(content)[:10]}.bin"
        self.write("bucket/" + name, content if stored is None else stored)
        return {"filename": f"asset-{sha(content)[:10]}.bin", "hash": sha(content), **more}

    def index(self, *assets):
        self.write("indexes/asset-index-x.json", {"assets": [{"id": str(i), **a} for i, a in enumerate(assets)]})

    def fetch(self):
        self.lines = []
        return fetch.Fetch(sources.Sources(self.store, self.repo), self.lines.append).source("things")

    def held(self):
        return [p for p, b in self.contents.items() if self.store.is_kept(sha(b))]

    def test_plain_and_elsewhere(self):
        self.file(b"beta")
        self.index({"assetFiles": [self.file(b"alpha"), self.file(SECRET)],
                    "extra": {"cityengine": {"elsewhere": {sha(b"beta"): f"asset-{sha(b'beta')[:10]}.bin"}}}})
        self.assertEqual(self.fetch(), 0)
        self.assertEqual(self.held(), ["a.txt", "b.txt", "c.txt"])
        self.assertIn("3 fetched, 0 missing", self.lines[0])
        self.assertEqual(self.fetch(), 0)
        self.assertIn("0 fetched", self.lines[0])

    def test_archive(self):
        b = io.BytesIO()
        with gzip.GzipFile("", "wb", fileobj=b, mtime=0) as z, tarfile.open(fileobj=z, mode="w") as tar:
            for p, c in {**self.contents, "c.txt": b"not what the list says"}.items():
                m = tarfile.TarInfo(p)
                m.size = len(c)
                tar.addfile(m, io.BytesIO(c))
        self.index({"assetFiles": [self.file(b.getvalue())], "extra": {"cityengine": {"source": "things", "snapshot": "1", "archive": "tar.gz"}}})
        self.assertEqual(self.fetch(), 1)
        self.assertEqual(self.held(), ["a.txt", "b.txt"])
        self.assertIn("c.txt", self.lines[-1])

    def test_sealed(self):
        self.index({"assetFiles": [self.file(b"alpha"), self.file(b"beta")]},
                   {"sealed": True, "assetFiles": [self.file(SECRET, SEALED, sealedName="sealed-" + "0" * 32 + ".bin")]})
        self.assertEqual(self.fetch(), 1)
        self.assertEqual(self.held(), ["a.txt", "b.txt"])
        self.assertIn(fetch.KEY, self.lines[-1])
        self.assertIn("c.txt", self.lines[-1])
        self.write(".env", f"X=1\n{fetch.KEY}={'cd' * 32}\n".encode())
        self.assertEqual(self.fetch(), 1)
        self.assertIn("another key", self.lines[-1])
        self.write(".env", f"X=1\n{fetch.KEY}={TEST_KEY}\n".encode())
        self.assertEqual(self.fetch(), 0)
        self.assertEqual(self.held(), ["a.txt", "b.txt", "c.txt"])
        self.assertNotIn(TEST_KEY, "".join(self.lines))

    def test_wrong_content_is_not_taken(self):
        self.index({"assetFiles": [self.file(b"alpha", b"ALPHA"), self.file(b"beta")]})
        self.assertEqual(self.fetch(), 1)
        self.assertEqual(self.held(), ["b.txt"])
        self.assertIn("another content", " ".join(self.lines))

    def test_changed_list_is_not_believed(self):
        self.write("bakery/sources/trees/things@1.json", {"a.txt": sha(b"evil")})
        self.index()
        with self.assertRaises(SystemExit):
            self.fetch()


if __name__ == "__main__":
    unittest.main()
