#!/usr/bin/env python3
"""bake_shaders.py — gdshader text (generated files and the glue's inline strings) -> sokol shaders for every backend (runtime/SOKOL.md).

  python3 runtime/engine/tools/bake_shaders.py [--slang metal_macos,glsl300es] [--key K] [-v]

Sources: runtime/engine/shaders/variants/<key>.gdshader, the exact text a Shader was given (the app writes the ones its bundle lacks). key = FNV-1a 64 of the text.
Output:  runtime/build/shaders/<slang>.json, one bundle a backend (engine/render.cpp loads it). Compiles are cached by the hash of the final GLSL.
"""
import argparse, concurrent.futures as cf, hashlib, json, os, re, shutil, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); PORT = os.path.normpath(HERE + '/../..')
SHDC = os.environ.get('SOKOL_SHDC', os.path.expanduser('~/sokol-tools/bin/sokol-shdc'))
CPP = 'clang' if shutil.which('clang') else 'gcc'
VAR = PORT + '/engine/shaders/variants'; OUT = PORT + '/build/shaders'; CACHE = OUT + '/cache'
VERSION = '9'
SELF = hashlib.sha1(open(os.path.abspath(__file__), 'rb').read()).hexdigest()[:12]
MODES = set('blend_mix blend_add blend_mul cull_back cull_front cull_disabled depth_draw_always depth_draw_never depth_draw_opaque depth_test_disabled unshaded fog_disabled shadows_disabled ambient_light_disabled diffuse_lambert specular_disabled'.split())

# the block every shader shares (render.cpp struct Frame)
FRAME = '''uniform %s { mat4 PROJECTION_MATRIX; mat4 VIEW_MATRIX; mat4 INV_VIEW_MATRIX; vec4 b_cam; vec4 b_vp; vec4 b_sun; vec4 b_sunCol; vec4 b_amb; vec4 b_fog; vec4 b_clip; };
'''   # b_cam xyz + time; b_vp w h 1/w 1/h; b_clip: z' = z*x - w*y, z = 1 when FRAGCOORD.y counts from the bottom, w = dFdy's sign
FRAME_SIZE = 64 * 3 + 16 * 7
TRACE_N = 89   # traced.gdshaderinc b_tr[] (engine/src/trace.inl)
ATTRS = [('POS', 'vec3', 'a_pos'), ('NRM', 'vec4', 'a_nrm'), ('COL', 'vec4', 'a_col'), ('UV', 'vec2', 'a_uv'), ('UV2', 'vec2', 'a_uv2'), ('CUS0', 'vec4', 'a_cus0'), ('CUS1', 'vec4', 'a_cus1'), ('CUS2', 'vec4', 'a_cus2'), ('BONES', 'vec4', 'a_bones'), ('WEIGHTS', 'vec4', 'a_weights'),
         ('M0', 'vec4', 'i_m0'), ('M1', 'vec4', 'i_m1'), ('M2', 'vec4', 'i_m2'), ('ICOL', 'vec4', 'i_col'), ('ICUS', 'vec4', 'i_cus')]
RENAME = {w: w + '_id' for w in 'sample patch shared buffer common partition active input output half fixed superp noinline volatile extern external interface resource template this using namespace cast union enum typedef packed centroid subroutine precise coherent readonly writeonly restrict'.split()}

def fnv(s):
    h = 1469598103934665603
    for c in s.encode(): h = ((h ^ c) * 1099511628211) & (2**64 - 1)
    return '%016x' % h
def res(p, base):
    if p.startswith('res://shaders/port/'): return PORT + '/shaders/' + p[19:]
    if p.startswith('res://engine/'): return PORT + '/engine/shaders/' + p[13:]
    if p.startswith('res://'): return PORT + '/godot/' + p[6:]
    return os.path.join(base, p)
def strip(s): return re.sub(r'"[^"\n]*"|//[^\n]*|/\*.*?\*/', lambda m: m[0] if m[0][0] == '"' else '\n' * m[0].count('\n'), s, flags=re.S)
TUNED = None
def tuned(text, f):
    """runtime/tune/*.conf: shader.<file>.<CONST> = v takes the place of the number in `const float CONST = …` (base/tune.hpp)"""
    global TUNED
    if TUNED is None:
        TUNED = {}; d = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/tune'
        for n in sorted(os.listdir(d)) if os.path.isdir(d) else []:
            if not n.endswith('.conf'): continue
            sec = ''
            for l in open(d + '/' + n):
                l = l.split('#')[0].strip()
                if l.startswith('['): sec = l[1:-1].strip(); sec += '.' if sec else ''
                elif '=' in l and (sec + l).startswith('shader.'): k, v = (sec + l).split('=', 1); _, file, c = k.strip().split('.'); TUNED.setdefault(file, {})[c] = v.strip()
    for c, v in TUNED.get(os.path.basename(f).split('.')[0], {}).items():
        num = v if 'vec' in v or '.' in v or 'e' in v else v + '.0'
        text, n = re.subn(r'(?m)^([ \t]*const (float|int)\b[^;\n]*?\b%s\s*=\s*)[^,;]+' % re.escape(c), lambda m: m[1] + (str(int(float(v))) if m[2] == 'int' else num), text)
        if not n and f.endswith('inc'): print('tune: no constant %s in %s' % (c, os.path.basename(f)))
    return text

