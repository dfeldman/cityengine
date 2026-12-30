/**
 * GENERATOR: SF's facade rows (`key: (out, fit) => facade(out, fit, { ...spec })`) -> the C++ table and the golden's row list.
 *
 *   npx vite-node runtime/tools/gen-facade-rows.ts
 *
 * No TS parsing: facade.ts's module namespace is patched so `facade` records each call (fit, spec), then sf/index.ts is imported
 * and every SF_BUILDERS key that landmarks-status.csv lists with fn `facade` is run under two fits. A key is generated only when it
 * is PURE: under both fits it makes exactly one facade() call, with the builder's own fit object, the same spec (JSON) both times,
 * and its mesh equals that one facade() call's mesh. The rest are printed as needing a hand port. src/ is not touched.
 *
 * Writes runtime/geo/landmarks/sf_facade_rows.hpp and runtime/golden/sf-facade-rows.json, and prints per source file the keys.
 */
import { readFileSync, writeFileSync } from 'node:fs'
import * as FA from '../../src/render/landmarks/facade.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { num, str, crown } from './cpp-emit.ts'

const ROOT = new URL('../../', import.meta.url).pathname
const LM = ROOT + 'src/render/landmarks/'
const real = FA.facade
let calls: { fit: unknown; spec: any; file: string }[] = []
Object.defineProperty(FA, 'facade', {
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
const EXCLUDE = /^paris\/(defense2\/|worship\.ts|palaces\/)/
const C = CITY === 'sf' ? { ns: 'sf', file: 'sf' } : { ns: 'paris', file: 'paris' }

export const rr = (hx: number, hz: number) => [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
export const FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 20 }]
const meshOf = (m: MeshBuilder) => JSON.stringify([m.positions, m.normals, m.uvs, m.colors, m.indices])

const candidates = readFileSync(ROOT + 'runtime/landmarks-status.csv', 'utf8').split('\n').map((l) => l.split(','))
  .filter((c) => CITY === 'sf' ? c[4] === 'facade.ts' && c[5] === 'facade' : c[3] === 'ready' && c[1] === 'paris' && !EXCLUDE.test(c[4]) && c[0] in SF_BUILDERS).map((c) => c[0])

// ---- C++ for a FacadeSpec (facade.hpp's structs); throws on anything it does not know
const ORDERS = ['tuscan', 'doric', 'ionic', 'corinthian']
const order = (v: unknown): string => { if (!ORDERS.includes(v as string)) throw new Error('order ' + v); return `ColumnOrder::${v}` }
const on = (v: unknown): string => typeof v === 'number' ? `On{On::num, ${v | 0}}` : ['front', 'street', 'all'].includes(v as string) ? `On{On::${v}, 0}` : (() => { throw new Error('on ' + v) })()
const mat = (v: unknown): string => v === null ? '""' : str(v)
const int = (v: unknown): string => { if (!Number.isInteger(v)) throw new Error('not an int ' + v); return String(v) }
function fields(v: any, pre: string, known: Record<string, (x: any) => string | string[]>): string[] {
  const L: string[] = []
  for (const [k, x] of Object.entries(v)) {
    if (x === undefined) continue
    const f = known[k]
    if (!f) throw new Error(`${pre}: field ${k}`)
    const r = f(x)
    if (Array.isArray(r)) L.push(...r); else L.push(`${pre}.${k} = ${r};`)
  }
  return L
}
const bool = (x: unknown) => { if (typeof x !== 'boolean') throw new Error('bool'); return x ? 'true' : 'false' }
function spec(s: any): string[] {
  const L: string[] = []
  for (const [k, x] of Object.entries(s)) {
    if (x === undefined) continue
    if (k === 'material') { L.push(`s.material = ${mat(x)};`); continue }
    if (x === null) continue  // a null slot is an empty optional
    if (k === 'ground') L.push('{ Ground g;', ...fields(x, 'g', { kind: str, arches: num, columns: num, storeys: num, depth: num, steps: num, bays: num, material: mat, on, order, windows: str, engaged: bool, flanks: bool, pediment: bool, projecting: bool }), 's.ground = g; }')
    else if (k === 'shaft') L.push('{ Shaft sh;', ...fields(x, 'sh', {
      storeys: num, windows: str, material: mat,
      by: (a: any[]) => a.map((b) => `{ ShaftBy b; ${fields(b, 'b', { on, windows: str, material: mat }).join(' ')} sh.by.push_back(b); }`),
    }), 's.shaft = sh; }')
    else if (k === 'top') L.push('{ Top t;', ...fields(x, 't', { kind: str, storeys: num, by: num, material: mat }), 's.top = t; }')
    else if (k === 'bands') { const b = (y: unknown) => y === null ? '""' : str(y); L.push('{ Bands bd;', ...fields(x, 'bd', { aboveGround: b, belowTop: b, top: b }), 's.bands = bd; }') }
    else if (k === 'crown') L.push('{ Crown c0;', ...crown(x, 'c0'), 's.crown = c0; }')
    else if (k === 'frame') L.push('{ FacadeFrame fr;', ...fields(x, 'fr', {
      verticals: (v: any) => v === null ? [] : [`{ FrameVerticals v; ${fields(v, 'v', { kind: str, at: str, width: num, order, count: num }).join(' ')} fr.verticals = v; }`],
      horizontals: (h: any) => h === null ? [] : [`{ FrameHorizontals h; ${fields(h, 'h', { top: num, base: num }).join(' ')} fr.horizontals = h; }`],
      recess: num, material: mat,
    }), 's.frame = fr; }')
    else if (k === 'entrance') L.push('{ Entrance en;', ...fields(x, 'en', {
      at: (a: unknown) => typeof a === 'number' ? [`en.at = "num"; en.atIdx = ${int(a)};`] : str(a),
      kind: str, steps: num,
      stoop: (st: any) => st === null ? [] : [`{ Stoop so; ${fields(st, 'so', { height: num, splay: num, rail: str, width: num }).join(' ')} en.stoop = so; }`],
    }), 's.entrance = en; }')
    else throw new Error('spec field ' + k)
  }
  return L
}

const rows: { key: string; file: string; cpp: string[] }[] = []
const hand: { key: string; why: string }[] = []
for (const key of candidates) {
  const fn = (SF_BUILDERS as Record<string, (o: MeshBuilder, f: any) => void>)[key]
  if (!fn) { hand.push({ key, why: 'not in SF_BUILDERS' }); continue }
  try {
    const seen: { spec: any; file: string }[] = []
    let why = ''
    for (const fit0 of FITS) {
      const fit = structuredClone(fit0)
      calls = []
      const m = new MeshBuilder()
      fn(m, fit)
      if (calls.length !== 1) { why = `${calls.length} facade() calls`; break }
      if (calls[0].fit !== fit) { why = 'facade() gets a changed fit'; break }
      const ref = new MeshBuilder()
      real(ref, structuredClone(fit0) as any, calls[0].spec)
      if (meshOf(ref) !== meshOf(m)) { why = 'draws more than its facade()'; break }
      seen.push(calls[0])
    }
    if (!why && JSON.stringify(seen[0].spec) !== JSON.stringify(seen[1].spec)) why = 'spec depends on the fit'
    if (why) { hand.push({ key, why }); continue }
    rows.push({ key, file: seen[0].file, cpp: spec(seen[0].spec) })
  } catch (e) { hand.push({ key, why: 'threw: ' + String((e as Error).message ?? e).slice(0, 80) }) }
}

const body = rows.map((r) => `  { FacadeSpec s; ${r.cpp.join(' ')} add(${JSON.stringify(r.key)}, s); }  // ${r.file}`)
const hpp = `// GENERATED by runtime/tools/gen-facade-rows.ts from ${CITY === 'sf' ? 'SF_BUILDERS (src/render/landmarks/sf/index.ts)' : 'PROCEDURAL (src/render/landmarks/procedural.ts), Paris keys'} — do not edit.
// ${rows.length} keys whose builder is exactly \`(out, fit) => facade(out, fit, { spec })\` (facade.ts), spec independent of the fit.
#pragma once
#include <string>
#include <unordered_map>
#include "landmarks/facade.hpp"

namespace geo {
namespace ${C.ns}_facade_rows {

inline const std::unordered_map<std::string, FacadeSpec>& rows() {
  static const std::unordered_map<std::string, FacadeSpec> M = [] {
    std::unordered_map<std::string, FacadeSpec> m;
    auto add = [&m](const char* key, const FacadeSpec& s) { m.emplace(key, s); };
${body.join('\n')}
    return m;
  }();
  return M;
}
inline bool has(const std::string& key) { return rows().count(key) != 0; }
// The row's builder: facade(out, fit, spec). False for a key that is not a facade row.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  const auto it = rows().find(key);
  if (it == rows().end()) return false;
  facade(out, fit, it->second);
  return true;
}

}  // namespace ${C.ns}_facade_rows
}  // namespace geo
`
writeFileSync(ROOT + `runtime/geo/landmarks/${C.ns}_facade_rows.hpp`, hpp)
writeFileSync(ROOT + `runtime/golden/${C.file}-facade-rows.json`, JSON.stringify({ fits: FITS, rows: rows.map((r) => ({ key: r.key, file: r.file })) }) + '\n')

const byFile = new Map<string, string[]>()
for (const r of rows) byFile.set(r.file, [...(byFile.get(r.file) ?? []), r.key])
for (const [f, ks] of byFile) console.log(`${f}\t${ks.join(', ')}`)
for (const h of hand) console.log(`HAND\t${h.key}\t${h.why}`)
console.log(`gen-facade-rows: ${rows.length} rows, ${byFile.size} files, ${hand.length} need a hand port (of ${candidates.length})`)
