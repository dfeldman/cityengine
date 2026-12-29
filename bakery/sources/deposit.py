#!/usr/bin/env python3
"""Writes down every pinned source in the indexes of assetmgr, ready for `assetmgr upload`: python3 bakery/sources/deposit.py [INDEX...]

One index for a group of sources, indexes/asset-index-cityengine-src-<group>.json. Pictures, models and fonts are assets, with
the files that belong together; a downloaded data set is one archive for each snapshot. What must not be public is sealed. Every
content stands in one place only: `bake source fetch` finds it by its hash. The files to upload are laid out as clones in
assets/ (git ignores it), which takes no room on the disk. The lists of the snapshots go to bakery/sources/trees/. It uploads nothing. Run it again after a source got a new snapshot
or more files: what has not changed keeps its entry, its archive and its sealed name.
"""
import gzip, json, os, re, secrets, struct, sys, tarfile, tempfile, unicodedata
from collections import defaultdict
from urllib.parse import quote

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(REPO, "bakery", "runner"))
import sources, store as stores

PREFIX, UNUSED = "cityengine-src-", "not-in-game"
OURS, UNKNOWN = "LicenseRef-CityEngine", "LicenseRef-Unknown"
SITE = "https://github.com/dfeldman/cityengine"
COMMONS = "https://commons.wikimedia.org/wiki/File:"
NO_CREDIT = "Sealed: the photographer or the photograph is not noted, so it cannot be credited."

SHUT = "Sealed: the bucket holds this sealed already (see alsoIn), and it stays so."

# Contents that lie in the bucket already, in an index of another project: {path in the source: its name there}.
ELSEWHERE = {"polyhaven-plants": {
    "dandelion_01/textures/dandelion_01_diff_1k.jpg": "asset-17e49d535d-plantgen-polyhaven-full-source.jpg",
    "fern_02/textures/fern_02_diff_1k.jpg": "asset-a828a6e7b4-plantgen-polyhaven-full-source.jpg",
    "flower_empodium/textures/flower_empodium_diff_1k.jpg": "asset-eca8de7f24-plantgen-polyhaven-full-source.jpg",
    "flower_gazania/textures/flower_gazania_diff_1k.jpg": "asset-9d3022ebe7-plantgen-polyhaven-full-source.jpg",
    "nettle_plant/textures/nettle_plant_diff_1k.jpg": "asset-7172a99718-plantgen-polyhaven-full-source.jpg",
    "periwinkle_plant/textures/periwinkle_plant_diff_1k.jpg": "asset-32d61084e6-plantgen-polyhaven-full-source.jpg"}}

# Data sets, one archive each: why it is sealed, or None.
DATA = {
    "100style-walks": None, "apur": None, "bdcom-2023": None, "bdtopo": None, "ign-lidar": None, "ign-lidar-fine": None,
    "insee-first-names": None, "osm": None, "osm-area-paris-centre": None, "osm-area-san-francisco": None, "osm-area-montreal": None, "nrcan-lidar": None, "overture-places": None,
    "sf-property-roll": None, "sf-street-trees": None,
    "building-looks": "Sealed: read off photographs of Panoramax; the licence is not settled.",
    "datasf-businesses": "Sealed: a register with names and addresses of owners; not to be passed on.",
    "terrain-tiles": "Sealed: many agencies with terms of their own; not looked through yet.",
    "usgs-lidar": "Sealed: the licence is not noted.",
}

