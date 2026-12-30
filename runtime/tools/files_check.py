"""The static check of files.py: every path in the game's sources belongs to a declaration (runtime/data/files/*.json).

A string literal that looks like a data path must be part of a path of a declaration whose `by` names the source file
(so a new reader of old data says so too). A literal put together at run time is matched piece by piece: "%s", "%d" are
gaps. What is no game data stands in not-data.json with its reason."""
import collections, json, os, re

ROOTS = ('base', 'geo', 'godot/src', 'engine')
SKIP = ('third_party', 'build', 'tools', 'variants', 'ios', 'tests')
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
FOLDER = re.compile(r'^/?(public|runtime|kits|docs|src|tools|assets|data|cities|landmarks|post|v3|places|signs|people|mh|tex|proxy|targets|species|tune)/')
KIND = re.compile(r'\.(png|jpe?g|webp|glb|gltf|bin|json|ktx2?|bank|tex|txt|conf|html|md|libs|gdshader)$')
GAP = re.compile(r'%[-0-9.]*l*[a-z]')


def literals(repo):
    """{(literal, source file name): 'file:line'}"""
    out = {}
    for root in ROOTS:
        for d, subs, files in os.walk(f'{repo}/runtime/{root}'):
            subs[:] = [s for s in subs if s not in SKIP]
            for f in files:
                if not f.endswith(('.h', '.hpp', '.cpp', '.mm', '.inl')):
                    continue
                for n, line in enumerate(open(f'{d}/{f}', errors='replace'), 1):
                    if line.lstrip().startswith(('//', '*', '/*', '#include')):
                        continue
                    for m in LITERAL.finditer(re.sub(r'\s//[^"]*$', '', line)):
                        v = m.group(1)
                        if ' ' not in v and not v.startswith('.') and '\\' not in v and (FOLDER.search(v) or KIND.search(v)):
                            out.setdefault((v, f), f'{os.path.relpath(d, repo)}/{f}:{n}')
    return out


def _matches(literal, path):
    at = 0
    for piece in GAP.split(literal.lstrip('/')):
        at = path.find(piece, at)
        if at < 0:
            return False
        at += len(piece)
    return True


def uncovered(expanded):
    from files import REPO
    paths = collections.defaultdict(set)   # source file -> paths its declarations stand for
    for _, e, keys in expanded:
        written = e.get('path', e.get('first', []))
        some = set(keys) | set([written] if isinstance(written, str) else written)
        some |= set(e.get('literals', []))   # (what the source writes, where that is not the path itself)
        some |= {e[k] for k in ('index', 'base') if isinstance(e.get(k), str)} | set(e.get('libraries', []))
        for by in e.get('by', []):
            paths[by] |= some
    known = {(x['literal'], b) for x in json.load(open(REPO + '/runtime/data/files/not-data.json'))['literals'] for b in x['by']}
    out, found = [], literals(REPO)
    for (v, f), at in sorted(found.items(), key=lambda x: x[1]):
        if v.startswith('res://'):
            if not os.path.isfile(REPO + '/runtime/godot/' + v[6:]) and not os.path.isfile(REPO + '/runtime/engine/' + v[6:]) and '%' not in v:
                out.append(f'{at}: "{v}" is not there')
        elif (v, f) not in known and not any(_matches(v, p) for p in paths[f]):
            out.append(f'{at}: "{v}" belongs to no declaration with {f} in `by` (runtime/data/files)')
    all_keys = {k for _, _, keys in expanded for k in keys}
    for city, e, _ in expanded:
        index = e.get('index')
        if isinstance(index, str) and index.replace('{city}', city) not in all_keys:
            out.append(f"runtime/data/files/{e['feature']}.json: {e['name']} reads {index}, which is declared nowhere")
    names = {f for _, f in found}
    out += [f'runtime/data/files: `by` names {f}, which holds no data path' for f in sorted(set(paths) - names)]
    out += [f'runtime/data/files/not-data.json: "{v}" is no longer in {f}' for v, f in sorted(known - set(found))]
    return out
