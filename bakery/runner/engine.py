"""Decides what has to run, and runs it.

A step's key is the hash of its code, its programs' versions, its parameters and the content of its inputs. A key that was made
before is taken from the store. When a step runs and makes what it made last time, the steps after it have the same key as
before and do not run.

A test is a step too: it has a key, its result is stored, and it stands in the record of the bake. It runs on a product before
anything reads that product. If it fails, what needs the product is not made and the bake does not become the current one; the
rest is still made, so that one run shows every fault.
"""
import glob, json, os, shutil, tempfile, time

import room, store as stores
from recipes import WHOLE

FORMAT = 1   # part of every key: raise it when the meaning of job.json changes


class Failed(Exception):
    pass


class Part:
    """one step of one product, after it was looked up, planned or run"""
    def __init__(self, slot, step, key=None, tree=None, state="", why="", facts=None):
        self.slot, self.step, self.key, self.tree, self.state, self.why, self.facts = slot, step, key, tree, state, why, facts or {}
        self.result = None   # of a test

    def record(self):
        """all that is needed to say how this was made; code, inputs and files are trees of the store"""
        return {"step": self.step["name"], "key": self.key, "run": self.step["run"], **self.facts, "files": self.tree.hash,
                **({"result": self.result} if self.result else {})}


class Engine:
    """dry: only says what would run. fresh: runs everything, whatever the store holds."""

    def __init__(self, recipes, store, map_name, dry=False, fresh=False, say=print):
        self.recipes, self.store, self.map, self.dry, self.fresh, self.say = recipes, store, map_name, dry, fresh, say
        self.recipe, self.repo = recipes.check(map_name), recipes.repo
        self.parts, self.inputs, self.done, self.under_way, self.failed = [], {}, {}, [], {}
        self.last = store.read("last", map_name + ".json") or {}

    # inputs

    def roots(self):
        return {"data": os.path.join(self.repo, "port/data"), "map": os.path.join(self.repo, "public/cities", self.map, "v3")}

    def patterns(self, step, name):
        spec = step["reads"].get(name, {"from": ""})["from"]
        return spec if isinstance(spec, list) else [spec]

    def outside(self, spec, where):
        """files of the checkout, named by pattern: data:regions/*.json (port/data) or map:index.json (the old bake's map)"""
        patterns = spec["from"] if isinstance(spec["from"], list) else [spec["from"]]
        files, origin = {}, {}
        for pattern in patterns:
            kind, _, rest = pattern.partition(":")
            if kind not in self.roots():
                raise SystemExit(f"{where}: do not know where {pattern} is")
            root = self.roots()[kind]
            optional = rest.endswith("?")
            rest = rest.rstrip("?").replace("{data}", self.recipe.get("data", "")).replace("{map}", self.map)
            found = [p for p in sorted(glob.glob(os.path.join(root, rest))) if os.path.isfile(p)]
            if not found and not optional:
                raise SystemExit(f"{where}: no file {os.path.relpath(os.path.join(root, rest), self.repo)}")
            for p in found:
                name = os.path.relpath(p, root)
                files[name], origin[name] = self.store.hash_file(p), p
                self.inputs[os.path.relpath(p, self.repo)] = files[name]
        return stores.Tree(files, origin)

    def read(self, step, given, slot):
        """{input: tree}; None in place of a tree that is not made yet (only in a dry run). `given`: "before" for a step that
        refines what the one before it made, "tested" for a test"""
        out = dict(given)
        for name, spec in step["reads"].items():
            source = spec["from"]
            if isinstance(source, str) and source.startswith("product:"):
                product = source[8:]
                if product in self.recipe["products"]:
                    out[name] = self.product(product)
                elif not spec.get("optional"):
                    raise SystemExit(f"{slot} reads {product}, which no step of this recipe makes")
            else:
                out[name] = self.outside(spec, slot)
        return out

    # code

    def code(self, step):
        """the step's files by their place in the checkout: beside step.json, `repo:` from its top, `lib:` from bakery/lib"""
        files = {}
        given = ["lib:job.py"] + (["lib:testing.py"] if step.get("tests") else [])
        for pattern in [*step["code"], *given]:
            base = {"repo": self.repo, "lib": os.path.join(os.path.dirname(self.recipes.steps_folder), "lib")}[pattern.split(":")[0]] if ":" in pattern else step["folder"]
            found = sorted(glob.glob(os.path.join(base, pattern.split(":")[-1])))
            if not found:
                raise SystemExit(f"step {step['name']}: no code file {pattern}")
            for p in found:
                files[os.path.relpath(p, self.repo)] = p
        return stores.Tree({n: self.store.hash_file(p) for n, p in files.items()}, files)

    # steps

    def product(self, name):
        if name in self.done:
            return self.done[name]
        if name in self.failed:
            raise Failed(f"not made: {' > '.join([*self.under_way, name])}, which failed")
        if name in self.under_way:
            raise SystemExit("products that need each other: " + " > ".join([*self.under_way, name]))
        if name not in self.recipe.get("products", {}):
            raise SystemExit(f"no step of this recipe makes {name}")
        self.under_way.append(name)
        try:
            tree = None
            for i, step_name in enumerate(self.recipe["products"][name]):
                tree = self.part(f"{name}/{i + 1}-{step_name}", self.recipes.step(step_name), {"before": tree} if i else {}).tree
            self.test(name, tree)
        except Failed as e:
            self.failed[name] = e
            raise
        finally:
            self.under_way.pop()
        self.done[name] = tree
        return tree

    def test(self, name, tree=None):
        """every test of a product, also after one of them failed"""
        bad = []
        for step_name in self.recipe.get("tests", {}).get(name, []):
            part = self.part(f"{name}/{step_name}", self.recipes.step(step_name), {"tested": tree} if name != WHOLE else {})
            if part.tree:
                part.result = self.store.tree(part.tree.files["result.json"])
                bad += [f"{part.slot}: {c['name']}: {c['found']}" for c in part.result["checks"] if not c["ok"]]
        if bad:
            raise Failed(f"{name} did not pass its tests:\n  " + "\n  ".join(bad))

    def part(self, slot, step, given):
        inputs, code = self.read(step, given, slot), self.code(step)
        program = room.tool(step["run"][0])
        facts = {"code": code.hash, "program": program[1], "parameters": self.recipes.params(step, self.recipe),
                 "inputs": {k: t.hash if t is not None else None for k, t in inputs.items()}}
        if any(t is None for t in inputs.values()):
            return self.note(Part(slot, step, None, None, "perhaps", "waits for " + ", ".join(k for k, t in inputs.items() if t is None)))
        if not self.dry:   # what the record of a bake points to
            self.store.keep(code, contents=True)
            for name, t in inputs.items():
                self.store.keep(t, contents=all(p.startswith("data:") for p in self.patterns(step, name)))
        key = stores.hash_json({"format": FORMAT, "step": step["name"], "run": step["run"], "writes": step["writes"], "path": step.get("path", []), **facts})
        made = None if self.fresh else self.store.action(key)
        if made:
            if not self.dry:
                self.store.keep(stores.Tree(made["files"]))
            return self.note(Part(slot, step, key, stores.Tree(made["files"]), "stored", "", facts))
        why = "asked for" if self.fresh else self.reason(slot, facts)
        if self.dry:
            return self.note(Part(slot, step, key, None, "runs", why, facts))
        return self.note(self.run(slot, step, key, inputs, code, facts, why))

    def note(self, part):
        self.parts.append(part)
        if self.dry or part.state != "stored":
            self.say(f"  {part.state:8} {part.slot}" + (f"  ({part.why})" if part.why else ""))
        return part

    def reason(self, slot, facts):
        old = self.last.get(slot)
        if not old:
            return "new"
        changed = [k for k in ("code", "program", "parameters") if old.get(k) != facts[k]]
        changed += [k for k in facts["inputs"] if old.get("inputs", {}).get(k) != facts["inputs"][k]]
        return "changed: " + ", ".join(changed) if changed else "its result is gone or damaged"

    def run(self, slot, step, key, inputs, code, facts, why):
        begun = time.time()
        work = tempfile.mkdtemp(prefix=step["name"] + "-", dir=self.store.path("tmp"))
        try:
            try:
                for name, tree in inputs.items():
                    self.store.lay_out(tree, os.path.join(work, "in", name))
                self.store.lay_out(code, os.path.join(work, "code"))
            except stores.Damaged as e:
                raise Failed(f"{slot}: {e}")
            out = os.path.join(work, "out")
            os.makedirs(out)
            job = {"in": {n: os.path.join(work, "in", n) for n in inputs}, "params": facts["parameters"], "out": out}
            with open(os.path.join(work, "job.json"), "w", encoding="utf-8") as f:
                json.dump(job, f, ensure_ascii=False)
            home = os.path.join(work, "code")
            paths = [os.path.join(home, os.path.relpath(os.path.dirname(self.recipes.steps_folder), self.repo), "lib")]
            paths += [os.path.join(home, p) for p in step.get("path", [])]
            done, strict = room.run([room.tool(step["run"][0])[0], *step["run"][1:]], work, os.path.join(home, os.path.relpath(step["folder"], self.repo)), self.repo, paths)
            if done.returncode:
                raise Failed(f"{slot} failed ({done.returncode}):\n" + "\n".join((done.stdout + done.stderr).strip().split("\n")[-30:]))
            files = self.collect(slot, step, out)
        finally:
            shutil.rmtree(work, ignore_errors=True)
        seconds = round(time.time() - begun, 2)
        old = self.store.read("actions", key + ".json") if self.fresh else None
        self.store.write({"step": step["name"], "slot": slot, "files": files, "seconds": seconds, "strict": strict, "facts": facts}, "actions", key + ".json")
        self.store.keep(stores.Tree(files))
        part = Part(slot, step, key, stores.Tree(files), "ran", f"{why}; {seconds:.1f} s", facts)
        if old and old["files"] != files:
            raise Failed(f"{slot} is not repeatable: the same inputs gave other files ({', '.join(sorted(k for k in {**old['files'], **files} if old['files'].get(k) != files.get(k))[:5])})")
        return part

    def collect(self, slot, step, out):
        """what the step wrote, which must be what it said it would"""
        found = sorted(os.path.relpath(os.path.join(d, f), out) for d, _, fs in os.walk(out) for f in fs)
        allowed = {os.path.relpath(p, out) for w in step["writes"] for p in glob.glob(os.path.join(out, w.rstrip("?")))}
        if extra := [f for f in found if f not in allowed]:
            raise Failed(f"{slot} wrote files it did not announce: {', '.join(extra[:5])}")
        for w in step["writes"]:
            if not w.endswith("?") and not glob.glob(os.path.join(out, w)):
                raise Failed(f"{slot} did not write {w}")
        return {f: self.store.put(os.path.join(out, f)) for f in found}

    def all(self, only=None):
        """everything that can be made; then says what failed"""
        faults = []
        for name in only or self.recipe.get("products", {}):
            try:
                self.product(name)
            except Failed as e:
                faults.append(str(e))
        if not only and not faults:
            try:
                self.test(WHOLE)
            except Failed as e:
                faults.append(str(e))
        if not self.dry:
            self.store.write({**self.last, **{p.slot: p.facts for p in self.parts}}, "last", self.map + ".json")
        if faults:
            raise Failed("\n".join(dict.fromkeys(faults)))
        return self.done
