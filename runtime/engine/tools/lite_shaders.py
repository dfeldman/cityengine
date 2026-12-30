#!/usr/bin/env python3
"""Light texts of the big fragment shaders, for a browser's first minutes (it makes a shader's machine code at its first draw, on the one thread that serves the page: 25 s for a cold start).
  python3 -I runtime/engine/tools/lite_shaders.py [--least=30000] [--keep=a,b] [--out=FILE]     after bake_shaders.py; reads build/shaders/glsl300es.json, writes
  glsl300es-first.json: those of first.txt, the long ones as light texts ("lite": ms their whole text took at its first draw, engine/shaders/draw-ms.txt, made by web-shaders.mjs --ms=FILE), and
  glsl300es-rest.json: all, whole, fetched while riding; the dearest (over CUT_MS) lose mirrors and lobbies for good. render.cpp (shadersPoll) puts the whole ones in, one at a time.
  Light: same uniforms, same inputs; big functions are emptied (what goes in comes out), mirrors show the sky, nobody marches; what nothing calls any more is cut."""
import json, os, re, sys
O = dict(a[2:].split('=', 1) for a in sys.argv[1:] if '=' in a); P = O.get('port', os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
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
  highp vec2 q_ = fract(vec2(a_ * 3.0, e_ * 7.0)); highp vec3 w_ = tr_open(vec3(-d.x, 0.0, -d.z)) * 0.75 * mix(vec3(0.62, 0.55, 0.46), vec3(0.42, 0.41, 0.42), fract(i_ * 0.37)) * (q_.x > 0.3 && q_.x < 0.7 && q_.y > 0.2 && q_.y < 0.8 && e_ > 0.0 ? 0.45 : 1.0); return mix(w_, s_, smoothstep(h_ - 0.03, h_ + 0.03, e_));''',   # no marching: a row of houses across the street, the sky over it
  'lmWeather': 'highp float n_ = vnoise(vec2(lP.x * 1.7, lP.y * 0.35)) - 0.5, o_ = vnoise(lP * 0.23 + 7.0) - 0.5; return c * (1.0 + (0.22 * n_ + 0.18 * o_) * (0.4 + dirt));',
  'lmSlate': 'highp vec2 u_ = vec2(lP.x / 0.22, lP.y / 0.16); highp float r_ = floor(u_.y), k_ = 1.0 - smoothstep(0.35, 1.1, max(lF.x / 0.22, lF.y / 0.16)); u_.x += 0.5 * mod(r_, 2.0); m.alb *= 1.0 + k_ * (0.34 * (hash2(vec2(floor(u_.x), r_)) - 0.5) - 0.45 * (1.0 - smoothstep(0.05, 0.16, fract(u_.y)))); m.rough = 0.6;',
  'lmZinc': 'highp float u_ = fract(lP.x / 0.6), k_ = 1.0 - smoothstep(0.35, 1.1, lF.x / 0.12); m.alb *= 1.0 + 0.16 * (vnoise(vec2(lP.x * 0.9, lP.y * 0.4)) - 0.5) - 0.40 * k_ * (1.0 - smoothstep(0.03, 0.09, min(u_, 1.0 - u_))); m.rough = 0.45;',
  'roomMap': '''highp vec3 t_ = normalize(vec3(uAxis.x, 0.0, uAxis.z) + vec3(1e-5, 0.0, 0.0)), w_ = vec3(dot(view, t_), view.y, max(-dot(view, n), 0.05)), a_ = vec3((pf.x - 0.5) * 3.2, pf.y * 2.9, 0.0); highp float D_ = 2.6 + 1.6 * fract(r * 3.7);
  highp float x_ = ((w_.x > 0.0 ? 1.6 : -1.6) - a_.x) / (abs(w_.x) < 1e-4 ? 1e-4 : w_.x), y_ = ((w_.y > 0.0 ? 2.9 : 0.0) - a_.y) / (abs(w_.y) < 1e-4 ? 1e-4 : w_.y), z_ = D_ / w_.z, s_ = min(z_, min(x_, y_)); highp vec3 h_ = a_ + w_ * s_;
  highp vec3 c_ = mix(vec3(0.72, 0.69, 0.62), vec3(0.58, 0.64, 0.66), fract(r * 5.31)); if (s_ == y_) return w_.y > 0.0 ? vec3(0.80, 0.78, 0.73) : vec3(0.42, 0.33, 0.24) * (0.85 + 0.15 * step(0.5, fract(h_.x * 3.0)));
  highp vec2 q_ = vec2((s_ == z_ ? h_.x : h_.z) * 5.0, h_.y * 2.4), i_ = floor(q_), f_ = fract(q_); highp float k_ = fract(sin(dot(i_, vec2(12.9898, 78.233)) + r * 40.0) * 43758.5453), o_ = step(h_.y, 2.05) * step(0.12, h_.y);
  highp vec3 g_ = mix(vec3(0.62, 0.40, 0.28), mix(vec3(0.30, 0.42, 0.46), vec3(0.78, 0.72, 0.55), fract(k_ * 7.0)), step(0.35, k_)); g_ = mix(vec3(0.36, 0.30, 0.23), g_, step(0.10, f_.x) * step(f_.x, 0.90) * step(0.10, f_.y) * step(f_.y, 0.45 + 0.45 * k_)); if (f_.y < 0.07) g_ = vec3(0.66, 0.58, 0.45);
  return mix(c_, g_, o_ * (1.0 - smoothstep(18.0, 40.0, vDepth) * 0.6)) * (s_ == z_ ? 0.95 : 0.75) * (1.0 - 0.10 * h_.z / D_);''',   # a shop's or an office's room: back wall and sides with shelves and goods, floor, ceiling
  'gw_wall': '''highp vec2 u_ = w.p / w.cell, f_ = clamp(w.f / w.cell, vec2(0.002), vec2(1.0)), c_ = floor(u_), q_ = fract(u_), e_ = min(q_, 1.0 - q_) * w.cell; highp float k_ = 1.0 - smoothstep(0.3, 1.0, max(f_.x, f_.y));
  highp float h_ = fract(sin(dot(c_ + w.key + floor((P.y - w.p.y) / w.cell.y + 0.37), vec2(12.9898, 78.233))) * 43758.5453), l_ = fract(h_ * 91.7), nv_ = max(dot(v, w.n), 0.0); highp vec3 amb_ = tr_open(w.n) * 0.8, r_ = reflect(-v, w.n), p_ = P;
  highp float bar_ = 0.03 + 0.03 * w.mull, m_ = max(1.0 - smoothstep(bar_, bar_ + w.f.x + 0.004, e_.x), 1.0 - smoothstep(bar_, bar_ + w.f.y + 0.004, e_.y)); m_ = mix(0.12, m_, k_) * step(0.05, w.mull); highp float sp_ = w.span > 0.0 && !w.hall ? mix(w.span, step(q_.y, w.span), k_) : 0.0;
  highp float bl_ = mix(0.15, step(h_, 0.42) * step(0.25 + 0.7 * l_, q_.y), k_); highp vec3 in_ = (vec3(0.055, 0.050, 0.043) + 0.12 * w.glass) * (0.7 + 0.6 * l_ * k_); in_ = mix(in_, w.blind * 0.45, bl_) * amb_; in_ = mix(in_, w.glass * 0.30 * amb_, sp_);
  in_ += night_ * mix(0.30, step(0.70, l_), k_) * vec3(1.0, 0.76, 0.48) * 0.15 * (0.5 + fract(h_ * 37.0)) * (1.0 - 0.6 * sp_); highp float co_ = w.coat + (1.0 - w.coat) * pow(1.0 - nv_, 5.0); return mix(mix(in_, tr_mirror(p_, r_), co_), w.metal * amb_, m_);'''}
# A landmark's or a San Francisco house's walls: each material only says which scan, how much, its blocks and tones (lLate, lHow, lCut); late_() lays it once, after lmLook (each lmLay written out a dozen times was what cost)
LATE = {'lmBrick': 'highp float L_ = dot(m.alb, vec3(0.3, 0.59, 0.11)), w_ = hash2(floor(m.alb.xy * 90.0) + 3.0); m.rough = 0.88; if (lWall) lLate = m.alb.y > 0.62 * m.alb.x ? 38 : L_ < 0.055 ? 37 : w_ < 0.35 ? 35 : w_ < 0.6 ? 36 : 34; lHow = vec3(1.0, 1.0, 0.40); m.alb = mix(m.alb, L_ * vec3(1.35, 0.95, 0.72), 0.28);',
  'lmConcrete': 'm.rough = 0.88; lLate = lWall ? (hash2(floor(m.alb.xy * 90.0) + 3.0) < 0.5 ? 69 : 67) : 6; lHow = vec3(0.65, 0.7, 0.0); if (lWall && min(lS.x, lS.y) > 1.0) lCut = vec4(3.0, 1.8, 0.0, 0.010);',
  'lmGranite': 'm.rough = mix(0.72, 0.34, gloss); m.f0 = 0.045; lLate = lWall ? 21 : 22; lHow = vec3(0.8, 0.3, 0.0); if (lWall) lCut = vec4(1.5, 0.9, 0.0, 0.006);',
  'lmTerracotta': 'm.rough = 0.45; m.f0 = 0.05; lLate = 1; lHow = vec3(0.25, 0.25, 0.0); if (lWall && min(lS.x, lS.y) > 0.3) lCut = vec4(0.60, 0.45, 0.5, 0.006);',
  'lmTile': 'm.rough = 0.8; lLate = 1; lHow = vec3(0.4, 0.4, 0.0); lCut = vec4(0.22, 0.30, 0.5, 0.012);', 'lmCopper': 'm.rough = 0.62; lLate = 63; lHow = vec3(0.6, 0.4, 0.0); if (min(lS.x, lS.y) > 0.9) lCut = vec4(0.6, 1.8, 0.0, 0.012);',
  'lmBoards': 'm.rough = 0.55; lLate = 4; lHow = vec3(0.3, 0.4, 0.0); if (lWall && min(lS.x, lS.y) > 0.5) lCut = vec4(3.4, 0.14, 0.37, 0.012);', 'lmPlanks': 'm.rough = 0.72; lLate = 54; lHow = vec3(0.6, 0.6, 0.0); lCut = lWall && lS.x < 3.5 ? vec4(0.14, 40.0, 0.0, 0.006) : vec4(2.6, 0.20, 0.37, 0.006);',
  'lmMetal': 'highp float L_ = dot(paint, vec3(0.3, 0.59, 0.11)); m.rough = L_ < 0.24 ? 0.46 : 0.5; m.f0 = 0.045; lLate = 59; lHow = vec3(0.6, 0.4, 0.0); if (lLand && lWall && min(lS.x, lS.y) > 2.2 && L_ > 0.3) lCut = vec4(1.2, 2.4, 0.0, 0.010);',
  'bwWall': 'm.rough = 0.8; lLate = kind == 5 ? 1 : kind == 0 ? 69 : 59; lHow = vec3(0.6, 0.6, 0.0); lCut = kind == 0 ? vec4(3.0, 1.8, 0.0, 0.018) : kind == 1 ? vec4(0.20, 0.10, 0.0, 0.006) : kind == 3 ? vec4(0.20, 3.6, 0.0, 0.03) : kind == 6 ? vec4(1.30, 0.62, 0.5, 0.018) : kind == 5 ? vec4(4.2, 3.4, 0.0, 0.012) : vec4(3.0, 1.2, 0.0, 0.018);'}
LATE_DO = '''void late_(inout TrMat m, inout highp vec2 lean, highp vec3 gx, highp vec3 gy) {
  highp vec3 c_ = m.alb; if (lCut.x > 0.0) { highp vec2 q_ = lP / lCut.xy; q_.x += lCut.z * floor(q_.y); highp vec2 i_ = floor(q_), f_ = q_ - i_, e_ = min(f_, 1.0 - f_) * lCut.xy, b_ = max(lF, vec2(1e-3)), g_ = 1.0 - clamp((e_ - 0.5 * lCut.w) / b_ + 0.5, 0.0, 1.0); g_ *= min(vec2(1.0), lCut.w / b_);
    highp float k_ = 1.0 - smoothstep(0.35, 1.1, max(lF.x / lCut.x, lF.y / lCut.y)); c_ *= (1.0 + 0.10 * (hash2(i_ + 3.0) - 0.5) * k_) * (1.0 - 0.5 * max(g_.x, g_.y)); }
  if (lLate >= 0) lmLay(lLate, lHow.x, lHow.y, lHow.z, gx, gy, c_, lean, m.rough); highp float d_ = 0.7, r_ = 0.8; m.alb = lmWeather(c_, d_, r_); }
'''
# the drawn ornament round a window without its relief: lintel, surround and sill as flat pieces with the shadow they throw, a string course, dentils, a rainwater pipe
HAND['wr_look'] = '''WrOut o; o.shift = vec2(0.0); o.lean = vec2(0.0); o.sun = 1.0; o.ao = 1.0; o.dirt = 0.0; highp float b_ = max(0.006, 0.6 * px), h_ = 0.0, s_ = 0.0;
  if (k < 3) { highp float c_ = 0.5 * S.x, dx_ = abs(p.x - c_) - (c_ - 0.34), dy_ = p.y - (S.y - 0.52), w_ = 1.0 - smoothstep(0.17, 0.17 + 2.0 * b_, dx_); h_ = smoothstep(-0.02 - b_, -0.02, dy_) * (1.0 - smoothstep(0.24, 0.24 + b_, dy_)) * w_;
    if (k > 0) h_ = max(h_, w_ * smoothstep(-0.03 - b_, -0.03, dx_) * step(0.42, p.y) * step(dy_, 0.1)); h_ = max(h_, w_ * smoothstep(0.30 - b_, 0.30, p.y) * (1.0 - smoothstep(0.42, 0.42 + b_, p.y))); s_ = w_ * smoothstep(0.14, 0.29, p.y) * step(p.y, 0.30) + 0.5 * w_ * smoothstep(-0.10, -0.02, dy_) * step(dy_, -0.02); }
  else if (k == 3 || k == 4) { h_ = smoothstep(0.05 - b_, 0.05, p.y) * (1.0 - smoothstep(0.40, 0.40 + b_, p.y)); if (k == 4 && p.y > 0.19 && p.y < 0.35) h_ *= mix(0.5, step(abs(fract(p.x / 0.21) - 0.5), 0.31), 1.0 - smoothstep(0.05, 0.12, px)); s_ = 0.6 * smoothstep(-0.12, 0.05, p.y) * step(p.y, 0.05) + (k == 4 ? 0.35 * (1.0 - h_) * step(0.05, p.y) * step(p.y, 0.4) : 0.0); }
  else if (k == 5) h_ = 1.0 - smoothstep(0.055, 0.055 + b_, abs(p.x - 0.5 * S.x)); o.high = 0.03 * h_; o.sun = 1.0 - 0.8 * s_; o.ao = 1.0 - 0.4 * s_; return o;'''
HAND['lmDoor'] = '''highp vec2 n_ = vec2(lS.x > 1.3 ? 2.0 : 1.0, 3.0), q_ = lQ * n_, i_ = floor(q_), f_ = q_ - i_, e_ = min(f_, 1.0 - f_) * lS / n_; highp float b_ = max(0.006, lPx), g_ = min(e_.x, e_.y), l_ = smoothstep(0.11 - b_, 0.11, g_) * (1.0 - smoothstep(0.14, 0.14 + b_, g_)); m.rough = 0.45; m.alb *= 1.0 - 0.55 * l_;
  if (i_.y > 1.5 && g_ > 0.14 && hash2(floor(m.alb.xy * 90.0) + 9.0) < 0.4) { m.alb = vec3(0.03); m.rough = 0.1; } m.alb *= mix(0.35, 1.0, smoothstep(0.0, 0.26, (1.0 - lQ.y) * lS.y)) * (n_.x > 1.5 ? smoothstep(0.0, 0.01, abs(lQ.x - 0.5) * lS.x) * 0.6 + 0.4 : 1.0);'''
# a scan without courses (walls, steel, concrete: under.gdshaderinc, the bridges and their ramps): one look, not two shifts and their seam; emptied, every such surface was flat for ever
HAND['tr_picFree'] = 'return tr_pic(k, u, ux, uy);'
STRUCTS = ''
FLOOR = ' inside = max(inside, tr_ambient(p, ng) * vec3(0.125, 0.110, 0.090));'
FLOOR_W = ' %s = max(%s, (face.xyz + 0.2 * b_trace[1].xyz * face.w) * vec3(0.125, 0.110, 0.090));'
AMBIENT = '''highp vec3 l_, n_ = n, u_ = vec3(0.0, 1.0, 0.0); if (b_trace[5].w < 0.5 && b_trace[4].w < 0.5) { highp vec3 p_ = p; l_ = tr_open(n_) * tr_street(p_, n_); }
  else { highp vec2 k_ = p.xz / b_trace[4].z - b_trace[4].xy, m_ = min(k_, 64.0 - k_); int w_ = b_trace[4].w > 0.5 && min(m_.x, m_.y) > 1.5 ? 0 : 1; highp vec3 q_ = p + n * (w_ == 0 ? 1.3 : 3.0); highp vec4 a_ = tr_probeAt(w_, q_, n_); l_ = mix(tr_open(n_), a_.xyz, a_.w); }
  return max(l_, tr_open(u_) * 0.24) * tr_glow();'''
HOMES = 'highp float homeNo()'
def common(t):
    """surfaceLook (a landmark's brick, stone, glass, metal by number) without its rare and dear ones: plain colour for love locks, the Philharmonie's tiles, the Institut du monde arabe's panels, flower beds."""
    for n in ('20.5', '19.5', '18.5', '17.5', '16.5'):
        for q in [x for x in functions(t) if x[4] == 'surfaceLook']:
            m = re.search(r'if \(sid > %s\d*\)\s*\{' % re.escape(n), t[q[1]:q[2]])
            if not m: continue
            i = j = q[1] + m.end(); d = 1
            while d: d += (t[j] == '{') - (t[j] == '}'); j += 1
            if 'return' in t[i:j]: t = t[:i] + ' return c; ' + t[j - 1:]
    return t
def homes(t):
    """A window with a room picture behind it (numbers from 48: shop-interiors.gdshaderinc) has no picture in the light text and was a black hole: it is dressed as a home's (nets, drapes, blinds), but for shop panes."""
    a = re.search(r'float (_\d+) = (_\d+) \* step\((_\d+), 1\.5\);', t); b = re.search(r'if \((_\d+)\)\s*\{\s*shopP = 1\.0', t); c = re.search(r'param_\d+ = (_\d+);\s*highp float _\d+ = \(?%s \* shopCell' % (a[1] if a else 'x'), t); no = 'floor(windowNo() + (-23.5))'
    if not (a and b and c and no in t and t.count('(homeWindow() && ') == 1): print('homes: not this text', bool(a), bool(b), bool(c), no in t, t.count('(homeWindow() && ')); return t
    t = t.replace('(homeWindow() && ', '((homeWindow() || (windowNo() > 47.5 && !%s && %s * shopCell(%s) < 0.5)) && ' % (b[1], a[2], c[1])).replace(no, 'homeNo()')
    m = re.search(r'^(?:highp )?vec4 homeDress\(', t, re.M)
    return t[:m.start()] + HOMES + ' { highp float w_ = windowNo(); if (w_ < 47.5) return floor(w_ - 23.5); highp float k_ = fract(sin(w_ * 12.9898 + floor(vFoot.y * 64.0 + 0.5) * 78.233) * 43758.5453); return k_ < 0.72 ? floor(k_ * 8.34) : 6.0 + floor((k_ - 0.72) * 32.0); }\n' + t[m.start():]
# a shopfront's own pane (geo/shopfront.hpp: vTint = 10 + the room, metres from the shop's middle, metres over its floor; vUV = its width, its number) without the room pictures: a room of the shop's true width
# (24 Dec, webshops) with a picture: ONE look at the sheet of rooms (sampler ROOM_TEX, a layer a room, tools/shop-interiors/flat.py; engine: eng::roomPictures), where the ray leaves the room's box;
# without (LOW, the Phone preset, or while the sheet comes: one pixel a room, its red the kind: godot/src/shop_interiors_port.h kindOf): a room drawn by its trade
TOLD = '''highp vec3 roomDrawn_(highp vec3 h, int side, highp float W, highp float D, highp vec3 a, highp vec3 w, highp float k, highp float r) {   // side 0 back, 1 left or right, 2 floor, 3 ceiling; k the kind
  highp float far = 1.0 - 0.35 * h.z / D; highp vec3 wall = mix(vec3(0.70, 0.64, 0.53), vec3(0.58, 0.62, 0.60), step(0.5, fract(r * 5.31))), wood = mix(vec3(0.36, 0.24, 0.14), vec3(0.55, 0.42, 0.27), fract(r * 9.7)), c; if (k > 14.5) k = floor(fract(r * 3.77) * 4.0) * 3.0;
  bool cold = k == 4.0 || k == 7.0 || k == 8.0 || k == 9.0 || k == 11.0; if (cold) wall = vec3(0.78, 0.79, 0.78);
  if (side == 2) c = (cold ? vec3(0.52, 0.51, 0.48) : wood) * (0.88 + 0.12 * step(0.5, fract(h.x * 2.5)));
  else if (side == 3) { highp vec2 l = abs(fract(vec2(h.x / 1.6, h.z / 1.4)) - 0.5); c = vec3(0.62, 0.60, 0.55) + 0.9 * step(max(l.x * 1.6, l.y * 1.4), 0.14); }
  else {
    highp float x = side == 0 ? h.x : h.z + 0.3; highp vec2 g = vec2(4.0, 2.4); if (k == 2.0) g = vec2(9.0, 0.95); else if (k == 3.0) g = vec2(10.0, 2.3); else if (k == 4.0) g = vec2(7.0, 3.4); else if (k == 5.0) g = vec2(2.6, 2.0); else if (k == 6.0) g = vec2(20.0, 2.9); else if (k == 7.0) g = vec2(0.8, 0.45); else if (k == 8.0) g = vec2(7.5, 3.2); else if (k == 9.0) g = vec2(0.7, 0.4); else if (k == 11.0) g = vec2(1.35, 1.1); else if (k == 12.0) g = vec2(5.0, 1.8); else if (k == 1.0 || k == 10.0) g = vec2(0.6, 0.4);
    highp vec2 u = vec2(x, h.y) * g, i = floor(u), f = fract(u), q = abs(f - 0.5); highp float n = fract(sin(dot(i, vec2(12.9898, 78.233)) + r * 40.0) * 43758.5453), m = fract(n * 7.0), on = step(0.12, h.y) * step(h.y, 2.1); highp vec3 dark = wood * 0.45, b = dark; c = wall;
    highp vec3 mixed = mix(vec3(0.62, 0.30, 0.20), mix(vec3(0.22, 0.38, 0.46), vec3(0.82, 0.74, 0.54), m), step(0.35, n));
    if (k == 0.0) b = mix(dark, mixed, step(q.x, 0.40) * step(f.y, 0.45 + 0.4 * n));
    else if (k == 2.0) { b = mix(wall, mix(vec3(0.07, 0.07, 0.09), mix(vec3(0.62, 0.58, 0.50), mix(vec3(0.10, 0.16, 0.30), vec3(0.50, 0.14, 0.13), step(0.6, m)), step(0.4, m)), step(0.35, n)) * (0.8 + 0.4 * f.x), step(0.22 + 0.25 * n, f.y) * step(f.y, 0.88)); if (abs(f.y - 0.93) < 0.02) b = vec3(0.12); }
    else if (k == 3.0) b = f.y < 0.07 ? wood * 1.3 : mix(dark, mix(vec3(0.05, 0.12, 0.06), mix(vec3(0.22, 0.04, 0.05), vec3(0.58, 0.44, 0.16), step(0.7, m)), step(0.4, n)) * (1.0 + 2.0 * step(q.x, 0.06)), max(step(q.x, 0.34) * step(f.y, 0.55), step(q.x, 0.12) * step(f.y, 0.82)));
    else if (k == 4.0) { b = mix(vec3(0.55, 0.60, 0.62), mix(mixed, vec3(0.85, 0.87, 0.85), step(0.6, m)) * 1.25, step(q.x, 0.42) * step(f.y, 0.75)); highp float d = abs(fract(x / 0.8) - 0.5); if (d > 0.46) b = vec3(0.86); on *= step(0.25, h.y); }
    else if (k == 5.0) { highp float e = length((vec2(fract(f.x * 3.0), f.y) - vec2(0.5, 0.36)) / vec2(0.42, 0.26)); b = f.y < 0.12 ? wood * 1.5 : mix(wood * 0.7, mix(vec3(0.62, 0.36, 0.13), vec3(0.76, 0.52, 0.24), n) * (1.15 - 0.4 * e), step(e, 1.0)); }
    else if (k == 6.0) b = f.y < 0.08 ? wood : mix(dark * 0.6, mix(mixed, vec3(0.86, 0.83, 0.74), step(0.8, m)), step(q.x, 0.44) * step(f.y, 0.62 + 0.33 * n));
    else if (k == 7.0) { on = step(q.x, 0.27) * step(0.95, h.y) * step(h.y, 2.05); b = q.x > 0.24 ? vec3(1.3, 1.2, 1.0) : vec3(0.36, 0.42, 0.45) + 0.25 * f.x; }
    else if (k == 8.0) { b = f.y < 0.08 ? vec3(0.9) : mix(vec3(0.62), mix(vec3(0.88), mix(vec3(0.15, 0.50, 0.36), vec3(0.30, 0.46, 0.70), m), step(0.5, n)), step(q.x, 0.40) * step(f.y, 0.80)); highp vec2 z = abs(vec2(h.x, h.y - 2.55)); if (side == 0 && max(z.x, z.y) < 0.3 && min(z.x, z.y) < 0.1) { b = vec3(0.05, 0.95, 0.35); on = 1.0; } }
    else if (k == 9.0) { on = step(q.x, 0.30) * step(1.05, h.y) * step(h.y, 1.95); b = q.x > 0.28 ? vec3(0.08) : mix(mixed, vec3(0.75, 0.66, 0.42), 0.5 + 0.5 * sin(h.y * 9.0 + x * 5.0 * m)); }
    else if (k == 11.0) { highp float e = length((f - vec2(0.5, 0.45)) * vec2(1.0, 1.2)); b = e < 0.24 ? vec3(0.10, 0.13, 0.17) : e < 0.31 ? vec3(0.50) : max(q.x, q.y) > 0.47 ? vec3(0.35) : vec3(0.88); on = step(h.y, 1.82); }
    else if (k == 12.0) { highp vec2 z = fract(u * 3.0) - 0.5; highp float v = fract(sin(dot(floor(u * 3.0), vec2(39.3, 11.1))) * 4375.85); b = f.y < 0.3 ? vec3(0.20, 0.22, 0.20) : mix(vec3(0.07, 0.17, 0.05), v < 0.4 ? vec3(0.85, 0.22, 0.34) : v < 0.7 ? vec3(0.90, 0.72, 0.25) : vec3(0.85, 0.80, 0.82), step(length(z), 0.36)); }
    else { on = step(q.x, 0.25) * step(1.2, h.y) * step(h.y, 1.9); b = q.x > 0.22 ? wood * 0.5 : k == 1.0 ? mixed * 0.7 : vec3(0.80, 0.82, 0.80) - 0.35 * step(0.5, fract(h.y * 9.0)) * step(0.4, m); if (h.y < 0.95 && k == 1.0) { b = wood * 0.8; on = 1.0; } }
    c = mix(c, mix((b + dark) * 0.5, b, 1.0 - smoothstep(14.0, 34.0, vDepth)), on) * (side == 0 ? 1.0 : 0.8);
  }
  highp float zm = 0.42 * D; highp vec3 p = a + w * ((zm - a.z) / w.z);   // what stands free: one flat row of it
  if (zm < h.z && zm > a.z && p.y < 1.4 && abs(p.x) < W) {
    highp float e = p.x / (k == 1.0 ? 1.15 : k == 7.0 ? 1.3 : k == 10.0 ? 1.8 : 2.6) + r, j = fract(e) - 0.5, z = abs(j); bool hit = false; highp vec3 o = wood * 1.1;
    if (k == 1.0) { hit = (z < 0.30 && abs(p.y - 0.74) < 0.03) || (z < 0.03 && p.y < 0.74); if (abs(z - 0.40) < 0.10 && (abs(p.y - 0.46) < 0.03 || (p.y < 0.92 && abs(z - 0.47) < 0.03) || (p.y < 0.46 && abs(abs(z - 0.40) - 0.08) < 0.02))) { hit = true; o = mix(wood * 0.6, vec3(0.42, 0.10, 0.08), step(0.5, fract(r * 13.0))); } }
    else if (k == 7.0) { hit = (z < 0.20 && p.y > 0.45 && p.y < 0.62) || (z < 0.16 && p.y > 0.62 && p.y < 1.05) || (z < 0.03 && p.y < 0.45) || (z < 0.14 && p.y < 0.05); o = vec3(0.05) + 0.10 * step(p.y, 0.45); }
    else if (k == 10.0) { hit = (z < 0.40 && abs(p.y - 0.74) < 0.025) || (abs(z - 0.38) < 0.02 && p.y < 0.74); if (abs(j - 0.1) < 0.15 && p.y > 0.80 && p.y < 1.14) { hit = true; o = vec3(0.09, 0.11, 0.14); } }
    else if (k == 5.0 || k == 8.0) { hit = z < 0.36 && p.y < 1.05; o = k == 8.0 ? vec3(0.82) : p.y > 0.95 ? vec3(0.75, 0.74, 0.70) : p.y > 0.55 ? mix(vec3(0.80, 0.66, 0.45), vec3(0.55, 0.22, 0.16), step(0.6, fract(p.x * 4.0))) * step(0.15, fract(p.x * 8.0)) : wood; }
    else if (k == 2.0 || k == 6.0 || k == 0.0) { hit = z < 0.24 && p.y < 0.86 && (p.y > 0.70 || z > 0.21); if (p.y > 0.76) o = mix(vec3(0.70, 0.62, 0.50), vec3(0.24, 0.30, 0.42), step(0.5, fract(floor(p.x * 5.0) * 0.37))); }
    if (hit) return o * 0.9;
  }
  return c * far;
}
highp vec3 roomAt_(highp vec3 a, highp vec3 w, highp float room, highp float W, highp float D, highp float flip, out highp vec3 h, out int side) {   // the picture; h: where the ray leaves the box
  highp vec3 q = vec3(((w.x > 0.0 ? W : -W) - a.x) / w.x, ((w.y > 0.0 ? 3.4 : 0.0) - a.y) / w.y, (D - a.z) / w.z); highp float s = min(q.x, min(q.y, q.z)); h = a + w * s; side = s == q.z ? 0 : s == q.x ? 1 : w.y < 0.0 ? 2 : 3; highp float px = float(textureSize(ROOM_TEX, 0).x);
  highp vec2 u = 0.5 + vec2(h.x / W * flip, 1.0 - h.y / 1.7) * 0.5 / (1.0 + 1.4 * h.z / D); highp vec3 c = pow(textureLod(ROOM_TEX, vec3(u, room), log2(max(vDepth * 0.0002 * px, 1.0))).xyz, vec3(2.2)); return mix(vec3(dot(c, vec3(0.3, 0.6, 0.1))), c, 0.65) * 1.7;   // (paler: the lamps' warm colour comes on top)
}
highp vec3 toldRoom_() { highp vec3 n = normalize(vec3(vNormal.x, 0.0, vNormal.z) + vec3(1e-5, 0.0, 0.0)), v = EYE_, t = vec3(-n.z, 0.0, n.x), w = vec3(dot(v, t), v.y, max(-dot(v, n), 0.05));
  highp float room = floor(vTint.x - 9.98), wide = max(mod(vUV.x, 32.0), 2.6), W = 0.5 * wide + 0.1, x = vTint.y, flip = fract(vUV.y * 29.7) < 0.5 ? -1.0 : 1.0, r = fract(vUV.y * 7.13 + vTint.x * 0.37);
  if (wide > 8.0) { highp float m = x < 0.0 ? -1.0 : 1.0; W *= 0.5; x = x * m - W; w.x *= m; }   // a wide shop: two rooms, each the other's mirror
  W = max(W, 1.9); w += vec3(1.3e-4, 1.7e-4, 0.0); highp vec3 a = vec3(clamp(x, 0.05 - W, W - 0.05), clamp(vTint.z, 0.02, 3.35), clamp((vTint.x - 10.0 - room) * 4.0, 0.0, 2.0)), h; int side; highp vec3 c = roomAt_(a, w, room, W, 5.2, flip, h, side);
  if (textureSize(ROOM_TEX, 0).x < 8) c = roomDrawn_(h, side, W, 5.2, a, w, floor(texelFetch(ROOM_TEX, ivec3(0, 0, int(room)), 0).x * 15.9), r); return c; }
highp vec3 paneRoom_(highp vec3 view, highp vec3 n, highp vec3 ax, highp vec2 pf, highp float r) {   // a shop window without a name: one of the first fifty rooms (all of them shops)
  if (textureSize(ROOM_TEX, 0).x < 8) return roomMap(view, n, ax, pf, r); highp vec3 t = normalize(vec3(ax.x, 0.0, ax.z) + vec3(1e-5, 0.0, 0.0)), h; int side;
  return roomAt_(vec3((pf.x - 0.5) * 3.2, clamp(pf.y, 0.01, 1.0) * 2.9, 0.0), vec3(dot(view, t) + 1.3e-4, view.y + 1.7e-4, max(-dot(view, n), 0.05)), floor(fract(r * 17.3) * 50.0), 2.3, 5.2, 1.0, h, side); }
'''
ROOM_TEX = 'b_t_roomPics_fs_b_s_lma_c_fs'
def told(s):
    t = s['fs']; b = re.search(r'interior = vec3\(0\.41999[\d.]*, 0\.36000[\d.]*, 0\.28000[\d.]*\);', t); e = re.search(r'normalize\(vWorld - fs_mat\[\d+\]\.xyz\)', t); f = [x for x in functions(t) if x[4] == 'fragment']; y = s['y']
    smp = [v for v in y['smps'].values() if v['name'] == 'b_s_lma_c_fs']
    if s['mode'].get('shadow') or not (b and e and f and smp and 'vDepth' in t and 'vNormal' in t): return False
    t = t[:b.start()] + 'interior = toldRoom_();' + t[b.end():]; t = t.replace('shopRoom = roomMap(', 'shopRoom = paneRoom_('); t = t[:f[0][0]] + TOLD.replace('EYE_', e[0]).replace('ROOM_TEX', ROOM_TEX) + t[f[0][0]:]
    m = re.search(r'^uniform highp sampler2D \w+;', t, re.M); s['fs'] = t[:m.start()] + 'uniform highp sampler2DArray %s;\n' % ROOM_TEX + t[m.start():]
    v = str(max(int(x['slot']) for x in y['views'].values()) + 1); n = str(max(int(x['slot']) for x in y['pairs']) + 1)
    y['views']['b_t_roomPics_fs'] = dict(slot=v, stage='fragment', name='b_t_roomPics_fs', multisampled='false', type='array', sample_type='float')
    y['pairs'].append(dict(slot=n, stage='fragment', name=ROOM_TEX, view_name='b_t_roomPics_fs', sampler_name='b_s_lma_c_fs', view_slot=v, sampler_slot=smp[0]['slot'], glsl_name=ROOM_TEX))
    s['texs'].append(dict(stage='fs', eng=True, name='roomPics', view='b_t_roomPics_fs', slot=int(v), array=True, nearest=False, screen=False, black=False)); return True
def later(t):
    """The walls' materials laid once (LATE): lmLook as it is, then late_()."""
    h = re.search(r'^int lmLook\(([^;{}]*)\)\s*\{', t, re.M)
    if not h or not re.search(r'^highp vec3 lmWeather\(', t, re.M): return t
    a = [x.strip().split() for x in h[1].split(',')]; e = [x for x in functions(t) if x[4] == 'lmLook'][0]; n = [x[-1] for x in a]
    w = '\n' + LATE_DO + 'int lmLook(%s) { lLate = -1; lCut = vec4(0.0); int k_ = lmLook0_(%s); if (lLate >= 0) late_(%s); return k_; }\n' % (h[1], ', '.join(n), ', '.join((n[-2], n[-1], n[-4], n[-3])))
    t = t[:h.start()] + t[h.start():e[2]].replace('int lmLook(', 'int lmLook0_(', 1) + w + t[e[2]:]
    for s, b, z, ret, name, args in reversed(functions(t)):
        if name in LATE: t = t[:b] + ' ' + LATE[name] + ' }' + t[z:]
    at = functions(t)[0][0]; return t[:at] + 'int lLate; highp vec3 lHow; highp vec4 lCut;\n' + t[at:]
def lite(t):
    global STRUCTS; STRUCTS = t
    f = functions(t); names = {x[4] for x in f}; big = []
    if 'tr_ambient' in names and FLOOR not in t and FLOOR_W[-30:] not in t:   # behind every pane at least a dim room, never black (by the light on the wall, which tr_window has at hand; tr_ambient once more costs 25 ms a call)
        w = [x for x in f if x[4] == 'tr_window' and 'vec4 face' in x[5] and re.search(r'(param_\d+) = tr_behind\([^;]*;', t[x[1]:x[2]])]
        for q in w: m = re.search(r'(param_\d+) = tr_behind\([^;]*;', t[q[1]:q[2]]); t = t[:q[1] + m.end()] + FLOOR_W % (m[1], m[1]) + t[q[1] + m.end():]
        if not w:
            for q in [x for x in f if x[4] == 'tr_pane' and 'vec3 inside' in x[5] and 'vec3 ng' in x[5]][:1]: t = t[:q[1]] + FLOOR + t[q[1]:]
    for q in [x for x in functions(t) if x[4] == 'tr_lit']:   # the light a surface mirrors is the light that falls on it: one look into the probes less a call (25 ms each)
        w = list(re.finditer(r'(_\d+) = tr_ambient\([^;]*\);', t[q[1]:q[2]]))
        if len(w) == 2: t = t[:q[1] + w[1].start()] + '%s = %s;' % (w[1][1], w[0][1]) + t[q[1] + w[1].end():]
    if {'tr_ambient', 'tr_probeAt', 'tr_open', 'tr_street', 'tr_glow'} <= names:   # one ring of probes at a point, not two blended
        for q in [x for x in functions(t) if x[4] == 'tr_ambient']: t = t[:q[1]] + ' ' + AMBIENT + ' }' + t[q[2]:]
    if 'lmGlass' in names:   # the bars of a landmark's window: no light of their own worked out (60 ms), an open wall's
        t = re.sub(r'mix\(lit, tr_lit\((param_\d+), param_\d+, (param_\d+), [^()]*\), ', r'mix(lit, \1.alb * (tr_open(\2) * 0.75 + 0.5 * b_trace[1].xyz * max(dot(\2, b_trace[0].xyz), 0.0)), ', t)
        if {'tr_open', 'tr_glow'} <= names:   # ... and the cloth and the room behind it by an open wall's light too; a sloping glass roof (the Louvre's pyramid) shows a share of the sky whatever it mirrors
            for q in [x for x in functions(t) if x[4] == 'lmGlass']: t = t[:q[1]] + re.sub(r'= tr_ambient\(\w+, (\w+)\);', r'= tr_open(\1) * tr_glow() * (b_trace[5].w > 0.5 ? 0.55 : 0.92);', t[q[1]:q[2]]) + t[q[2]:]
            for q in [x for x in functions(t) if x[4] == 'tr_pane' and 'vec3 inside' in x[5] and 'vec3 ng' in x[5]][:1]: t = t[:q[1]] + ' highp vec3 sl_ = ng; if (sl_.y > 0.3) inside += tr_open(sl_) * vec3(0.13, 0.19, 0.29);' + t[q[1]:]
    if 'surfaceLook' in names and 'surfaceLook' in KEEP: t = common(t)
    if 'homeDress' in names and 'homeDress' not in (ALWAYS - KEEP) and HOMES not in t: t = homes(t)
    if 'lmLook' in names and 'lmLook' in KEEP and 'lLate' not in t: t = later(t)
    f = functions(t)
    for s, h, e, ret, name, args in reversed(f):
        if name in LATE and 'lLate' in t: continue
        if name in KEEP or not (name in ALWAYS or e - h > MOST): continue
        b = stub(ret, name, args)
        if name in HAND and (name not in ('gw_wall', 'tr_mirror') or {'tr_skyAt', 'tr_open', 'tr_mirror'} <= names) and (name[:2] != 'lm' or {'vnoise', 'hash2'} <= names): b = HAND[name]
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
LOOK = set(O.get('look', 'toldRoom_,paneRoom_,roomAt_,roomDrawn_,lmLook,lmLook0_,late_,lmTower,lmGlass,lmStone,lmBlocks,lmPlaster,lmScan,lmFace,lmLay,louvre,lvHeight,homeDress,hwCloth,fs_wall,litterWall,roofSurface,ld_ground,plazaSurface,surfaceLook,lw_look,lw_place,st_high,st_cell,qwLook,ulLook,rk_skin,rk_detail,grassField,kerbPaint,marineLook,tr_steel,lmCave').split(','))   # (lw_ lawns, st_ setts, qw/ul quay and vault stone, rk_ rock: emptied they leave the ground black or flat for ever)
# the walls and windows of houses and landmarks: in the light text too, for these stay light (STAY_MS)
WALLS = set('fs_wall fs_years homeDress hwCloth roofSurface'.split())
STAY_MS = 300   # a whole text that holds the page longer at its first draw never comes: the light one is made to be looked at
TWIN = ('LITTER', 'GRASS_DETAIL')   # switches a preset turns on that make a new text of nearly every wall and road
def twins(keys, by):
    """{key: its sister in first.txt}: texts that differ from a listed one only in these switches. Unlisted, a sister was fetched WHOLE and drawn whole for ever (24 Dec: litter = 1 at High, +18 ms a frame before a shop)."""
    V = P + '/engine/shaders/variants/'; seen = {}
    def body(m):
        for r in ('/shaders/', '/engine/shaders/'):
            for q in (m[1], m[1].replace('runtime/', '')):
                if os.path.exists(P + r + q): return open(P + r + q).read()
        return m[0]
    def plain(k):
        if not os.path.exists(V + k + '.gdshader'): return None
        t = re.sub(r'#include "res://shaders/((?:runtime/)?[\w-]+\.gdshader)"', body, open(V + k + '.gdshader').read()).replace('"./', '"res://shaders/port/')
        t = re.sub(r'(?<!:)//[^\n]*', '', t); t = re.sub(r'#define (?:%s)\w* [-\w.]+' % '|'.join(TWIN), '', t); return re.sub(r'\s+', ' ', t).strip()
    for k in keys:
        if k in by and (t := plain(k)) is not None: seen.setdefault(t, k)
    return {k: seen[t] for k in by if k not in set(keys) and (t := plain(k)) in seen}
def main():
    global KEEP, MOST, ALWAYS
    D = P + '/build/shaders/'; d = json.load(open(D + 'glsl300es.json')); keys = open(O.get('keys', P + '/engine/shaders/first.txt')).read().split(); by = {s['key']: s for s in d['shaders']}; first = []; n = a = b = cut = stay = 0; texts = set()
    print('rooms behind shop panes: %d texts' % sum(told(s) for s in d['shaders']))   # (whole, cut and light alike)
    ms = {}; f = P + '/engine/shaders/draw-ms.txt'
    if os.path.exists(f): ms = {k: int(v) for k, v in (l.split() for l in open(f) if l.strip())}
    f = P + '/engine/shaders/cut-ms.txt'; cutMs = {k: int(v) for k, v in (l.split() for l in open(f) if l.strip())} if os.path.exists(f) else {}   # measured for the cut texts (web-shaders.mjs --lite)
    listed = set(keys); tw = twins(keys, by)
    for k, o in tw.items():
        for m in (ms, cutMs):
            if k not in m and o in m: m[k] = m[o]
    keys = [x for k in keys for x in [k] + [t for t, o in tw.items() if o == k]]; print('twins of listed texts: %d' % len(tw))
    size = {k: len(s['fs']) for k, s in by.items()}; tall = {k: s['fs'] for k, s in by.items() if 'lmTower(' in s['fs']}; shadow = {k for k, s in by.items() if s['mode'].get('shadow')}
    for k in dict.fromkeys(keys):   # (in the order of first.txt: each figure counts for the next) one measured in 1 ms had its machine code from a sister (the same text but for a line): whichever comes first pays
        if k in by and k not in shadow and size[k] >= LEAST: ms[k] = max([ms.get(k, size[k] // 250 if k not in ms else 0)] + [m for o, m in ms.items() if o in size and o not in shadow and abs(size[o] - size[k]) < 200])
    KEEP = KEEP | SHOP | LOOK; whole = (KEEP, MOST, ALWAYS)
    for k in by:
        if k in shadow:   # only its holes count: light for good
            if size[k] >= LEAST: KEEP, MOST, ALWAYS = whole; by[k]['fs'] = lite(by[k]['fs'])[0]
        elif ms.get(k, 0) >= CUT_MS: MOST = 1 << 30; ALWAYS = CUT; KEEP = set(); by[k]['fs'] = lite(by[k]['fs'])[0]; ms[k] = cutMs.get(k, ms[k] // 2); cut += 1
    KEEP, MOST, ALWAYS = whole
    for k in dict.fromkeys(keys):
        if k not in by: continue
        s = dict(by[k]); first.append(s)
        if k in tall and k not in shadow and ms.get(k, 0) > STAY_MS: s['fs'] = tall[k]   # (it stays: a tower's panes in it, by gw_wall's short hand)
        if len(s['fs']) < LEAST or k in shadow: continue

        KEEP = whole[0] - WALLS if s['mode'].get('up') and 'ld_ground(' in s['fs'] else whole[0]   # (the houses' text drawing the ground of parks and squares)
        l, big = lite(s['fs']); a += len(s['fs']); b += len(l); n += 1; texts.add(l); s['fs'] = l; stay += ms[k] > STAY_MS
        if ms[k] <= STAY_MS: s['lite'] = ms[k]
        s['key'] = s.pop('key')   # (key stays last: render.cpp looks for it from the end)
        if '--say' in sys.argv: print(k, len(by[k]['fs']), len(l), ' '.join(big)[:150])
    once = {}   # each text once: a later shader with the same says whose it is (engine/src/shaders.inl textOf)
    for s in first:
        for st in ('vs', 'fs'):
            t = s[st]; s[st] = '=' + once[t] if t in once else t; once.setdefault(t, s['key'])
    json.dump(dict(frame=d['frame'], shaders=first), open(O.get('out', D + 'glsl300es-first.json'), 'w')); json.dump(d, open(O.get('rest', D + 'glsl300es-rest.json'), 'w'))
    PARTS = O.get('rest', D + 'glsl300es-rest.json')[:-5] + '/'; os.makedirs(PARTS, exist_ok=True)   # the same in 256 parts by the key's first two letters: a phone takes one part, not 125 MB (render.cpp partOf)
    for x in range(256): json.dump(dict(frame=d['frame'], shaders=[s for s in d['shaders'] if s['key'][:2] == '%02x' % x]), open(PARTS + '%02x.json' % x, 'w'))
    print('first: %d shaders, %d of them light (%d different texts), %.1f MB -> %.1f MB; %d cut for good, %d stay light' % (len(first), n, len(texts), a / 1e6, b / 1e6, cut, stay))
main()
