/** GENERATOR: La Defense (defense3) rows: d3(look) = tower() + cutDeckWays (+ cutDomeImax), and canopy() rows. KEYS_FILE=list of keys. Writes geo/landmarks/paris_d3_rows.hpp, golden/paris-d3-rows.json. */
import { readFileSync, writeFileSync } from 'node:fs'
import * as TW from '../../src/render/landmarks/tower.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { num, rgb, str, face, crown, FIT_HEIGHT } from './cpp-emit.ts'

const ROOT = new URL('../../', import.meta.url).pathname
const LM = ROOT + 'src/render/landmarks/'
const real = TW.tower
let calls: { fit: unknown; spec: any; file: string }[] = []
import * as PS from '../../src/render/landmarks/paris/defense3/passages.ts'
import * as SM from '../../src/render/landmarks/paris/defense3/small2.ts'
const order: string[] = []
let canOpts: any[] = []
const realCan = SM.canopy
Object.defineProperty(SM, 'canopy', { configurable: true, enumerable: true, get: () => (out: MeshBuilder, fit: any, o: any) => { order.push('C'); canOpts.push(JSON.parse(JSON.stringify(o))); realCan(out, fit, o) } })
const realDeck = PS.cutDeckWays, realDome = PS.cutDomeImax
Object.defineProperty(PS, 'cutDeckWays', { configurable: true, enumerable: true, get: () => (o: any, f: any, w?: any) => { order.push('D'); realDeck(o, f, w) } })
Object.defineProperty(PS, 'cutDomeImax', { configurable: true, enumerable: true, get: () => (o: any, f: any) => { order.push('M'); realDome(o, f) } })
Object.defineProperty(TW, 'tower', {
  configurable: true,
  enumerable: true,
  get: () => (out: MeshBuilder, fit: any, spec: any) => {
    const line = (new Error().stack ?? '').split('\n')[2] ?? ''
    const m = /(\/[^\s():]+\.ts)/.exec(line)
    order.push('T'); calls.push({ fit, spec: JSON.parse(JSON.stringify(spec)), file: m ? m[1].replace(LM, '') : '?' })
    real(out, fit, spec)
  },
})
// CITY=sf (default) reads SF_BUILDERS; CITY=paris reads the whole PROCEDURAL registry (render/landmarks/procedural.ts) for the
// Paris keys, leaving out the files other agents port by hand.
const CITY = 'paris'
const SF_BUILDERS: Record<string, any> = CITY === 'sf' ? (await import('../../src/render/landmarks/sf/index.ts')).SF_BUILDERS : (await import('../../src/render/landmarks/procedural.ts')).PROCEDURAL
// files another agent is porting by hand: GEN_EXCLUDE='regex' (none by default)
const EXCLUDE = new RegExp(process.env.GEN_EXCLUDE || '^$(?!)')
const C = CITY === 'sf' ? { ns: 'sf', file: 'sf' } : { ns: 'paris', file: 'paris' }

const rr = (hx: number, hz: number) => [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
const Lr = [{ x: -15, z: -11 }, { x: 15, z: -11 }, { x: 15, z: 2 }, { x: 3, z: 2 }, { x: 3, z: 11 }, { x: -15, z: 11 }]
const FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 20 }, { hx: 15, hz: 11, height: 47, ring: Lr }]
const meshOf = (m: MeshBuilder) => JSON.stringify([m.positions, m.normals, m.uvs, m.colors, m.indices])

const candidates = readFileSync(process.env.KEYS_FILE!, 'utf8').split('\n').filter((k) => k && k in SF_BUILDERS)