# Photographs of the sculptures on three bridges: the start of the picture's or shape's name, the title at Commons, licence, who.
BRIDGES = [
    ("comm", "Pont Bir Hakeim Paris 22.jpg", "CC-BY-SA-4.0", "Chabe01"),
    ("elec", "Jean-Antoine Injalbert, L'Électricité, viaduc de Passy, pont de Bir-Hakeim, Paris.jpg", "CC-BY-SA-4.0", "Polymagou"),
    ("fr2", "La France renaissante-2026-06-msu-2615-.jpg", "CC-BY-SA-4.0", "Matthias Süßen"),
    ("trav", "Statue France Renaissante Belvédère Susan Travers - Paris XV (FR75) - 2026-05-30 - 2.jpg", "CC-BY-SA-4.0", "Chabe01"),
    ("forg", "Pont de Bir-Hakeim Sculpture.jpg", "CC-BY-SA-3.0", "Hispalois"),
    ("shield", "Pont de Bir-Hakeim Sculpture.jpg", "CC-BY-SA-3.0", "Hispalois"),
    ("nau", "Paris 15e - pont de Bir-Hakeim - Nautes et armes de Paris.JPG", "CC-BY-SA-3.0", "Ordifana75"),
    ("sci", "Paris Viaduc de Passy (Pont de Bir-Hakeim) 20151119.jpg", "CC-BY-2.0", "Guilhem Vellut"),
    ("mAb", "Paris 15e - Pont Mirabeau - L'Abondance (Jean-Antoine Injalbert) 01.jpg", "CC0-1.0", "Romainbehar"),
    ("mCo", None, "CC0-1.0", "Romainbehar"), ("mNa", None, "CC0-1.0", "Romainbehar"), ("mVi", None, "CC0-1.0", "Romainbehar"),
    ("pn", None, "CC0-1.0", "Paris Musées, musée Carnavalet"),
]
# keys of shapes whose statue is not in bakery/workshop/statues/mk
SHAPES = {"foch": "foch-equestre", "foch-a": "foch-equestre"}


def slug(*words):
    s = unicodedata.normalize("NFKD", " ".join(words)).encode("ascii", "ignore").decode().lower()
    return "-".join(dict.fromkeys(w for w in re.split(r"[^a-z0-9]+", s) if w))[:80].strip("-")


def ident(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]+", "-", s).strip("-")


def spdx(s):
    """'CC BY-SA 4.0' as SPDX has it"""
    s = s.strip()
    if re.fullmatch(r"CC BY(-SA)? \d\.\d", s):
        return s.replace(" ", "-")
    return {"CC0": "CC0-1.0", "CC0 1.0": "CC0-1.0", "Public domain": "LicenseRef-PublicDomain", "GFDL": "LicenseRef-GFDL",
            "Licence Ouverte": "LicenseRef-LicenceOuverte"}.get(s, "LicenseRef-" + re.sub(r"[^A-Za-z0-9.]+", "-", s).strip("-"))


def photo(title, licence, by, made=False):
    """the fields that credit a photograph of Wikimedia Commons"""
    page = COMMONS + quote(title.replace(" ", "_"), safe="()',!-_.~") if title else None
    lead = "Made from " if made else ""
    text = f'{lead}"{title}" by {by}, {licence} ({page})' if title else f"{lead}a photograph by {by}, {licence}"
    return {"license": licence, "attribution": text, **({"sourceUrl": page} if page else {})} | ({} if made else {"artist": by})


