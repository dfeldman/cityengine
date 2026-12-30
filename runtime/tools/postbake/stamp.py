"""post/stamp.json: what each file of the post-bake was made from, so that a missing or outdated one is found.

  {"files": {"profile.json": {"size": 1234, "crc": 99, "from": {"runtime/data/regions/default.json": 7, "runtime/data/cities/x/places/": 8}}}}

A source that ends in "/" is a folder: its number is that of the names in it, so a new file counts too. Two readers:
`postbake.py --check CITY|all` (everything), and the game, runtime/geo/profile/stamp.hpp (one line in the log for each file).
"""
import json, os, zlib

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
REMEDY = "python3 runtime/tools/postbake.py"
used = set()   # the sources read since the last file was written


def source(path):
    used.add(path)
    return path


def names(folder):
    """the .json files of a folder, in order; the folder is noted as a source"""
    source(folder.rstrip("/") + "/")
    return sorted(n for n in os.listdir(folder) if n.endswith(".json") and n[0] != ".") if os.path.isdir(folder) else []


def number(path):
    if path.endswith("/"):
        text = "\n".join(sorted(n for n in os.listdir(path) if n.endswith(".json") and n[0] != ".")).encode() if os.path.isdir(path) else b""
    elif os.path.isfile(path):
        with open(path, "rb") as f:
            text = f.read()
    else:
        return None
    return zlib.crc32(text)


def relative(path):
    return os.path.relpath(path, REPO) + ("/" if path.endswith("/") else "")


def read(post):
    path = os.path.join(post, "stamp.json")
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as f:
        return json.load(f)["files"]


def entry(data, scripts):
    sources = sorted({relative(p) for p in used | set(scripts)})
    used.clear()
    return {"size": len(data), "crc": zlib.crc32(data), "from": {p: number(os.path.join(REPO, p)) for p in sources}}


def faults(post):
    """one line for each file that is missing, changed by another hand, or older than its sources"""
    files = read(post)
    if files is None:
        return ["stamp.json is missing: the post-bake never ran here"]
    out = []
    for name, made in files.items():
        now = number(os.path.join(post, name))
        if now is None:
            out.append(f"{name} is missing")
        elif now != made["crc"]:
            out.append(f"{name} is not the file the post-bake wrote")
        else:
            changed = [p for p, was in made["from"].items() if number(os.path.join(REPO, p)) != was]
            if changed:
                out.append(f"{name} is outdated: {changed[0]} changed" + (f" (and {len(changed) - 1} more)" if changed[1:] else ""))
    return out
