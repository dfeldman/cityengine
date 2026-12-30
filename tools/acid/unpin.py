#!/usr/bin/env python3
"""Takes AcidCity1's own files out of the pinned sources, so that the city can be made again at the same place.

    unpin.py [--write] [--city=acidcity1]     without --write it only says what would go. make.py and make2.py (acidcity2) call it before they pin

osm, terrain-tiles: shared by all cities. Only paths under the city's name leave the snapshot in use; every other path must keep its hash.
osm-area-<city>: ours alone. All its snapshots go, with their lists in sources/trees.
The contents stay in the store (old bakes name them); only the lists change.
"""
import os, sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__))))
sys.dont_write_bytecode = True; sys.path.insert(0, os.path.join(REPO, "bakery", "runner"))
import store as stores
from recipes import load
from sources import Sources

SHARED = ("osm", "terrain-tiles"); CITIES = ("acidcity1", "acidcity2")       # (invented ones only: a real city's downloads are never taken out)


def shared(src, name, write, city):
    for _ in range(5):                       # (again, if another session wrote the file meanwhile)
        path = src.path(name); src._read.pop(name, None)
        with open(path, "rb") as f: before = f.read()
        o = load(path); shot = o["use"]; s = o["snapshots"][shot]; old = src.files(name, shot)
        gone = {p: h for p, h in old.items() if p.startswith(city + "/")}
        new = {p: h for p, h in old.items() if p not in gone}
        others = {p: h for p, h in old.items() if p.split("/")[0] != city}
        size = sum(os.path.getsize(src.store.object(h)) for h in new.values())
        away = sum(os.path.getsize(src.store.object(h)) for h in gone.values())
        if new != others or len(new) + len(gone) != s["files"] or size + away != s["bytes"]:
            raise SystemExit(f"{name}@{shot}: the list and its counts do not agree. Nothing was changed")
        print(f"{name}@{shot}: {len(gone)} files of {city} go ({away} bytes), {len(new)} of other cities stay" + ("" if write else " (dry run)"))
        if not gone or not write: return
        tree = src.store.put_json(new, kept=True)
        if src.store.tree(tree) != others: raise SystemExit(f"{name}: the new list reads back differently. Nothing was changed")
        s.update(tree=tree, files=len(new), bytes=size)
        with open(path, "rb") as f: same = f.read() == before
        if same:
            stores.save(path, o); src._read.pop(name, None); src.note_tree(name, shot)
            return
    raise SystemExit(f"{path} keeps changing: another session is writing it. Try again")


def area(src, write, city):
    AREA = f"osm-area-{city}"; path = src.path(AREA)
    if not os.path.exists(path): return
    o = load(path); shots = o.pop("snapshots", {}); o.pop("use", None)
    print(f"{AREA}: {len(shots)} snapshots go" + ("" if write else " (dry run)"))
    if not write: return
    stores.save(path, o); src._read.pop(AREA, None)
    for shot in shots:
        if os.path.exists(p := src.tree_path(AREA, shot)): os.remove(p)


def unpin(write=True, city="acidcity1"):
    if city not in CITIES: raise SystemExit(f"{city} is none of {CITIES}")
    src = Sources(stores.Store(), REPO)
    for name in SHARED: shared(src, name, write, city)
    area(src, write, city)


if __name__ == "__main__": unpin("--write" in sys.argv, next((a[7:] for a in sys.argv if a.startswith("--city=")), "acidcity1"))