class Deposit:
    def __init__(self):
        self.store = stores.Store()
        self.sources = sources.Sources(self.store, REPO)
        self.seen, self.names, self.lists, self.old = {}, {}, {}, {}
        for p in self.index_files():
            index = self.load(p)
            for a in index["assets"]:
                for f in a["assetFiles"]:
                    if "sealedName" in f:
                        self.names[f["hash"]] = f["sealedName"]
                if t := a.get("extra", {}).get("cityengine", {}).get("tree"):
                    self.old[t] = a["assetFiles"][0]["hash"]
        self.shut = {}   # {content sealed in the bucket by another index: (its name there or "-", that index)}
        with open(os.path.join(HERE, "sealed-in-bucket.txt"), encoding="utf-8") as f:
            for h, name, where in (l.split() for l in f if l.strip() and l[0] != "#"):
                self.shut[h] = name, where
                if name != "-":
                    self.names[h] = name
        self.prompts = {}
        for n in ("food", "props", "statues-own", "murals"):
            for a in self.load(self.index_path("cityengine-" + n))["assets"]:
                if a.get("aiPrompt"):
                    self.prompts[a["id"]] = a["aiPrompt"]

    def index_path(self, name):
        return os.path.join(REPO, "indexes", f"asset-index-{name}.json")

    def index_files(self):
        folder = os.path.join(REPO, "indexes")
        return [os.path.join(folder, n) for n in sorted(os.listdir(folder)) if n.startswith("asset-index-" + PREFIX)]

    def load(self, p):
        with open(p, encoding="utf-8") as f:
            return json.load(f)

    def files(self, name):
        """{path: hash} of the snapshot in use"""
        return dict(sorted(self.sources.files(name, self.sources.read(name)["use"]).items()))

    def text(self, h):
        with open(self.store.object(h), encoding="utf-8", errors="replace") as f:
            return f.read()

    def gltf(self, h):
        with open(self.store.object(h), "rb") as f:
            f.read(12)
            return json.loads(f.read(struct.unpack("<II", f.read(8))[0]))["asset"].get("extras", {})

    def asset(self, group, id, source, files, name=None, keywords=(), sealed=None, **more):
        """`files`: {path in the source: hash}. `sealed`: the reason. What the bucket holds sealed becomes a sealed asset beside it."""
        shut = {p: h for p, h in files.items() if h in self.shut and h not in self.seen}
        if shut and not sealed:
            rest = {p: h for p, h in files.items() if p not in shut}
            where = {self.shut[h][1] for h in shut.values()}
            self.asset(group, id + ("-sealed" if rest else ""), source, shut, name, keywords, SHUT, **{**more, "extra": more.get("extra", {}) | {"alsoIn": sorted(where)}})
            if rest:
                self.asset(group, id, source, rest, name, keywords, None, **more)
            return
        o, use = self.sources.read(source), self.sources.read(source)["use"]
        day = o["snapshots"][use]["accessed"]
        ours = o["license"] == OURS or o["maker"].startswith("CityEngine")
        out = {"id": id, "name": name or id.replace("-", " "), "creationDate" if ours else "downloadDate": day,
               "license": UNKNOWN if o["license"] == "unknown" else o["license"], "artist": o["maker"]}
        if o.get("credit"):
            out["attribution"] = o["credit"]
        if o["url"] != "unknown" and o["url"] != SITE:
            out["sourceUrl"] = o["url"]
        out |= {k: v for k, v in more.items() if v is not None}
        notes = " ".join(x for x in (sealed, more.get("notes")) if x)
        if notes:
            out["notes"] = notes
        if sealed:
            out["sealed"] = True
        out["assetKeywords"] = list(dict.fromkeys([UNUSED, "source", source, *keywords]))
        extra = {"source": source, "snapshot": use} | more.get("extra", {})
        rows, there = [], {}
        for path, h in files.items():
            if n := ELSEWHERE.get(source, {}).get(path):
                extra.setdefault("elsewhere", {})[h] = n
            elif h in self.seen:
                there[path] = self.seen[h]
            else:
                self.seen[h] = id
                rows.append(self.row(group, path, h, id, sealed))
        if there:
            extra["sameAs"] = there
        out["extra"] = {"cityengine": extra}
        out["assetFiles"] = rows
        if rows:
            self.lists.setdefault(group, []).append(out)

    def row(self, group, path, h, id, sealed):
        ext = re.sub(r"[^a-z0-9]", "", os.path.splitext(path)[1].lower()) or "bin"
        ext = "tar.gz" if path.endswith(".tar.gz") else ext
        base = os.path.splitext(os.path.basename(path))[0]
        name = f"asset-{h[:10]}-{slug(id, '' if path.endswith('.tar.gz') else base)}.{'gz' if ext == 'tar.gz' else ext}"
        src = self.store.object(h)
        dst = os.path.join(REPO, "assets", PREFIX + group, name)
        size = os.path.getsize(src)
        if not os.path.exists(dst) or os.path.getsize(dst) != size:
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            if not stores.clone(src, dst):
                raise SystemExit(f"{dst}: this disk makes no clones; copying would take {size} bytes")
        row = {"filename": name, "hash": h, "size": size, "fileFormat": ext, "extension": name.rsplit(".", 1)[1], "isSource": True, "fileNote": path}
        if m := re.search(r"\.lod(\d)\.", path):
            row["lod"] = int(m[1])
        if sealed:
            row["sealedName"] = self.names.get(h) or f"sealed-{secrets.token_hex(16)}.bin"
        return row

    def archive(self, source, shot):
        """one .tar.gz of a snapshot, the same bytes whenever it is made; it lies in kept/ of the store"""
        t = self.sources.read(source)["snapshots"][shot]["tree"]
        if t in self.old and self.store.has(self.old[t]):
            return self.old[t]
        fd, tmp = tempfile.mkstemp(dir=self.store.path("tmp"))
        with os.fdopen(fd, "wb") as f, gzip.GzipFile("", "wb", 6, f, mtime=0) as z, tarfile.open(fileobj=z, mode="w", format=tarfile.PAX_FORMAT) as tar:
            for path, h in sorted(self.sources.files(source, shot).items()):
                m = tarfile.TarInfo(path)
                m.size, m.mode = os.path.getsize(self.store.object(h)), 0o644
                with open(self.store.object(h), "rb") as g:
                    tar.addfile(m, g)
        try:
            return self.store.put(tmp, kept=True)
        finally:
            os.remove(tmp)

    # the groups

    def data(self):
        for s, why in DATA.items():
            o = self.sources.read(s)
            for shot, x in o["snapshots"].items():
                self.asset("data", ident(f"{s}-{shot}"), s, {f"{s}-{shot}.tar.gz": self.archive(s, shot)}, f"{s}, {shot}", ["data"], why,
                           type="3d" if s == "100style-walks" else "2d", subtype="animation" if s == "100style-walks" else "json",
                           description=o.get("what"), downloadDate=x["accessed"], license=self.licence(s),
                           extra={"snapshot": shot, "tree": x["tree"], "files": x["files"], "archive": "tar.gz"})

    def licence(self, s):
        l = self.sources.read(s)["license"]
        return UNKNOWN if l == "unknown" else "LicenseRef-Joerd-attribution" if l.startswith("see ") else l

    def fonts(self):
        for s in ("google-sign-fonts", "noto-script-fonts"):
            for d, files in folders(self.files(s)).items():
                if d == "":
                    self.asset("fonts", s + "-list", s, files, "Shop names in other scripts", ["data"], type="2d", subtype="json",
                               license="ODbL-1.0", attribution="© OpenStreetMap contributors", artist="OpenStreetMap contributors",
                               sourceUrl="https://www.openstreetmap.org/copyright")
                    continue
                text = next(self.text(h) for p, h in files.items() if p.endswith(".txt"))
                apache = "Apache License" in text[:300]
                by = None if apache else re.sub(r"\s*[(<][^)>]*@[^)>]*[)>]", "", text.splitlines()[0]).strip()
                self.asset("fonts", "font-" + ident(d), s, files, d, ["font"], type="2d", subtype="2dsign",
                           license="Apache-2.0" if apache else "OFL-1.1", artist=None if apache else by,
                           attribution=by or f"{d}, a font of Google Fonts, Apache-2.0", sourceUrl=self.sources.read(s)["url"])

    def people(self):
        for p, h in self.files("style3d-outfits").items():
            if p.endswith(".glb"):
                e = self.gltf(h)
                self.asset("people", "outfit-" + ident(p[:-4]), "style3d-outfits", {p: h}, e["title"], ["outfit"], type="3d", subtype="garment",
                           license="CC-BY-4.0", artist=e["author"].split(" (")[0], sourceUrl=e["source"],
                           attribution=f'"{e["title"]}" by {e["author"].split(" (")[0]}, CC BY 4.0 ({e["source"]})')
            else:
                self.asset("people", "outfits-list", "style3d-outfits", {p: h}, "List of the outfits", ["data"], type="2d", subtype="json")
        for s in ("cityengine-cast-bakes", "cityengine-cast-before"):
            for p, h in self.files(s).items():
                self.asset("people", ident(p[:-4]), s, {p: h}, None, ["people"], type="3d", subtype="avatar",
                           attribution="CityEngine; outfits by Style3D CG, CC BY 4.0; motion from the 100STYLE dataset, Mason, Starke and Komura, 2022, CC BY 4.0")

    def flux_pictures(self):
        for s, what in (("flux-kiosk-covers-paris", "cover"), ("flux-kiosk-covers-san-francisco", "cover"), ("flux-murals", "mural"),
                        ("flux-posters", "poster"), ("flux-truck-sides", "truck-side")):
            for p, h in self.files(s).items():
                stem = ident(os.path.splitext(p)[0])
                id = f"{s[5:]}-{stem}"
                self.asset("flux-pictures", id, s, {p: h}, None, [what], type="2d", subtype="painting", isAi=True, aiModel="FLUX.2 klein",
                           aiPrompt=self.prompts.get(f"mural-{stem}") if what == "mural" else None)

    def generic_statues(self):
        g = defaultdict(dict)
        for s in ("flux-generic-statues", "hunyuan-generic-statues-raw", "cityengine-generic-statues-made"):
            for p, h in self.files(s).items():
                if p == "all.json":
                    self.asset("generic-statues", "statues-of-osm", s, {p: h}, "Statues of the two cities, after OpenStreetMap", ["data"], type="2d",
                               subtype="json", license="ODbL-1.0", attribution="© OpenStreetMap contributors", sourceUrl="https://www.openstreetmap.org/copyright")
                    continue
                g[s, thing(p)][p] = h
        for (s, t), files in g.items():
            pic = s.startswith("flux")
            self.asset("generic-statues", f"{t}-{'pictures' if pic else 'raw' if s.startswith('hun') else 'made'}", s, files, None, ["statue"],
                       type="2d" if pic else "3d", subtype="painting" if pic else "sculpture", isAi=True, aiPrompt=self.prompts.get(t),
                       aiModel="FLUX.2 klein" if pic else "FLUX.2 klein; Hunyuan3D 2.1 or Trellis 2")

    def things(self, group, prefix, *names):
        for s in names:
            g = defaultdict(dict)
            for p, h in self.files(s).items():
                g[thing(p) if "/" in p else ""][p] = h
            for t, files in g.items():
                tail = "" if s.startswith("flux") else "-fitted"
                if t == "":
                    self.asset(group, s + "-lists", s, files, None, ["data"], type="2d", subtype="json")
                else:
                    self.asset(group, f"{prefix}-{t}{tail}", s, files, None, [prefix], type="3d", subtype="scenery", isAi=True,
                               aiModel="FLUX.2 klein; Hunyuan3D 2.1 or Trellis 2", aiPrompt=self.prompts.get(f"{prefix}-{t}"))

    def food(self):
        self.things("food", "food", "flux-food")

    def props(self):
        self.things("props", "prop", "flux-props", "cityengine-props-fitted")

    def shop_rooms(self):
        s, g = "cityengine-shop-room-renders", defaultdict(dict)
        for p, h in self.files(s).items():
            parts = p.split("/")
            room = "" if len(parts) == 2 else parts[-2] + "-" + re.sub(r"(_\w)?\.\w+$", "", parts[-1])
            g[room][p] = h
        for r, files in g.items():
            self.asset("shop-rooms", ident("room-" + r) if r else "rooms-lists", s, files, None, ["shop-room"] if r else ["data"], type="2d",
                       subtype="texture" if r else "json")

    def cars(self):
        for s in ("sketchfab-civil-service-cars", "sketchfab-passenger-cars"):
            for p, h in self.files(s).items():
                self.asset("cars", ident(p[:-4]), s, {p: h}, None, ["car"], type="3d", subtype="scenery")
        s, g = "comrade1280-cars-unpacked", defaultdict(dict)
        for p, h in self.files(s).items():
            g[re.match(r"[a-z]+\d*", p)[0]][p] = h
        for c, files in g.items():
            self.asset("cars", "comrade1280-" + c, s, files, None, ["car"], "Sealed: taken out of the two packs, which are sealed.", type="3d", subtype="scenery")

    def animals(self):
        for p, h in self.files("tripo-animals").items():
            self.asset("animals", "animal-" + ident(p[:-4]), "tripo-animals", {p: h}, None, ["animal"], type="3d", subtype="scenery", isAi=True, aiTool="Tripo")

    def plants(self):
        s = "polyhaven-plants"
        files = self.files(s)
        who = {r.split("\t")[0]: r.split("\t") for r in self.text(files["got.tsv"]).splitlines() if r}
        for d, fs in folders(files).items():
            if d == "":
                self.asset("plants", "polyhaven-list", s, fs, None, ["data"], type="2d", subtype="json")
                continue
            by = who[d][2]
            self.asset("plants", "polyhaven-" + ident(d), s, fs, who[d][1], ["plant"], type="3d", subtype="scenery", artist=by,
                       attribution=f"{who[d][1]} by {by}, Poly Haven, CC0", sourceUrl="https://polyhaven.com/a/" + d)

    def signs(self):
        for p, h in self.files("cityengine-galeries-lafayette-sign").items():
            self.asset("signs", "sign-" + ident(p[:-4]), "cityengine-galeries-lafayette-sign", {p: h}, None, ["sign"], type="3d", subtype="3dsign")

    def trailer(self):
        for p, h in self.files("cityengine-trailer-stills").items():
            self.asset("trailer", "still-" + ident(p[:-4]), "cityengine-trailer-stills", {p: h}, None, ["trailer"], type="2d", subtype="screenshot")

    def statue_photos_paris(self):
        s = "commons-statue-photos-paris"
        for d, files in folders(self.files(s), 2).items():
            if d == "":
                self.asset("statue-photos-paris", "statue-photos-chosen", s, files, "Which photograph was chosen", ["data"], type="2d", subtype="json", license=OURS)
                continue
            about = next((self.text(h) for p, h in files.items() if p.endswith(".md")), "")
            pics = [os.path.basename(p) for p in files if not p.endswith(".md")]
            m = re.search(rf'`{re.escape(pics[0])}`: "(.*)" \(Wikimedia Commons\), (.*)$', about, re.M) if len(pics) == 1 else None
            title = re.search(r"^# (.*)", about)
            fields, why = {"license": UNKNOWN}, NO_CREDIT
            if m:
                rest = re.fullmatch(r"((?:CC BY(?:-SA)? \d\.\d(?: [A-Za-z]{2,3})?)|CC0(?: 1\.0)?|Public domain|GFDL|Licence Ouverte|[^,]*)(?:, (.*))?", m[2].strip())
                lic, by = spdx(rest[1]), rest[2]
                fields = {"license": lic, "sourceUrl": COMMONS + quote(m[1].replace(" ", "_"), safe="()',!-_.~")}
                if by:
                    fields, why = photo(m[1], lic, by), None
                elif lic == "LicenseRef-PublicDomain":
                    fields["attribution"], why = f'"{m[1]}", public domain', None
                if why is None and re.search(r"NC|ND", lic):
                    why = "Sealed: the licence allows no commercial use or no changes."
            self.asset("statue-photos-paris", "photo-" + ident(d.split("/")[1]), s, files, title[1] if title else d.split("/")[1], ["statue", "photo"],
                       why, type="2d", subtype="photo", artist=fields.pop("artist", None), **fields)

    def statue_photos_guided(self):
        s = "statue-photos-guided"
        for d, files in folders(self.files(s)).items():
            self.asset("statue-photos-guided", "guided-" + (ident(d) or "lists"), s, files, None, ["statue", "photo"],
                       "Sealed: licence and photographer were not noted.", type="2d", subtype="photo")

    def second_credits(self):
        c = json.loads(self.text(self.files("commons-statue-photos")["second-photos/credits.json"]))
        return {k: (v["file"].removeprefix("File:"), spdx(v["lic"]), v["by"]) for k, v in c.items()}

    def bridge(self, key, made=False):
        hit = next((b for b in BRIDGES if key.startswith(b[0])), None)
        return photo(*hit[1:], made) if hit else None

    def statues(self):
        second = self.second_credits()
        s, lists = "commons-statue-photos", {}
        for p, h in self.files(s).items():
            d, n = p.split("/")
            key = os.path.splitext(n)[0]
            if n.endswith(".json"):
                lists[p] = h
                continue
            f = self.bridge(key) if d == "bridges" else photo(*second[key[2:]]) if key[2:] in second else None
            self.asset("statues", ident(f"photo-{'bridge-' if d == 'bridges' else ''}{key}"), s, {p: h}, None, ["statue", "photo"], None if f else NO_CREDIT,
                       type="2d", subtype="photo", **(f or {"license": UNKNOWN, "artist": None}))
        self.asset("statues", "second-photos-lists", s, lists, "Which photographs, and by whom", ["data"], type="2d", subtype="json", license=OURS)
        own = {a["id"]: a for n in ("statues-webp", "statues-own") for a in self.load(self.index_path("cityengine-" + n))["assets"]}
        for d, files in folders(self.files("cityengine-statues-made")).items():
            a = own[d]
            self.asset("statues", "made-" + d, "cityengine-statues-made", files, a["name"], ["statue"], type="3d", subtype="sculpture", isAi=True,
                       license=a["license"], attribution=a["attribution"], sourceUrl=a.get("sourceUrl"), aiModel="Trellis 2")
        statue = dict(SHAPES)
        folder = os.path.join(REPO, "bakery", "workshop", "statues", "mk")
        for n in sorted(os.listdir(folder)):
            if n.endswith(".json"):
                o = self.load(os.path.join(folder, n))
                for one in o if isinstance(o, list) else [o]:
                    for part in one.get("parts", []):
                        if part.get("raw"):
                            statue[part["raw"].removesuffix("-solid")] = one["id"]
        for p, h in self.files("statue-shapes-raw").items():
            stem = p[:-4]
            key = re.sub(r"-(solid(-\d+)?|(trel|huny)-\d+)$", "", stem)
            short = re.sub(r"^[hg]-", "", key)
            f = self.bridge(key, True)
            if not f and short in second:
                f = photo(*second[short], True)
            a = next((own[statue[k]] for k in (key, f"{key}-7") if k in statue and statue[k] in own), None)
            if a and not (f and key != short):   # the statue's own entry says more than one photograph
                f = {k: a[k] for k in ("license", "attribution", "sourceUrl") if k in a}
            self.asset("statues", "shape-" + ident(stem), "statue-shapes-raw", {p: h}, None, ["statue", "raw"], None if f else NO_CREDIT, type="3d",
                       subtype="sculpture", isAi=True, aiModel="Hunyuan3D 2.1" if "huny" in stem else "Trellis 2", **(f or {"license": UNKNOWN}))

    GROUPS = {"data": "Downloaded data sets, one archive for each snapshot", "fonts": "Fonts for signs, with their licences",
              "people": "Outfits by Style3D and the cast made of them", "flux-pictures": "Pictures by FLUX: magazine covers, murals, posters, sides of lorries",
              "generic-statues": "Statues of no one in particular: pictures, raw shapes and the finished models", "food": "Food: pictures and models",
              "props": "Small things of streets and gardens: pictures, raw shapes and fitted models", "shop-rooms": "Rooms behind shop windows, as rendered",
              "cars": "Cars by Comrade1280", "animals": "Animals by Tripo", "plants": "Plants and pots of Poly Haven", "signs": "Signs",
              "trailer": "Stills for the trailer", "statue-photos-paris": "Photographs of statues in Paris, from Wikimedia Commons",
              "statue-photos-guided": "Photographs of statues whose licence was not noted (sealed)",
              "statues": "Statues: photographs, raw shapes made from them and the finished models"}

    def write(self, only):
        for s in self.sources.names():
            for shot in self.sources.read(s).get("snapshots", {}):
                self.sources.note_tree(s, shot)
        for g in self.GROUPS:   # (all of them always, so that a content stands in the same place whatever is asked for)
            getattr(self, g.replace("-", "_"))()
        for g, assets in self.lists.items():
            if only and g not in only:
                continue
            ids = [a["id"] for a in assets]
            if twice := {i for i in ids if ids.count(i) > 1}:
                raise SystemExit(f"{g}: twice the same id: {sorted(twice)[:5]}")
            index = {"format": "assetmgr-index/1", "name": PREFIX + g, "description": "Originals the game does not use: " + self.GROUPS[g],
                     "defaults": {"project": "cityengine", "projectName": "CityEngine", "repo": SITE, "folder": PREFIX + g}, "assets": assets}
            order(index)
            with open(self.index_path(PREFIX + g), "w", encoding="utf-8") as f:
                json.dump(index, f, ensure_ascii=False, indent=2)
                f.write("\n")
            fs = [(f["size"], bool(a.get("sealed"))) for a in assets for f in a["assetFiles"]]
            print(f"{PREFIX + g}: {len(assets)} assets, public {sum(not s for _, s in fs)} files {sum(b for b, s in fs if not s) / 1e6:.1f} MB, "
                  f"sealed {sum(s for _, s in fs)} files {sum(b for b, s in fs if s) / 1e6:.1f} MB")


