"""The store: every file's content under its own hash, outside the checkout (CITY_STORE, default ~/city-store).

  objects/ab/abcd...    contents, read-only
  actions/<key>.json    what a step made, found by the hash of everything that went into it
  bakes/<id>.json       finished bakes (bakes.py)
  current/<map>         the ID of the bake in use
  last/<map>.json       the keys of the last run, only to say why something runs again
  tmp/                  work in progress
  files.db              hashes of files seen before, by path, size, time and inode

A tree is a set of files: {path in the set: hash}. Files outside the store are remembered with where they lie. The list itself is
kept as an object under the tree's own hash, so a record that names a tree can always be opened to its files (bake trace).
"""
import contextlib, ctypes, fcntl, hashlib, json, os, shutil, sqlite3, sys, tempfile, time

YOUNG = 2.0   # s: a file changed this recently may change again within the clock's grain, so its hash is not remembered


class Damaged(Exception):
    pass


def digest(data):
    return hashlib.sha256(data).hexdigest()


def plain(o):
    return json.dumps(o, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()


def hash_json(o):
    return digest(plain(o))


class Tree:
    def __init__(self, files=None, origin=None):
        self.files = dict(sorted((files or {}).items()))
        self.origin = origin or {}   # path in the set -> where it lies, for files outside the store

    @property
    def hash(self):
        return hash_json(self.files)


def _cloner():
    """macOS: a copy that takes no space and no time"""
    if sys.platform != "darwin":
        return None
    f = ctypes.CDLL(None, use_errno=True).clonefile
    f.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32]
    return f


_clone = _cloner()


def copy(src, dst):
    if not (_clone and _clone(os.fsencode(src), os.fsencode(dst), 0) == 0):
        shutil.copyfile(src, dst)


class Store:
    def __init__(self, root=None):
        self.root = os.path.realpath(root or os.environ.get("CITY_STORE") or os.path.expanduser("~/city-store"))
        for d in ("objects", "actions", "bakes", "current", "last", "tmp"):
            os.makedirs(self.path(d), exist_ok=True)
        self.db = sqlite3.connect(self.path("files.db"), timeout=30, isolation_level=None)
        self.db.execute("pragma journal_mode=wal")
        self.db.execute("create table if not exists files (path text primary key, size int, time int, inode int, hash text)")

    def path(self, *parts):
        return os.path.join(self.root, *parts)

    @contextlib.contextmanager
    def lock(self, alone=False):
        """Bakes may run side by side; cleaning needs the store for itself."""
        with open(self.path("lock"), "w") as f:
            try:
                fcntl.flock(f, (fcntl.LOCK_EX if alone else fcntl.LOCK_SH) | fcntl.LOCK_NB)
            except BlockingIOError:
                raise SystemExit("the store is in use by another bake" if alone else "the store is being cleaned; try again in a moment")
            yield

    # contents

    def hash_file(self, path):
        st = os.stat(path)
        seen = (st.st_size, st.st_mtime_ns, st.st_ino)
        row = self.db.execute("select size, time, inode, hash from files where path = ?", (path,)).fetchone()
        if row and row[:3] == seen:
            return row[3]
        with open(path, "rb") as f:
            h = hashlib.file_digest(f, "sha256").hexdigest()
        if time.time() - st.st_mtime > YOUNG:
            self.db.execute("insert or replace into files values (?, ?, ?, ?, ?)", (path, *seen, h))
        return h

    def object(self, h):
        return self.path("objects", h[:2], h)

    def has(self, h):
        """A damaged file counts as missing."""
        p = self.object(h)
        return os.path.isfile(p) and self.hash_file(p) == h

    def put(self, path):
        with open(path, "rb") as f:
            h = hashlib.file_digest(f, "sha256").hexdigest()
        if not self.has(h):
            tmp = tempfile.mktemp(dir=self.path("tmp"))
            copy(path, tmp)
            os.chmod(tmp, 0o444)
            os.makedirs(os.path.dirname(self.object(h)), exist_ok=True)
            os.replace(tmp, self.object(h))
        return h

    def keep(self, tree, contents=False):
        """the list of a tree, and with `contents` its files too (small ones only: code and hand-written data)"""
        if contents:
            for p in tree.origin.values():
                self.put(p)
        if not self.has(tree.hash):
            tmp = tempfile.mktemp(dir=self.path("tmp"))
            with open(tmp, "wb") as f:
                f.write(plain(tree.files))
            self.put(tmp)
            os.remove(tmp)
        return tree.hash

    def tree(self, h):
        if not self.has(h):
            raise Damaged(f"the list {h[:12]} is missing from the store or damaged")
        with open(self.object(h), encoding="utf-8") as f:
            return json.load(f)

    def lay_out(self, tree, folder):
        """The files of a tree as copies in a folder: a step may scribble on them and harms nothing."""
        made = set()
        for name, h in tree.files.items():
            src, dst = tree.origin.get(name) or self.object(h), os.path.join(folder, name)
            if name not in tree.origin and not self.has(h):
                raise Damaged(f"{name} ({h[:12]}) is missing from the store or damaged")
            if (d := os.path.dirname(dst)) not in made:
                os.makedirs(d, exist_ok=True)
                made.add(d)
            copy(src, dst)
            os.chmod(dst, 0o644)
            if name in tree.origin and self.hash_file(src) != h:
                raise Damaged(f"{src} changed while the bake was reading it: run it again")
        os.makedirs(folder, exist_ok=True)

    # records

    def read(self, *parts):
        try:
            with open(self.path(*parts), encoding="utf-8") as f:
                return json.load(f)
        except FileNotFoundError:
            return None

    def write(self, o, *parts):
        """Whole or not at all: a crash leaves the old file."""
        tmp = tempfile.mktemp(dir=self.path("tmp"))
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(o, f, ensure_ascii=False, indent=1)
        os.replace(tmp, self.path(*parts))

    def action(self, key):
        """What was made with this key, if all of it is still there and whole."""
        a = self.read("actions", key + ".json")
        return a if a and all(self.has(h) for h in a["files"].values()) else None
