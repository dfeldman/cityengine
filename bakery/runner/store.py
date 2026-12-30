"""The store: every file's content under its own hash, outside the checkout (CITY_STORE, default ~/city-store).

  objects/ab/abcd...    contents, read-only: what steps made, code, lists
  kept/ab/abcd...       contents that no bake can make again: sources and made assets. Nothing here is ever deleted
  actions/<key>.json    what a step made, found by the hash of everything that went into it
  bakes/<id>.json       finished bakes (bakes.py)
  current/<map>         the ID of the bake in use
  last/<map>.json       the keys of the last run, only to say why something runs again
  known/<key>.json      files that a step with "reuses" made before, whatever it read then (engine.py)
  used/, replaced/      what `bake use` put into a checkout, and what was there before (use.py)
  tmp/                  work in progress
  files.db              hashes of files seen before, by path, size, time and inode

A tree is a set of files: {path in the set: hash}. Files outside the store are remembered with where they lie. The list itself is
kept as an object under the tree's own hash, so a record that names a tree can always be opened to its files (bake trace).
"""
import contextlib, ctypes, fcntl, hashlib, json, os, shutil, sqlite3, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor

YOUNG = 2.0   # s: a file changed this recently may change again within the clock's grain, so its hash is not remembered


class Damaged(Exception):
    pass


def read_hash(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def digest(data):
    return hashlib.sha256(data).hexdigest()


def entry(table, name):
    """one entry of a table as the bytes of a file of its own, or nothing (in the order of the table: a palette is a list)"""
    with open(table, encoding="utf-8") as f:
        o = json.load(f)
    return json.dumps(o[name], ensure_ascii=False, separators=(",", ":")).encode() if name in o else None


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


def clone(src, dst):
    """a file or a whole folder; False where the disk cannot do it"""
    return bool(_clone) and _clone(os.fsencode(src), os.fsencode(dst), 0) == 0


def stamp(path):
    st = os.stat(path)
    return st.st_size, st.st_mtime_ns, st.st_ino


def side_by_side(work, items):
    if len(items) < 8:
        return [work(i) for i in items]
    with ThreadPoolExecutor() as pool:
        return list(pool.map(work, items))


def save(path, o):
    """JSON for people, beside its place first and then moved there: whole or not at all"""
    tmp = f"{path}.{os.getpid()}.tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        f.write(json.dumps(o, ensure_ascii=False, indent=2) + "\n")
    os.replace(tmp, path)


def copy(src, dst):
    if not clone(src, dst):
        shutil.copyfile(src, dst)


class Store:
    def __init__(self, root=None):
        self.root = os.path.realpath(root or os.environ.get("CITY_STORE") or os.path.expanduser("~/city-store"))
        for d in ("objects", "kept", "actions", "bakes", "current", "last", "known", "used", "replaced", "tmp"):
            os.makedirs(self.path(d), exist_ok=True)
        self.db = sqlite3.connect(self.path("files.db"), timeout=30, isolation_level=None)
        self.db.execute("pragma journal_mode=wal")
        self.db.execute("pragma synchronous=normal")   # (only a memory of hashes: a power cut may take the last ones)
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
        return self.hash_files([path])[path]

    def hash_files(self, paths):
        """{path: hash}. A file is read only if its size, time or inode is not what it was; many at once go side by side."""
        out, new = {}, []
        for path in paths:
            seen = stamp(path)
            row = self.db.execute("select size, time, inode, hash from files where path = ?", (path,)).fetchone()
            if row and row[:3] == seen:
                out[path] = row[3]
            else:
                new.append((path, seen))
        for (path, seen), h in zip(new, side_by_side(read_hash, [p for p, _ in new])):
            out[path] = h
            if time.time() - seen[1] / 1e9 > YOUNG:
                self.remember(path, seen, h)
        return out

    def remember(self, path, seen, h):
        self.db.execute("insert or replace into files values (?, ?, ?, ?, ?)", (path, *seen, h))

    @contextlib.contextmanager
    def many(self):
        """one transaction for thousands of small writes to files.db"""
        self.db.execute("begin")
        try:
            yield
        finally:
            self.db.execute("commit")

    def object(self, h):
        """where a content lies, or would lie"""
        kept = self.path("kept", h[:2], h)
        return kept if os.path.isfile(kept) else self.path("objects", h[:2], h)

    def has(self, h):
        """A damaged file counts as missing."""
        p = self.object(h)
        return os.path.isfile(p) and self.hash_file(p) == h

    def is_kept(self, h):
        return self.has(h) and self.object(h) == self.path("kept", h[:2], h)

    def put(self, path, kept=False, known=None):
        """Takes a file's content into the store; `kept`: for good. `known`: the hash the caller goes by."""
        seen = stamp(path)
        h = self.hash_file(path) if known else read_hash(path)
        if known and h != known:
            raise Damaged(f"{path} changed while it was read: try again")
        there = self.has(h)
        dst = self.path("kept", h[:2], h) if kept else self.object(h)
        if there and self.object(h) == dst:
            return h
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if there:   # a step made it before: it moves, so that it is not there twice
            os.replace(self.object(h), dst)
            return h
        tmp = tempfile.mktemp(dir=self.path("tmp"))
        cloned = clone(path, tmp)
        if not cloned:
            shutil.copyfile(path, tmp)
        if stamp(path) != seen:
            os.remove(tmp)
            raise Damaged(f"{path} changed while it was read: try again")
        os.chmod(tmp, 0o444)
        os.replace(tmp, dst)
        if cloned:
            self.remember(dst, stamp(dst), h)
        return h

    def put_json(self, o, kept=False):
        return self.put_bytes(plain(o), kept)

    def put_bytes(self, b, kept=False):
        tmp = tempfile.mktemp(dir=self.path("tmp"))
        with open(tmp, "wb") as f:
            f.write(b)
        try:
            return self.put(tmp, kept)
        finally:
            os.remove(tmp)

    def keep(self, tree, contents=None):
        """the list of a tree, and its files that lie in the folder `contents` (small ones only: code and hand-written data)"""
        for name, p in tree.origin.items():
            if contents and p.startswith(contents + os.sep) and not self.has(tree.files[name]):
                self.put(p)
        return tree.hash if self.has(tree.hash) else self.put_json(tree.files)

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
