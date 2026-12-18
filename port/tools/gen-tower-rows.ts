/**
 * CAVEAT (2026-12-18): sf_tower_rows.hpp also holds 4 hand-kept rows whose TS builder is tower() plus sign() calls
 * (fireStation3, fireStation16, t4b62_32947763, market1089; their lettering is in sf_tower_row_signs.hpp). This
 * generator no longer matches them, so a rerun drops them: re-add those 4 add() lines from git after regenerating.
 * GENERATOR: SF's tower rows (`key: (out, fit) => tower(out, fit, { ...spec })`, often a named function with local colour consts)
 * -> the C++ table and the golden's row list.
 *
 *   npx vite-node port/tools/gen-tower-rows.ts
 *
 * No TS parsing: tower.ts's module namespace is patched so `tower` records each call (fit, spec); sf/index.ts is imported and every
 * SF_BUILDERS key that landmarks-status.csv lists as `ready` (and that is not already a recipe or facade row) is run under three
 * fits. A key is generated only when it is PURE: under every fit exactly one tower() call, with the builder's own fit object, a mesh
 * equal to that call's mesh, and one spec — leaf for leaf the same, or equal to the fit's height under every fit (emitted as
 * `fit.height`). Others print as HAND with the reason. src/ is not touched.
 *
 * Writes port/geo/landmarks/sf_tower_rows.hpp and port/golden/sf-tower-rows.json, and prints per source file the keys.
 */
import { readdirSync, readFileSync, writeFileSync } from 'node:fs'
import * as TW from '../../src/render/landmarks/tower.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { num, rgb, face, crown, FIT_HEIGHT } from './cpp-emit.ts'

const ROOT = new URL('../../', import.meta.url).pathname
const LM = ROOT + 'src/render/landmarks/'
const real = TW.tower
let calls: { fit: unknown; spec: any; file: string }[] = []
Object.defineProperty(TW, 'tower', {
  configurable: true,
  enumerable: true,
  get: () => (out: MeshBuilder, fit: any, spec: any) => {
    const line = (new Error().stack ?? '').split('\n')[2] ?? ''
    const m = /(\/[^\s():]+\.ts)/.exec(line)
    calls.push({ fit, spec: JSON.parse(JSON.stringify(spec)), file: m ? m[1].replace(LM, '') : '?' })
    real(out, fit, spec)
  },
})
// CITY=sf (default) reads SF_BUILDERS; CITY=paris reads the whole PROCEDURAL registry (render/landmarks/procedural.ts) for the
// Paris keys, leaving out the files other agents port by hand.
const CITY = process.env.CITY === 'paris' ? 'paris' : 'sf'
const SF_BUILDERS: Record<string, any> = CITY === 'sf' ? (await import('../../src/render/landmarks/sf/index.ts')).SF_BUILDERS : (await import('../../src/render/landmarks/procedural.ts')).PROCEDURAL
// files another agent is porting by hand: GEN_EXCLUDE='regex' (none by default)
const EXCLUDE = new RegExp(process.env.GEN_EXCLUDE || '^$(?!)')
const C = CITY === 'sf' ? { ns: 'sf', file: 'sf' } : { ns: 'paris', file: 'paris' }

const rr = (hx: number, hz: number) => [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
const Lr = [{ x: -15, z: -11 }, { x: 15, z: -11 }, { x: 15, z: 2 }, { x: 3, z: 2 }, { x: 3, z: 11 }, { x: -15, z: 11 }]
const FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 20 }, { hx: 15, hz: 11, height: 47, ring: Lr }]
/** extra heights merge() also sees, only to tell plain fit.height from a gated fallback (`fit.height > 40 && fit.height < 80 ? fit.height : 60`):
 *  a spec that follows the fit at 20/30/47 but not at these is fit-dependent in a way a row cannot say, so it goes HAND */
const PROBE_HEIGHTS = [0.5, 1.5, 8, 75, 120, 180, 260, 400]
const ALL_FITS = [...FITS, ...PROBE_HEIGHTS.map((height) => ({ hx: 12, hz: 9, height, ring: rr(12, 9) }))]
const meshOf = (m: MeshBuilder) => JSON.stringify([m.positions, m.normals, m.uvs, m.colors, m.indices])

