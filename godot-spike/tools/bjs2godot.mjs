// Translate the game's compiled Babylon shaders (captured by tools/fx-capture.mjs) into Godot shaders, and write a manifest of what
// each material binding feeds them.
//   node godot-spike/tools/bjs2godot.mjs [--fx=~/godot-tools/fx/opera] [--out=godot-spike/project/bjs]
// Output: <out>/<hash>.gdshader per (effect, render state) and <fx>/godot.json { shaders: {hash: {attrs, uniforms, errors}},
// mats: {bindingKey: {shader, params: {name: {type, v}}, tex: {name: texId}}} }.
//
// How the Babylon world is rebuilt inside the Godot shader (the loader stores positions and normals with z negated, triangle winding flipped):
//   position/normal = the vertex with z negated back; Babylon world = S * MODEL_MATRIX * S (S = diag(1,1,-1,1));
//   with per-instance matrices (world0..3 declared), world0..3 = that matrix's columns and `world` = identity (the loader bakes the mesh world
//   into the instance transforms), else `world` = it;
//   view = Sz * VIEW_MATRIX * S, projection = PROJECTION_MATRIX * Sz, viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * S, vpRel = the same
//   without the view's translation (render/camera-relative.ts); the camera position (camPos, eye, uCam, vEyePosition.xyz when they held it
//   at capture) and the clock are global uniforms the loader sets every frame.
//   gl_Position goes to POSITION (pushed back for the ground's depth-cleared render groups, instance uniform groundLayer), the fragment
//   colour to ALBEDO (sRGB to linear: Babylon writes display values), unshaded.
import { readFileSync, writeFileSync, mkdirSync, readdirSync, unlinkSync } from "node:fs"
import { createHash } from 'node:crypto'
import { resolve } from 'node:path'
import { homedir } from 'node:os'

const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const FX = resolve(arg('fx', homedir() + '/godot-tools/fx/opera').replace(/^~/, homedir()))
const OUT = resolve(arg('out', new URL('../project/bjs', import.meta.url).pathname))
mkdirSync(OUT, { recursive: true })
// (the folder is this tool's own output: stale shaders from an earlier run go)
for (const f of readdirSync(OUT)) if (f.endsWith(".gdshader") || f.endsWith(".gdshader.uid")) unlinkSync(OUT + "/" + f)
const fx = JSON.parse(readFileSync(FX + '/fx.json', 'utf8'))
const CAM0 = fx.cam ?? null   // camera position at capture (Babylon); a binding merged from a tile stop carries its own (mat.cam)

// ---- tunables
const T = {
  layerPushRoad: 0.4,        // the road shaders' push per ground layer (as the hand ports)
  layerPushOther: 0.08,
  camNear: 1.0,              // a vec3 uniform within this of the camera at capture is the camera
  timeNames: ['time', 'uTime', 'grassTime', 'bakedVertexAnimationTime'],
}
const INSTANCE_ATTRS = new Set(['world0', 'world1', 'world2', 'world3', 'instanceColor', 'instColor', 'bakedVertexAnimationSettingsInstanced', 'crowdFrame', 'splatColor'])
const GODOT_KEYWORDS = ['instance', 'global', 'varying', 'render_mode', 'shader_type', 'group_uniforms', 'hint_range', 'source_color', 'filter', 'repeat', 'sampler']
const GODOT_BUILTINS = new Set(['VERTEX', 'NORMAL', 'TANGENT', 'BINORMAL', 'UV', 'UV2', 'COLOR', 'POSITION', 'POINT_SIZE', 'INSTANCE_ID', 'INSTANCE_CUSTOM', 'VERTEX_ID', 'ROUGHNESS', 'ALBEDO', 'ALPHA', 'EMISSION', 'METALLIC', 'SPECULAR', 'NORMAL_MAP', 'AO', 'TIME', 'PI', 'TAU', 'E', 'FRAGCOORD', 'FRONT_FACING', 'SCREEN_UV', 'DEPTH', 'LIGHT', 'VIEW', 'CUSTOM0', 'CUSTOM1', 'CUSTOM2', 'CUSTOM3', 'MODEL_MATRIX', 'VIEW_MATRIX', 'PROJECTION_MATRIX', 'INV_VIEW_MATRIX', 'MODELVIEW_MATRIX', 'EXPOSURE', 'OUTPUT_IS_SRGB', 'CLEARCOAT', 'ANISOTROPY', 'RIM', 'SSS_STRENGTH', 'BACKLIGHT', 'IRRADIANCE', 'RADIANCE', 'BONE_INDICES', 'BONE_WEIGHTS'])
const MATRIX_LOCALS = ['view', 'projection', 'viewProjection', 'worldViewProjection', 'worldView', 'vpRel', 'world', 'invView']