OPENED = {}   # (a file is read, stripped and tuned once a process, not once a variant)
def opened(f):
    if f not in OPENED: OPENED[f] = expand(tuned(open(f).read(), f), os.path.dirname(f))
    return OPENED[f]
def expand(s, base): return re.sub(r'^[ \t]*#include[ \t]+"([^"]+)".*$', lambda m: opened(res(m[1], base)), strip(s), flags=re.M)
def preprocess(s):
    r = subprocess.run([CPP, '-E', '-P', '-undef', '-x', 'c', '-w', '-'], input=s, capture_output=True, text=True)
    if r.returncode: raise Exception('preprocess: ' + r.stderr[:400])
    return r.stdout

def top_level(s):
    """split into ('fn', name, header, body) and ('decl', text)"""
    out, i, n = [], 0, len(s)
    while i < n:
        m = re.compile(r'\s*').match(s, i); i = m.end()
        if i >= n: break
        m = re.compile(r'((?:[a-z]+\s+)*?[A-Za-z_]\w*(?:\[\d+\])?\s+([A-Za-z_]\w*)\s*\(([^)]*)\))\s*\{').match(s, i)
        if m:
            d, j = 1, m.end()
            while d: d += {'{': 1, '}': -1}.get(s[j], 0); j += 1
            out.append(('fn', m[2], m[1], s[m.end():j - 1])); i = j; continue
        j, d = i, 0
        while s[j] != ';' or d: d += {'{': 1, '}': -1, '(': 1, ')': -1}.get(s[j], 0); j += 1
        out.append(('decl', s[i:j + 1])); i = j + 1
    return out
def words(s): return set(re.findall(r'[A-Za-z_]\w*', s))
NC = {'float': 1, 'int': 1, 'bool': 1, 'vec2': 2, 'vec3': 3, 'vec4': 4, 'mat4': 16}
def num(e):
    e = e.strip(); m = re.match(r'(vec\d)\s*\((.*)\)$', e, re.S)
    if m: v = [num(x)[0] for x in m[2].split(',')]; k = int(m[1][3]); return v * k if len(v) == 1 else v
    return [1.0] if e == 'true' else [0.0] if e == 'false' else [float(eval(e, {}))]

class Bad(Exception): pass
def wrap_srgb(text, full):
    out, at = '', 0
    for m in re.finditer(r'\b(texture|textureLod|texelFetch)\s*\(\s*' + re.escape(full), text):
        d, j = 0, m.start() + len(m[1])
        while True:
            d += {'(': 1, ')': -1}.get(text[j], 0); j += 1
            if d == 0 and text[j - 1] == ')': break
        out += text[at:m.start()] + 'b_srgb(' + text[m.start():j] + ')'; at = j
    return out + text[at:]

def traced(code):
    """scene shaders see the light's functions, right after shader_type and render_mode"""
    i = code.rfind('render_mode'); i = code.find(';', i if i >= 0 else code.find('shader_type')) + 1
    return code[:i] + '\n#define TRACED 1\n#include "res://shaders/port/traced.gdshaderinc"\n' + code[i:] + ('\n#ifndef TRACED_DONE\nconst int b_plain = 1;\n#endif\n')
# what light falls on a surface never decides its shape: in a shadow these say nothing, and all they call goes
LIGHTS = set('tr_lit tr_ambient tr_street tr_lamps tr_hitLight tr_mirror tr_air tr_pane tr_behind tr_window tr_sunSeen tr_face tr_probeAt tr_sheet tr_room tr_skyAt tr_skyDome'.split())
def whole_text(code):
    src = expand(code, PORT + '/shaders')
    return expand(traced(src), PORT + '/shaders') if 'shader_type spatial' in ' '.join(src.split()) else src
