// Source-level GLSL (Babylon, WebGL1 style) -> Godot 4 .gdshader translator for the game's own shader modules.
// Input: the GLSL strings the TS modules evaluate to (tools/extract.ts dumps them), not the compiled Babylon shaders.
//   node runtime/shaders/tools/glsl2gd.mjs <glsl-dump-dir> <out-dir>        (see build.sh)
// The translation is mechanical and line for line: comments, names and order are kept; what changes is the dialect
// (see CONVENTIONS in the output's bjs-common.gdshaderinc) and a `// file.ts:line` marker on every block.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs'

/**
 * Port-only: screen derivatives of the world position are taken from the camera (vRel), not from the city's origin. Kilometres out a float holds half a millimetre and a pixel is a few, so
 * a window's own place (facade winR: the pixel carried back to the pane's centre) came out centimetres off and its random number flickered: speckled glass.
 */
function eyeRelative(t) {
  if (!/dFdx\(vWorld\)|fwidth\(vWorld\.xz\)/.test(t) || !/uniform vec3 eye;/.test(t)) return t
  return t.replace(/varying vec3 vWorld;/, 'varying vec3 vWorld;\nvarying vec3 vRel;   // port-only: from the eye (glsl2gd.mjs eyeRelative)').replace(/(\n\s*)(vWorld = [^;]+;)/, '$1$2$1vRel = vWorld - eye;')
    .replace(/dFd([xy])\(vWorld\)/g, 'dFd$1(vRel)').replace(/fwidth\(vWorld\.xz\)/g, 'fwidth(vRel.xz)')
}
import { CONFIG, INCLUDES } from './config.mjs'

const [DUMP, OUT, SRC = new URL('../../../src/render/', import.meta.url).pathname] = process.argv.slice(2)
mkdirSync(OUT, { recursive: true })
const tsCache = {}
const tsLines = (f) => (tsCache[f] ??= readFileSync(SRC + f, 'utf8').split('\n'))

