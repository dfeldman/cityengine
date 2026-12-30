"""Recipes and steps as they are written down, checked when read. A mistake here stops the bake before it starts.

A recipe, bakery/recipes/<map>.json:
  extends    another recipe; objects merge key by key, everything else is replaced
  data       the folder of runtime/data/cities this map takes its data from (a test area names its city)
  place      where the map lies, if that is not called like the map: {place} in `data:`, and its folder in sources that keep one for each place
  maps       {map: {"lacks": [...]}}, of a recipe that is no map itself: the maps whose files it puts together, and which declarations
             (feature/name) one of them may be without. For the inputs `declared:`
  products   {product: [step, ...]}; "+" stands for the chain of the recipe it extends; [] takes the product away, with its tests and parameters
  tests      {product: [test step, ...]}, run on the product before anything reads it; under "bake": after everything else
  params     {step: {parameter: value}}
  game       {product: folder of the game}; a product that is not named here is an intermediate

A step, bakery/steps/<name>/step.json: README.md, "A step".
"""
import glob, json, os, re

import browser, compiled, programs, wheels

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(BAKERY)
RECIPE_KEYS = {"extends", "data", "place", "maps", "products", "tests", "params", "game"}
STEP_KEYS = {"browser", "name", "does", "reads", "refines", "writes", "params", "run", "code", "path", "tests", "packages", "programs", "c++", "python", "reuses"}
WHOLE = "bake"   # the name under `tests` for what looks at the whole bake
KINDS = ("data", "hand", "map", "product", "source", "asset", "index", "declared", "baked")   # of what a step can read: inputs.py, and engine.py for products
HAND = ("data/islands", "data/trees", "data/water", "data/zones", "public/landmarks", "public/patches", "runtime/data/posters", "bakery/lib/city-model/regions.json")   # of `hand:`
OF_A_PLACE = re.compile(r"\{(region|place|data|map|param:\w+)\}|#default$")
PACKAGE = re.compile(r"(@[\w.-]+/)?[\w.-]+")
PARAM = re.compile(r"\{param:(\w+)\}")   # in what a step reads: the value of a parameter of its own
TYPES = {"number": (int, float), "string": str, "boolean": bool, "list": list, "object": dict}