def translate(src):
    """src: a shader with all it includes (whole_text)"""
    src = preprocess(src)
    for a, b in RENAME.items(): src = re.sub(r'\b%s\b' % a, b, src)
    # what the engine may draw without the holes (render.cpp, Cuts): `const vec4 ENGINE_CUT_x = vec4(attribute * 4 + component, modulus or 0, lo, hi)`: triangles whose value lies there keep the whole shader; `const float ENGINE_UP = 1.0`: all face up
    cuts = [[float(x) for x in m.split(',')] for m in re.findall(r'const\s+vec4\s+ENGINE_CUT_\w+\s*=\s*vec4\s*\(([^)]*)\)', src)]; up = bool(re.search(r'const\s+float\s+ENGINE_UP\b', src))
    fns, consts, varys, unis, texs, modes, stencil, canvas = {}, [], [], [], [], [], [], False
    for t in top_level(src):
        if t[0] == 'fn': fns.setdefault(t[1], []).append(t); continue
        d = ' '.join(t[1].split()); w = d.rstrip(';').split()
        if w[0] == 'shader_type': canvas = w[1] == 'canvas_item'
        elif w[0] == 'render_mode': modes += [x.strip() for x in d[11:-1].split(',')]
        elif w[0] == 'stencil_mode': stencil += [x.strip() for x in d[12:-1].split(',')]
        elif w[0] == 'varying': varys.append(d[8:])
        elif w[0] in ('uniform', 'global', 'instance'):
            m = re.match(r'uniform (?:(?:lowp|mediump|highp) )?(\w+) (\w+)\s*(?:\[\s*([^\]]+)\s*\])?\s*(?::([^=;]*))?(?:=(.*))?;$', d)
            if not m: raise Bad('uniform? ' + d)
            ty, name, cnt, hint, dv = m[1], m[2], m[3], (m[4] or ''), m[5]
            if ty.startswith(('sampler', 'usampler')):
                texs.append(dict(name=name, kind='uint' if ty == 'usampler2DArray' else 'cmp' if ty == 'sampler2DArrayShadow' else '', eng='engine_tex' in hint, array=ty in ('sampler2DArray', 'usampler2DArray', 'sampler2DArrayShadow'), nearest='filter_nearest' in hint and ty != 'sampler2DArrayShadow', mip='mipmap' in hint or not 'filter_' in hint, aniso='anisotropic' in hint, repeat='repeat_disable' not in hint and (not canvas), srgb='source_color' in hint, screen='hint_screen_texture' in hint, black='default_black' in hint)); hint = ''
            else:
              if 'source_color' in hint: raise Bad('source_color on a plain uniform: ' + d)
              unis.append(dict(name=name, type=ty, count=int(eval(cnt)) if cnt else 0, dv=num(dv) if dv else [0.0] * NC[ty]))
        else: consts.append((d, words(d)))
    if 'fragment' not in fns: raise Bad('no fragment()')
    if 'light' in fns or 'start' in fns: raise Bad('light() is not supported')
    if set(modes) - MODES: raise Bad('render_mode ' + str(set(modes) - MODES))
    if [x for x in stencil if not (x in ('read', 'write') or x.isdigit() or x.startswith('compare_'))]: raise Bad('stencil_mode ' + str(stencil))
    if SHADOW:   # only its shape: the fragment stage goes unless it cuts holes
        def body_(): return ' '.join(b for n in fns for _, _, _, b in fns[n])
        for n in LIGHTS & set(fns): fns[n] = [(k, n, h, b if h.startswith('void') else 'return %s(0.0);' % h.split()[0]) for k, _, h, b in fns[n]]
        k, n, h, b = fns['fragment'][0]; fns['fragment'] = [(k, n, h, b.split('ENGINE_SHAPE_DONE;')[0])]   # (the mark: its holes are cut by here)
        if 'discard' not in body_() and 'ALPHA_SCISSOR_THRESHOLD' not in body_(): fns['fragment'] = [('fn', 'fragment', 'void fragment()', ' ')]
    else: fns['fragment'] = [(k, n, h, b.replace('ENGINE_SHAPE_DONE;', '')) for k, n, h, b in fns['fragment']]
    def reach(root):
        seen, todo = [], [root] if root in fns else []
        while todo:
            f = todo.pop()
            if f in seen: continue
            seen.append(f)
            for _, _, h, b in fns[f]: todo += [x for x in words(h + b) if x in fns and x not in seen]
        return seen
    all_v = {}
    for v in varys:
        m = re.match(r'(?:(flat|smooth) )?(?:(?:lowp|mediump|highp) )?(\w+) (.*);$', v)
        for nm in m[3].split(','): nm = nm.strip(); all_v[re.match(r'\w+', nm)[0]] = (m[1] == 'flat' or m[2].startswith(('int', 'ivec', 'uint', 'uvec')), m[2], nm)
    def stage(root):
        use = reach(root); text = ''; used = set()
        if root == 'fragment' and not canvas and not SHADOW: use += [n for r in (['tr_lit', 'tr_mat', 'tr_air'] if 'unshaded' not in modes else []) for n in reach(r) if n not in use]
        if root == 'fragment' and not canvas: used.add('b_tr')
        body = [(n, h, b) for n in fns for _, _, h, b in fns[n] if n in use]
        for _, h, b in body: used |= words(h + b)
        while True:   # constants bring constants
            n0 = len(used)
            for d, w in consts:
                if w & used - {'const', 'float', 'vec2', 'vec3', 'vec4', 'int', 'struct'} and any(x in used for x in re.findall(r'(\w+)\s*(?:\[[^\]]*\]\s*)?(?==)|struct\s+(\w+)', d) and [y for t in re.findall(r'(\w+)\s*(?:\[[^\]]*\]\s*)?(?==)|struct\s+(\w+)', d) for y in t if y]): used |= w
            if len(used) == n0: break
        cs = [d for d, w in consts if any(y in used for t in re.findall(r'(\w+)\s*(?:\[[^\]]*\]\s*)?(?==)|struct\s+(\w+)', d) for y in t if y)]
        us = [u for u in unis if u['name'] in used]; ts = [t for t in texs if t['name'] in used]
        text = '\n'.join(cs) + '\n' + '\n'.join('%s;' % h for n, h, b in body if n not in ('vertex', 'fragment')) + '\n' + '\n'.join('%s {%s}' % (h, b) for n, h, b in body)
        for u in us:
            if u['count']: text = re.sub(r'\b%s\s*\[((?:[^\[\]]|\[[^\]]*\])*)\]' % u['name'], lambda m, u=u: 'u_%s[%s]%s' % (u['name'], m[1], {1: '.x', 2: '.xy', 3: '.xyz'}.get(NC[u['type']], '')), text)
            elif u['type'] == 'bool': text = re.sub(r'\b%s\b' % u['name'], '(u_%s > 0.5)' % u['name'], text)
            elif u['type'] == 'int': text = re.sub(r'\b%s\b' % u['name'], 'int(u_%s)' % u['name'], text)
        # functions with a sampler parameter take the pair
        for n in list(fns):
            for _, _, h, b in fns[n]:
                for pm in re.finditer(r'sampler2D\s+(\w+)', h):
                    p = pm[1]; hh = h.replace(pm[0], 'texture2D %s_t, sampler %s_s' % (p, p)); nb = re.sub(r'\b(texture\w*|textureSize)\s*\(\s*%s\b' % p, r'\1(sampler2D(%s_t, %s_s)' % (p, p), b)
                    text = text.replace(h, hh).replace(b, nb)
                    for t in ts: text = re.sub(r'\b%s\s*\(\s*%s\s*,' % (n, t['name']), '%s(b_t_%s, %s,' % (n, t['name'], samp(t)), text)
        for t in ts:
            full = '%ssampler2D%s%s(b_t_%s, %s)' % ('u' if t['kind'] == 'uint' else '', 'Array' if t['array'] else '', 'Shadow' if t['kind'] == 'cmp' else '', t['name'], samp(t))
            text = re.sub(r'\b%s\b(?!\s*\()' % t['name'], full, text)
            if t['srgb']: text = wrap_srgb(text, full)
        return dict(text=text, us=us, ts=ts, used=used, has=root in fns)
    V, F = stage('vertex'), stage('fragment')
    fr_used = {v for v in all_v if v in F['used']}
    lit = not canvas and 'unshaded' not in modes; fog = not canvas and 'fog_disabled' not in modes
    # ---- blocks
    slots = dict(tex=0, smp=0); refl = dict(ubs=[], texs=[], smps=[], attrs=[])
    def ublock(us, stg, slot):
        if not us: return ''
        off, mem, tx = 0, [], ''
        for u in us:
            n = NC[u['type']]; al = 16 if u['count'] or n >= 3 else n * 4; off = (off + al - 1) // al * al
            mem.append(dict(name=u['name'], n=n, off=off, count=u['count'], dv=u['dv'])); nm = u['name'] if u['type'] not in ('bool', 'int') and not u['count'] else 'u_' + u['name']
            tx += '%s %s%s; ' % ('vec4' if u['count'] else {'bool': 'float', 'int': 'float'}.get(u['type'], u['type']), nm, '[%d]' % u['count'] if u['count'] else ''); off += 16 * u['count'] if u['count'] else n * 4
        refl['ubs'].append(dict(stage=stg, slot=slot, size=(off + 15) // 16 * 16, members=mem)); return 'layout(binding=%d) uniform %s_mat { %s};\n' % (slot, stg, tx)
    def tex_decl(st, stg):
        o, done = '', set()
        for t in st['ts']:
            s = samp(t); sn = s + '_' + stg; tn = 'b_t_%s_%s' % (t['name'], stg)
            st['text'] = re.sub(r'\bb_t_%s\b' % t['name'], tn, st['text']); st['text'] = re.sub(r'\b%s\b' % s, sn, st['text'])
            if t['kind']: o += '@image_sample_type %s %s\n' % (tn, 'uint' if t['kind'] == 'uint' else 'depth')
            elif t['nearest']: o += '@image_sample_type %s unfilterable_float\n' % tn
            o += 'layout(binding=%d) uniform %stexture2D%s %s;\n' % (slots['tex'], 'u' if t['kind'] == 'uint' else '', 'Array' if t['array'] else '', tn); slots['tex'] += 1
            if s not in done:
                done.add(s)
                if t['kind'] == 'cmp': o += '@sampler_type %s comparison\n' % sn
                elif t['nearest']: o += '@sampler_type %s nonfiltering\n' % sn
                o += 'layout(binding=%d) uniform sampler %s;\n' % (slots['smp'], sn); slots['smp'] += 1
                refl['smps'].append(dict(stage=stg, cmp=t['kind'] == 'cmp', name=sn, slot=slots['smp'] - 1, nearest=t['nearest'], mip=t['mip'], aniso=t['aniso'], repeat=t['repeat']))
            refl['texs'].append(dict(stage=stg, eng=t['eng'], name=t['name'], view=tn, slot=slots['tex'] - 1, array=t['array'], nearest=t['nearest'], screen=t['screen'], black=t['black']))
        return o
    trace = 'layout(binding=5) uniform b_trace { vec4 b_tr[%d]; };\n' % TRACE_N if 'b_tr' in F['used'] else ''
    srgb = 'vec4 b_srgb(vec4 c) { return vec4(mix(c.rgb / 12.92, pow((max(c.rgb, 0.0) + 0.055) / 1.055, vec3(2.4)), step(0.04045, c.rgb)), c.a); }\n'
    def vary(io, names): return ''.join('layout(location=%d) %s%s %s;\n' % (k, 'flat ' if all_v[n][0] else '', io + ' ' + all_v[n][1], all_v[n][2]) for k, n in enumerate(sorted(names)))
    nv = len(fr_used)
    alias = '#define tr_unexpose b_tr[19].y\n#define TIME b_cam.w\n#define CAMERA_POSITION_WORLD b_cam.xyz\n#define VIEWPORT_SIZE b_vp.xy\n#define PI 3.14159265358979\n#define TAU 6.28318530717959\n#define E 2.71828182845905\n'
    if canvas:
        vs = 'layout(location=0) in vec2 a_pos;\nlayout(location=0) out vec2 v_uv;\nvoid main() { v_uv = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }\n'; refl['attrs'] = ['FSQ']
        fs = 'layout(binding=1) ' + FRAME % 'b_frame_fs' + trace + ublock(F['us'], 'fs', 3) + tex_decl(F, 'fs') + alias + srgb
        fs += 'layout(location=0) in vec2 v_uv;\nlayout(location=0) out vec4 b_out;\nvec2 SCREEN_UV; vec2 UV; vec4 COLOR; vec4 FRAGCOORD;\n#define SCREEN_PIXEL_SIZE b_vp.zw\n' + F['text']
        fs += '\nvoid main() { UV = SCREEN_UV = b_clip.z > 0.5 ? v_uv : vec2(v_uv.x, 1.0 - v_uv.y); FRAGCOORD = vec4(gl_FragCoord.x, b_clip.z > 0.5 ? b_vp.y - gl_FragCoord.y : gl_FragCoord.y, 0.0, 1.0); COLOR = vec4(1.0); fragment(); b_out = COLOR; }\n'
    else:
        fu, vu = F['used'], V['used']
        need = {'COL': 'COLOR' in fu | vu, 'UV': 'UV' in fu | vu, 'UV2': 'UV2' in fu | vu, 'NRM': lit or 'NORMAL' in fu | vu, 'CUS0': 'CUSTOM0' in vu, 'CUS1': 'CUSTOM1' in vu, 'CUS2': 'CUSTOM2' in vu, 'ICUS': 'INSTANCE_CUSTOM' in vu, 'BONES': SKIN, 'WEIGHTS': SKIN, 'ICOL': 'COLOR' in fu | vu, 'POS': True, 'M0': True, 'M1': True, 'M2': True}
        ins = ''
        for sem, ty, nm in ATTRS:
            if need[sem]: ins += 'layout(location=%d) in %s %s;\n' % (len(refl['attrs']), ty, nm); refl['attrs'].append(sem)
        bi = []   # built-in varyings
        for k, ty in (('COLOR', 'vec4'), ('UV', 'vec2'), ('UV2', 'vec2')):
            if k in fu: bi.append((k, ty))
        if lit or 'NORMAL' in fu: bi.append(('NORMAL', 'vec3'))
        if lit or fog or 'VERTEX' in fu or 'VIEW' in fu: bi.append(('VERTEX', 'vec3'))
        bv = lambda io: ''.join('layout(location=%d) %s %s b_v_%s;\n' % (nv + i, io, ty, k) for i, (k, ty) in enumerate(bi))
        vs = 'layout(binding=0) ' + FRAME % 'b_frame_vs' + ublock(V['us'], 'vs', 2) + tex_decl(V, 'vs')
        vs += '' if not SKIN else 'layout(binding=4) uniform b_skin { vec4 b_bone[%d]; };\n' % (3 * MAX_BONES)
        vs += ins + vary('out', fr_used) + bv('out') + ''.join('%s %s;\n' % (all_v[n][1], all_v[n][2]) for n in all_v if n not in fr_used and n in vu) + alias + srgb
        vs += 'mat4 MODEL_MATRIX; vec3 VERTEX; vec3 NORMAL; vec4 COLOR; vec2 UV; vec2 UV2; vec4 CUSTOM0; vec4 CUSTOM1; vec4 CUSTOM2; vec4 INSTANCE_CUSTOM; vec4 POSITION;\n#define MODELVIEW_MATRIX (VIEW_MATRIX * MODEL_MATRIX)\n' + V['text']
        g = lambda k, a, z: a if need[k] else z
        vs += '\nvoid main() {\n  MODEL_MATRIX = transpose(mat4(i_m0, i_m1, i_m2, vec4(0.0, 0.0, 0.0, 1.0)));\n  VERTEX = a_pos; NORMAL = %s; COLOR = %s; UV = %s; UV2 = %s; CUSTOM0 = %s; CUSTOM1 = %s; CUSTOM2 = %s; INSTANCE_CUSTOM = %s;\n' % (g('NRM', 'a_nrm.xyz', 'vec3(0.0)'), g('COL', 'a_col * i_col', 'vec4(1.0)'), g('UV', 'a_uv', 'vec2(0.0)'), g('UV2', 'a_uv2', 'vec2(0.0)'), g('CUS0', 'a_cus0', 'vec4(0.0)'), g('CUS1', 'a_cus1', 'vec4(0.0)'), g('CUS2', 'a_cus2', 'vec4(0.0)'), g('ICUS', 'i_cus', 'vec4(0.0)'))
        if SKIN: vs += '  { vec4 r0 = vec4(0.0), r1 = vec4(0.0), r2 = vec4(0.0); for (int i = 0; i < 4; i++) { int k = int(a_bones[i] * 32767.0 + 0.5) * 3; r0 += b_bone[k] * a_weights[i]; r1 += b_bone[k + 1] * a_weights[i]; r2 += b_bone[k + 2] * a_weights[i]; } vec4 p = vec4(VERTEX, 1.0); VERTEX = vec3(dot(r0, p), dot(r1, p), dot(r2, p)); vec4 q = vec4(NORMAL, 0.0); NORMAL = normalize(vec3(dot(r0, q), dot(r1, q), dot(r2, q))); }\n'
        if V['has']: vs += '  vertex();\n'
        vs += '  gl_Position = %s;\n' % ('POSITION' if 'POSITION' in vu else 'PROJECTION_MATRIX * (VIEW_MATRIX * (MODEL_MATRIX * vec4(VERTEX, 1.0)))')
        for k, _ in bi: vs += '  b_v_%s = %s;\n' % (k, {'NORMAL': '(VIEW_MATRIX * vec4(mat3(MODEL_MATRIX) * NORMAL, 0.0)).xyz', 'VERTEX': '(VIEW_MATRIX * (MODEL_MATRIX * vec4(VERTEX, 1.0))).xyz'}.get(k, k))
        vs += '  gl_Position.z = gl_Position.z * b_clip.x - gl_Position.w * b_clip.y;\n}\n'
        cut = 'ALPHA_SCISSOR_THRESHOLD' in fu
        fs = 'layout(binding=1) ' + FRAME % 'b_frame_fs' + trace + ublock(F['us'], 'fs', 3) + tex_decl(F, 'fs') + vary('in', fr_used) + bv('in') + alias + srgb
        fs += '#define FRONT_FACING gl_FrontFacing\n#define dFdy(x) (dFdy(x) * b_clip.w)\n#define dFdyCoarse(x) (dFdyCoarse(x) * b_clip.w)\n' + ('' if SHADOW else 'layout(location=0) out vec4 b_out;\n') + 'vec3 ALBEDO = vec3(1.0); float ALPHA = 1.0; vec3 EMISSION = vec3(0.0); float ROUGHNESS = 1.0; float METALLIC = 0.0; float SPECULAR = 0.5; float ALPHA_SCISSOR_THRESHOLD = 0.5; vec3 NORMAL; vec3 VERTEX; vec3 VIEW; vec4 COLOR; vec2 UV; vec2 UV2; vec4 FRAGCOORD; vec2 SCREEN_UV;\n' + F['text']
        fs += '\nvoid main() {\n  FRAGCOORD = vec4(gl_FragCoord.x, b_clip.z > 0.5 ? b_vp.y - gl_FragCoord.y : gl_FragCoord.y, gl_FragCoord.zw); SCREEN_UV = FRAGCOORD.xy * b_vp.zw;\n'
        for k, _ in bi: fs += '  %s = %s;\n' % (k, 'normalize(b_v_NORMAL)' + (' * (gl_FrontFacing ? 1.0 : -1.0)' if 'cull_disabled' in modes else '') if k == 'NORMAL' else 'b_v_' + k)
        if any(k == 'VERTEX' for k, _ in bi): fs += '  VIEW = -normalize(VERTEX);\n'
        fs += '  fragment();\n'
        if cut: fs += '  if (ALPHA < ALPHA_SCISSOR_THRESHOLD) discard;\n  ALPHA = 1.0;\n'
        plain = any('b_plain' in d for d, _ in consts); fs += '  vec3 c = ALBEDO;\n'
        if SHADOW: lit = fog = False
        if lit: fs += LIGHT
        elif plain and not SHADOW: fs += '  c *= tr_unexpose;\n'
        if fog and not lit: fs += '  if (b_fog.w > 0.0) c = mix(b_fog.rgb * tr_unexpose, c, exp(-length(VERTEX) * b_fog.w));\n'
        fs += '}\n' if SHADOW else '  b_out = vec4(c, ALPHA);\n}\n'
    blend = next((m[6:] for m in modes if m.startswith('blend_')), 'mix'); trans = not canvas and (blend != 'mix' or ('ALPHA' in F['used'] and 'ALPHA_SCISSOR_THRESHOLD' not in F['used']))
    dd = next((m[11:] for m in modes if m.startswith('depth_draw_')), 'opaque')
    st = dict(read='read' in stencil, write='write' in stencil, ref=next((int(x) for x in stencil if x.isdigit()), 0), cmp=next((x[8:] for x in stencil if x.startswith('compare_')), 'always'))
    refl['mode'] = dict(cuts=cuts, up=up, canvas=canvas, shadow=SHADOW, cull='back' if WHOLE and up and not SHADOW else next((m[5:] for m in modes if m.startswith('cull_')), 'back'), blend=blend, trans=trans, zwrite=dd == 'always' or (dd == 'opaque' and not trans), ztest='depth_test_disabled' not in modes, stencil=st if stencil else None, skin=SKIN)
    return '@vs vs\n%s@end\n@fs fs\n%s@end\n@program p vs fs\n' % (vs, fs), refl
def samp(t): return 'b_s_cmp' if t['kind'] == 'cmp' else 'b_s_' + ('n' if t['nearest'] else 'l') + ('m' if t['mip'] else '') + ('a' if t['aniso'] else '') + ('_r' if t['repeat'] else '_c')
SKIN = False; SHADOW = False; WHOLE = False; MAX_BONES = 64
# Godot's scene light on a rough dielectric or metal: a Burley-like diffuse, GGX + Schlick, the environment's flat ambient
LIGHT = '''  { vec3 wp_ = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz, n_ = mat3(INV_VIEW_MATRIX) * normalize(NORMAL), g_ = mat3(INV_VIEW_MATRIX) * normalize(cross(dFdx(VERTEX), dFdy(VERTEX))), v_ = mat3(INV_VIEW_MATRIX) * VIEW;
    wp_.z = -wp_.z; n_.z = -n_.z; g_.z = -g_.z; v_.z = -v_.z; g_ = normalize(mix(n_, dot(g_, n_) < 0.0 ? -g_ : g_, 0.5));
    TrMat m_ = tr_mat(ALBEDO, clamp(ROUGHNESS, 0.05, 1.0)); m_.metal = METALLIC; m_.f0 = 0.08 * SPECULAR; m_.mirror = smoothstep(0.55, 0.3, ROUGHNESS); m_.shine = EMISSION * tr_unexpose;
    c = tr_air(tr_lit(m_, wp_, g_, n_, v_), wp_); }
'''

def yaml_glsl(txt, slang):
    """the pieces the renderer needs from shdc's reflection: GLSL uniform names, MSL slots"""
    cur = txt.split('slang: ' + slang)[1].split('\n    slang:')[0]; r = dict(ubs={}, views={}, smps={}, pairs=[])
    sec = None; e = {}
    def flush():
        if sec == 'uniform_blocks' and 'slot' in e: r['ubs'][int(e['slot'])] = dict(e)
        if sec == 'views' and 'slot' in e: r['views'][e['name']] = dict(e)
        if sec == 'samplers' and 'slot' in e: r['smps'][int(e['slot'])] = dict(e)
        if sec == 'texture_sampler_pairs' and 'slot' in e: r['pairs'].append(dict(e))
        e.clear()
    for ln in cur.split('\n'):
        ind = len(ln) - len(ln.lstrip()); s = ln.strip()
        if ind == 8 and s.endswith(':') and s[:-1] in ('attrs', 'uniform_blocks', 'views', 'samplers', 'texture_sampler_pairs'): flush(); sec = s[:-1]; continue
        if ind == 10 and s == '-': flush(); continue
        if ':' in s:
            k, v = s.split(':', 1); v = v.strip()
            if ind == 16 and k in ('glsl_name', 'array_count', 'type'): e['u_' + k] = v
            elif v: e[k] = v
    flush(); return r

def bound(refl, y):
    """the reflection without what the compiler found unused"""
    ub, vi, sm = ({str(k) for k in y[x]} for x in ('ubs', 'views', 'smps'))
    return dict(refl, ubs=[u for u in refl['ubs'] if str(u['slot']) in ub], texs=[t for t in refl['texs'] if t['view'] in vi], smps=[t for t in refl['smps'] if str(t['slot']) in sm])
def bake(key, code, slangs, verbose):
    global SKIN, SHADOW, WHOLE
    WHOLE = '#define ENGINE_WHOLE' in code
    SHADOW = '#define ENGINE_SHADOW' in code
    SKIN = '#define ENGINE_SKIN' in code
    src = whole_text(code); told = '%s/src-%s.json' % (CACHE, hashlib.sha1((SELF + ' %d%d%d ' % (WHOLE, SHADOW, SKIN) + src).encode()).hexdigest()[:20])   # nothing in it changed: nothing is translated
    if os.path.exists(told) and all(os.path.exists('%s/%s-%s.json' % (CACHE, json.load(open(told))['h'], sl)) for sl in slangs): q = json.load(open(told)); glsl, refl, h = '', q['refl'], q['h']
    else: glsl, refl = translate(src); h = hashlib.sha1((VERSION + glsl).encode()).hexdigest()[:20]
    out = {}
    for sl in slangs:
        cf_ = '%s/%s-%s.json' % (CACHE, h, sl)
        if os.path.exists(cf_): out[sl] = json.load(open(cf_)); out[sl].update(bound(refl, out[sl]['y']), key=key); continue
        with tempfile.TemporaryDirectory() as td:
            open(td + '/s.glsl', 'w').write(glsl)
            r = subprocess.run([SHDC, '-i', td + '/s.glsl', '-o', td + '/o', '-l', sl, '-f', 'bare_yaml'], capture_output=True, text=True)
            if r.returncode or not os.path.exists(td + '/o_reflection.yaml'):
                open('%s/fail-%s.glsl' % (OUT, key), 'w').write(glsl); raise Bad((r.stdout + r.stderr).replace(td, '')[:1500])
            y = yaml_glsl(open(td + '/o_reflection.yaml').read(), sl)
            refl = bound(refl, y)
            for u in refl['ubs']:
                if str(u['size']) != y['ubs'][u['slot']]['size']: raise Bad('block size %s, shdc has %s' % (u, y['ubs'][u['slot']]['size']))
            ext = '.metal' if 'metal' in sl else '.wgsl' if sl == 'wgsl' else '.glsl'
            d = dict(vs=open('%s/o_p_%s_vertex%s' % (td, sl, ext)).read(), fs=open('%s/o_p_%s_fragment%s' % (td, sl, ext)).read(), y=y)
        t_ = '%s.%d' % (cf_, os.getpid()); json.dump(d, open(t_, 'w')); os.replace(t_, cf_); d = dict(d); d.update(refl, key=key); out[sl] = d
    if glsl: t_ = '%s.%d' % (told, os.getpid()); json.dump(dict(h=h, refl=refl), open(t_, 'w')); os.replace(t_, told)
    return out
def job(a):
    try: return a[0], bake(*a), None
    except Exception as e: return a[0], None, '%s: %s' % (type(e).__name__, e)
def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--slang', default='metal_macos,glsl300es' if sys.platform == 'darwin' else 'glsl430'); ap.add_argument('--key'); ap.add_argument('--add', help='only these keys (a,b), put into the bundles that are there'); ap.add_argument('-v', action='store_true'); a = ap.parse_args()
    os.makedirs(CACHE, exist_ok=True); slangs = a.slang.split(','); jobs = []; add = set(filter(None, (a.add or '').split(',')))
    if add and not all(os.path.exists('%s/%s.json' % (OUT, s)) for s in slangs): add = set()   # (no bundle yet: all of them)
    for f in sorted(os.listdir(VAR)):
        if not f.endswith('.gdshader') or (a.key and not f.startswith(a.key)) or (add and f[:-9] not in add): continue
        code = open(VAR + '/' + f).read(); k = fnv(code)
        if f[:-9] != k: print('note: %s is keyed %s' % (f, k))
        jobs.append((k, code, slangs, a.v))
    bundles = {s: [] for s in slangs}; bad = 0
    with cf.ProcessPoolExecutor(max(1, min(len(jobs), int(os.environ.get('J', 4 if sys.platform == 'darwin' else os.cpu_count()))))) as ex:
        for k, o, err in ex.map(job, jobs):
            if err: bad += 1; print('FAIL %s %s\n     %s' % (k, ' '.join(open('%s/%s.gdshader' % (VAR, k)).read().split())[:150], err)); continue
            for s in slangs: bundles[s].append(o[s])
    if not a.key:
        for s in slangs:
            if add: new = {o['key'] for o in bundles[s]}; bundles[s] = [o for o in json.load(open('%s/%s.json' % (OUT, s)))['shaders'] if o['key'] not in new] + bundles[s]
            tmp = '%s/%s.json.tmp' % (OUT, s); json.dump(dict(frame=FRAME_SIZE, shaders=bundles[s]), open(tmp, 'w')); os.replace(tmp, '%s/%s.json' % (OUT, s))
    print('baked %d shaders, %d failed' % (len(jobs) - bad, bad)); sys.exit(bad > 0)
if __name__ == '__main__': main()
