"""Node packages a step declares (`packages` in step.json): finds them and what they depend on in node_modules of the checkout, or of the
main checkout when a worktree has none, and copies exactly these into the clean room. Their versions are part of the step's key.
"""
import functools, json, os, re, shutil, subprocess

import store as stores

NOT_TAKEN = ("node_modules", ".git")


@functools.cache
def main(repo):
    """the main checkout, when this is a worktree of it"""
    git = subprocess.run(["git", "-C", repo, "rev-parse", "--git-common-dir"], capture_output=True, text=True).stdout.strip()
    return os.path.dirname(os.path.realpath(os.path.join(repo, git))) if git else os.path.realpath(repo)


def home(repo):
    """the node_modules to take from"""
    own = os.path.join(repo, "node_modules")
    if os.path.isdir(own) and any(not n.startswith(".") for n in os.listdir(own)):   # (vitest makes one that holds only its own .vite)
        return own
    other = os.path.join(main(repo), "node_modules")
    if not os.path.isdir(other):
        raise SystemExit(f"no node_modules in {repo}: npm install")
    return other


def lookup(root, inside, name):
    """as Node does it: beside the package that asks, then further up. The place is a path in root"""
    parts = inside.split("/node_modules/") if inside else []
    for n in range(len(parts), -1, -1):
        rel = "/node_modules/".join([*parts[:n], name])
        if os.path.isfile(os.path.join(root, rel, "package.json")):
            return rel
    return None


class Packages:
    def __init__(self, store, repo):
        self.store, self.repo, self._found = store, repo, {}

    def find(self, names):
        """{place in node_modules: version} of these packages and all they need"""
        if not names:
            return {}
        if tuple(names) not in self._found:
            root, out = home(self.repo), {}
            todo = [("", n, False) for n in names]
            while todo:
                asks, name, optional = todo.pop()
                rel = lookup(root, asks, name)
                if not rel and not optional:
                    raise SystemExit(f"package {name} is not in {root}" + (f", and {asks} needs it" if asks else ""))
                if not rel or rel in out:
                    continue
                with open(os.path.join(root, rel, "package.json"), encoding="utf-8") as f:
                    p = json.load(f)
                out[rel] = p.get("version", "") + self.content(os.path.join(root, rel))
                loose = p.get("optionalDependencies", {})
                may = {k for k, v in p.get("peerDependenciesMeta", {}).items() if v.get("optional")}
                todo += [(rel, n, n in loose) for n in {**p.get("dependencies", {}), **loose}]
                todo += [(rel, n, False) for n in p.get("peerDependencies", {}) if n not in may]
            self._found[tuple(names)] = dict(sorted(out.items()))
        return self._found[tuple(names)]

    def content(self, folder):
        """a package that is a link to a folder one works in: its version says nothing, so its files count"""
        if not os.path.islink(folder):
            return ""
        real, files = os.path.realpath(folder), []
        for d, below, names in os.walk(real):
            below[:] = [b for b in below if b not in NOT_TAKEN]
            files += [p for n in names if os.path.isfile(p := os.path.join(d, n))]
        return " " + stores.hash_json({os.path.relpath(p, real): h for p, h in self.store.hash_files(files).items()})

    def lay_out(self, names, folder):
        root = home(self.repo)
        for rel in sorted(self.find(names), key=lambda r: r.count("/node_modules/")):
            src, dst = os.path.join(root, rel), os.path.join(folder, "node_modules", rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            if os.path.islink(src) or not stores.clone(src, dst):
                shutil.copytree(src, dst, copy_function=stores.copy, ignore=lambda d, names: [n for n in names if n in NOT_TAKEN])
            shutil.rmtree(os.path.join(dst, "node_modules"), ignore_errors=True)   # what it needs comes on its own
