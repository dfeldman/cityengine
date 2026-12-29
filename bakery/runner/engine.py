"""Decides what has to run, and runs it.

A step's key is the hash of its code, its programs' versions, its parameters and the content of its inputs. A key that was made
before is taken from the store. When a step runs and makes what it made last time, the steps after it have the same key as
before and do not run.

A test is a step too: it has a key, its result is stored, and it stands in the record of the bake. It runs on a product before
anything reads that product. If it fails, what needs the product is not made and the bake does not become the current one; the
rest is still made, so that one run shows every fault.
"""
import glob, json, os, re, shutil, tempfile, time

import browser, compiled, imports, programs, room, store as stores
from inputs import Inputs
from packages import Packages
from recipes import PARAM, WHOLE, of_products
from wheels import Wheels

FORMAT = 1   # part of every key: raise it when the meaning of job.json changes


class Failed(Exception):
    pass


class Part:
    """one step of one product, after it was looked up, planned or run"""
    def __init__(self, slot, step, key=None, tree=None, state="", why="", facts=None):
        self.slot, self.step, self.key, self.tree, self.state, self.why, self.facts = slot, step, key, tree, state, why, facts or {}
        self.result = None   # of a test
        self.origins = {}    # {input: [what stands before its paths among the inputs of the bake]}

    def record(self):
        """all that is needed to say how this was made; code, inputs and files are trees of the store"""
        return {"step": self.step["name"], "key": self.key, "run": self.step["run"], **self.facts, "from": self.origins, "files": self.tree.hash,
                **({"result": self.result} if self.result else {})}


