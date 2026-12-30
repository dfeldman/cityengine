#!/usr/bin/env python3
"""The game's binaries, kept by assetmgr and not by Git (docs/archive/plans/bake-refactor/BINARIES.md).

  binaries.py lay [--to DIR] [INDEX...]   puts what the indexes list where `assetmgr upload` looks for it, DIR/assets/<folder>/<name>
                                          (default DIR: this checkout), as clones, from its place in the game or in a kit
  binaries.py leaving [-0]                the tracked files that `assetmgr restore` can bring back: what may leave Git. Exit 1, with
                                          the names on stderr, when a tracked binary is in no index or differs from it

INDEX is a name without "cityengine-"; without one, all those of INDEXES. Deletes nothing and uploads nothing.
"""
import glob, hashlib, json, os, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KITS = {"assetkit": os.environ.get("ASSETKIT_DIR") or os.path.expanduser("~/assetkit"), "avatarkit": os.environ.get("AVATARKIT_DIR") or os.path.expanduser("~/avatarkit")}
GAME = "atlases cars city-tables food greens kiosks-posters murals people props shop-rooms sound-banks splash statues-own surfaces".split()   # needed to build and play
REFERENCE = "leftovers ref-docs ref-benchmark ref-plans".split()                                                                     # no game reads them
KIT_COPIES = "nature-copies statues-webp".split()                                                                                    # lie in a kit, were never tracked here (so do the statues of statues-own; its masks.bin is here)
INDEXES = GAME + REFERENCE + KIT_COPIES
STAYS = {"runtime/engine/third_party/fonts/OpenSans-ExtraBold.ttf", "runtime/engine/third_party/fonts/OpenSans-SemiBold.ttf"}   # third-party source code's fonts, OFL.txt beside them
BINARY = {".jpg", ".jpeg", ".png", ".webp", ".bin", ".tif", ".glb", ".bank", ".ttf", ".otf", ".ktx2", ".ogg", ".wav", ".mp3", ".gif", ".pdf", ".zip", ".gz", ".mp4"}


def sha(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def entries(names):
    """(folder, asset, file) of every file in these indexes"""
    for n in names:
        with open(os.path.join(REPO, "indexes", f"asset-index-cityengine-{n}.json"), encoding="utf-8") as f:
            d = json.load(f)
        for a in d["assets"]:
            for x in a["assetFiles"]:
                yield a.get("folder") or d["defaults"].get("folder", ""), a, x


def places(a, x):
    if p := x.get("localPath"):
        yield os.path.join(REPO, p)
    e = a.get("extra", {}).get("cityengine", {})
    if e.get("kit") in KITS and e.get("kitPath"):
        yield from sorted(glob.glob(os.path.join(KITS[e["kit"]], e["kitPath"])))


def lay(names, to):
    there = laid = 0
    lost = []
    for folder, a, x in entries(names):
        dst = os.path.join(to, "assets", folder, x["filename"])
        if os.path.exists(dst) and sha(dst) == x["hash"]:
            there += 1
            continue
        src = next((p for p in places(a, x) if os.path.isfile(p) and os.path.getsize(p) == x["size"] and sha(p) == x["hash"]), None)
        if not src:
            lost.append(f"{a['id']}: {x['filename']}")
            continue
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        subprocess.run(["cp", *(["-c"] if sys.platform == "darwin" else ["--reflink=auto"]), src, dst], check=True)
        laid += 1
    print(f"{laid} laid, {there} there already, {len(lost)} not found with the right hash")
    for l in lost[:30]:
        print("  " + l)
    return 1 if lost else 0


def leaving(end):
    want = {x["localPath"]: x["hash"] for _, _, x in entries(INDEXES) if x.get("localPath")}
    bad = []
    for row in subprocess.run(["git", "ls-tree", "-r", "-z", "HEAD"], cwd=REPO, capture_output=True, check=True).stdout.decode().split("\0"):
        if not row:
            continue
        what, p = row.split("\t", 1)
        mode, kind, blob = what.split()
        if kind != "blob" or mode == "120000" or p in STAYS or not (p in want or os.path.splitext(p)[1].lower() in BINARY):
            continue
        body = subprocess.run(["git", "cat-file", "blob", blob], cwd=REPO, capture_output=True, check=True).stdout
        if p not in want:
            bad.append(p + ": in no index")
        elif hashlib.sha256(body).hexdigest() != want[p]:
            bad.append(p + ": the index has other contents")
        else:
            sys.stdout.write(p + end)
    for b in bad:
        print(b, file=sys.stderr)
    return 1 if bad else 0


if __name__ == "__main__":
    args = sys.argv[1:]
    if args[:1] == ["lay"]:
        to = REPO
        if "--to" in args:
            i = args.index("--to")
            to = os.path.abspath(args[i + 1])
            del args[i:i + 2]
        if bad := [a for a in args[1:] if a not in INDEXES]:
            raise SystemExit(f"no such index: {' '.join(bad)}; there are {' '.join(INDEXES)}")
        sys.exit(lay(args[1:] or INDEXES, to))
    if args[:1] == ["leaving"]:
        sys.exit(leaving("\0" if "-0" in args else "\n"))
    raise SystemExit(__doc__)
