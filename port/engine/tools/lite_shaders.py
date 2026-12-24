#!/usr/bin/env python3
"""Light texts of the big fragment shaders, for a browser's first minutes (it makes a shader's machine code at its first draw, on the one thread that serves the page: 25 s for a cold start).
  python3 -I port/engine/tools/lite_shaders.py [--least=30000] [--keep=a,b] [--out=FILE]     after bake_shaders.py; reads build/shaders/glsl300es.json, writes
  glsl300es-first.json: those of first.txt, the long ones as light texts ("lite": ms their whole text took at its first draw, engine/shaders/draw-ms.txt, made by web-shaders.mjs --ms=FILE), and
  glsl300es-rest.json: all, whole, fetched while riding; the dearest (over CUT_MS) lose mirrors and lobbies for good. render.cpp (shadersPoll) puts the whole ones in, one at a time.
  Light: same uniforms, same inputs; big functions are emptied (what goes in comes out), mirrors show the sky, nobody marches; what nothing calls any more is cut."""
import json, os, re, sys
P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); O = dict(a[2:].split('=', 1) for a in sys.argv[1:] if '=' in a)
MOST = int(O.get('most', 1200)); LEAST = int(O.get('least', 30000)); KEEP = set(filter(None, O.get('keep', 'main,fragment,tr_lit,tr_probeAt,tr_sunSeen,tr_street,tr_ambient,tr_lamps,tr_pane,tr_behind,tr_blocks,st_look,as_look,pv_look,tr_lay,coatColour,water_body,po_cut,lf_shape').split(',')))
ALWAYS = set(O.get('always', 'tr_march,tr_mirror,tr_hitLight,gw_wall,gw_lobby,gw_room,lmRoom,lmWeather,lmSlate,lmZinc').split(','))   # emptied however short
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
# by hand, short, in the place of what draws a window's inside: never a black pane (light and cut texts)
HAND = {'gw_lobby': 'return vec4(0.34, 0.31, 0.27, 0.0);', 'gw_room': 'return vec2(0.55, 0.0);', 'lmRoom': 'return 0.7;', 'fs_years': 'return vec3(0.96 + 0.06 * sin(q.x * 1.7 + seed * 40.0) * sin(q.y * 0.6 + q.x * 0.31));',
  'tr_mirror': '''highp float a_ = atan(d.z, d.x) * 5.0, i_ = floor(a_), e_ = d.y / max(length(d.xz), 0.05), h_ = (0.35 + 0.45 * fract(sin(i_ * 12.9898) * 43758.5453)) * (1.0 - 0.8 * smoothstep(25.0, 90.0, p.y)); highp vec3 s_ = tr_skyAt(vec3(d.x, abs(d.y), d.z), 0.0); if (e_ > h_ + 0.03) return s_;
  highp vec2 q_ = fract(vec2(a_ * 3.0, e_ * 7.0)); highp vec3 w_ = tr_ambient(p, vec3(-d.x, 0.0, -d.z)) * mix(vec3(0.62, 0.55, 0.46), vec3(0.42, 0.41, 0.42), fract(i_ * 0.37)) * (q_.x > 0.3 && q_.x < 0.7 && q_.y > 0.2 && q_.y < 0.8 && e_ > 0.0 ? 0.45 : 1.0); return mix(w_, s_, smoothstep(h_ - 0.03, h_ + 0.03, e_));''',   # no marching: a row of houses across the street, the sky over it
  'lmWeather': 'highp float n_ = vnoise(vec2(lP.x * 1.7, lP.y * 0.35)) - 0.5, o_ = vnoise(lP * 0.23 + 7.0) - 0.5; return c * (1.0 + (0.22 * n_ + 0.18 * o_) * (0.4 + dirt));',
  'lmSlate': 'highp vec2 u_ = vec2(lP.x / 0.22, lP.y / 0.16); highp float r_ = floor(u_.y), k_ = 1.0 - smoothstep(0.35, 1.1, max(lF.x / 0.22, lF.y / 0.16)); u_.x += 0.5 * mod(r_, 2.0); m.alb *= 1.0 + k_ * (0.34 * (hash2(vec2(floor(u_.x), r_)) - 0.5) - 0.45 * (1.0 - smoothstep(0.05, 0.16, fract(u_.y)))); m.rough = 0.6;',
  'lmZinc': 'highp float u_ = fract(lP.x / 0.6), k_ = 1.0 - smoothstep(0.35, 1.1, lF.x / 0.12); m.alb *= 1.0 + 0.16 * (vnoise(vec2(lP.x * 0.9, lP.y * 0.4)) - 0.5) - 0.40 * k_ * (1.0 - smoothstep(0.03, 0.09, min(u_, 1.0 - u_))); m.rough = 0.45;',
  'roomMap': 'float t_ = fract(r * 7.3); return mix(vec3(0.34, 0.29, 0.22), vec3(0.21, 0.24, 0.27), t_) * (0.45 + 0.55 * smoothstep(0.1, 0.95, pf.y));',
  'gw_wall': '''highp vec2 u_ = w.p / w.cell, f_ = clamp(w.f / w.cell, vec2(0.002), vec2(1.0)), c_ = floor(u_), q_ = fract(u_), e_ = min(q_, 1.0 - q_) * w.cell; highp float k_ = 1.0 - smoothstep(0.3, 1.0, max(f_.x, f_.y));
  highp float h_ = fract(sin(dot(c_ + w.key + floor(P.y / w.cell.y), vec2(12.9898, 78.233))) * 43758.5453), l_ = fract(h_ * 91.7), nv_ = max(dot(v, w.n), 0.0); highp vec3 amb_ = tr_ambient(P, w.n), r_ = reflect(-v, w.n), p_ = P;
  highp float bar_ = 0.03 + 0.03 * w.mull, m_ = max(1.0 - smoothstep(bar_, bar_ + w.f.x + 0.004, e_.x), 1.0 - smoothstep(bar_, bar_ + w.f.y + 0.004, e_.y)); m_ = mix(0.12, m_, k_) * step(0.05, w.mull); highp float sp_ = w.span > 0.0 && !w.hall ? mix(w.span, step(q_.y, w.span), k_) : 0.0;
  highp float bl_ = mix(0.15, step(h_, 0.42) * step(0.25 + 0.7 * l_, q_.y), k_); highp vec3 in_ = (vec3(0.055, 0.050, 0.043) + 0.12 * w.glass) * (0.7 + 0.6 * l_ * k_); in_ = mix(in_, w.blind * 0.45, bl_) * amb_; in_ = mix(in_, w.glass * 0.30 * amb_, sp_);
  in_ += night_ * mix(0.35, step(0.62, l_), k_) * vec3(1.0, 0.76, 0.48) * 0.45 * (1.0 - 0.6 * sp_); highp float co_ = w.coat + (1.0 - w.coat) * pow(1.0 - nv_, 5.0); return mix(mix(in_, tr_mirror(p_, r_), co_), w.metal * amb_, m_);'''}
