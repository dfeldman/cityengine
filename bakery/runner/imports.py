"""`imports:FILE` in a step's code: FILE and every module it imports by relative path, for TypeScript and JavaScript.

Follows `import`, `export ... from`, and import() and require() of a literal text. `import type` is gone before the program runs, so it
is not followed. What is put together at run time (import(name), new URL(...)) cannot be seen: name such a file in `code` too.
Comments, texts and templates are read as such, so an import that stands in one of them does not count.
"""
import json, os, re

VERSION = 1   # raise it when this file finds other imports than before
ENDINGS = ("", ".ts", ".tsx", ".mts", ".js", ".mjs", ".json", "/index.ts", "/index.js")
BEFORE_REGEX = r"(?:(?<=[(,=:\[!&|?{};>+~])|(?<=\breturn)|(?<=^))"
CODE = re.compile(r"(?P<gap>//[^\n]*|/\*.*?\*/)|(?P<text>\"(?:[^\"\\\n]|\\.)*\"|'(?:[^'\\\n]|\\.)*')"
                  r"|" + BEFORE_REGEX + r"(?P<regex>[ \t]*/(?![/*])(?:[^/\\\[\n]|\\.|\[(?:[^\]\\\n]|\\.)*\])+/)|(?P<sign>[`{}])", re.S | re.M)
TEMPLATE = re.compile(r"(?:[^`\\$]|\\.|\$(?!\{))*(`|\$\{|\Z)", re.S)
STATIC = re.compile(r"(?<![\w$.])(?:import|export)\b(?P<what>(?:(?!\b(?:import|export)\b)[\w$*\s{},\"])*?)\bfrom\s*\"(\d+)\"|(?<![\w$.])import\s*\"(\d+)\"|(?<![\w$.])(?:import|require)\s*\(\s*\"(\d+)\"")


def bare(source):
    """(the code with nothing in its comments, regular expressions and templates and a number for each text, [text])"""
    out, texts, depth, at = [], [], [], 0
    while m := CODE.search(source, at):
        out.append(source[at:m.start()])
        at, sign = m.end(), m["sign"]
        if m["text"]:
            out.append(f'"{len(texts)}"')
            texts.append(m["text"][1:-1])
        elif sign == "{":
            depth.append("{")
            out.append("{")
        elif sign == "}" and (not depth or depth.pop() == "{"):
            out.append("}")
        elif sign:   # a template begins, or goes on after ${...}
            t = TEMPLATE.match(source, at)
            if sign == "`" and t[1] == "`":
                out.append(f'"{len(texts)}"')
                texts.append(source[at:t.end() - 1])
            else:
                out.append(" ")
            if t[1] == "${":
                depth.append("$")
            at = t.end()
        else:
            out.append(" ")
    return "".join(out) + source[at:], texts


def named(source):
    """the relative paths a module imports, as it writes them"""
    code, texts = bare(source)
    out = []
    for m in STATIC.finditer(code):
        if not re.match(r"\s*type\s+(?!from\b)", m["what"] or ""):
            out.append(texts[int(m[2] or m[3] or m[4])].split("?")[0])
    return list(dict.fromkeys(p for p in out if re.match(r"\.\.?/", p)))


def follow(entry, repo, store):
    """[path in the checkout] of a module and all it needs"""
    store.db.execute("create table if not exists imports (hash text primary key, names text)")
    done, todo = {}, [(entry, "")]
    while todo:
        path, asked = todo.pop()
        found = next((path + e for e in ENDINGS if os.path.isfile(path + e)), None)
        if not found and path.endswith(".js"):
            found = next((path[:-3] + e for e in (".ts", ".tsx") if os.path.isfile(path[:-3] + e)), None)
        name = os.path.relpath(found or path, repo)
        if not found:
            raise SystemExit(f"no code file {name}{asked}")
        if name.startswith(".."):
            raise SystemExit(f"{name} is outside the checkout{asked}")
        if name in done:
            continue
        done[name] = found
        if found.endswith(".json"):
            continue
        key = f"{VERSION}:{store.hash_file(found)}"
        row = store.db.execute("select names from imports where hash = ?", (key,)).fetchone()
        if not row:
            with open(found, encoding="utf-8") as f:
                row = (json.dumps(named(f.read())),)
            store.db.execute("insert or replace into imports values (?, ?)", (key, *row))
        todo += [(os.path.normpath(os.path.join(os.path.dirname(found), p)), f", which {name} imports") for p in json.loads(row[0])]
    return sorted(done)