/** one spec from the per-fit specs: equal leaves stay, leaves equal to each fit's height become FIT_HEIGHT; else throw */
function merge(specs: any[], path = ''): any {
  const a = specs[0]
  if (specs.every((s) => JSON.stringify(s) === JSON.stringify(a))) return a
  if (specs.every((s, i) => s === FITS[i].height)) return FIT_HEIGHT
  if (specs.every((s) => typeof s === 'number')) { const r = Math.round((specs[0] / FITS[0].height) * 1e6) / 1e6; if (specs.every((s, i) => s === r * FITS[i].height)) return '__FIT_RATIO__' + r }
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

const rows: { key: string; file: string; cpp: string[]; usesFit: boolean; kind: 'T' | 'C'; dome: boolean; can?: any }[] = []
const hand: { key: string; why: string }[] = []
for (const key of candidates) {
  const fn = (SF_BUILDERS as Record<string, (o: MeshBuilder, f: any) => void>)[key]
  try {
    const seen: { spec: any; file: string }[] = []
    const cans: any[] = []
    let why = '', seq = ''
    for (const fit0 of FITS) {
      const fit = structuredClone(fit0)
      calls = []; order.length = 0; canOpts = []
      const m = new MeshBuilder()
      fn(m, fit)
      let sq = order.join('')
      if (sq === '') { const mm = new RegExp('const ' + key + ' = cn\\((\\{[^}]*\\})\\)').exec(readFileSync(LM + 'paris/defense3/small2.ts', 'utf8')); if (mm) { const o = new Function('return ' + mm[1])(); canOpts = [o]; sq = 'C' } }
      if (sq !== 'TD' && sq !== 'TDM' && sq !== 'C') { why = 'call sequence ' + sq; break }
      seq = sq
      const ref = new MeshBuilder()
      if (sq === 'C') { realCan(ref, structuredClone(fit0) as any, canOpts[0]); cans.push(canOpts[0]) }
      else { if (calls[0].fit !== fit) { why = 'tower() gets a changed fit'; break }
        real(ref, structuredClone(fit0) as any, calls[0].spec); seen.push(calls[0]) }
      if (meshOf(ref) !== meshOf(m)) { why = 'draws more than its call'; break }
    }
    if (why) { hand.push({ key, why }); continue }
    if (seq === 'C') {
      if (!cans.every((c) => JSON.stringify(c) === JSON.stringify(cans[0]))) { hand.push({ key, why: 'canopy opts depend on fit' }); continue }
      const o = cans[0]
      for (const k of Object.keys(o)) if (!['clear', 'slab', 'fascia', 'post', 'thick', 'every', 'postR', 'lip'].includes(k)) throw new Error('canopy field ' + k)
      const L = [`paris_d3::CanopyOpts o; o.clear = ${num(o.clear)};`]
      for (const k of ['thick', 'every', 'postR', 'lip']) if (o[k] !== undefined) L.push(`o.${k} = ${num(o[k])};`)
      for (const k of ['slab', 'fascia', 'post']) if (o[k] !== undefined) L.push(`o.${k} = ${str(o[k])};`)
      rows.push({ key, file: 'paris/defense3', cpp: L, usesFit: false, kind: 'C', dome: false })
      continue
    }
    const spec = merge(seen.map((c) => c.spec))
    const cpp = towerSpec(spec)
    rows.push({ key, file: seen[0].file, cpp, usesFit: cpp.some((l) => l.includes('fit.height')), kind: 'T', dome: seq === 'TDM' })
  } catch (e) { hand.push({ key, why: String((e as Error).message ?? e).slice(0, 90) }) }
}

const tb = rows.filter((r) => r.kind === 'T').map((r) => `  add(${JSON.stringify(r.key)}, ${r.dome ? 'true' : 'false'}, [](const Fit& fit) { ${r.usesFit ? '' : '(void)fit; '}TowerSpec s; ${r.cpp.join(' ')} return s; });  // ${r.file}`)
const cb = rows.filter((r) => r.kind === 'C').map((r) => `  addC(${JSON.stringify(r.key)}, []() { ${r.cpp.join(' ')} return o; });`)
const hpp = `// GENERATED by port/tools/gen-d3-rows.ts from PROCEDURAL (La Defense defense3 keys) — do not edit.
// ${tb.length} tower rows (d3 look: tower() then cutDeckWays, then cutDomeImax for dome rows) and ${cb.length} canopy rows (small2.ts canopy()).
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "tower.hpp"
#include "paris_d3.hpp"

namespace geo {
namespace paris_d3_rows {
using SpecFn = TowerSpec (*)(const Fit& fit);
struct TRow { bool dome; SpecFn f; };
using CanFn = paris_d3::CanopyOpts (*)();

inline const std::unordered_map<std::string, TRow>& trows() {
  static const std::unordered_map<std::string, TRow> M = [] {
    std::unordered_map<std::string, TRow> m;
    auto add = [&m](const char* key, bool dome, SpecFn f) { m.emplace(key, TRow{dome, f}); };
${tb.join('\n')}
    return m;
  }();
  return M;
}
inline const std::unordered_map<std::string, CanFn>& crows() {
  static const std::unordered_map<std::string, CanFn> M = [] {
    std::unordered_map<std::string, CanFn> m;
    auto addC = [&m](const char* key, CanFn f) { m.emplace(key, f); };
${cb.join('\n')}
    return m;
  }();
  return M;
}
inline bool has(const std::string& key) { return trows().count(key) != 0 || crows().count(key) != 0; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  const auto it = trows().find(key);
  if (it != trows().end()) {
    tower(out, fit, it->second.f(fit));
    paris_d3::cutDeckWays(out, fit);
    if (it->second.dome) paris_d3::cutDomeImax(out, fit);
    return true;
  }
  const auto ic = crows().find(key);
  if (ic == crows().end()) return false;
  paris_d3::canopy(out, fit, ic->second());
  return true;
}

}  // namespace paris_d3_rows
}  // namespace geo
`
writeFileSync(ROOT + 'port/geo/landmarks/paris_d3_rows.hpp', hpp)
writeFileSync(ROOT + 'port/golden/paris-d3-rows.json', JSON.stringify({ fits: [FITS[0], FITS[2]], rows: rows.map((r) => ({ key: r.key, file: r.file })) }) + '\n')

const byFile = new Map<string, string[]>()
for (const r of rows) byFile.set(r.file, [...(byFile.get(r.file) ?? []), r.key])
for (const [f, ks] of byFile) console.log(`${f}\t${ks.join(', ')}`)
for (const h of hand) console.log(`HAND\t${h.key}\t${h.why}`)
console.log(`gen-tower-rows: ${rows.length} rows, ${byFile.size} files, ${hand.length} not generatable (of ${candidates.length} keys)`)
