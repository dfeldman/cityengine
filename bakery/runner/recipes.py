"""Recipes and steps as they are written down, checked when read. A mistake here stops the bake before it starts.

A recipe, bakery/recipes/<map>.json:
  extends    another recipe; objects merge key by key, everything else is replaced
  data       the folder of port/data/cities this map takes its data from (a test area names its city)
  products   {product: [step, ...]}; "+" stands for the chain of the recipe it extends
  tests      {product: [test step, ...]}, run on the product before anything reads it; under "bake": after everything else
  params     {step: {parameter: value}}
  game       {product: folder of the game}; a product that is not named here is an intermediate

A step, bakery/steps/<name>/step.json: README.md, "A step".
"""
import glob, json, os

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(BAKERY)
RECIPE_KEYS = {"extends", "data", "products", "tests", "params", "game"}
STEP_KEYS = {"name", "does", "reads", "refines", "writes", "params", "run", "code", "path", "tests"}
WHOLE = "bake"   # the name under `tests` for what looks at the whole bake
TYPES = {"number": (int, float), "string": str, "boolean": bool, "list": list, "object": dict}


def load(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except json.JSONDecodeError as e:
        raise SystemExit(f"{os.path.relpath(path, REPO)}: {e}")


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
        return s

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