// ---- a small GLSL top-level scanner
function stripComments(s) { return s.replace(/\/\*[\s\S]*?\*\//g, ' ').replace(/\/\/[^\n]*/g, '') }
function items(src) {
  const s = stripComments(src), out = []
  let i = 0
  while (i < s.length) {
    while (i < s.length && /\s/.test(s[i])) i++
    if (i >= s.length) break
    if (s[i] === '#') { let j = s.indexOf('\n', i); if (j < 0) j = s.length; while (s[j - 1] === '\\') { j = s.indexOf('\n', j + 1); if (j < 0) { j = s.length; break } } out.push({ kind: 'pp', text: s.slice(i, j).trim() }); i = j; continue }
    // a declaration up to ';' at depth 0, or a function: signature then a balanced { }
    let j = i, depth = 0, paren = 0
    for (; j < s.length; j++) {
      const c = s[j]
      if (c === '(') paren++; else if (c === ')') paren--
      else if (c === '{') { depth++ }
      else if (c === '}') { depth--; if (depth === 0) { // end of a function body or a struct
        let k = j + 1; while (k < s.length && /\s/.test(s[k])) k++
        if (s[k] === ';') { j = k; } // struct ...{};
        j++; break } }
      else if (c === ';' && depth === 0 && paren === 0) { j++; break }
    }
    const text = s.slice(i, j).trim()
    out.push({ kind: /\)\s*\{/.test(text) && !/^struct\b/.test(text) && !/=/.test(text.split('{')[0]) ? 'fn' : 'decl', text })
    i = j
  }
  return out
}
const fnName = (t) => (t.match(/(\w+)\s*\(/) ?? [])[1]
const fnSig = (t) => t.slice(0, t.indexOf("{")).replace(/\s+/g, " ").trim()
const declRe = /^(?:(flat|smooth|noperspective)\s+)?(in|out|uniform|attribute|varying)\s+(?:(?:highp|mediump|lowp)\s+)?(\w+)\s+(\w+)\s*(\[[^\]]*\])?\s*;$/


// matN(a, b, c, ...) with N*N scalars: Godot takes columns only
function splitArgs(s, open) { const args = []; let d = 0, st = open + 1, i = open + 1; for (; i < s.length; i++) { const c = s[i]; if (c === '(' || c === '[') d++; else if (c === ')' || c === ']') { if (d === 0) break; d-- } else if (c === ',' && d === 0) { args.push(s.slice(st, i)); st = i + 1 } } args.push(s.slice(st, i)); return { args, end: i } }
// vecN(v) with one argument: GLSL truncates a longer vector, Godot does not; the bjs_vN overloads do it
function vecOne(x) {
  let out = '', i = 0
  const re = /\bvec([234])\s*\(/g; let m
  while ((m = re.exec(x))) {
    if (/[\w.]$/.test(x.slice(0, m.index))) continue
    const open = m.index + m[0].length - 1, { args, end } = splitArgs(x, open)
    if (args.length === 1 && args[0].trim()) { out += x.slice(i, m.index) + 'bjs_v' + m[1] + '('; i = open + 1 }
  }
  return out + x.slice(i)
}
const VEC_ONE = ['vec2 bjs_v2(float a) { return vec2(a); }', 'vec2 bjs_v2(vec2 a) { return a; }', 'vec2 bjs_v2(vec3 a) { return a.xy; }', 'vec2 bjs_v2(vec4 a) { return a.xy; }',
  'vec2 bjs_v2(ivec2 a) { return vec2(a); }', 'vec2 bjs_v2(uvec2 a) { return vec2(a); }',
  'vec3 bjs_v3(float a) { return vec3(a); }', 'vec3 bjs_v3(vec3 a) { return a; }', 'vec3 bjs_v3(vec4 a) { return a.xyz; }', 'vec3 bjs_v3(ivec3 a) { return vec3(a); }',
  'vec4 bjs_v4(float a) { return vec4(a); }', 'vec4 bjs_v4(vec4 a) { return a; }', 'vec4 bjs_v4(ivec4 a) { return vec4(a); }']
function matScalars(x) {
  let out = '', i = 0
  const re = /\bmat([234])\s*\(/g; let m
  while ((m = re.exec(x))) {
    const n = +m[1], open = m.index + m[0].length - 1, { args, end } = splitArgs(x, open)
    if (args.length === n * n && args.every((a) => !/\b(vec|mat)\d/.test(a))) {
      const cols = []; for (let c = 0; c < n; c++) cols.push(`vec${n}(${args.slice(c * n, c * n + n).join(',')})`)
      out += x.slice(i, m.index) + `mat${n}(${cols.join(', ')})`; i = end + 1; re.lastIndex = end + 1
    }
  }
  return out + x.slice(i)
}
// GLSL lets a local or a parameter hide a global; Godot does not: rename them inside the function. And uint shifts by an int literal.
const TYPES = '(?:u?int|float|bool|[biu]?vec[234]|mat[234](?:x[234])?)'
function fixFunction(t, globalNames) {
  let x = t
  // a local hiding a global: renamed from its declaration to the end of its block
  const declRe = new RegExp('\\b' + TYPES + '\\s+(\\w+)\\s*(?=[=;,)\\[])', 'g')
  for (;;) {
    let hit = null
    for (const m of x.matchAll(declRe)) if (globalNames.has(m[1])) { hit = m; break }
    if (!hit) break
    const n = hit[1], at = hit.index
    let d = 0, end = x.length
    // a parameter's scope is the whole function body
    const inParams = x.lastIndexOf('{', at) < 0
    if (!inParams) for (let i = at; i < x.length; i++) { const c = x[i]; if (c === '{') d++; else if (c === '}') { if (d === 0) { end = i; break } d-- } }
    const seg = x.slice(at, end).replace(new RegExp('(^|[^.\\w])' + n + '\\b', 'g'), '$1' + n + '_l')
    x = x.slice(0, at) + seg + x.slice(end)
  }
  // shifts: Godot wants both sides uint when the left one is
  const uints = new Set([...x.matchAll(/\buint\s+(\w+)/g)].map((m) => m[1]))
  x = x.replace(/(\b\w+\b|\))\s*(>>|<<)\s*(\(?[\w.]+\)?)/g, (m, a, op, b) => {
    const left = uints.has(a) || /^\d+u$/.test(a)
    if (!left) return m
    if (/^\d+$/.test(b)) return `${a} ${op} ${b}u`
    if (/^\d+u$/.test(b) || uints.has(b)) return m
    return `${a} ${op} uint(${b})`
  })
  return x
}

// helpers that use a GLSL global variable take it as an inout parameter, and every call passes it on (to a fixed point: callers of callers)
function threadMutables(fnTexts, mutables) {
  if (!mutables.length) return fnTexts
  const names = mutables.map((g) => g.name)
  const needs = new Map()   // function name -> mutable names it needs
  const fname = (t) => (t.match(/(\w+)\s*\(/) ?? [])[1]
  for (const t of fnTexts) { const used = names.filter((n) => new RegExp('\\b' + n + '\\b').test(t.slice(t.indexOf('{')))); if (used.length) needs.set(fname(t), new Set(used)) }
  for (let changed = true; changed;) {
    changed = false
    for (const t of fnTexts) {
      const me = fname(t), body = t.slice(t.indexOf('{'))
      for (const [callee, set] of needs) if (callee !== me && new RegExp('\\b' + callee + '\\s*\\(').test(body)) {
        const mine = needs.get(me) ?? new Set(); const before = mine.size; for (const n of set) mine.add(n); if (mine.size !== before) { needs.set(me, mine); changed = true }
      }
    }
  }
  const order = (set) => names.filter((n) => set.has(n))
  const addArgs = (text) => {
    let out = text
    for (const [callee, set] of needs) {
      const extra = order(set).join(', ')
      out = out.replace(new RegExp('(^|[^\\w.])' + callee + '\\s*\\(', 'g'), (m, pre, off) => m)   // (calls rewritten below with a scan)
      let res = '', i = 0; const re = new RegExp('(^|[^\\w.])(' + callee + ')\\s*\\(', 'g'); let m
      while ((m = re.exec(out))) {
        const open = m.index + m[0].length - 1
        // the definition itself is handled with the parameters
        const before = out.slice(Math.max(0, m.index - 30), m.index + m[1].length)
        if (/\b(?:void|float|int|uint|bool|[biu]?vec[234]|mat[234])\s*$/.test(before)) continue
        const { args, end } = splitArgs(out, open)
        const has = args.length === 1 && !args[0].trim() ? '' : args.join(',')
        res += out.slice(i, open + 1) + (has ? has + ', ' : '') + extra; i = end; re.lastIndex = end
      }
      out = res + out.slice(i)
    }
    return out
  }
  return fnTexts.map((t) => {
    const me = fname(t), set = needs.get(me)
    let x = t
    if (set) {
      const open = x.indexOf('('), close = x.indexOf(')')
      const params = x.slice(open + 1, close).trim()
      const add = order(set).map((n) => `inout ${mutables.find((g) => g.name === n).type} ${n}`).join(', ')
      x = x.slice(0, open + 1) + (params && params !== 'void' ? params + ', ' : '') + add + x.slice(close)
    }
    const b = x.indexOf('{')
    return x.slice(0, b) + addArgs(x.slice(b))
  })
}

function sha(s) { return createHash('sha1').update(s).digest('hex').slice(0, 12) }
const srgbLin = 'vec3 bjs_lin(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }'

function bodyFix(t, stage, outName) {
  let x = t
  x = x.replace(/\b(highp|mediump|lowp)\s+/g, '')
  x = x.replace(/\btexture2D(Lod)?(EXT)?\b/g, (m, l) => l ? 'textureLod' : 'texture').replace(/\btextureCube\b/g, 'texture')
  x = x.replace(/\bgl_FragCoord\b/g, 'FRAGCOORD').replace(/\bgl_FrontFacing\b/g, 'FRONT_FACING').replace(/\bgl_VertexID\b/g, 'VERTEX_ID').replace(/\bgl_InstanceID\b/g, 'INSTANCE_ID')
  x = x.replace(/\bgl_Position\b/g, 'bjs_pos')
  if (outName) x = x.replace(new RegExp('\\b' + outName + '\\b', 'g'), 'bjs_out')
  x = x.replace(/\bgl_FragColor\b/g, 'bjs_out')
  x = x.replace(/\bglFragData\s*\[\s*0\s*\]/g, 'bjs_out').replace(/\bglFragData\b/g, 'bjs_mrt')
  for (const k of GODOT_KEYWORDS) x = x.replace(new RegExp('\\b' + k + '\\b', 'g'), k + '_')
  // Godot wants a digit after the point
  x = x.replace(/(\d)\.(?![\d\w])/g, '$1.0')
  x = matScalars(x)
  x = vecOne(x)
  return x
}

function translate(eff, mat, tex) {
  const errors = [], V = items(eff.v), F = items(eff.f)
  const attrs = [], varyings = new Map(), uniforms = new Map(), pp = [], globals = [], fns = new Map()
  let outName = null, vMain = null, fMain = null, mrt = false
  const mutables = []   // GLSL global variables: Godot has none; each stage gets a local, helpers an inout parameter
  const addGlobal = (t, stage) => {
    if (/^\s*precision\b/.test(t) || /^#\s*(version|extension)\b/.test(t)) return
    const k = t.replace(/\s+/g, ' ')
    if (!globals.some((g) => g.k === k)) globals.push({ k, t: bodyFix(t, stage) })
  }
  for (const [stage, list] of [['v', V], ['f', F]]) for (const it of list) {
    if (it.kind === 'pp') {
      if (/^#\s*(version|extension)\b/.test(it.text) || /^#\s*define\s+(SHADER_NAME|PI|TAU|E)\b/.test(it.text)) continue
      const k = it.text.replace(/\s+/g, ' ')
      const dn = (k.match(/^#\s*define\s+(\w+)/) ?? [])[1]
      // Babylon's feature flags (empty, its #if already resolved) and anything named like a Godot builtin go: Godot's preprocessor
      // would expand NORMAL, UV, COLOR… inside the translated code
      if (dn && (GODOT_BUILTINS.has(dn) || (/^#\s*define\s+\w+\s*$/.test(k) && !/^[a-z]/.test(dn)))) continue
      if (dn) { const prev = pp.find((p) => (p.match(/^#\s*define\s+(\w+)/) ?? [])[1] === dn); if (prev) { if (prev !== k) errors.push(`#define ${dn} differs between stages`); continue } }
      if (!pp.includes(k)) pp.push(k); continue
    }
    if (it.kind === 'fn') {
      const n = fnName(it.text)
      if (n === 'main') { if (stage === 'v') vMain = it.text; else fMain = it.text; continue }
      const sig = fnSig(it.text), prev = fns.get(sig)
      if (prev && prev.text.replace(/\s+/g, '') !== it.text.replace(/\s+/g, '')) { errors.push(`function ${n} differs between stages`); continue }
      fns.set(sig, { text: it.text, stage }); continue
    }
    const t = it.text.replace(/\s+/g, ' ')
    if (/^precision\b/.test(t)) continue
    if (/^layout\s*\([^)]*\)\s*out\s+(?:\w+\s+)?vec4\s+glFragData\s*\[/.test(t)) { mrt = true; continue }
    if (/^(?:highp\s+)?vec4\s+glFragColor\s*;$/.test(t)) { outName = 'glFragColor'; continue }
    const lo = t.match(/^layout\s*\([^)]*\)\s*out\s+(?:\w+\s+)?vec4\s+(\w+)\s*;$/)
    if (lo) { outName = lo[1]; continue }
    const d = t.match(declRe)
    if (d) {
      const [, interp, q, type, name, arr] = d
      if (stage === 'v' && (q === 'in' || q === 'attribute')) { attrs.push({ type, name }); continue }
      if ((stage === 'v' && q === 'out') || (stage === 'f' && q === 'in') || q === 'varying') { if (!varyings.has(name)) varyings.set(name, { type, interp, arr }); continue }
      if (q === 'uniform') { const u = uniforms.get(name); if (!u) uniforms.set(name, { type, arr: arr ?? '' }); continue }
      if (stage === 'f' && q === 'out') { outName = name; continue }
    }
    if (/^const\s+\w+\s+(PI|TAU|E)\s*=/.test(t)) continue
    if (/^struct\b/.test(t) || /^const\b/.test(t)) { addGlobal(it.text, stage); continue }
    const mg = t.match(/^(?:highp\s+|mediump\s+|lowp\s+)?(\w+)\s+(\w+)\s*(?:=\s*(.+))?;$/)
    if (mg) { if (!mutables.some((g) => g.name === mg[2])) mutables.push({ type: mg[1], name: mg[2], init: mg[3] ?? null }); continue }
    errors.push('global ' + t.slice(0, 80))
  }
  if (!vMain || !fMain) errors.push('no main')
  // instance-data uniforms vs attributes
  const hasW = attrs.some((a) => a.name === 'world0')
  const instAttrs = attrs.filter((a) => INSTANCE_ATTRS.has(a.name) && !/^world\d$/.test(a.name))
  const vtxAttrs = attrs.filter((a) => !INSTANCE_ATTRS.has(a.name) && !['position', 'normal', 'uv', 'uv2'].includes(a.name))
  const slot = {}
  const fallback = []
  if (instAttrs.length > 1) { errors.push('instance attributes ' + instAttrs.map((a) => a.name).join(',') + ' (extra ones constant)'); for (const a of instAttrs.slice(1)) fallback.push(a) }
  if (instAttrs[0]) slot[instAttrs[0].name] = 'INSTANCE_CUSTOM'
  vtxAttrs.forEach((a, i) => { if (i < 4) slot[a.name] = 'CUSTOM' + i; else { errors.push('too many attributes ' + a.name + ' (constant)'); fallback.push(a) } })
  // uniforms: camera, clock, matrices from builtins, the rest declared
  const camU = new Set(), timeU = new Map(), drop = new Set(MATRIX_LOCALS)
  const params = {}, texs = {}, decl = []
  for (const [n, u] of uniforms) {
    if (drop.has(n)) continue
    const val = mat.u[n] ?? mat.m[n]
    if (u.type.startsWith('sampler')) {
      const tid = mat.t[n]; const tr = tid && tex[tid]
      const nearest = tr && (tr.f32 || tr.file?.endsWith('.f32') || tr.mode === 1 || tr.mode === 8)
      const wrap = tr && tr.wrapU === 0 ? 'repeat_disable' : 'repeat_enable'
      decl.push(`uniform ${u.type} ${n}${u.arr} : ${nearest ? 'filter_nearest' : 'filter_linear_mipmap_anisotropic'}, ${wrap};`)
      if (tid) texs[n] = tid
      continue
    }
    if (T.timeNames.includes(n)) { timeU.set(n, val ? val[0] : 0); continue }
    const CAM = mat.cam ?? CAM0
    if (CAM && val && (u.type === 'vec3' || u.type === 'vec4') && Math.hypot(val[0] - CAM[0], val[1] - CAM[1], val[2] - CAM[2]) < T.camNear) { camU.add(n); continue }
    decl.push(`uniform ${u.type} ${n}${u.arr};`)
    if (val) params[n] = { type: u.type + (u.arr ? '[]' : ''), v: val }
  }
  const cu = (n, t) => t === 'vec4' ? `vec4(bjs_eye, ${(mat.u[n] ?? [0, 0, 0, 1])[3] ?? 1})` : 'bjs_eye'
  const macros = [...camU].map((n) => `#define ${n} ${cu(n, uniforms.get(n).type)}`).concat([...timeU].map(([n, v]) => `#define ${n} (bjs_time + ${v.toFixed(3)})`))
  // render state
  const road = /SHADER_NAME vertex:road/.test(eff.v)
  const modes = ['unshaded', mat.cull ? 'cull_back' : 'cull_disabled']
  // Babylon alpha modes (Engine.ALPHA_*): 1 add, 4 multiply, 6 one-one, 7/8 premultiplied; the rest mix
  const BLEND = { 1: 'blend_add', 4: 'blend_mul', 6: 'blend_add', 7: 'blend_premul_alpha', 8: 'blend_premul_alpha' }
  if (mat.blend) modes.push(BLEND[mat.alphaMode] ?? 'blend_mix', mat.depthWrite ? 'depth_draw_always' : 'depth_draw_never')
  if (!mat.depthWrite && !mat.blend) modes.push('depth_draw_never')
  const used = (n, src) => new RegExp('\\b' + n + '\\b').test(src)
  const vB = vMain ? bodyFix(vMain, 'v', null) : 'void main(){}', fB = fMain ? bodyFix(fMain, 'f', outName) : 'void main(){}'
  const allSrc = vB + fB + [...fns.values()].map((f) => f.text).join('\n')
  // builtins usable only inside the stage functions
  const declares = (m, t) => new RegExp('\\b(?:vec[234]|mat[234]|float|int|bool)\\s+' + m + '\\b').test(t)
  for (const [n, f] of fns) { const t = bodyFix(f.text, f.stage); const bad = MATRIX_LOCALS.filter((m) => used(m, t) && !declares(m, t)); if (/\b(FRAGCOORD|FRONT_FACING|VERTEX_ID|INSTANCE_ID)\b/.test(t) || bad.length) errors.push(`function ${n} uses a builtin or ${bad.join(',')}`) }
  const vPro = [
    'mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));',
    'mat4 bjs_M = bjs_S * MODEL_MATRIX * bjs_S;',
    `mat4 world = ${hasW ? 'mat4(1.0)' : 'bjs_M'};`,
    ...(hasW ? ['vec4 world0 = bjs_M[0]; vec4 world1 = bjs_M[1]; vec4 world2 = bjs_M[2]; vec4 world3 = bjs_M[3];'] : []),
    'mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S;',
    'mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;',
    'mat4 bjs_R = VIEW_MATRIX; bjs_R[3] = vec4(0.0, 0.0, 0.0, 1.0); mat4 vpRel = PROJECTION_MATRIX * bjs_R * bjs_S;',
    'mat4 worldViewProjection = viewProjection * world; mat4 worldView = view * world;',
    'vec3 position = vec3(VERTEX.x, VERTEX.y, -VERTEX.z);',
    ...(attrs.some((a) => a.name === 'normal') ? ['vec3 normal = vec3(NORMAL.x, NORMAL.y, -NORMAL.z);'] : []),
    ...(attrs.some((a) => a.name === 'uv') ? ['vec2 uv = UV;'] : []),
    ...(attrs.some((a) => a.name === 'uv2') ? ['vec2 uv2 = UV2;'] : []),
    ...Object.entries(slot).map(([n, sl]) => { const a = attrs.find((x) => x.name === n); const sw = { float: '.x', vec2: '.xy', vec3: '.xyz', vec4: '' }[a.type] ?? ''; return `${a.type} ${n} = ${a.type === 'vec4' || a.type === 'float' || a.type === 'vec2' || a.type === 'vec3' ? `${sl}${sw}` : `${a.type}(${sl})`};` }),
    ...fallback.map((a) => `${a.type} ${a.name} = ${a.type}(${/Color/.test(a.name) ? '1.0' : '0.0'});`),
    'vec4 bjs_pos = vec4(0.0);',
  ]
  const vEpi = 'POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);'
  const fPro = [
    'mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));',
    ...(['view', 'viewProjection', 'projection'].some((m) => used(m, fB)) ? ['mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S; mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;'] : []),
    'vec4 bjs_out = vec4(0.0);',
    ...(mrt ? ['vec4 bjs_mrt[8];'] : []),
  ]
  const fEpi = mat.blend ? 'ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);' : 'ALBEDO = bjs_lin(bjs_out.rgb);\n#ifdef BJS_GROUND\n  ALPHA = 1.0;\n#endif\n'
  const mutDecl = mutables.map((g) => `${g.type} ${g.name} = ${g.init ? bodyFix(g.init, 'v') : g.type + '(0.0)'};`)
  vPro.push(...mutDecl); fPro.splice(fPro.length - 1, 0, ...mutDecl)
  const gNames = new Set([...uniforms.keys(), ...varyings.keys(), 'bjs_eye', 'bjs_time', 'groundLayer', 'layerPush', 'PI', 'TAU', 'E'])
  const stageFn = (b, name, pro, epi) => {
    const proNames = new Set(pro.join(' ').match(/\b(?:mat4|vec[234]|float)\s+(\w+)/g)?.map((d) => d.split(/\s+/)[1]) ?? [])
    b = fixFunction(b, new Set([...gNames, ...proNames]))
    if (mutables.length) { const [t] = threadMutables(['void bjs_main_tmp() ' + b.slice(b.indexOf('{')), ...[...fns.values()].map((f) => f.text)], mutables); b = b.slice(0, b.indexOf('{')) + t.slice(t.indexOf('{')) }
    const open = b.indexOf('{'), close = b.lastIndexOf('}')
    let body = b.slice(open + 1, close)
    if (name === 'vertex' && /\breturn\s*;/.test(body)) {
      // Godot refuses 'return' in vertex(): run the body in a one-pass loop and leave it with break (a return inside a loop of its own would only end that loop)
      if (/\b(for|while)\s*\(/.test(body)) errors.push('vertex return beside a loop: check it')
      body = 'do {\n' + body.replace(/\breturn\s*;/g, 'break;') + '\n} while (false);'
    } else body = body.replace(/\breturn\s*;/g, `{ ${epi} return; }`)
    return `void ${name}() {\n  ${pro.join('\n  ')}\n${body}\n  ${epi}\n}`
  }
  const code = [
    `// translated from Babylon (${(eff.v.match(/SHADER_NAME (\S+)/) ?? [])[1] ?? '?'} / ${(eff.f.match(/SHADER_NAME (\S+)/) ?? [])[1] ?? '?'}) by godot-spike/tools/bjs2godot.mjs`,
    'shader_type spatial;',
    // BJS_GROUND (defined by the loader for Babylon rendering groups 0..2): Babylon clears depth between those groups, so each paints over
    // the one before whatever its height; here they go to the transparent pass, ordered by render_priority, depth-tested but not written
    '#ifdef BJS_GROUND', '#ifdef BJS_GROUND_DEPTH', `render_mode ${[...modes.filter((m) => !m.startsWith('depth_draw')), 'depth_draw_always'].join(', ')};`,
    '#else', `render_mode ${[...modes.filter((m) => !m.startsWith('depth_draw')), 'depth_draw_never'].join(', ')};`, '#endif', '#else', `render_mode ${modes.join(', ')};`, '#endif',
    ...pp.map((p) => bodyFix(p, 'pp')),
    'global uniform vec3 bjs_eye;', 'global uniform float bjs_time;',
    'uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)', `uniform float layerPush = ${road ? T.layerPushRoad : T.layerPushOther};`,
    ...globals.map((g) => g.t),
    ...macros, ...decl,
    ...[...varyings].map(([n, v]) => `varying ${v.interp === 'flat' || /^(u?int|ivec|uvec)/.test(v.type) ? 'flat ' : ''}${v.type} ${n}${v.arr ?? ''};`),
    srgbLin, ...VEC_ONE,
    'vec4 bjs_push(vec4 c, float layer, float push, mat4 P, mat4 IP) { if (layer >= 2.5) return c; float s = 1.0 + (2.0 - min(layer, 2.0)) * push; vec4 v = IP * c; return P * vec4(v.xyz / v.w * s, 1.0); }',
    ...threadMutables([...fns.values()].map((f) => fixFunction(bodyFix(f.text, f.stage), gNames)), mutables),
    stageFn(vB, 'vertex', vPro, vEpi),
    stageFn(fB, 'fragment', fPro, fEpi),
  ].join('\n')
  return { code, modes, attrs: attrs.map((a) => ({ ...a, slot: slot[a.name] ?? null })), hasW, params, texs, errors, cam: [...camU], time: [...timeU.keys()] }
}

const shaders = {}, mats = {}
let nErr = 0
for (const [key, mat] of Object.entries(fx.mats)) {
  const eff = fx.effects[mat.effect]
  if (!eff?.v || !eff?.f) continue
  const r = translate(eff, mat, fx.textures)
  const h = sha(r.code)
  if (!shaders[h]) {
    shaders[h] = { name: (eff.v.match(/SHADER_NAME (\S+)/) ?? [])[1], attrs: r.attrs, hasW: r.hasW, errors: r.errors, modes: r.modes, cam: r.cam, time: r.time, mats: 0 }
    writeFileSync(`${OUT}/${h}.gdshader`, r.code)
    if (r.errors.length) nErr++
  }
  shaders[h].mats++
  mats[key] = { shader: h, name: mat.name, cls: mat.cls, params: r.params, tex: r.texs }
}
// the textures' shape for the loader (fx.json is large: sources)
const texOut = {}
for (const [id, t] of Object.entries(fx.textures)) if (t.file) texOut[id] = { file: t.file, w: t.w, h: t.h, ch: t.channels ?? 4, wrapU: t.wrapU, mode: t.mode, layers: t.layers ?? 0 }
writeFileSync(FX + '/godot.json', JSON.stringify({ shaders, mats, textures: texOut }))
console.log(`${Object.keys(shaders).length} Godot shaders for ${Object.keys(mats).length} bindings → ${OUT}; ${nErr} with translator errors`)
for (const [h, s] of Object.entries(shaders)) if (s.errors.length) console.log(' ', h, s.name, s.errors.slice(0, 3).join(' | '))
