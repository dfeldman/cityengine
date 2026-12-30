"""Zip files that are the same, byte for byte, whenever their contents are: entries in the order given, one fixed date, fixed rights,
no clock. Written by hand because Python's zipfile notes the machine and its own version. No zip64, which the game does not read.
"""
import hashlib, os, struct, zlib
from concurrent.futures import ThreadPoolExecutor

DATE = (1 << 5 | 1)          # 1 January 1980, the first a zip can say; its time is 0
LEVEL = 6
UTF8 = 0x800                 # the names are UTF-8
STORED, DEFLATED = 0, 8
MOST_FILES, MOST_BYTES = 65534, 2**32 - 1
AT_ONCE = 32                 # files in memory


def digest(b):
    return hashlib.sha256(b).hexdigest()


def squeeze(data):
    c = zlib.compressobj(LEVEL, zlib.DEFLATED, -15)
    return c.compress(data) + c.flush()


class Zip:
    def __init__(self, path):
        self.f, self.rows, self.at = open(path, "wb"), [], 0

    def add(self, name, data, packed=None):
        """`packed`: the same data deflated; None stores it as it is"""
        how, body, n = STORED if packed is None else DEFLATED, data if packed is None else packed, name.encode()
        if self.at + len(body) + len(n) + 30 > MOST_BYTES or len(self.rows) >= MOST_FILES:
            raise SystemExit(f"{self.f.name}: over 4 GB or {MOST_FILES} files (no zip64: runtime/ASSETS.md)")
        head = struct.pack("<5H3I", 20, UTF8, how, 0, DATE, zlib.crc32(data), len(body), len(data))
        self.f.write(b"PK\3\4" + head + struct.pack("<2H", len(n), 0) + n + body)
        self.rows.append(b"PK\1\2" + struct.pack("<H", 3 << 8 | 20) + head + struct.pack("<5H2I", len(n), 0, 0, 0, 0, 0o100644 << 16, self.at) + n)
        self.at += 30 + len(n) + len(body)

    def close(self):
        table = b"".join(self.rows)
        if self.at + len(table) + 22 > MOST_BYTES:
            raise SystemExit(f"{self.f.name}: over 4 GB")
        self.f.write(table + b"PK\5\6" + struct.pack("<4H2IH", 0, 0, len(self.rows), len(self.rows), len(table), self.at, 0))
        self.f.close()


def write(path, entries, last):
    """entries: [(name, file, whether to deflate it)]. `last(rows)` gets [[name, hash of the content, hash of it as packed]] and gives
    [(name, bytes)] to store at the end. Returns the rows."""
    def load(e):
        name, file, small = e
        with open(file, "rb") as f:
            data = f.read()
        packed = squeeze(data) if small else None
        return name, data, packed, digest(data), digest(data if packed is None else packed)
    z, rows = Zip(path), []
    with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        for i in range(0, len(entries), AT_ONCE):
            for name, data, packed, h, hp in pool.map(load, entries[i:i + AT_ONCE]):
                z.add(name, data, packed)
                rows.append([name, h, hp])
    for name, data in last(rows):
        z.add(name, data)
    z.close()
    return rows