STRUCTS = ''
def lite(t):
    global STRUCTS; STRUCTS = t
    f = functions(t); names = {x[4] for x in f}; big = []
    if 'tr_ambient' in names:   # behind every pane at least a dim room, never black
        for q in [x for x in f if x[4] == 'tr_pane' and 'vec3 inside' in x[5] and 'vec3 ng' in x[5]][:1]: t = t[:q[1]] + ' inside = max(inside, tr_ambient(p, ng) * vec3(0.085, 0.074, 0.060));' + t[q[1]:]
        f = functions(t)
    for s, h, e, ret, name, args in reversed(f):
        if name in KEEP or not (name in ALWAYS or e - h > MOST): continue
        b = stub(ret, name, args)
        if name in HAND and (name not in ('gw_wall', 'tr_mirror') or {'tr_skyAt', 'tr_ambient', 'tr_mirror'} <= names) and (name[:2] != 'lm' or {'vnoise', 'hash2'} <= names): b = HAND[name]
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
LOOK = set(O.get('look', 'lmLook,lmGlass,lmStone,lmBlocks,lmPlaster,lmScan,lmFace,lmLay,louvre,lvHeight,homeDress,hwCloth,fs_wall,roofSurface,ld_ground,plazaSurface').split(','))   # the walls and windows of houses and landmarks: in the light text too, for these stay light (STAY_MS)
WALLS = set('fs_wall fs_years homeDress hwCloth roofSurface'.split())
STAY_MS = 300   # a whole text that holds the page longer at its first draw never comes: the light one is made to be looked at
def main():
    global KEEP, MOST, ALWAYS
    D = P + '/build/shaders/'; d = json.load(open(D + 'glsl300es.json')); keys = open(O.get('keys', P + '/engine/shaders/first.txt')).read().split(); by = {s['key']: s for s in d['shaders']}; first = []; n = a = b = cut = stay = 0; texts = set()
    ms = {}; f = P + '/engine/shaders/draw-ms.txt'
    if os.path.exists(f): ms = {k: int(v) for k, v in (l.split() for l in open(f) if l.strip())}
    f = P + '/engine/shaders/cut-ms.txt'; cutMs = {k: int(v) for k, v in (l.split() for l in open(f) if l.strip())} if os.path.exists(f) else {}   # measured for the cut texts (web-shaders.mjs --lite)
    size = {k: len(s['fs']) for k, s in by.items()}; shadow = {k for k, s in by.items() if s['mode'].get('shadow')}
    for k in set(keys) & set(by) - shadow:   # one measured in 1 ms had its machine code from a sister (the same text but for a line): whichever comes first pays
        if size[k] >= LEAST: ms[k] = max([ms.get(k, size[k] // 250 if k not in ms else 0)] + [m for o, m in ms.items() if o in size and o not in shadow and abs(size[o] - size[k]) < 200])
    KEEP = KEEP | SHOP | LOOK; whole = (KEEP, MOST, ALWAYS)
    for k in by:
        if k in shadow:   # only its holes count: light for good
            if size[k] >= LEAST: KEEP, MOST, ALWAYS = whole; by[k]['fs'] = lite(by[k]['fs'])[0]
        elif ms.get(k, 0) >= CUT_MS: MOST = 1 << 30; ALWAYS = CUT; KEEP = set(); by[k]['fs'] = lite(by[k]['fs'])[0]; ms[k] = cutMs.get(k, ms[k] // 2); cut += 1
    KEEP, MOST, ALWAYS = whole
    for k in dict.fromkeys(keys):
        if k not in by: continue
        s = dict(by[k]); first.append(s)
        if len(s['fs']) < LEAST or k in shadow: continue

        KEEP = whole[0] - WALLS if s['mode'].get('up') and 'ld_ground(' in s['fs'] else whole[0]   # (the houses' text drawing the ground of parks and squares)
        l, big = lite(s['fs']); a += len(s['fs']); b += len(l); n += 1; texts.add(l); s['fs'] = l; stay += ms[k] > STAY_MS
        if ms[k] <= STAY_MS: s['lite'] = ms[k]
        s['key'] = s.pop('key')   # (key stays last: render.cpp looks for it from the end)
        if '--say' in sys.argv: print(k, len(by[k]['fs']), len(l), ' '.join(big)[:150])
    json.dump(dict(frame=d['frame'], shaders=first), open(O.get('out', D + 'glsl300es-first.json'), 'w')); json.dump(d, open(O.get('rest', D + 'glsl300es-rest.json'), 'w'))
    print('first: %d shaders, %d of them light (%d different texts), %.1f MB -> %.1f MB; %d cut for good, %d stay light' % (len(first), n, len(texts), a / 1e6, b / 1e6, cut, stay))
main()
