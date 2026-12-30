#!/usr/bin/env python3
"""split_landmarks.py SRC GEO OUT — godot/src/landmarks_port.cpp as several files, so that a landmark's edit compiles in under a minute and not in five (engine/CMakeLists.txt LM_SPLIT; the source stays the one place to edit).
Each header goes, by its name, into one of the PARTS of its city, with the table's rows and the has()/build() pairs it defines; the rest of the source becomes main.cpp. Same calls, same order.
Keep a table row on one line, as they are. What cannot be placed stays in main.cpp."""
import os, re, sys, zlib
src, geo, out = sys.argv[1:4]; PARTS = {'paris': 12, 'sf': 8}
text = open(src).read(); L = text.split('\n'); inc = [m[1] for l in L if (m := re.match(r'#include "(landmarks/[^"]+)"', l))]; inc = list(dict.fromkeys(inc))
files = {}
def closure(f, seen):
    if f in seen: return seen
    seen.append(f); p = os.path.join(geo, f)
    if f not in files: files[f] = open(p).read() if os.path.exists(p) else ''
    for m in re.finditer(r'^#include "([^"]+)"', files[f], re.M):
        for q in (os.path.normpath(os.path.join(os.path.dirname(f), m[1])), m[1]):
            if os.path.exists(os.path.join(geo, q)): closure(q, seen); break
    return seen
clo = {f: closure(f, []) for f in inc}; home = {}
DEF = re.compile(r'^\s*(?:template\s*<[^>]*>\s*)?(?:static |inline |constexpr )+[^;={(\n]*?\b(\w+)\s*\(', re.M); defs = {f: set(DEF.findall(t)) for f, t in files.items()}
nss = {f: set(re.findall(r'\bnamespace\s+([\w:]+)', t)) for f, t in files.items()}
for f in files: nss[f] |= {x for n in nss[f] for x in n.split('::')}
def where(q):
    """the first header of the source's list that brings geo::<q>"""
    if q not in home:
        *ns, fn = q.split('::'); has = lambda g: fn in defs[g] and all(n in nss[g] for n in ns); home[q] = next((f for f in inc if has(f)), None) or next((f for f in inc if any(has(g) for g in clo[f])), None)
    return home[q]
BIG = 220000; users = {}   # bytes: a header that brings so much of its own (not the kits that several share) gets a part to itself
for f in inc:
    for g in clo[f]: users[g] = users.get(g, 0) + 1
own = {f: sum(len(files[g]) for g in clo[f] if users[g] <= 2) for f in inc}
def part(f):
    n = os.path.basename(f)[:-4]; c = 'sf' if n.startswith('sf_') else 'paris'; return n if own[f] > BIG else '%s%d' % (c, zlib.crc32((n + '.hpp').encode()) % PARTS[c])
rows, seen, keep = {}, set(), []; ROW = re.compile(r'^    \{"(\w+)", \[\]\(')
for l in L:
    m = ROW.match(l)
    if not m: keep.append(l); continue
    if m[1] in seen: continue   # (a map keeps the first)
    seen.add(m[1]); f = [where(q) for q in re.findall(r'\bgeo::([\w:]+)\(', l)]
    if not f or None in f or len(set(f)) > 1: print('split_landmarks: %s stays in main.cpp' % m[1]); keep.append(l); continue
    rows.setdefault(part(f[0]), []).append((f[0], l))
body = '\n'.join(l for l in keep if not l.startswith('#include "landmarks/')); pairs = {}
def pair(m):
    f = where(m[1])
    if not f: return m[0]
    n = 'part_' + m[1].replace('::', '_'); pairs.setdefault(part(f), {})[m[1]] = (f, n); return n + '('
body = re.sub(r'\bgeo::((?:\w+::)?(?:\w+_)?(?:has|build))\((?=name\)|in\.proc, mb, p\.built\))', pair, body); parts = sorted(set(rows) | set(pairs))
sig = lambda n: 'bool %s(const std::string& name%s)' % (n, '' if n.endswith('has') else ', geo::MeshBuilder& mb, const geo::Placement& p'); body = re.sub(r'(part_\w+build)\(in\.proc, mb, p\.built\)', r'\1(in.proc, mb, p)', body)
decl = 'using BuildFn = void (*)(geo::MeshBuilder& mb, const geo::Placement& p, const Input& in);'; T0 = '  static const std::unordered_map<std::string, BuildFn> T = {\n'; assert body.count(decl) == 1 and body.count(T0) == 1
a = body.index(T0); b = body.index('\n  };\n', a); Map = 'std::unordered_map<std::string, BuildFn>'
body = body[:a] + '  static const %s T = [] { %s T = {\n' % (Map, Map) + body[a + len(T0):b] + '\n  };\n  ' + ' '.join('rows_%s(T);' % k for k in parts if k in rows) + ' return T; }();\n' + body[b + 6:]
body = body.replace(decl, decl + '\n' + '\n'.join(['void rows_%s(%s& T);' % (k, Map) for k in parts if k in rows] + [sig(n) + ';' for k in parts for f, n in pairs.get(k, {}).values()]), 1)
need = {where(q) for q in re.findall(r'\bgeo::([\w:]+)\s*\(', body)} - {None}; common = '\n'.join(l for l in L if l.startswith('#include') and '"landmarks/' not in l)
def put(n, t):
    p = os.path.join(out, n)
    if not os.path.exists(p) or open(p).read() != t: open(p, 'w').write(t)
os.makedirs(out, exist_ok=True); i = body.index('\nnamespace lmk'); note = '// made by tools/split_landmarks.py from godot/src/landmarks_port.cpp: edit that\n'; names = {'main.cpp'}
put('main.cpp', note + body[:i] + '\n' + '\n'.join('#include "%s"' % f for f in inc if f in need) + body[i:])
for k in parts:
    r, q = rows.get(k, []), pairs.get(k, {}); use = {'landmarks/placement.hpp'} | {f for f, _ in r} | {f for f, _ in q.values()}; t = note + common + '\n' + '\n'.join('#include "%s"' % f for f in inc if f in use) + '\nnamespace lmk {\n' + decl + '\n'
    if r: t += 'void rows_%s(%s& T) {\n  const %s R = {\n' % (k, Map, Map) + '\n'.join(l for _, l in r) + '\n  };\n  T.insert(R.begin(), R.end());\n}\n'
    for g, (f, n) in q.items(): t += sig(n) + ' { return geo::%s(name%s); }\n' % (g, '' if n.endswith('has') else ', mb, p.built')
    put(k + '.cpp', t + '}\n'); names.add(k + '.cpp')
for n in os.listdir(out):
    if n not in names: os.remove(os.path.join(out, n))
print('split_landmarks: %d rows and %d functions in %d parts, main.cpp keeps %d of %d headers' % (sum(map(len, rows.values())), sum(map(len, pairs.values())), len(parts), len(need), len(inc)))
