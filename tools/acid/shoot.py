#!/usr/bin/env python3
"""Photographs AcidCity1 in the game from its last bake, without putting the bake into the game's folders (public/cities may be a link out of the checkout).

    shoot.py OUT.jpg "x=-140 z=60 bearing=180 dist=60 up=20 aim=2" [more views ...] [--size=240x150] [--settle=5] [--look=paris|sf|plain] [--surf=1]
    shoot.py --city=acidcity2 ...           another invented city (its looks: looks-acidcity2.json); all its cases: cases.py
    shoot.py --ride=1 [--look=paris]        no picture: prints the command to ride there (its folder is acidcity1-shots; the next pictures overwrite it)

x east, z north, metres; bearing: the side it is seen from. The bake is laid into tools/cache/acidcity1-root, a checkout of links that the game takes with --repo.
"""
import json, os, shutil, subprocess, sys
from PIL import Image
CITY = next((a[7:] for a in sys.argv if a.startswith("--city=")), "acidcity1"); REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))); ROOT = os.path.join(REPO, "tools", "cache", CITY + "-shots")   # (not -root: somebody may be riding there)
opt = dict(a[2:].split("=", 1) for a in sys.argv[1:] if a.startswith("--")); out, *views = [a for a in sys.argv[1:] if not a.startswith("--")] or [None]


def over(real, laid, to):
    """a folder of links to what is in `real`, with the files of `laid` over them"""
    os.makedirs(to, exist_ok=True)
    mine = os.listdir(laid) if os.path.isdir(laid) else []
    for n in sorted(set(os.listdir(real) if os.path.isdir(real) else []) | set(mine)):
        a, b, c = (os.path.join(d, n) for d in (real, laid, to))
        if n not in mine: os.symlink(os.path.realpath(a), c)
        elif os.path.isdir(b): over(a, b, c)
        else: shutil.copy(b, c)


shutil.rmtree(ROOT, ignore_errors=True); laid = ROOT + "-laid"; shutil.rmtree(laid, ignore_errors=True)
subprocess.run([sys.executable, os.path.join(REPO, "bakery", "bake"), "lay", CITY, laid], check=True, stdout=subprocess.DEVNULL)
more = os.path.join(REPO, "tools", "cache", CITY + "-laid-over")       # litter.json, and lists of San Francisco's with this city's own at the end (make.py, laid_over)
if os.path.isdir(more): shutil.copytree(more, laid, dirs_exist_ok=True)
over(REPO, laid, ROOT); shutil.rmtree(laid)
GAME = os.environ.get("GAME") or os.path.join(REPO, "port/build/engine/cityride")       # GAME=path: another build
if "look" in opt:                       # one city's whole set of signs, signals and furniture instead of the mixture (looks.json): the game knows one set for a city
    p = os.path.join(ROOT, "public", "cities", CITY, "post", "profile.json"); o = json.load(open(p))
    for k, v in json.load(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "looks.json" if CITY == "acidcity1" else f"looks-{CITY}.json")))[opt["look"]].items(): o[k] = {**o[k], **v} if isinstance(v, dict) and isinstance(o.get(k), dict) else v
    os.remove(p); json.dump(o, open(p, "w"), ensure_ascii=False)
if "surf" in opt:                       # --surf=1: Neutral Beach as San Francisco's Ocean Beach is, with a zone `water: beach` (surf, a sloped face); the zones file must not change (CHECKLIST.md), so only here
    p = os.path.join(ROOT, "public", "cities", CITY, "v3", "index.json"); o = json.load(open(p)); ring = lambda x0, y0, x1, y1: [round(v * 100) for v in (x0, y0, x1, y0, x1, y1, x0, y1)]
    o["zones"] = [z for z in o["zones"] if z["ref"] != "acid-all"] + [{"ref": f"acid-{n}", "priority": 0, "props": {"terrain": "fine", "relief": "raw", "water": w}, "ring": ring(*b)} for n, w, b in (
        ("north", "waves", (-3000, -210, 3000, 3000)), ("beach", "beach", (-3000, -790, 3000, -210)), ("south", "waves", (-3000, -3000, 3000, -790)))]
    os.remove(p); json.dump(o, open(p, "w"), ensure_ascii=False)
if "ride" in opt: print(f"{GAME} --city={CITY} --repo={ROOT}"); raise SystemExit
W, H = map(int, opt.get("size", "240x150").split("x")); t = 6 + float(opt.get("settle", 5)); tmp = os.path.join(ROOT, "shots"); os.makedirs(tmp); do = [f"{i}:until idle=1" for i in (0, 2, 4, 6)]
first = dict(kv.split("=") for kv in views[0].split())
for i, v in enumerate(views):
    do += [f"{t - .4 if i == 0 else t:.1f}:look {v} fov=55", f"{t + 2.4:.1f}:shot {tmp}/{i}.png"]; t += 3
env = {**os.environ, "ENGINE_DO": ";".join([*do, f"{t:.1f}:end"]), "GP_START_XZ": f"{first['x']},{first['z']}"}
log = subprocess.run([GAME, "--offscreen", "--fresh", f"--repo={ROOT}", f"--city={CITY}", "--power=0", f"--size={W}x{H}"], env=env, capture_output=True, text=True, timeout=int(opt.get("wait", 540)))
with open(os.path.join(REPO, "tools", "cache", CITY + "-game.log"), "w") as f: f.write(log.stdout + log.stderr)
pics = [Image.open(p).convert("RGB").resize((W, H)) for i in range(len(views)) if os.path.exists(p := f"{tmp}/{i}.png")]
print(f"exit {log.returncode}, {len(pics)} pictures; log tools/cache/{CITY}-game.log")
if pics:
    sheet = Image.new("RGB", (W * 3, H * -(-len(pics) // 3)))
    for i, p in enumerate(pics): sheet.paste(p, (i % 3 * W, i // 3 * H))
    sheet.save(out, quality=85)