ORDER = ("id name creationDate downloadDate license attribution sourceUrl description artist notes type subtype sealed isAi aiPrompt aiModel aiTool "
         "assetKeywords assetFiles extra").split()
FILE_ORDER = "filename hash size fileFormat extension lod isSource fileNote sealedName".split()


def order(index):
    """the order of fields assetmgr writes, so that it changes nothing when it saves"""
    for i, a in enumerate(index["assets"]):
        a["assetFiles"] = [{k: f[k] for k in FILE_ORDER if k in f} for f in a["assetFiles"]]
        assert not set(a) - set(ORDER), set(a) - set(ORDER)
        index["assets"][i] = {k: a[k] for k in ORDER if a.get(k) is not None}


def folders(files, deep=1):
    """{folder: its files}; files above that depth under "" """
    out = defaultdict(dict)
    for p, h in files.items():
        parts = p.split("/")
        out["/".join(parts[:deep]) if len(parts) > deep else ""][p] = h
    return dict(sorted(out.items()))


def thing(path):
    """out/part-barrel-half/part-barrel-half.lod0.glb, pic/barrel-half_107.png, raw/p-barrel-half_2-huny-1234.glb -> barrel-half"""
    s = os.path.basename(path).split(".")[0]
    s = re.sub(r"-(huny|trel)\b.*$", "", s)
    s = re.sub(r"_\d+$", "", s)
    return re.sub(r"^(part|prop|p)-", "", s)


if __name__ == "__main__":
    groups = [a.removeprefix(PREFIX) for a in sys.argv[1:]]
    if bad := [g for g in groups if g not in Deposit.GROUPS]:
        raise SystemExit(f"no such group: {', '.join(bad)}; there are {', '.join(Deposit.GROUPS)}")
    Deposit().write(groups)
