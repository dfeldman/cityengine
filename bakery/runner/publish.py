"""`bake publish`: lays what goes to the players into a folder that can be served or uploaded as it is.

Every file is named by its content but for a few heads (the index of the packs, the manifest of the web files), which say which
names belong together. A named file is written once and never again with other bytes; the heads come last, each in one move. So
a folder that is only half filled, or an upload that was cut off, still shows the old state, whole. Nothing is deleted: who
loaded the old head goes on finding its files.

Beside the folder comes FOLDER.tsv: name, content-type, content-encoding, cache-control, a line for each file of this bake, the
heads at the end. That is what an upload goes by.
"""
import json, os, re

import store as stores

SITE = "runtime/build/site/"   # what stands under it in a bake is published
NAMED = re.compile(r"(?:^|[/-])[0-9a-f]{16}\.[\w.]+$")
FOREVER, ASK = "public, max-age=31536000, immutable", "no-cache"
TYPES = {"zip": ("application/zip", ""), "json": ("application/json", "")}   # besides what a head says under "headers"


def split(bake):
    """({name: hash} of the named files, the same of the heads)"""
    all = {p[len(SITE):]: h for p, h in bake["files"].items() if p.startswith(SITE)}
    if not all:
        raise SystemExit(f"{bake['id']} has nothing to publish: no product of it goes to {SITE}")
    named = {p: h for p, h in all.items() if NAMED.search(p)}
    return named, {p: h for p, h in all.items() if p not in named}


def kept(head, h):
    """the name under which a head stays for good, for the way back"""
    stem, ext = os.path.splitext(head)
    return f"{stem}-{h[:16]}{ext}"


def headers(store, heads):
    """what each kind of file is sent as; {folder of a head: {ending: (type, encoding)}}"""
    out = {}
    for p, h in heads.items():
        with open(store.object(h), encoding="utf-8") as f:
            out[os.path.dirname(p)] = {**TYPES, **{e: tuple(x) for e, x in json.load(f).get("headers", {}).items()}}
    return out


def line(name, kinds, plain, cache):
    folder = max((d for d in kinds if name.startswith(d + "/") or not d), key=len, default=None)
    known = TYPES if plain or folder is None else kinds[folder]
    return "\t".join((name, *known.get(name.rsplit(".", 1)[1], ("application/octet-stream", "")), cache)) + "\n"


def put(store, h, full, once):
    """whole or not at all; `once`: never over a file that is there"""
    os.makedirs(os.path.dirname(full), exist_ok=True)
    tmp = f"{full}.{os.getpid()}.part"
    try:
        stores.copy(store.object(h), tmp)
        os.chmod(tmp, 0o644)
        os.utime(tmp)
        os.link(tmp, full) if once else os.replace(tmp, full)
    finally:
        if os.path.lexists(tmp):
            os.remove(tmp)


def publish(store, bake, folder):
    folder = os.path.abspath(folder)
    named, heads = split(bake)
    if lost := [p for p, h in {**named, **heads}.items() if not store.has(h)]:
        raise SystemExit(f"{len(lost)} files are no longer in the store: {', '.join(lost[:3])}. Bake it again")
    kinds = headers(store, heads)
    old_heads = {kept(p, h): h for p, h in heads.items()}
    named = {**named, **old_heads}
    there = {p: os.path.join(folder, p) for p in named if os.path.lexists(os.path.join(folder, p))}
    if wrong := [p for p, f in there.items() if os.path.islink(f) or not os.path.isfile(f) or stores.read_hash(f) != named[p]]:
        raise SystemExit(f"{len(wrong)} files in {folder} have the name of a content and are not that content: {', '.join(wrong[:3])}. "
                         "Nothing was changed. Damaged? Delete them and publish again")
    for p, h in named.items():
        if p not in there:
            put(store, h, os.path.join(folder, p), once=True)
    rows = [line(p, kinds, p in old_heads, FOREVER) for p in sorted(named)] + [line(p, kinds, True, ASK) for p in sorted(heads)]
    with open(folder + ".tsv.part", "w", encoding="utf-8") as f:
        f.writelines(rows)
    os.replace(folder + ".tsv.part", folder + ".tsv")
    for p, h in heads.items():
        put(store, h, os.path.join(folder, p), once=False)
    return {"new": len(named) - len(there), "same": len(there), "heads": sorted(heads)}
