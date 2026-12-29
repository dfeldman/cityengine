"""Python packages a step declares: `"python": ["numpy", "PIL"]` in its step.json, by the names it imports them under.

bakery/python.txt says which Python and which versions. `bake python` lays them out once in the store (`python/<hash of that file>`), with
uv, which may download; a bake does not. A step gets those it named and what these need; no other can be imported. It runs with that
Python instead of the one that runs the bake, and versions and the kind of machine they were made for are part of its key.
"""
import functools, os, re, shutil, subprocess

import store as stores

LIST = "bakery/python.txt"
NAME = re.compile(r"[A-Za-z_]\w*")


def faults(names):
    if not isinstance(names, list) or not all(isinstance(n, str) and NAME.fullmatch(n) for n in names):
        return '"python" must be a list of names of Python packages, as one imports them'


def found(version):
    return subprocess.run(["uv", "python", "find", "--offline", "--no-project", version], capture_output=True, text=True).stdout.strip()


@functools.cache
def interpreter(version):
    """(where it is, what it says of its version, the folder it is installed in)"""
    if not shutil.which("uv"):
        raise SystemExit("uv is not installed")
    path = found(version)
    if not path:
        raise SystemExit(f"Python {version} is not here: bake python")
    said = subprocess.run([path, "-I", "-c", "import sys; print(sys.version.split()[0]); print(sys.base_prefix)"], capture_output=True, text=True).stdout.split("\n")
    return path, f"Python {said[0]}", said[1]


class Wheels:
    def __init__(self, store, repo):
        self.store, self.list, self._made = store, os.path.join(repo, LIST), None

    def wanted(self):
        """(version of Python, [name==version])"""
        if not os.path.isfile(self.list):
            raise SystemExit(f"no {LIST}")
        with open(self.list, encoding="utf-8") as f:
            text = f.read()
        version = re.search(r"^# python (\S+)$", text, re.M)
        if not version:
            raise SystemExit(f"{LIST} does not say which Python: # python 3.13.9")
        return version[1], [line.strip() for line in text.split("\n") if line.strip() and not line.startswith("#")]

    def home(self):
        return self.store.path("python", stores.hash_json(self.wanted())[:16])

    def install(self):
        """lays them out, and says where"""
        version, packages = self.wanted()
        home = self.home()
        if not os.path.isdir(home):
            if not found(version):
                subprocess.run(["uv", "python", "install", version], check=True)
            shutil.rmtree(home + ".new", ignore_errors=True)
            subprocess.run(["uv", "pip", "install", "--python", version, "--no-deps", "--only-binary", ":all:", "--target", home + ".new", *packages], check=True)
            os.rename(home + ".new", home)
        self._made = None
        return home

    def there(self):
        """{name of a package as one imports it: (what it is, its files and folders, the packages it needs)}"""
        if self._made is None:
            home = self.home()
            if not os.path.isdir(home):
                raise SystemExit(f"the packages of {LIST} are not laid out: bake python")
            infos, out = {}, {}
            for d in sorted(n for n in os.listdir(home) if n.endswith(".dist-info")):
                with open(os.path.join(home, d, "METADATA"), encoding="utf-8") as f:
                    head = f.read().split("\n\n")[0]
                with open(os.path.join(home, d, "WHEEL"), encoding="utf-8") as f:
                    tags = re.findall(r"^Tag: (.*)$", f.read(), re.M)
                with open(os.path.join(home, d, "RECORD"), encoding="utf-8") as f:
                    tops = sorted({line.split("/")[0].split(",")[0] for line in f if not line.startswith(("..", "/", '"'))} - {"bin", "__pycache__"})
                name, version = (re.search(rf"^{k}: (.*)$", head, re.M)[1] for k in ("Name", "Version"))
                needs = [re.match(r"[\w.-]+", n)[0].lower() for n in re.findall(r"^Requires-Dist: (.*)$", head, re.M) if ";" not in n]
                infos[name.lower()] = f"{version} {' '.join(tags)}", tops, needs
            for name, (what, tops, needs) in infos.items():
                for top in tops:
                    if not top.endswith(".dist-info"):
                        out[top.removesuffix(".py")] = name
            self._made = infos, out
        return self._made

    def closure(self, names):
        """the packages of these names and all they need, by the names they are installed under"""
        infos, modules = self.there()
        todo, out = [], []
        for n in names:
            if n not in modules:
                raise SystemExit(f"Python package {n} is not in {LIST}")
            todo.append(modules[n])
        while todo:
            name = todo.pop()
            if name not in infos:
                raise SystemExit(f"{LIST} lacks {name}, which another package needs")
            if name not in out:
                out.append(name)
                todo += infos[name][2]
        return sorted(out)

    def find(self, names):
        """{package: version and the machine it is for} of these and all they need; part of the key"""
        return {n: self.there()[0][n][0] for n in self.closure(names)} if names else {}

    def python(self):
        return interpreter(self.wanted()[0])

    def lay_out(self, names, folder):
        home = self.home()
        os.makedirs(folder, exist_ok=True)
        for name in self.closure(names):
            for top in self.there()[0][name][1]:
                src, dst = os.path.join(home, top), os.path.join(folder, top)
                if not stores.clone(src, dst):
                    shutil.copytree(src, dst) if os.path.isdir(src) else stores.copy(src, dst)
