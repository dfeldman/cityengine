#!/usr/bin/env python3
"""Light texts of the big fragment shaders, for a browser's first minutes (it makes a shader's machine code at its first draw, on the one thread that serves the page: 25 s for a cold start).
  python3 -I port/engine/tools/lite_shaders.py [--least=30000] [--keep=a,b] [--out=FILE]     after bake_shaders.py; reads build/shaders/glsl300es.json, writes glsl300es-first.json: the shaders of
  warm.txt, each with "lite" (its light fragment text) where that is much shorter. Same uniforms, same inputs: big functions are emptied (what goes in comes out), mirrors show the sky, nobody marches; what nothing calls any more is cut."""
import json, os, re, sys
P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); O = dict(a[2:].split('=', 1) for a in sys.argv[1:] if '=' in a)
MOST = int(O.get('most', 2200)); LEAST = int(O.get('least', 30000)); KEEP = set(filter(None, O.get('keep', 'main,fragment,tr_lit,tr_probeAt,tr_sunSeen,tr_street').split(',')))
ALWAYS = set(O.get('always', 'tr_march,tr_mirror,tr_hitLight').split(','))   # emptied however short
HEAD = re.compile(r'^(?:(?:highp|mediump|lowp) )?(\w+) (\w+)\(([^;{}]*)\)\s*\{', re.M)
def functions(t):
    out = []; at = 0
    while (m := HEAD.search(t, at)):
        d = 0; j = m.end() - 1
        while True:
            d += (t[j] == '{') - (t[j] == '}'); j += 1
            if d == 0: break
        out.append((m.start(), m.end(), j, m[1], m[2], m[3])); at = j
    return out
ZERO = {'float': '0.0', 'int': '0', 'uint': '0u', 'bool': 'false', 'vec2': 'vec2(0.0)', 'vec3': 'vec3(0.0)', 'vec4': 'vec4(0.0)', 'ivec2': 'ivec2(0)', 'ivec3': 'ivec3(0)', 'uvec4': 'uvec4(0u)'}
COLOUR = ('c', 'paint', 'tint_l', 'col', 'alb')
def stub(ret, name, args):
    b = ''; same = None
    for a in filter(None, (x.strip() for x in args.split(','))):
        w = [x for x in a.split() if x not in ('highp', 'mediump', 'lowp')]; ty, nm = w[-2], w[-1]
        if w[0] == 'out' and ty in ZERO: b += '%s = %s; ' % (nm, ZERO[ty])
        elif w[0] != 'out' and ty == ret and same is None and '[' not in nm: same = nm
    if ret == 'void': return b
    if name == 'tr_mirror': return b + 'return tr_skyAt(%s, 0.0);' % args.split(',')[1].split()[-1]
    if name == 'tr_street': return b + 'return tr_open(%s);' % args.split(',')[1].split()[-1]
    if ret in ZERO: return b + 'return %s;' % (same if ret == 'vec3' and same in COLOUR else 'vec3(0.05)' if name == 'gw_wall' else ZERO[ret])
    m = re.search(r'struct %s\s*\{([^}]*)\}' % ret, STRUCTS); one = [x for x in ('rel', 'thru') if m and re.search(r'\b%s;' % x, m[1])]   # (a share of the colour, of the light: all of it)
    return b + '%s none_; %sreturn none_;' % (ret, ''.join('none_.%s = %s(1.0); ' % (x, re.search(r'(\w+) %s;' % x, m[1])[1]) for x in one))
STRUCTS = ''
def lite(t):
    global STRUCTS; STRUCTS = t
    f = functions(t); names = {x[4] for x in f}; big = []
    for s, h, e, ret, name, args in reversed(f):
        if name in KEEP or not (name in ALWAYS or e - h > MOST): continue
        b = stub(ret, name, args)
        if name in ('tr_mirror', 'tr_street') and not {'tr_mirror': 'tr_skyAt', 'tr_street': 'tr_open'}[name] in names: b = 'return vec3(0.3);'
        t = t[:h] + ' ' + b + ' }' + t[e:]; big.append(name)
    while True:   # what nobody calls (each round lets others fall)
        f = functions(t); n = {}
        for w in re.findall(r'\b(\w+)\s*\(', t): n[w] = n.get(w, 0) + 1
        have = {}
        for x in f: have[x[4]] = have.get(x[4], 0) + 1
        have = {k: v + len(re.findall(r'^(?:highp )?\w+ %s\([^{}]*\);' % k, t, re.M)) for k, v in have.items()}
        dead = [x for x in f if x[4] != 'main' and n.get(x[4], 0) <= have[x[4]]]
        if not dead: return t, big
        for s, h, e, *_ in reversed(dead): t = t[:s] + t[e:]
def main():
    d = json.load(open(P + '/build/shaders/glsl300es.json')); keys = open(O.get('keys', P + '/engine/shaders/warm.txt')).read().split(); by = {s['key']: s for s in d['shaders']}; out = []; n = a = b = 0; texts = set()
    for k in dict.fromkeys(keys):
        if k not in by: continue
        s = dict(by[k]); out.append(s)
        if len(s['fs']) < LEAST: continue
        l, big = lite(s['fs']); a += len(s['fs']); b += len(l); n += 1; texts.add(l); s['lite'] = l; s['key'] = s.pop('key')
        if '--say' in sys.argv: print(k, len(s['fs']), len(l), ' '.join(big)[:150])
    json.dump(dict(frame=d['frame'], shaders=out), open(O.get('out', P + '/build/shaders/glsl300es-first.json'), 'w'))
    print('lite: %d of %d shaders, %d different texts, %.1f MB -> %.1f MB' % (n, len(out), len(texts), a / 1e6, b / 1e6))
main()