const done = new Set<string>([
  ...JSON.parse(readFileSync(ROOT + 'port/golden/sf-recipe-rows.json', 'utf8')).rows.map((r: any) => r.key),
  ...JSON.parse(readFileSync(ROOT + 'port/golden/sf-facade-rows.json', 'utf8')).rows.map((r: any) => r.key),
])
const csv = readFileSync(ROOT + 'port/landmarks-status.csv', 'utf8').split('\n').map((l) => l.split(','))
if (CITY === 'paris') for (const r of JSON.parse(readFileSync(ROOT + 'port/golden/paris-facade-rows.json', 'utf8')).rows) done.add(r.key)
// keys Godot's hand-wired table already builds (port/godot/src/landmarks_port.cpp `{"key", ...}` rows)
for (const m of readFileSync(ROOT + 'port/godot/src/landmarks_port.cpp', 'utf8').matchAll(/^\s*\{"([A-Za-z0-9_]+)",/gm)) done.add(m[1])
// and keys the landmarks test already dispatches by hand (`name == "key"`)
for (const m of readFileSync(ROOT + 'port/tests/landmarks_test.cpp', 'utf8').matchAll(/name == "([A-Za-z0-9_]+)"/g)) done.add(m[1])
// and keys another port header already builds (agents' dispatch tables quote them), so a row never duplicates a hand port
for (const h of readdirSync(ROOT + 'port/geo/landmarks')) {
  if (!h.endsWith('.hpp') || /tower_rows\.hpp$/.test(h)) continue
  for (const m of readFileSync(ROOT + 'port/geo/landmarks/' + h, 'utf8').matchAll(/"([A-Za-z][A-Za-z0-9_]*)"/g)) done.add(m[1])
}
const candidates = csv.filter((c) => c[3] === 'ready' && (CITY === 'sf' ? c[1] === 'sf' || c[1] === '-' : c[1] === 'paris' && !EXCLUDE.test(c[4])) && !done.has(c[0]) && c[0] in SF_BUILDERS).map((c) => c[0])

/** one spec from the per-fit specs: equal leaves stay, leaves equal to each fit's height become FIT_HEIGHT; else throw */
function merge(specs: any[], path = ''): any {
  const a = specs[0]
  if (specs.every((s) => JSON.stringify(s) === JSON.stringify(a))) return a
  if (specs.every((s, i) => s === ALL_FITS[i].height)) return FIT_HEIGHT
  if (Array.isArray(a)) {
    if (!specs.every((s) => Array.isArray(s) && s.length === a.length)) throw new Error('spec depends on the fit at ' + path)
    return a.map((_, i) => merge(specs.map((s) => s[i]), `${path}[${i}]`))
  }
  if (a && typeof a === 'object') {
    const ks = Object.keys(a)
    if (!specs.every((s) => s && typeof s === 'object' && JSON.stringify(Object.keys(s)) === JSON.stringify(ks))) throw new Error('spec depends on the fit at ' + path)
    return Object.fromEntries(ks.map((k) => [k, merge(specs.map((s) => s[k]), `${path}.${k}`)]))
  }
  throw new Error('spec depends on the fit at ' + path)
}

// ---- C++ for a TowerSpec (tower.hpp); throws on anything it does not know
function known(v: any, pre: string, ks: string[]): void { for (const k of Object.keys(v)) if (v[k] !== undefined && !ks.includes(k)) throw new Error(`${pre}: field ${k}`) }
function towerSpec(s: any): string[] {
  known(s, 's', ['height', 'base', 'tiers', 'cornices', 'roof', 'crown', 'penthouse'])
  const L: string[] = [`s.height = ${num(s.height)};`]
  if (s.base) {
    known(s.base, 'base', ['height', 'face', 'canopy'])
    L.push(`{ BaseSpec b; b.height = ${num(s.base.height)};`, ...face(s.base.face, 'b.face'))
    if (s.base.canopy) { known(s.base.canopy, 'canopy', ['depth', 'colour']); L.push(`b.canopy = BaseSpec::Canopy{${num(s.base.canopy.depth)}, ${rgb(s.base.canopy.colour)}};`) }
    L.push('s.base = b; }')
  }
  for (const t of s.tiers ?? []) {
    known(t, 'tier', ['to', 'face', 'inset', 'cornice', 'faceOverrides'])
    L.push(`{ Tier t; t.to = ${num(t.to)};`, ...face(t.face, 't.face'))
    if (t.inset !== undefined) L.push(`t.inset = ${num(t.inset)};`)
    if (t.cornice) {
      known(t.cornice, 'cornice', ['depth', 'height', 'colour'])
      L.push(`{ TierCornice c; c.depth = ${num(t.cornice.depth)};${t.cornice.height !== undefined ? ` c.height = ${num(t.cornice.height)};` : ''}${t.cornice.colour ? ` c.colour = ${rgb(t.cornice.colour)};` : ''} t.cornice = c; }`)
    }
    for (const ov of t.faceOverrides ?? []) {
      known(ov, 'faceOverride', ['edges', 'face'])
      L.push(`{ FaceOverride ov; ov.edges = {${ov.edges.map((e: number) => { if (!Number.isInteger(e)) throw new Error('edge'); return String(e) }).join(', ')}};`, ...face(ov.face, 'ov.face'), 't.faceOverrides.push_back(ov); }')
    }
    L.push('s.tiers.push_back(t); }')
  }
  for (const c of s.cornices ?? []) {
    known(c, 'cornices[]', ['at', 'depth', 'height', 'colour'])
    L.push(`{ CornicePlace c; c.at = ${num(c.at)}; c.depth = ${num(c.depth)};${c.height !== undefined ? ` c.height = ${num(c.height)};` : ''}${c.colour ? ` c.colour = ${rgb(c.colour)};` : ''} s.cornices.push_back(c); }`)
  }
  if (s.roof) L.push(`s.roof = ${rgb(s.roof)};`)
  if (s.crown) L.push('{ Crown c0;', ...crown(s.crown, 'c0'), 's.crown = c0; }')
  if (s.penthouse !== undefined) L.push(`s.penthouse = ${num(s.penthouse)};`)
  return L
}

const rows: { key: string; file: string; cpp: string[]; usesFit: boolean }[] = []
const hand: { key: string; why: string }[] = []
for (const key of candidates) {
  const fn = (SF_BUILDERS as Record<string, (o: MeshBuilder, f: any) => void>)[key]
  try {
    const seen: { spec: any; file: string }[] = []
    let why = ''
    for (const fit0 of ALL_FITS) {
      const fit = structuredClone(fit0)
      calls = []
      const m = new MeshBuilder()
      fn(m, fit)
      if (calls.length !== 1) { why = `${calls.length} tower() calls`; break }
      if (calls[0].fit !== fit) { why = 'tower() gets a changed fit'; break }
      const ref = new MeshBuilder()
      real(ref, structuredClone(fit0) as any, calls[0].spec)
      if (meshOf(ref) !== meshOf(m)) { why = 'draws more than its tower()'; break }
      seen.push(calls[0])
    }
    if (why) { hand.push({ key, why }); continue }
    const spec = merge(seen.map((c) => c.spec))
    const cpp = towerSpec(spec)
    if (EXCLUDE.test(seen[0].file)) { hand.push({ key, why: 'in a file another agent ports by hand: ' + seen[0].file }); continue }
    rows.push({ key, file: seen[0].file, cpp, usesFit: cpp.some((l) => l.includes('fit.height')) })
  } catch (e) { hand.push({ key, why: String((e as Error).message ?? e).slice(0, 90) }) }
}

const body = rows.map((r) => `  add(${JSON.stringify(r.key)}, [](const Fit& fit) { ${r.usesFit ? '' : '(void)fit; '}TowerSpec s; ${r.cpp.join(' ')} return s; });  // ${r.file}`)
const hpp = `// GENERATED by port/tools/gen-tower-rows.ts from ${CITY === 'sf' ? 'SF_BUILDERS (src/render/landmarks/sf/index.ts)' : 'PROCEDURAL (src/render/landmarks/procedural.ts), Paris keys'} — do not edit.
// ${rows.length} keys whose builder is exactly \`tower(out, fit, { spec })\` (tower.ts); a spec leaf that is the fit's height is \`fit.height\`.
#pragma once
#include <string>
#include <unordered_map>
#include "tower.hpp"
${CITY === 'sf' ? '#include "sf_tower_row_signs.hpp"\n' : ''}
namespace geo {
namespace ${C.ns}_tower_rows {
using SpecFn = TowerSpec (*)(const Fit& fit);

inline const std::unordered_map<std::string, SpecFn>& rows() {
  static const std::unordered_map<std::string, SpecFn> M = [] {
    std::unordered_map<std::string, SpecFn> m;
    auto add = [&m](const char* key, SpecFn f) { m.emplace(key, f); };
${body.join('\n')}
    return m;
  }();
  return M;
}
inline bool has(const std::string& key) { return rows().count(key) != 0; }
// The row's builder: tower(out, fit, spec(fit)). False for a key that is not a tower row.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  const auto it = rows().find(key);
  if (it == rows().end()) return false;
  tower(out, fit, it->second(fit));
${CITY === 'sf' ? '  sf_tower_row_signs::extras(key, out, fit);  // hand-written lettering after the tower (sf_tower_row_signs.hpp)\n' : ''}  return true;
}

}  // namespace ${C.ns}_tower_rows
}  // namespace geo
`
writeFileSync(ROOT + `port/geo/landmarks/${C.ns}_tower_rows.hpp`, hpp)
writeFileSync(ROOT + `port/golden/${C.file}-tower-rows.json`, JSON.stringify({ fits: [FITS[0], FITS[2]], rows: rows.map((r) => ({ key: r.key, file: r.file })) }) + '\n')

const byFile = new Map<string, string[]>()
for (const r of rows) byFile.set(r.file, [...(byFile.get(r.file) ?? []), r.key])
for (const [f, ks] of byFile) console.log(`${f}\t${ks.join(', ')}`)
for (const h of hand) console.log(`HAND\t${h.key}\t${h.why}`)
console.log(`gen-tower-rows: ${rows.length} rows, ${byFile.size} files, ${hand.length} not generatable (of ${candidates.length} ready ${CITY} keys)`)
