"""Who made what a bake was made from: `bake credits`. Goes from the files of the game back through the steps to every source and made
asset, reads only the record of the bake, and lists the gaps: what has no maker, licence, date or address, and what nobody can tell.
What only a test read is not in the game and gets no credit.
"""
import bakes

OURS = "runtime/data/"   # written by hand for this project: needs no credit


def card(origin, o):
    """the same few fields for a source and an asset, and what is missing"""
    if origin.startswith("source:"):
        c = {"name": o.get("name"), "what": o.get("what"), "maker": o.get("maker"), "license": o.get("license"), "credit": o.get("credit"),
             "date": o.get("accessed"), "url": o.get("url"), "redistribute": o.get("redistribute")}
        own = None
    else:
        script = o.get("generator") if isinstance(o.get("generator"), dict) else {}
        own = o.get("aiTool") or script.get("script")
        c = {"name": o.get("name") or o.get("id"), "maker": o.get("artist"), "license": o.get("license"), "credit": o.get("attribution"),
             "date": o.get("downloadDate") or o.get("creationDate"), "url": o.get("sourceUrl") or o.get("clickUrl"),
             "aiTool": o.get("aiTool"), "aiModel": o.get("aiModel"), "aiSourceUrls": o.get("aiSourceUrls"), "generator": script.get("script")}
    gaps = [k for k in ("maker", "license", "date", "url") if not c[k] and not (k == "url" and own)]
    return {k: v for k, v in c.items() if v is not None}, gaps


def owner(name):
    """the source or asset an input belongs to, by its name in the record; None for a file of the checkout"""
    if name.startswith("source:"):
        return name.split("/")[0]
    return "/".join(name.split("/")[:2]) if name.startswith("asset:") else None


def credits(store, bake):
    """{"credits": {origin: card and number of files}, "gaps": [sentence], "ours": number of our own files}"""
    r = bakes.trace(store, bake)
    if r["origins"] is None:
        raise SystemExit(f"{r['id']} was made before origins were noted: bake it again")
    files = {}   # owner, or the folder of files without one: names
    ends = [slot for slot, s in r["steps"].items() if slot.split("/")[0] not in bake["intermediates"] and "result" not in s]
    for slot in bakes.behind(r, ends):
        s = r["steps"][slot]
        for name, prefixes in s["from"].items():
            for path, h in s["inputs"][name].items():
                for p in prefixes:
                    if r["inputs"].get(p + path) == h:
                        files.setdefault(owner(p + path) or p, set()).add(p + path)
    cards, gaps, ours = {}, [], len(files.pop(OURS, ())) + len(files.pop("declared:", ()))
    for bake_of in [p for p in files if p.startswith("bake:")]:   # files another bake made: its credits are ours too
        c = credits(store, bakes.get(store, bake_of[5:-1]))
        del files[bake_of]
        cards.update(c["credits"])
        gaps += c["gaps"]
    for origin, names in sorted(files.items()):
        if origin in r["origins"]:
            c, missing = card(origin, r["origins"][origin])
            cards[origin] = {**c, "files": len(names)}
            gaps += [f"{origin}: no {', '.join(missing)}"] if missing else []
        else:
            gaps.append(f"{origin or 'the checkout'}: {len(names)} files {'of the old bake, ' if origin else ''}whose sources nobody noted")
    return {"id": r["id"], "credits": cards, "gaps": gaps, "ours": ours}


def show(c):
    for origin, o in c["credits"].items():
        print(f"\n{o['name']}  ({origin}, {o['files']} files)")
        for k, v in o.items():
            if k not in ("name", "files"):
                print(f"  {k:12} {', '.join(v) if isinstance(v, list) else v}")
    print(f"\n{c['id']}: {len(c['credits'])} sources and assets, {c['ours']} hand-written files of our own, {len(c['gaps'])} gaps")
    for g in c["gaps"]:
        print("  GAP " + g)