def load(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except json.JSONDecodeError as e:
        raise SystemExit(f"{os.path.relpath(path, REPO)}: {e}")


def of_products(spec):
    """[(product, pattern of its files or "")] of an input that takes what steps of the bake make; [] for one from outside it"""
    given = spec["from"] if isinstance(spec["from"], list) else [spec["from"]]
    return [p[8:].partition("/")[::2] for p in given] if all(p.startswith("product:") for p in given) else []


def without_notes(o):
    return {k: without_notes(v) for k, v in o.items() if not k.startswith("_")} if isinstance(o, dict) else o


def merge(base, own):
    if not (isinstance(base, dict) and isinstance(own, dict)):
        return own
    return {**base, **{k: merge(base[k], v) if k in base else v for k, v in own.items()}}


class Recipes:
    def __init__(self, folder=None, steps=None, repo=REPO):
        self.folder, self.steps_folder = folder or os.path.join(BAKERY, "recipes"), steps or os.path.join(BAKERY, "steps")
        self.repo, self._steps = repo, {}

    def names(self):
        """the maps that can be baked: every recipe that says where its data lies"""
        all = sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(self.folder, "*.json")))
        return [n for n in all if self.recipe(n).get("data")]

    def recipe(self, name, below=()):
        path = os.path.join(self.folder, name + ".json")
        if name in below:
            raise SystemExit(f"recipe {name} extends itself: {' > '.join([*below, name])}")
        if not os.path.exists(path):
            raise SystemExit(f"no recipe {name} in {os.path.relpath(self.folder, self.repo)}")
        own = without_notes(load(path))
        if bad := set(own) - RECIPE_KEYS:
            raise SystemExit(f"recipe {name}: unknown {', '.join(sorted(bad))}")
        base = self.recipe(own["extends"], (*below, name)) if own.get("extends") else {}
        out = merge(base, own)
        for part in ("products", "tests"):
            for product, chain in own.get(part, {}).items():
                before = base.get(part, {}).get(product, [])
                out[part][product] = [s for x in chain for s in (before if x == "+" else [x])]
        out.pop("extends", None)
        gone = [p for p, chain in out.get("products", {}).items() if not chain]
        steps = {s for p in gone for part in ("products", "tests") for s in base.get(part, {}).get(p, [])}
        for product in gone:
            for part in ("products", "tests", "game"):
                out.get(part, {}).pop(product, None)
        for s in steps - {s for part in ("products", "tests") for c in out.get(part, {}).values() for s in c}:
            out.get("params", {}).pop(s, None)
        return out

    def step(self, name):
        if name not in self._steps:
            self._steps[name] = self._read_step(name)
        return self._steps[name]

    def _read_step(self, name):
        path = os.path.join(self.steps_folder, name, "step.json")
        if not os.path.exists(path):
            raise SystemExit(f"no step {name} ({os.path.relpath(path, self.repo)})")
        s = without_notes(load(path))
        if bad := set(s) - STEP_KEYS:
            raise SystemExit(f"step {name}: unknown {', '.join(sorted(bad))}")
        if s.get("tests"):
            s["writes"] = ["result.json", *s.get("writes", [])]
        for k in ("does", "writes", "run", "code"):
            if not s.get(k):
                raise SystemExit(f"step {name}: \"{k}\" is missing")
        if s.get("name") != name:
            raise SystemExit(f"step {name}: its file says \"{s.get('name')}\"")
        s["folder"] = os.path.dirname(path)
        s["reads"] = {k: v if isinstance(v, dict) else {"from": v} for k, v in s.get("reads", {}).items()}
        for k, spec in s["reads"].items():
            self._check_read(f"step {name}: {k}", spec)
            if bad := {p for f in ([spec["from"]] if isinstance(spec["from"], str) else spec["from"]) for p in PARAM.findall(f)} - set(s.get("params", {})):
                raise SystemExit(f"step {name}: {k}: no parameter {', '.join(sorted(bad))}")
        packages = s.get("packages", [])
        if not isinstance(packages, list) or not all(isinstance(p, str) and PACKAGE.fullmatch(p) for p in packages):
            raise SystemExit(f"step {name}: \"packages\" must be a list of names of Node packages")
        if fault := browser.faults(s) or programs.faults(s.get("programs", [])):
            raise SystemExit(f"step {name}: {fault}")
        if fault := wheels.faults(s.get("python", [])) or s.get("python") and s["run"][0] != "python3" and '"python" is for a step that runs with python3':
            raise SystemExit(f"step {name}: {fault}")
        if not isinstance(s.get("reuses", []), list) or set(s.get("reuses", [])) - set(s["writes"]):
            raise SystemExit(f"step {name}: \"reuses\" must be a list of patterns that stand in \"writes\"")
        if fault := compiled.faults(s):
            raise SystemExit(f"step {name}: {fault}")
        return s

    def _check_read(self, where, spec):
        if bad := set(spec) - {"from", "optional", "files"}:
            raise SystemExit(f"{where}: unknown {', '.join(sorted(bad))}")
        given = spec.get("from")
        for p in given if isinstance(given, list) and given else [given]:
            kind, _, rest = p.partition(":") if isinstance(p, str) else ("", "", "")
            if kind not in KINDS or not rest:
                raise SystemExit(f"{where}: do not know where {p} is ({', '.join(k + ':' for k in KINDS)})")
            if kind == "hand" and not (re.match(rf"({'|'.join(map(re.escape, HAND))})[/#]", rest) and OF_A_PLACE.search(rest.rstrip("?"))):
                raise SystemExit(f"{where}: {p} must lie in {', '.join(HAND)} and say of which place it is ({{region}}, {{place}}, {{data}}, {{param:NAME}}): no map may depend on the files of all")
            if kind in ("source", "asset") and not all(rest.partition("/")[::2]):
                raise SystemExit(f"{where}: {p} must be {'source:NAME/PATTERN' if kind == 'source' else 'asset:INDEX/ID or asset:INDEX/*'}")
        if len({p.startswith("product:") for p in (given if isinstance(given, list) else [given])}) > 1:
            raise SystemExit(f"{where}: products and files from outside the bake must be inputs of their own")
        if "files" in spec and (spec["files"] not in ("all", "prod", "source") or not all(p.startswith("asset:") for p in (given if isinstance(given, list) else [given]))):
            raise SystemExit(f"{where}: \"files\" is for assets, and is all, prod or source")

    def params(self, step, recipe):
        """the step's own values with the recipe's over them; an unknown name or a wrong type is a mistake"""
        known, given = step.get("params", {}), recipe.get("params", {}).get(step["name"], {})
        out = {k: p["default"] for k, p in known.items()}
        for k, v in given.items():
            if k not in known:
                raise SystemExit(f"step {step['name']} has no parameter {k}")
            kind = known[k]["type"]
            if not isinstance(v, TYPES[kind]) or (kind == "number" and isinstance(v, bool)):
                raise SystemExit(f"step {step['name']}: {k} must be a {kind}")
            out[k] = v
        return out

    def check(self, name):
        """what can be wrong without running anything"""
        r = self.recipe(name)
        for product, chain in r.get("products", {}).items():
            for i, s in enumerate(chain):
                step = self.step(s)
                if step.get("tests"):
                    raise SystemExit(f"{product}: {s} is a test; it belongs under \"tests\"")
                if bool(step.get("refines")) != (i > 0):
                    raise SystemExit(f"{product}: {s} {'needs a step before it' if i == 0 else 'does not take what the step before it made (refines)'}")
                self.params(step, r)
        for product, chain in r.get("tests", {}).items():
            if product != WHOLE and product not in r.get("products", {}):
                raise SystemExit(f"recipe {name}: tests for {product}, which no step makes")
            for s in chain:
                if not self.step(s).get("tests"):
                    raise SystemExit(f"{product}: {s} is not a test (\"tests\": true)")
                self.params(self.step(s), r)
        used = {s for part in ("products", "tests") for c in r.get(part, {}).values() for s in c}
        for s in r.get("params", {}):
            if s not in used:
                raise SystemExit(f"recipe {name}: parameters for {s}, which it does not use")
        for p in r.get("game", {}):
            if p not in r.get("products", {}):
                raise SystemExit(f"recipe {name}: {p} is to go into the game, but no step makes it")
        return r
