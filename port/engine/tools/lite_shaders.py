#!/usr/bin/env python3
"""Light texts of the big fragment shaders, for a browser's first minutes (it makes a shader's machine code at its first draw, on the one thread that serves the page: 25 s for a cold start).
  python3 -I port/engine/tools/lite_shaders.py [--least=30000] [--keep=a,b] [--out=FILE]     after bake_shaders.py; reads build/shaders/glsl300es.json, writes
  glsl300es-first.json: those of first.txt, the long ones as light texts ("lite": ms their whole text took at its first draw, engine/shaders/draw-ms.txt, made by web-shaders.mjs --ms=FILE), and
  glsl300es-rest.json: all, whole, fetched while riding; the dearest (over CUT_MS) lose mirrors and lobbies for good. render.cpp (shadersPoll) puts the whole ones in, one at a time.
  Light: same uniforms, same inputs; big functions are emptied (what goes in comes out), mirrors show the sky, nobody marches; what nothing calls any more is cut."""
import json, os, re, sys
P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); O = dict(a[2:].split('=', 1) for a in sys.argv[1:] if '=' in a)
MOST = int(O.get('most', 1200)); LEAST = int(O.get('least', 30000)); KEEP = set(filter(None, O.get('keep', 'main,fragment,tr_lit,tr_probeAt,tr_sunSeen,tr_street,tr_ambient,tr_lamps,tr_pane,tr_behind,tr_blocks,st_look,as_look,pv_look,tr_lay,coatColour,water_body,po_cut,lf_shape').split(',')))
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
    if name == 'wet_lit': return b + 'return tr_lit(%s);' % ', '.join(a.split()[-1] for a in args.split(',')[:5])   # a dry street
    if name == 'tr_street': return b + 'return tr_open(%s);' % args.split(',')[1].split()[-1]
    if ret in ZERO: return b + 'return %s;' % (same if ret == 'vec3' and same in COLOUR else 'vec3(0.05)' if name == 'gw_wall' else ZERO[ret])
    m = re.search(r'struct %s\s*\{([^}]*)\}' % ret, STRUCTS); one = [x for x in ('rel', 'thru', 'ao', 'sun') if m and re.search(r'\b%s;' % x, m[1])]   # (a share of the colour, of the light: all of it)
    return b + '%s none_; %s return none_;' % (ret, ''.join('none_.%s = %s(1.0); ' % (x, re.search(r'(\w+) %s;' % x, m[1])[1]) for x in one) + (' none_.alb = vec3(0.13); none_.rough = 0.9;' if m and re.search(r'\balb;', m[1]) and re.search(r'\brough;', m[1]) else ''))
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
CUT = set(filter(None, O.get('cut', 'tr_mirror,tr_march,tr_hitLight,gw_lobby,gw_room,lmTower').split(',')))   # emptied for good in those that took over CUT_MS
CUT_MS = 180    # (24 Dec: mirrors, rooms and marching are half of a dear one's time)
SHOP = set('shopPicture shopPaper shopClutter shopSignLit neonPicture'.split())   # without them shop windows and signs are black: kept in the light text
def main():
    global KEEP, MOST, ALWAYS
    D = P + '/build/shaders/'; d = json.load(open(D + 'glsl300es.json')); keys = open(O.get('keys', P + '/engine/shaders/first.txt')).read().split(); by = {s['key']: s for s in d['shaders']}; first = []; n = a = b = cut = 0; texts = set()
    ms = {}; f = P + '/engine/shaders/draw-ms.txt'
    if os.path.exists(f): ms = {k: int(v) for k, v in (l.split() for l in open(f) if l.strip())}
    f = P + '/engine/shaders/cut-ms.txt'; cutMs = {k: int(v) for k, v in (l.split() for l in open(f) if l.strip())} if os.path.exists(f) else {}   # measured for the cut texts (web-shaders.mjs --lite)
    size = {k: len(s['fs']) for k, s in by.items()}; shadow = {k for k, s in by.items() if s['mode'].get('shadow')}
    for k in set(keys) & set(by) - shadow:   # one measured in 1 ms had its machine code from a sister (the same text but for a line): whichever comes first pays
        if size[k] >= LEAST: ms[k] = max([ms.get(k, size[k] // 250 if k not in ms else 0)] + [m for o, m in ms.items() if o in size and o not in shadow and abs(size[o] - size[k]) < 200])
    KEEP = KEEP | SHOP; whole = (KEEP, MOST, ALWAYS)
    for k in by:
        if k in shadow:   # only its holes count: light for good
            if size[k] >= LEAST: KEEP, MOST, ALWAYS = whole; by[k]['fs'] = lite(by[k]['fs'])[0]
        elif ms.get(k, 0) >= CUT_MS: MOST = 1 << 30; ALWAYS = CUT; KEEP = set(); by[k]['fs'] = lite(by[k]['fs'])[0]; ms[k] = cutMs.get(k, ms[k] // 2); cut += 1
    KEEP, MOST, ALWAYS = whole
    for k in dict.fromkeys(keys):
        if k not in by: continue
        s = dict(by[k]); first.append(s)
        if len(s['fs']) < LEAST or k in shadow: continue
        if re.search(r'\bld_ground\(', s['fs']): continue   # the ground of parks, quays and paths: dark slate in the light text, and the rider stands on it. Whole (cut) from the start, about 0.5 s each
        l, big = lite(s['fs']); a += len(s['fs']); b += len(l); n += 1; texts.add(l); s['fs'] = l; s['lite'] = ms[k]; s['key'] = s.pop('key')   # (key stays last: render.cpp looks for it from the end)
        if '--say' in sys.argv: print(k, len(by[k]['fs']), len(l), ' '.join(big)[:150])
    json.dump(dict(frame=d['frame'], shaders=first), open(O.get('out', D + 'glsl300es-first.json'), 'w')); json.dump(d, open(O.get('rest', D + 'glsl300es-rest.json'), 'w'))
    print('first: %d shaders, %d of them light (%d different texts), %.1f MB -> %.1f MB; %d cut for good' % (len(first), n, len(texts), a / 1e6, b / 1e6, cut))
main()