// ---------------------------------------------------------------- scanner (keeps comments)
function scan(src) {
  const out = [], n = src.length
  let i = 0, lead = ''
  const skipComment = (j) => {
    if (src.startsWith('//', j)) { const e = src.indexOf('\n', j); return e < 0 ? n : e }
    if (src.startsWith('/*', j)) { const e = src.indexOf('*/', j + 2); return e < 0 ? n : e + 2 }
    return -1
  }
  while (i < n) {
    if (/\s/.test(src[i])) { i++; continue }
    const c = skipComment(i)
    if (c >= 0) { lead += src.slice(i, c) + '\n'; i = c; continue }
    if (src[i] === '#') {
      let j = src.indexOf('\n', i); if (j < 0) j = n
      while (src[j - 1] === '\\') { j = src.indexOf('\n', j + 1); if (j < 0) { j = n; break } }
      out.push({ kind: 'pp', text: src.slice(i, j).trim(), lead }); lead = ''; i = j; continue
    }
    let j = i, depth = 0, paren = 0
    for (; j < n; j++) {
      const k = skipComment(j)
      if (k >= 0) { j = k - 1; continue }
      const ch = src[j]
      if (ch === '(') paren++; else if (ch === ')') paren--
      else if (ch === '{') depth++
      else if (ch === '}') { depth--; if (depth === 0) { let q = j + 1; while (q < n && /\s/.test(src[q])) q++; if (src[q] === ';') j = q; j++; break } }
      else if (ch === ';' && depth === 0 && paren === 0) { j++; break }
    }
    { const tm = src.slice(j).match(/^[ \t]*\/\/[^\n]*/); if (tm) j += tm[0].length }
    const text = src.slice(i, j).trim()
    const head = text.split('{')[0]
    out.push({ kind: /\)\s*\{/.test(text) && !/^struct\b/.test(text) && !/=/.test(head.replace(/==|<=|>=|!=/g, '')) ? 'fn' : 'decl', text, lead }); lead = ''
    i = j
  }
  if (lead.trim()) out.push({ kind: 'comment', text: lead.trim(), lead: '' })
  return out
}
const fnName = (t) => (t.match(/(\w+)\s*\(/) ?? [])[1]

// ---------------------------------------------------------------- expression fixes (from godot-spike/tools/bjs2godot.mjs)
function splitArgs(s, open) { const args = []; let d = 0, st = open + 1, i = open + 1; for (; i < s.length; i++) { const c = s[i]; if (c === '(' || c === '[') d++; else if (c === ')' || c === ']') { if (d === 0) break; d-- } else if (c === ',' && d === 0) { args.push(s.slice(st, i)); st = i + 1 } } args.push(s.slice(st, i)); return { args, end: i } }
// vecN(v) with one argument: GLSL truncates a longer vector, Godot does not; the bjs_vN overloads do it
function vecOne(x) {
  let out = '', i = 0
  const re = /\bvec([234])\s*\(/g; let m
  while ((m = re.exec(x))) {
    if (/[\w.]$/.test(x.slice(0, m.index))) continue
    const open = m.index + m[0].length - 1, { args } = splitArgs(x, open)
    const a = args[0].trim()
    // a number or a swizzle of the right width is already fine in Godot (vec3(0.5) splats; vec3(p.xyx) is three wide)
    const fine = /^-?[\d.]+(e-?\d+)?$/.test(a) || new RegExp('\\.[xyzwrgba]{' + m[1] + '}$').test(a)
    if (args.length === 1 && a && !fine) { out += x.slice(i, m.index) + 'bjs_v' + m[1] + '('; i = open + 1 }
  }
  return out + x.slice(i)
}
// matN(a, b, ...) with N*N scalars: Godot takes columns only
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
const KEYWORDS = ['instance', 'global', 'render_mode', 'shader_type', 'group_uniforms', 'hint_range', 'source_color', 'filter', 'repeat', 'sampler']
const TYPES = '(?:u?int|float|bool|[biu]?vec[234]|mat[234](?:x[234])?)'
// GLSL lets a local or a parameter hide a global; Godot does not: rename them to <name>_l from the declaration to the end of the block
function renameShadowing(t, globalNames) {
  let x = t
  const declRe = new RegExp('\\b' + TYPES + '\\s+(\\w+)\\s*(?=[=;,)\\[])', 'g')
  for (let guard = 0; guard < 400; guard++) {
    let hit = null
    for (const m of x.matchAll(declRe)) if (globalNames.has(m[1])) { hit = m; break }
    if (!hit) break
    const nm = hit[1], at = hit.index
    let d = 0, end = x.length
    const inParams = x.lastIndexOf('{', at) < 0
    if (!inParams) for (let i = at; i < x.length; i++) { const c = x[i]; if (c === '{') d++; else if (c === '}') { if (d === 0) { end = i; break } d-- } }
    const seg = x.slice(at, end).replace(new RegExp('(^|[^.\\w])' + nm + '\\b', 'g'), '$1' + nm + '_l')
    x = x.slice(0, at) + seg + x.slice(end)
  }
  return x
}
// shifts: Godot wants both sides uint when the left one is
function uintShifts(x) {
  const uints = new Set([...x.matchAll(/\buint\s+(\w+)/g)].map((m) => m[1]))
  return x.replace(/(\b\w+\b|\))\s*(>>|<<)\s*(\(?[\w.]+\)?)/g, (m, a, op, b) => {
    const left = uints.has(a) || /^\d+u$/.test(a)
    if (!left) return m
    if (/^\d+$/.test(b)) return `${a} ${op} ${b}u`
    if (/^\d+u$/.test(b) || uints.has(b)) return m
    return `${a} ${op} uint(${b})`
  })
}
function bodyFix(t) {
  let x = uintShifts(t)
  x = x.replace(/\b(highp|mediump|lowp)\s+/g, '')
  x = x.replace(/\btexture2DLodEXT\b|\btexture2DLod\b/g, 'textureLod').replace(/\btexture2D\b|\btextureCube\b/g, 'texture')
  x = x.replace(/\bgl_FragCoord\b/g, 'FRAGCOORD').replace(/\bgl_FrontFacing\b/g, 'FRONT_FACING')
  x = x.replace(/\bgl_Position\b/g, 'bjs_pos').replace(/\bgl_FragColor\b/g, 'bjs_out')
  for (const k of [...KEYWORDS, 'E', 'PI', 'TAU']) x = x.replace(new RegExp('(?<![\\w.])' + k + '\\b(?!\\.)', 'g'), k + '_')   // (E, PI, TAU are Godot built-in constants)
  x = x.replace(/(\d)\.(?![\d\w])/g, '$1.0')      // Godot wants a digit after the point
  x = x.replace(/(^|[^\w.])\.(\d)/g, '$10.$2')    // ...and before it
  x = matScalars(x); x = vecOne(x)
  return x
}

// ---------------------------------------------------------------- source-line lookup for the // file.ts:line markers
function findLine(file, text, from) {
  const L = tsLines(file)
  const first = text.split('\n').map((s) => s.trim()).find((s) => s && !s.startsWith('//') && !s.startsWith('/*') && !s.startsWith('*'))
  if (!first) return null
  const key = first.replace(/\s+/g, ' ').slice(0, 36)
  const norm = (l) => l.replace(/\s+/g, ' ').trim()
  for (let i = Math.max(0, from); i < L.length; i++) if (norm(L[i]).startsWith(key)) return i + 1
  for (let i = 0; i < Math.max(0, from) && i < L.length; i++) if (norm(L[i]).startsWith(key)) return i + 1   // (chunks defined above the shader that uses them)
  return null
}

// ---------------------------------------------------------------- one stage list -> classified pieces
const declRe = /^(?:(?:highp|mediump|lowp)\s+)?(attribute|varying|uniform|in|out)\s+(?:(?:highp|mediump|lowp)\s+)?(\w+)\s+([\w\s,\[\]]+?)\s*;$/

function build(cfg) {
  const read = (n) => readFileSync(`${DUMP}/${n}.glsl`, 'utf8')
  const warn = []
  const stages = {}, srcs = {}
  for (const st of ['vs', 'fs']) {
    let src = cfg[st] ? read(cfg[st]) : ''
    for (const [from, to] of cfg.subst ?? []) src = src.split(from).join(to.startsWith('@') ? read(INCLUDES[to.slice(1)].dump) : to)
    for (const inc of cfg.includes ?? []) {
      const text = read(INCLUDES[inc].dump)
      if (!src.includes(text)) { if (st === 'fs' && !cfg.subst) warn.push(`include ${inc} not found in ${cfg.fs}`); continue }
      src = src.replace(text, `\n#pragma bjs_inc_begin ${inc}\n${text}\n#pragma bjs_inc_end\n`)
    }
    srcs[st] = src
    stages[st] = scan(src)
  }
  // a helper or constant the two stages define DIFFERENTLY under one name (beach-surf's breakAt, waveHeight): GLSL has two programs, Godot one
  // file, so the fragment stage's copy is renamed <name>_fs (identical copies stay one)
  const topDefs = (items) => {
    const m = new Map(), norm = (t) => t.replace(/\/\/[^\n]*/g, '').replace(/\/\*[\s\S]*?\*\//g, '').replace(/\s+/g, '')
    for (const it of items) {
      if (it.kind === 'fn') { const n = fnName(it.text); if (n && n !== 'main') m.set(n, norm(it.text)) }
      else if (it.kind === 'decl') { const mm = it.text.replace(/\s+/g, ' ').match(/^(?:const\s+)?(?:float|int|bool|[biu]?vec[234])\s+(\w+)\s*(?:=|;)/); if (mm && !/^(uniform|varying|attribute)\b/.test(it.text)) m.set(mm[1], norm(it.text)) }
    }
    return m
  }
  if (cfg.vs && cfg.fs) {
    const a = topDefs(stages.vs), b = topDefs(stages.fs)
    const clash = [...b].filter(([n, t]) => a.has(n) && a.get(n) !== t).map(([n]) => n)
    if (clash.length) {
      let src = srcs.fs
      for (const n of clash) src = src.replace(new RegExp('(?<![\\w.])' + n + '\\b', 'g'), n + '_fs')
      stages.fs = scan(src); warn.push('stage-specific copies renamed _fs: ' + clash.join(', '))
    }
  }
  return { stages, warn }
}

function translate(cfg, ctx) {
  const { stages, warn } = build(cfg)
  const attrs = new Map(), varyings = new Set(), uniforms = new Map()
  const mainBody = {}
  const parts = []        // {kind, text, lead, stage, inc}
  const mutables = []
  let inc = null, skipping = false
  const seenInc = new Set(), seenFn = new Set()
  for (const st of ['vs', 'fs']) for (const it of stages[st]) {
    if (it.kind === 'pp') {
      const m = it.text.match(/^#\s*pragma\s+bjs_inc_(begin|end)\s*(\w+)?/)
      if (m && m[1] === 'begin' && seenInc.has(m[2])) { skipping = true; continue }
      if (m && m[1] === 'end' && skipping) { skipping = false; continue }
      if (m && m[1] === 'begin') seenInc.add(m[2])
    }
    if (skipping) continue
    if (it.kind === 'comment') { parts.push({ ...it, st, inc }); continue }
    if (it.kind === 'pp') {
      const m = it.text.match(/^#\s*pragma\s+bjs_inc_(begin|end)\s*(\w+)?/)
      if (m) { inc = m[1] === 'begin' ? m[2] : null; parts.push({ kind: 'incmark', text: it.text, st, inc: m[1] === 'begin' ? m[2] : null, begin: m[1] === 'begin', name: m[2] }); continue }
      if (/^#\s*(version|extension)\b/.test(it.text) || /^#\s*define\s+SHADER_NAME\b/.test(it.text)) continue
      parts.push({ ...it, st, inc }); continue
    }
    if (it.kind === 'fn') {
      if (fnName(it.text) === 'main') { mainBody[st] = it.text; continue }
      const key = it.text.replace(/\s+/g, '')
      if (seenFn.has(key)) continue   // the same helper in both stages (a shared prefix such as grass-near's COMMON)
      seenFn.add(key)
      parts.push({ ...it, st, inc }); continue
    }
    const cm = it.text.match(/[ \t]*\/\/[^\n]*$/), cmt = cm && it.kind === 'decl' && !it.text.includes('{') ? cm[0].trim() : ''
    const t = (cmt ? it.text.slice(0, cm.index) : it.text).replace(/\s+/g, ' ')
    if (/^precision\b/.test(t)) continue
    const d = t.match(declRe)
    if (d) {
      const [, q, type, names] = d
      const list = names.split(',').map((s) => s.trim())
      if (q === 'attribute' || (st === 'vs' && q === 'in')) { for (const n of list) attrs.set(n, type); continue }
      if (q === 'varying' || q === 'out' || q === 'in') {
        const keep = list.filter((n) => !varyings.has(n.replace(/\[.*/, '')))
        keep.forEach((n) => varyings.add(n.replace(/\[.*/, '')))
        if (keep.length) parts.push({ kind: 'decl', text: `varying ${type} ${keep.join(', ')};`, cmt, lead: it.lead, st, inc })
        continue
      }
      if (q === 'uniform') {
        const keep = list.filter((n) => !uniforms.has(n.replace(/\[.*/, '')))
        keep.forEach((n) => uniforms.set(n.replace(/\[.*/, ''), type))
        if (keep.length) parts.push({ kind: 'decl', text: `uniform ${type} ${keep.join(', ')};`, cmt, lead: it.lead, st, inc, uni: { type, names: keep } })
        continue
      }
    }
    if (/^const\b/.test(t) || /^struct\b/.test(t)) {
      const key = t.replace(/\/\/[^\n]*/g, '').replace(/\s+/g, '')
      if (seenFn.has(key)) continue   // the same constant in both stages
      seenFn.add(key); parts.push({ ...it, st, inc }); continue
    }
    const mg = t.match(/^(\w+)\s+(\w+)\s*(?:=\s*(.+))?;$/)
    if (mg) { if (mutables.some((q) => q.name === mg[2])) continue; mutables.push({ type: mg[1], name: mg[2], init: mg[3] ?? null }); warn.push(`global mutable ${mg[2]}`); continue }
    warn.push('unclassified: ' + t.slice(0, 70))
  }
  return { parts, attrs, uniforms, varyings, mainBody, mutables, warn }
}

// ---------------------------------------------------------------- emission
const BANNER = (file, what) => `// ${file} -- ${what}\n// Generated by runtime/shaders/tools/glsl2gd.mjs from the evaluated GLSL of src/render; do not edit by hand (see ../README.md).\n`

function emitParts(parts, cfg, ctx, tsFile, which) {
  // which: null = everything not in an include, else the include name; returns text
  const lines = []
  let cursor = 0, lastNote = null, fnSeen = false
  const note = (file, ln) => `// ${file}${ln ? ':' + ln : ''}`
  let prevKind = null
  for (const p of parts) {
    if (p.kind === 'incmark') continue
    const here = p.inc ?? null
    if (here !== which) continue
    if (p.kind === 'comment') { lines.push(p.text); continue }
    if (!p.text) continue
    const file = p.inc ? INCLUDES[p.inc].ts : tsFile
    let t = p.text
    if (p.kind === 'fn' || p.kind === 'decl' && /^(const|struct)\b/.test(t)) t = bodyFix(renameShadowing(t, ctx.globals))
    else if (p.kind === 'decl') t = bodyFix(t)
    else t = bodyFix(t)
    if (p.uni) t = uniformHints(t, p.uni, cfg)
    else if (/^uniform sampler/.test(t)) t = uniformHints(t, null, cfg)
    // the // file:line marker: every function, and every run of declarations/defines
    const asBlock = p.kind === 'fn'
    if (asBlock || prevKind === 'fn' || prevKind === null || p.kind === 'pp' && /^#\s*if/.test(p.text) && prevKind !== 'pp') {
      const ln = findLine(file, p.srcText ?? p.text, p.inc ? 0 : cursor - 2)
      if (ln) { if (!p.inc) cursor = ln }
      lines.push(note(file, ln ?? (p.inc ? null : `~${cursor}`)))
    }
    if (p.lead && p.lead.trim()) lines.push(p.lead.trimEnd())
    lines.push(p.cmt ? t + ' ' + p.cmt : t)
    prevKind = p.kind === 'fn' ? 'fn' : p.kind === 'pp' ? 'pp' : 'decl'
  }
  return lines.join('\n')
}

function uniformHints(t, u, cfg) {
  if (!/^uniform sampler/.test(t)) return t
  return t.replace(/^uniform (\w+) ([\w, ]+);$/, (m, type, names) => names.split(',').map((n) => {
    n = n.trim()
    const h = cfg.samplers?.[n] ?? ctx0.defaultSampler
    return `uniform ${type} ${n} : ${h};`
  }).join('\n'))
}
const ctx0 = { defaultSampler: 'filter_linear_mipmap_anisotropic, repeat_enable' }

function vertexMain(res, cfg) {
  if (!res.mainBody.vs) return 'void vertex() {}'
  const { attrs } = res
  const has = (n) => attrs.has(n)
  const pro = []
  const body0 = res.mainBody.vs
  const used = (n) => new RegExp('\\b' + n + '\\b').test(body0.slice(body0.indexOf('{')))
  pro.push('vec4 bjs_pos = vec4(0.0);')
  if (has('position')) pro.push('vec3 position = VERTEX;')
  if (has('normal')) pro.push('vec3 normal = NORMAL;')
  if (has('uv')) pro.push('vec2 uv = UV;')
  if (has('uv2')) pro.push('vec2 uv2 = UV2;')
  if (has('color')) pro.push(`vec4 color = ${cfg.colorAttr ?? 'BJS_COLOR'};`)
  for (const [n, expr] of Object.entries(cfg.attrMap ?? {})) if (has(n)) pro.push(`${attrs.get(n)} ${n} = ${expr};`)
  const needWorld = used('world') || (['world0', 'world1', 'world2', 'world3'].some(has) && !cfg.attrMap?.world0) || used('worldViewProjection')
  if (needWorld) pro.push('mat4 world = bjs_F * MODEL_MATRIX;   // TS world matrix (the root node applies bjs_F)')
  if (['world0', 'world1', 'world2', 'world3'].some(has) && !cfg.attrMap?.world0) pro.push('vec4 world0 = world[0]; vec4 world1 = world[1]; vec4 world2 = world[2]; vec4 world3 = world[3];')
  if (used('viewProjection') || used('worldViewProjection')) pro.push('mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;')
  if (used('worldViewProjection')) pro.push('mat4 worldViewProjection = viewProjection * world;')
  if (used('vpRel')) pro.push('mat4 vpRel = bjs_vp_rel(PROJECTION_MATRIX, VIEW_MATRIX);')
  if (used('projection')) pro.push('mat4 projection = PROJECTION_MATRIX;')
  if (used('view')) pro.push('mat4 view = VIEW_MATRIX * bjs_F;')
  const gl = res.mutables.map((m) => `${m.type} ${m.name} = ${m.init ?? m.type + '(0.0)'};`)
  let b = bodyFix(renameShadowing(body0, res.ctx.globals))
  b = b.slice(b.indexOf('{') + 1, b.lastIndexOf('}'))
  if (/\breturn\s*;/.test(b)) b = 'do {\n' + b.replace(/\breturn\s*;/g, 'break;') + '\n} while (false);'
  return `void vertex() {\n  ${[...pro, ...gl].join('\n  ')}\n${b}\n  ${cfg.vertexPost ?? ''}${cfg.zbias ? '\n  bjs_pos.z += BJS_ZBIAS * bjs_pos.w;   // (zOffset stand-in)' : ''}\n  POSITION = bjs_pos;\n}`
}

// Port-only night-emitter gain (the Environment glow blooms what ends above 1.0 linear; bjs_lin clamps, so the gain is a multiplier AFTER it, on the emissive term only).
// The EMIT_GAIN_* constants live in bjs-common.gdshaderinc (hand-written). Every rule must match or the build fails, so a TS change that moves the code is noticed.
const EMIT_RULES = {
  'cartoon-material': [[/  ALBEDO = bjs_lin\(bjs_out\.rgb\);\n\}\s*$/, `  {  // night emitters above 1.0 for the glow: windows (gEmit) and EMIT bulbs, scaled by what fog leaves of them
    float emW = clamp(gEmit, 0.0, 1.0), emB = clamp(vColour.a * night, 0.0, 1.0);
    ALBEDO = bjs_lin(bjs_out.rgb) * (1.0 + ((EMIT_GAIN_WINDOW - 1.0) * emW + (EMIT_GAIN_BULB - 1.0) * emB) * (1.0 - clamp(fog, 0.0, 1.0)));
  }
}
`]],
  'facade-material': [
    [/void fragment\(\) \{/, 'void fragment() {\n  float hdrEmit = 0.0;  // night windows lit this much (the glow gain applies to them only)'],
    [/      lit = mix\(lit, warm, on \* 0\.9\);/, '      lit = mix(lit, warm, on * 0.9);\n      hdrEmit = on * 0.9;'],
    [/  ALBEDO = bjs_lin\(bjs_out\.rgb\);\n\}\s*$/, '  ALBEDO = bjs_lin(bjs_out.rgb) * (1.0 + (EMIT_GAIN_WINDOW - 1.0) * hdrEmit * (1.0 - clamp(fog, 0.0, 1.0)));\n}\n']],
  'signs-port': [[/  ALBEDO = bjs_lin\(mix\(c, fogColour, clamp\(fog, 0\.0, 1\.0\)\)\);/, '  ALBEDO = bjs_lin(mix(c, fogColour, clamp(fog, 0.0, 1.0))) * (1.0 + (EMIT_GAIN_SIGN - 1.0) * (litM > 0.5 ? clamp(night, 0.0, 1.0) * (1.0 - clamp(fog, 0.0, 1.0)) : 0.0));']],
  'lamp-glow': [[/ALBEDO = bjs_lin\(bjs_out\.rgb\); ALPHA/, 'ALBEDO = bjs_lin(bjs_out.rgb) * EMIT_GAIN_POOL; ALPHA']],
}
EMIT_RULES['cartoon-material-static'] = EMIT_RULES['cartoon-material']
function portEmit(out, text) {
  for (const [re, to] of EMIT_RULES[out] ?? []) {
    if (!re.test(text)) throw new Error(`emitter rule did not match in ${out}: ${re}`)
    text = text.replace(re, () => to)
  }
  return text
}

function fragmentMain(res, cfg) {
  if (!res.mainBody.fs) return 'void fragment() {}'
  const epi = cfg.blend ? 'ALBEDO = bjs_lin(bjs_out.rgb); ALPHA = clamp(bjs_out.a, 0.0, 1.0);' : 'ALBEDO = bjs_lin(bjs_out.rgb);'
  let b = bodyFix(renameShadowing(res.mainBody.fs, res.ctx.globals))
  b = b.slice(b.indexOf('{') + 1, b.lastIndexOf('}'))
  b = b.replace(/\breturn\s*;/g, `{ ${epi} return; }`)
  const pro = ['vec4 bjs_out = vec4(0.0);', ...res.mutables.map((m) => `${m.type} ${m.name} = ${m.init ?? m.type + '(0.0)'};`)]
  if (/\bworld\b/.test(b) && !/\bvec3 world\b/.test(b)) { /* a fragment `world` is a local */ }
  return `void fragment() {\n  ${pro.join('\n  ')}\n${b}\n  ${epi}\n}`
}

// GLSL global variables: Godot has none. Each stage main gets a local, and every helper that touches one (or calls one that does)
// takes it as an inout parameter, every call passes it on (to a fixed point).
function threadMutables(res) {
  const names = res.mutables.map((m) => m.name)
  if (!names.length) return
  const fns = res.parts.filter((p) => p.kind === 'fn')
  const bodyOf = (t) => t.slice(t.indexOf('{'))
  const needs = new Map()
  for (const f of fns) { const used = names.filter((n) => new RegExp('\\b' + n + '\\b').test(bodyOf(f.text))); if (used.length) needs.set(fnName(f.text), new Set(used)) }
  for (let changed = true; changed;) {
    changed = false
    for (const f of fns) {
      const me = fnName(f.text), body = bodyOf(f.text)
      for (const [callee, set] of needs) if (callee !== me && new RegExp('\\b' + callee + '\\s*\\(').test(body)) {
        const mine = needs.get(me) ?? new Set(); const before = mine.size; for (const n of set) mine.add(n)
        if (mine.size !== before || !needs.has(me)) { needs.set(me, mine); changed = true }
      }
    }
  }
  const order = (set) => names.filter((n) => set.has(n))
  const addArgs = (body) => {
    for (const [callee, set] of needs) {
      const extra = order(set).join(', ')
      let res2 = '', i = 0; const re = new RegExp('(^|[^\\w.])' + callee + '\\s*\\(', 'g'); let m
      while ((m = re.exec(body))) {
        const open = m.index + m[0].length - 1
        const { args, end } = splitArgs(body, open)
        const has = args.length === 1 && !args[0].trim() ? '' : args.join(',')
        res2 += body.slice(i, open + 1) + (has ? has + ', ' : '') + extra; i = end; re.lastIndex = end
      }
      body = res2 + body.slice(i)
    }
    return body
  }
  for (const f of fns) {
    const me = fnName(f.text), set = needs.get(me)
    let x = f.text
    const b = x.indexOf('{')
    let head = x.slice(0, b), body = addArgs(x.slice(b))
    if (set) {
      const open = head.indexOf('('), close = head.lastIndexOf(')')
      const params = head.slice(open + 1, close).trim()
      const add = order(set).map((n) => `inout ${res.mutables.find((g) => g.name === n).type} ${n}`).join(', ')
      head = head.slice(0, open + 1) + (params && params !== 'void' ? params + ', ' : '') + add + head.slice(close)
    }
    f.srcText = f.text; f.text = head + body
  }
  for (const st of ['vs', 'fs']) if (res.mainBody[st]) res.mainBody[st] = addArgs(res.mainBody[st])
}

// ---------------------------------------------------------------- driver
const results = {}
// pass 1: collect every global name (uniforms, varyings, defines) so locals that hide one are renamed
const allGlobals = new Set(['bjs_pos', 'bjs_out'])
const pre = {}
for (const [name, cfg] of Object.entries(CONFIG)) {
  const res = translate(cfg, null); pre[name] = res
  for (const n of res.uniforms.keys()) allGlobals.add(n)
  for (const n of res.varyings) allGlobals.add(n)
  for (const p of res.parts) { const d = p.text?.match?.(/^#\s*define\s+(\w+)/); if (d) allGlobals.add(d[1]) }
  for (const p of res.parts) if (p.kind === 'fn') allGlobals.add(fnName(p.text))
  // `world`, `eye`... that the prologue declares are globals of the stage functions too
}
for (const c of Object.values(CONFIG)) for (const n of c.noRename ?? []) allGlobals.delete(n)
for (const n of ['world', 'view', 'viewProjection', 'worldViewProjection', 'vpRel', 'position', 'normal', 'uv', 'uv2', 'color']) allGlobals.delete(n)
const ctx = { globals: allGlobals }
const report = []
const incDone = new Set()
for (const [name, cfg] of Object.entries(CONFIG)) {
  const res = pre[name]; res.ctx = ctx
  threadMutables(res)
  const tsFile = cfg.ts
  const dropped = new Set(['world', 'worldViewProjection', 'vpRel', 'viewProjection', 'view', 'projection', ...(cfg.dropUniforms ?? [])])
  // drop uniform decls the prologue replaces
  for (const p of res.parts) if (p.uni) {
    const keep = p.uni.names.filter((n) => !dropped.has(n.replace(/\[.*/, '')))
    if (keep.length !== p.uni.names.length) { p.text = keep.length ? `uniform ${p.uni.type} ${keep.join(', ')};` : ''; p.lead = keep.length ? p.lead : ''; p.uni = keep.length ? { type: p.uni.type, names: keep } : null }
  }
  const incs = []
  for (const p of res.parts) if (p.kind === 'incmark' && p.begin) incs.push(p.name)
  let body = emitParts(res.parts, cfg, ctx, tsFile, null)
  // splice the #include lines where the chunks sat: re-emit in order
  const ordered = []
  let buf = []
  const flush = () => { if (buf.length) { ordered.push(emitParts(buf, cfg, ctx, tsFile, null)); buf = [] } }
  for (const p of res.parts) {
    if (p.kind === 'incmark') { if (p.begin) { flush(); ordered.push(`#include "./${INCLUDES[p.name].out}.gdshaderinc"`) } continue }
    if (p.inc) continue
    buf.push(p)
  }
  flush()
  body = ordered.join('\n')
  // include files (once)
  for (const nm of incs) if (!incDone.has(nm)) {
    incDone.add(nm)
    const inc = INCLUDES[nm]
    const txt = emitParts(res.parts, cfg, ctx, tsFile, nm)
    writeFileSync(`${OUT}/${inc.out}.gdshaderinc`, portEmit(inc.out, BANNER(inc.out + '.gdshaderinc', `from src/render/${inc.ts}`) + (inc.head ?? '') + txt + '\n'))
  }
  const hasW = res.attrs.has('world0')
  const header = [
    BANNER(`${cfg.out}.gdshaderinc`, `from src/render/${tsFile}`),
    '#include "./bjs-common.gdshaderinc"',
    '',
    '// ---- quality tiers / variant switches: a wrapper .gdshader defines these BEFORE including this file; defaults are the mobile tier',
    ...Object.entries(cfg.defaults ?? {}).map(([k, v]) => `#ifndef ${k}\n#define ${k} ${v[0]}   // ${v[1]}\n#endif`),
    ...(cfg.zbias ? [`#ifndef BJS_ZBIAS\n#define BJS_ZBIAS ${cfg.zbias}   // clip-z push toward the eye, in NDC (reverse-Z): stands in for Babylon's material.zOffset (${cfg.zbiasWhy ?? 'polygon offset'}); tune per scene\n#endif`] : []),
    '',
  ].join('\n')
  const mode = cfg.renderMode ?? 'unshaded, cull_back, depth_draw_opaque, fog_disabled'
  const inc = [header, body, '', vertexMain(res, cfg), '', fragmentMain(res, cfg), ''].join('\n')
  writeFileSync(`${OUT}/${cfg.out}.gdshaderinc`, portEmit(cfg.out, eyeRelative(inc)))
  const variants = cfg.variants ?? { '': [] }
  for (const [vn, defs] of Object.entries(variants)) {
    const file = vn ? `${cfg.out}-${vn}` : cfg.out
    const wmode = defs.mode ?? mode
    writeFileSync(`${OUT}/${file}.gdshader`, [
      `// ${file}.gdshader -- ${vn ? 'variant "' + vn + '" of' : 'default variant of'} src/render/${tsFile} (${cfg.what ?? ''})`,
      '// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.',
      'shader_type spatial;',
      `render_mode ${wmode};`,
      ...(cfg.stencil ? [`stencil_mode ${cfg.stencil};   // = the TS material.stencil (${cfg.stencilNote ?? 'shadows.ts SHADOW_STENCIL'})`] : []),
      ...(defs.defines ?? defs).map((d) => '#define ' + d),
      `#include "./${cfg.out}.gdshaderinc"`, '',
    ].join('\n'))
    results[file] = { uniforms: [...res.uniforms.entries()], warn: res.warn, ts: tsFile, name }
  }
  report.push(`${name}: ${res.warn.join('; ') || 'ok'}`)
}
writeFileSync(`${OUT}/.uniforms.json`, JSON.stringify(Object.fromEntries(Object.entries(CONFIG).map(([n, c]) => [n, { ts: c.ts, out: c.out, uniforms: [...pre[n].uniforms.entries()], variants: Object.keys(c.variants ?? { '': 1 }) }])), null, 1))
console.log(report.join('\n'))