class Engine:
    """dry: only says what would run. fresh: runs everything, whatever the store holds."""

    def __init__(self, recipes, store, map_name, dry=False, fresh=False, say=print):
        self.recipes, self.store, self.map, self.dry, self.fresh, self.say = recipes, store, map_name, dry, fresh, say
        self.recipe, self.repo = recipes.check(map_name), recipes.repo
        self.inputs = Inputs(store, self.repo, map_name, self.recipe.get("data", ""), take=not dry, place=self.recipe.get("place"),
                             maps={m: {**o, "data": recipes.recipe(m).get("data", "")} for m, o in self.recipe.get("maps", {}).items()})
        self.packages, self.wheels = Packages(store, self.repo), Wheels(store, self.repo)
        self.parts, self.done, self.under_way, self.failed, self._code, self._mains = [], {}, [], {}, {}, {}
        self.last = store.read("last", map_name + ".json") or {}

    # inputs

    def reads(self, step):
        """{input: where from}, with `{param:NAME}` replaced by that parameter: so a recipe can name a source or a product.
        A list, or an object {name: reason}, stands for one place for each name in it"""
        params = self.recipes.params(step, self.recipe)

        def fill(text):
            out = [text]
            for name in dict.fromkeys(PARAM.findall(text)):
                values = params[name] if isinstance(params[name], (list, dict)) else [params[name]]
                out = [t.replace(f"{{param:{name}}}", str(v)) for t in out for v in values]
            return out

        def filled(given):
            if isinstance(given, list):
                return [t for p in given for t in fill(p)]
            return fill(given) if any(isinstance(params[n], (list, dict)) for n in PARAM.findall(given)) else fill(given)[0]
        return {k: {**spec, "from": filled(spec["from"])} for k, spec in step["reads"].items()}

    def read(self, step, given, slot):
        """{input: tree}; None in place of a tree that is not made yet (only in a dry run). `given`: "before" for a step that
        refines what the one before it made, "tested" for a test"""
        out = dict(given)
        for name, spec in self.reads(step).items():
            if wanted := of_products(spec):
                known = [(p, pattern) for p, pattern in wanted if p in self.recipe["products"]]
                if len(known) < len(wanted) and not spec.get("optional"):
                    raise SystemExit(f"{slot} reads {', '.join(p for p, _ in wanted if (p, _) not in known)}, which no step of this recipe makes")
                if known:
                    out[name] = self.some(slot, name, [(self.product(p), p, pattern) for p, pattern in known])
            else:
                out[name] = self.inputs.find(spec, slot)[0]
        return out

    def some(self, slot, name, parts):
        """the files of products that an input asks for: `product:map` is all of them, `product:map/*.json` those that fit. So a step
        does not run again for a file it never reads"""
        if any(tree is None for tree, *_ in parts):
            return None
        if len(parts) == 1 and not parts[0][2]:
            return parts[0][0]
        files = {}
        for tree, product, pattern in parts:
            fits = re.compile(glob.translate(pattern or "**", recursive=True, include_hidden=True, seps="/")).match
            found = {p: h for p, h in tree.files.items() if fits(p)}
            if not found:
                raise Failed(f"{slot}: {name}: {product} has no file {pattern}")
            if two := [p for p, h in found.items() if files.get(p, h) != h]:
                raise SystemExit(f"{slot}: {name}: two different files would be {two[0]}")
            files.update(found)
        return stores.Tree(files)

    def check(self, only=None):
        """finds every file of every step that is going to be used, so that a mistake stops the bake before it starts"""
        products = self.recipe.get("products", {})
        todo, seen = list(only or [*products, WHOLE]), set()
        while todo:
            name = todo.pop(0)
            if name in seen:
                continue
            seen.add(name)
            for step in map(self.recipes.step, [*products.get(name, []), *self.recipe.get("tests", {}).get(name, [])]):
                self.code(step)
                self.packages.find(step.get("packages", []))
                programs.versions(step.get("programs", []))
                if step.get("browser"):
                    browser.find(self.repo, step["browser"])
                if step.get("python"):
                    self.wheels.find(step["python"]), self.wheels.python()
                for spec in self.reads(step).values():
                    if wanted := of_products(spec):
                        todo += [p for p, _ in wanted]
                    else:
                        self.inputs.find(spec, f"step {step['name']}")

    # code

    def code(self, step):
        """the step's files by their place in the checkout: beside step.json, `repo:` from its top, `lib:` from bakery/lib;
        with `imports:` before that: the file and all it imports; with `includes:` a C++ program and its headers"""
        if step["name"] in self._code:
            return self._code[step["name"]]
        files, mains = {}, {}
        given = ["lib:job.py"] + (["lib:testing.py"] if step.get("tests") else [])
        for pattern in [*step["code"], *given]:
            *kinds, rest = pattern.split(":")
            follow = kinds[0] if kinds[:1] in (["imports"], ["includes"]) else None
            path = self.place(step, pattern.removeprefix(f"{follow}:"))
            if follow:
                try:
                    if follow == "imports":
                        names = imports.follow(path, self.repo, self.store)
                    else:
                        main, told = os.path.relpath(path, self.repo), self.told(step)[0]
                        names = compiled.follow(main, self.repo, told, self.more(step))
                        mains[compiled.name_of(rest)] = main, {n: os.path.join(self.repo, n) for n in names}
                    files.update({n: os.path.join(self.repo, n) for n in names})
                except SystemExit as e:
                    raise SystemExit(f"step {step['name']}: {e}")
                continue
            found = sorted(glob.glob(path))
            if not found:
                raise SystemExit(f"step {step['name']}: no code file {pattern}")
            for p in found:
                files[os.path.relpath(p, self.repo)] = p
        self._code[step["name"]] = stores.Tree({n: self.store.hash_file(p) for n, p in files.items()}, files)
        self._mains[step["name"]] = mains
        return self._code[step["name"]]

    def place(self, step, written):
        """where a file or folder of a step's code is: FILE, repo:FILE or lib:FILE"""
        *kinds, rest = written.split(":")
        bases = {"repo": self.repo, "lib": os.path.join(os.path.dirname(self.recipes.steps_folder), "lib")}
        if len(kinds) > 1 or kinds and kinds[0] not in bases:
            raise SystemExit(f"step {step['name']}: do not know where the code {written} is")
        return os.path.normpath(os.path.join(bases[kinds[0]] if kinds else step["folder"], rest))

    def told(self, step):
        """what the C++ compiler is told for a step: (flags, libraries)"""
        return compiled.flags(step, lambda p: os.path.relpath(self.place(step, p), self.repo))

    def more(self, step):
        """the other files of its program ("sources"), as paths of the checkout"""
        out = []
        for written in step.get("c++", {}).get("sources", []):
            if not (found := sorted(glob.glob(self.place(step, written)))):
                raise SystemExit(f"no code file {written}")
            out += [os.path.relpath(p, self.repo) for p in found]
        return out

    def compile(self, slot, step, code):
        """{name: hash} of the C++ programs of a step"""
        out = {}
        for name, (main, files) in self._mains[step["name"]].items():
            try:
                out[name] = compiled.make(self.store, self.repo, main, stores.Tree({n: code.files[n] for n in files}, files), *self.told(step), more=self.more(step), fresh=self.fresh)
            except ValueError as e:
                raise Failed(f"{slot}: {main} does not compile:\n{e}")
        return out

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
        program = compiled.tool() if step["run"][0] == "c++" else self.wheels.python() if step.get("python") else room.tool(step["run"][0])
        facts = {"code": code.hash, "program": program[1], "parameters": self.recipes.params(step, self.recipe),
                 "inputs": {k: t.hash if t is not None else None for k, t in inputs.items()}}
        if step.get("packages"):
            facts["packages"] = self.packages.find(step["packages"])
        if step.get("python"):
            facts["python"] = self.wheels.find(step["python"])
        if step.get("programs"):
            facts["programs"] = programs.versions(step["programs"])
        if step.get("browser"):
            facts["browser"] = browser.find(self.repo, step["browser"])[1]
        if self._mains[step["name"]]:
            facts["compiler"] = {"version": compiled.tool()[1], "flags": [*self.told(step)], **({"more": more} if (more := self.more(step)) else {})}
        if any(t is None for t in inputs.values()):
            return self.note(Part(slot, step, None, None, "perhaps", "waits for " + ", ".join(k for k, t in inputs.items() if t is None)))
        if not self.dry:   # what the record of a bake points to
            self.store.keep(code, contents=self.repo)
            for t in inputs.values():
                self.store.keep(t, contents=self.inputs.roots()["data"])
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
        part.origins = {k: self.inputs.find(spec, part.slot)[1] for k, spec in self.reads(part.step).items() if not of_products(spec)}
        if self.dry or part.state != "stored":
            self.say(f"  {part.state:8} {part.slot}" + (f"  ({part.why})" if part.why else ""))
        return part

    def reason(self, slot, facts):
        old = self.last.get(slot)
        if not old:
            return "new"
        changed = [k for k in ("code", "program", "parameters", "packages", "python", "programs", "browser", "compiler") if old.get(k) != facts.get(k)]
        changed += [k for k in facts["inputs"] if old.get("inputs", {}).get(k) != facts["inputs"][k]]
        return "changed: " + ", ".join(changed) if changed else "its result is gone or damaged"

    def run(self, slot, step, key, inputs, code, facts, why):
        begun = time.time()
        made = self.compile(slot, step, code)
        work = tempfile.mkdtemp(prefix=step["name"] + "-", dir=self.store.path("tmp"))
        try:
            try:
                for name, tree in inputs.items():
                    self.store.lay_out(tree, os.path.join(work, "in", name))
                self.store.lay_out(code, os.path.join(work, "code"))
            except stores.Damaged as e:
                raise Failed(f"{slot}: {e}")
            if step.get("packages"):
                self.packages.lay_out(step["packages"], os.path.join(work, "code"))
            out = os.path.join(work, "out")
            os.makedirs(out)
            job = {"in": {n: os.path.join(work, "in", n) for n in inputs}, "params": facts["parameters"], "out": out}
            if step.get("reuses"):
                job["known"] = os.path.join(work, "known")
                self.store.lay_out(stores.Tree({} if self.fresh else self.known(step, facts)), job["known"])
            if step.get("programs") or made:
                job["programs"] = {**programs.lay_out(step.get("programs", []), os.path.join(work, "tools"), self.repo), **{n: os.path.join(work, "programs", n) for n in made}}
            if step.get("browser"):
                job["browser"] = browser.lay_out(self.repo, step["browser"], os.path.join(work, "browser"))
            self.store.lay_out(stores.Tree(made), os.path.join(work, "programs"))
            for n in made:
                os.chmod(job["programs"][n], 0o755)
            with open(os.path.join(work, "job.json"), "w", encoding="utf-8") as f:
                json.dump(job, f, ensure_ascii=False)
            home = os.path.join(work, "code")
            paths = [os.path.join(home, os.path.relpath(os.path.dirname(self.recipes.steps_folder), self.repo), "lib")]
            paths += [os.path.join(home, p) for p in step.get("path", [])]
            python = None
            if step["run"][0] == "c++":
                command = [job["programs"][compiled.name_of(step["run"][1])], *step["run"][2:]]
            elif step.get("python"):
                self.wheels.lay_out(step["python"], os.path.join(work, "python"))
                paths.append(os.path.join(work, "python"))
                program, _, python = self.wheels.python()
                command = [program, *step["run"][1:]]
            else:
                command = [room.tool(step["run"][0])[0], *step["run"][1:]]
            done, strict = room.run(command, work, os.path.join(home, os.path.relpath(step["folder"], self.repo)), self.repo, paths, python)
            if done.returncode:
                raise Failed(f"{slot} failed ({done.returncode}):\n" + "\n".join((done.stdout + done.stderr).strip().split("\n")[-30:]))
            files = self.collect(slot, step, out)
        finally:
            shutil.rmtree(work, ignore_errors=True)
        seconds = round(time.time() - begun, 2)
        old = self.store.read("actions", key + ".json") if self.fresh else None
        self.store.write({"step": step["name"], "slot": slot, "files": files, "seconds": seconds, "strict": strict, "facts": facts}, "actions", key + ".json")
        self.store.keep(stores.Tree(files))
        if step.get("reuses"):
            self.remember(step, facts, files)
        part = Part(slot, step, key, stores.Tree(files), "ran", f"{why}; {seconds:.1f} s", facts)
        if old and old["files"] != files:
            raise Failed(f"{slot} is not repeatable: the same inputs gave other files ({', '.join(sorted(k for k in {**old['files'], **files} if old['files'].get(k) != files.get(k))[:5])})")
        return part

    # A step whose files are each made of one piece of its input, and named by the content of that piece, says "reuses": [which of its files].
    # It finds those it made before, from whatever input, in the folder `known` of its job. All but the inputs must be the same: code,
    # program, parameters. --fresh gives it none, and stops if a file then differs from what was reused.

    def known(self, step, facts):
        """{file: hash} of what this step made before, as far as it is still there"""
        return {f: h for f, h in (self.store.read("known", self.sort(step, facts)) or {}).items() if self.store.has(h)}

    def remember(self, step, facts, files):
        fits = [re.compile(glob.translate(w)).match for w in step["reuses"]]
        self.store.write({**self.known(step, facts), **{f: h for f, h in files.items() if any(m(f) for m in fits)}}, "known", self.sort(step, facts))

    def sort(self, step, facts):
        return stores.hash_json({"step": step["name"], **{k: v for k, v in facts.items() if k != "inputs"}}) + ".json"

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
        self.check(only)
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
