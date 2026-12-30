# The pictures the web game reads through godot/src/tex_compress.h, packed with the game's own encoder (runtime/engine/tools/tex-pack.cpp).
# The rules, which folder is read how, are those of runtime/engine/tools/tex-pack.py.
#
# A texture's name is the hash of what it is made of: the content of its picture, or of its two, and how they are packed. So one that was made
# before is taken from there (`reuses` in step.json), and a picture that changed gets another name, also when it is as long as before.
# index.txt has a line for each picture and way: NAME PATH|WAY. The ways: f|astc4|s1 (turned over or n, the format, how often halved);
# 512|person (a person's two pictures, the path is that of the first), 384|car, half|sides (of trucks), room7|astc8 (one room of a sheet).
import hashlib, os, re, subprocess
from concurrent.futures import ThreadPoolExecutor
from fnmatch import fnmatchcase
from PIL import Image
import declared, job

MAKING = 1       # part of every name: raise it when the same picture gets other blocks
AT_ONCE = 3      # pictures side by side, of up to 100 MB each
ROOMS_ACROSS, ROOM_LAYERS = 12, 3   # runtime/geo/shop_rooms.hpp; the small sheets of the rooms behind shop windows
HOME = "kits/avatarkit/public/mh/tex/"

with open(os.path.join(declared.CODE, "runtime/engine/tools/tex-pack.py"), encoding="utf-8") as f:
    RULES = eval(re.search(r"RULES = (\[.*?\])\ndef", f.read(), re.S)[1])
root = declared.join(job.folder("made"), job.folder("rest"))
wanted, asked = job.params["only"].split(), {"content": False, "asked": True}[job.params["names"]]
every = {os.path.relpath(os.path.join(d, n), root) for d, _, names in os.walk(root) for n in names}
pictures = sorted(p for p in every if " " not in p and any(fnmatchcase(p, w) for w in wanted))


def read(path):
    with open(os.path.join(root, path), "rb") as f:
        return f.read()


def fnv(data):
    h = 1469598103934665603
    for c in data:
        h = ((h ^ c) * 1099511628211) & (2 ** 64 - 1)
    return h


def by_path(path, *how):
    """the name the game asks for today, "/repo/PATH|0|SIZE|HOW" """
    place = "/repo/" + (path.replace("kits/", "kits/home/", 1) if path.startswith("kits/") else path)
    return "%016x" % fnv("|".join([place, "0", str(os.path.getsize(os.path.join(root, path))), *how]).encode())


def ways(path):
    """[(way, today's name, the pictures it is made of, what tex-pack is told)]"""
    folder, out = path[:path.rfind("/") + 1], []
    small = [(folder, "n", "astc4", 0)] if folder == HOME + "eyes/" or folder.startswith(HOME) and ".lo." in path and folder != HOME + "hair/" else []   # (the people's small pictures; eyes have no small ones)
    for of, turned, kind, halved in RULES + small:
        if of == folder:
            out.append((f"{turned}|{kind}|s{halved}", lambda t=turned, k=kind, h=halved: by_path(path, t, k, "mobile", f"s{h}"), [path], [turned, kind, halved]))
    if re.fullmatch(r"runtime/assets/people/p\d+_c\.jpg", path):
        both = [path] + [p for p in [path[:-5] + "a.jpg"] if p in every]
        out.append(("512|person", lambda: str(fnv(b"".join(map(read, both)) + b"512astc42")), both, ["n", "person", 512]))
    if re.search(r"/skin_\d\d\.webp$", path):
        out.append(("384|car", lambda: str(fnv(read(path) + b"384astc4")), [path], ["n", "car", 384]))
    if re.fullmatch(r"runtime/assets/cars/sides-\w+\.webp", path):   # (cars_real.h sides(): not among the rules of tex-pack.py)
        out.append(("half|sides", lambda: str(fnv(read(path) + b"sidesmastc4")), [path], ["n", "astc4", 1]))
    return out


def rooms(path, work):
    """a sheet cut into its rooms, as godot/src/shop_interiors_port.h load() does it; without the empty places at its end"""
    with Image.open(os.path.join(root, path)) as f:
        sheet = f.convert("RGBA")
    w = sheet.width // ROOMS_ACROSS
    h = w * 432 // 640
    cells = [sheet.crop((i % ROOMS_ACROSS * w, i // ROOMS_ACROSS * h, (i % ROOMS_ACROSS + 1) * w, (i // ROOMS_ACROSS + 1) * h)) for i in range(sheet.height // h * ROOMS_ACROSS)]
    while not cells[-1].getchannel("A").getbbox():
        cells.pop()
    if sheet.height % h or len(cells) % ROOM_LAYERS:
        raise SystemExit(f"{path}: {sheet.size} does not divide into rooms of {ROOM_LAYERS} layers")
    out = []
    for i, cell in enumerate(cells):
        at = os.path.join(work, f"{os.path.basename(path)[:-5]}-{i}.png")
        cell.save(at, compress_level=1)
        out.append((f"room{i}|astc8", lambda i=i: by_path(path, f"room{i}of{len(cells)}", "astc8"), [path], at, ["n", "astc8", 0]))
    return out


todo, index = {}, []   # {name: (picture, how)}
work = os.path.join(os.environ["TMPDIR"], "rooms")
os.makedirs(work)
content = {}
for path in pictures:
    made = [(way, old, of, os.path.join(root, path), how) for way, old, of, how in ways(path)]
    if re.fullmatch(r"public/shop-interiors/\w+-m\.webp", path):
        made += rooms(path, work)
    for way, old, of, at, how in made:
        for p in of:
            if p not in content:
                content[p] = hashlib.sha256(read(p)).hexdigest()
        name = old() if asked else hashlib.sha256("|".join([str(MAKING), way, *(content[p] for p in of)]).encode()).hexdigest()[:16]
        index.append(f"{name} {path}|{way}\n")
        todo.setdefault(name, (at, how))
if not todo:
    raise SystemExit(f"no picture fits {job.params['only']}")
out, known = job._job["out"], job._job["known"]
for kind in ("astc", "bc"):
    os.makedirs(os.path.join(out, kind))


def pack(item):
    name, (at, how) = item
    files = [f"{kind}/{name}.tex" for kind in ("astc", "bc")]
    if not asked and all(os.path.isfile(os.path.join(known, f)) for f in files):
        for f in files:
            os.rename(os.path.join(known, f), os.path.join(out, f))
        return 0
    line = " ".join(map(str, [name, os.path.relpath(at, "/"), *how]))
    done = subprocess.run([job._job["programs"]["tex-pack"], "", out], input=line + "\n", capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f"{at}: {(done.stdout + done.stderr).strip()[-500:]}")
    return 1


with ThreadPoolExecutor(AT_ONCE) as pool:
    print(sum(pool.map(pack, todo.items())), "of", len(todo), "packed")
if not asked:
    job.write("index.txt", "".join(sorted(index, key=lambda l: l.split(" ", 1)[1])).encode())
