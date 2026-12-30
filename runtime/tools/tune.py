#!/usr/bin/env python3
"""tune.py — the numbers in runtime/tune/*.conf (base/tune.hpp).
  tools/tune.py sync              write every number the code reads into its file (what is there is kept; new ones come with the code's value and comment)
  tools/tune.py find WORD…        where a number is, and what it is now
  tools/tune.py set KEY=V …       change values (the running game takes them at once)
  tools/tune.py convert FILE…     constexpr numbers at the start of a line become TUNE(…)"""
import glob, os, re, sys
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = P + '/tune'
FILES = {'city': 'buildings, streets, signs, plants: most of it is built into the tiles (a saved change starts the ride again)', 'life': 'cars, people, animals, boats, aircraft', 'light': 'the hour, the lamps, the sky, the eye', 'ride': 'the bicycle, the cameras, the routes', 'flags': 'features on and off: quality.<field>, see godot/src/quality.h', 'shaders': 'shader constants: shader.<include file>.<CONST>'}
def home(path):
    b = os.path.basename(path)
    if re.search(r'light|lamp|sky_port|daylight|look_port|trace', b): return 'light'
    if re.search(r'/ride/|/nav|camera|tour|deliver|free_|/route', path): return 'ride'
    if re.search(r'/sim/|car|crowd|people|stroll|cast|bird|critter|dog|zoo|boat|aircraft|sky_life|tram|two|entertain|busker|beach|diner|traffic|fleet|life', path[len(P):]): return 'life'
    return 'city'
T = re.compile(r'\bTUNE\((\w+), (\w+), ([^;]*?)\);'); IN = re.compile(r'\bTUNE_IN\((\w+), (\w+(?:\.\w+|\[\d+\])*)\);')
def sources(): return [f for d in ('base', 'geo', 'godot/src', 'engine/src', 'engine/app') for e in ('hpp', 'h', 'cpp', 'inl') for f in glob.glob(f'{P}/{d}/**/*.{e}', recursive=True) if not f.endswith('base/tune.hpp')]
def numbers():
    out = {}
    for f in sorted(sources()):
        for l in open(f, errors='replace'):
            if 'TUNE(' not in l: continue
            c = l.split('//', 1)[1].strip() if '//' in l else ''
            for t, n, v in T.findall(l): out[f'{os.path.basename(f).split(".")[0]}.{n}'] = (home(f), v.strip(), c, f)
    return out
def have():
    o = {}
    for f in glob.glob(D + '/*.conf'):
        s = ''
        for i, l in enumerate(open(f)):
            q = l.split('#')[0].strip()
            if q.startswith('['): s = q[1:-1].strip(); s += '.' if s else ''
            elif '=' in q: k, v = q.split('=', 1); o[s + k.strip()] = (f, i, v.strip())
    return o
def value(v):
    v = re.sub(r'(?<=[\d.])f\b', '', v)
    try: return repr(eval(v, {'__builtins__': {}, 'true': True, 'false': False})).lower()
    except Exception: return None
a = sys.argv[1:]; cmd = a[0] if a else ''
if cmd == 'sync':
    os.makedirs(D, exist_ok=True); H = have(); N = numbers(); new = {}
    for k, (h, v, c, f) in N.items():
        if k not in H and value(v) is not None: new.setdefault(h, {}).setdefault(k.split('.')[0], []).append(f'{k.split(".")[1]} = {value(v)}' + (f'   # {c[:150]}' if c else ''))
    for h, t in FILES.items():
        f = f'{D}/{h}.conf'; s = open(f).read() if os.path.exists(f) else f'# {t}\n'
        for sec, ls in new.get(h, {}).items():
            m = re.search(r'^\[%s\][^\n]*\n(?:[^\[\n][^\n]*\n)*' % re.escape(sec), s, re.M); s = s[:m.end()] + '\n'.join(ls) + '\n' + s[m.end():] if m else s.rstrip('\n') + f'\n\n[{sec}]\n' + '\n'.join(ls) + '\n'
        open(f, 'w').write(s)
    print(len(N), 'numbers,', sum(len(x) for t in new.values() for x in t.values()), 'new'); gone = [k for k in H if k not in N and not k.startswith(('shader.', 'quality.'))]; gone and print('nothing reads:', *gone)
elif cmd == 'find':
    H = have()
    for k, (h, v, c, f) in numbers().items():
        if all(w.lower() in (k + c).lower() for w in a[1:]): print(f'{k} = {H[k][2] if k in H else v}   # {c[:100]}')
elif cmd == 'set':
    H = have()
    for kv in a[1:]:
        k, v = kv.split('=', 1)
        if k in H: f, i, _ = H[k]; L = open(f).read().split('\n'); L[i] = re.sub(r'=\s*[^#]*?(\s*(#.*)?)$', lambda m: '= ' + v + m[1], L[i], count=1); open(f, 'w').write('\n'.join(L))
        elif k.startswith(('shader.', 'quality.')): open(f'{D}/{"shaders" if k[0] == "s" else "flags"}.conf', 'a').write(f'[]\n{k} = {v}\n')
        else: sys.exit('no such number: ' + k)
elif cmd == 'convert':
    for f in a[1:]:
        s = open(f).read(); n = 0
        def one(m):
            global n
            ty, body, rest = m[2], m[3], m[4]; parts = re.findall(r'(\w+)\s*=\s*(-?[\d.]+(?:e-?\d+)?f?|true|false)\s*(?:,|$)', body.strip()); again = ', '.join(f'{x} = {y}' for x, y in parts)
            if re.sub(r'\s', '', again) != re.sub(r'\s', '', body): return m[0]
            keep = [p for p in parts if len(re.findall(r'(?:\[|std::array<[^>]*|constexpr[^;]*)\b%s\b' % p[0], s)) > 1 or re.search(r'(\[|array<[^>]*)\b%s\b' % p[0], s)]
            if keep or any(re.fullmatch(r'.*PI.*|.*TAU.*|.*DEG.*|.*RAD|.*EPS.*|KX|KZ|INF|.*VERSION.*|MASK.*|.*_BIT.*|STRIDE|.*MAGIC.*|D2R|R2D', p[0]) for p in parts): return m[0]
            n += len(parts); return ' '.join(f'TUNE({ty}, {x}, {y});' for x, y in parts) + rest
        s2 = re.sub(r'^((?:inline |static )?constexpr (double|float|int|bool)) ([^;{(]*);(.*)$', one, s, flags=re.M)
        if n and 'tune.hpp"' not in s2: i = s2.index('#include'); s2 = s2[:i] + '#include "tune.hpp"\n' + s2[i:]
        if n: open(f, 'w').write(s2); print(f'{os.path.relpath(f, P)}: {n}')
else: sys.exit(__doc__)
