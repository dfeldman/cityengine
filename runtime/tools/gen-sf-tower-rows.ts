/**
 * GENERATOR: SF builder files whose builders are one tower() call each (plus constants) -> a C++ header of the same specs.
 *   npx vite-node runtime/tools/gen-sf-tower-rows.ts -- <ts file rel. to src/render/landmarks/sf> <exported table> <hpp stem> <ns>
 * It evaluates each builder with a recording tower() (a copy of the TS in the scratch dir, imports made absolute), then prints
 * the spec as C++ in the style of geo/landmarks/sf_prominent.hpp. Builders that do anything else (other out.* calls, towerRing,
 * a Fit change beyond height, unknown spec fields) are skipped and listed as complex on stderr.
 * Writes runtime/geo/landmarks/<stem>.hpp, and prints the key list to stdout.
 */
import * as fs from 'fs'
import * as path from 'path'
const ROOT = '/Users/dfeldman/cityengine'
const [, , rel, exp, stem, ns] = process.argv.filter(a => a !== '--')
const scratch = process.env.GEN_SCRATCH ?? '/private/tmp/claude-501/s/252194635435/scratchpad/gen'
fs.mkdirSync(scratch, { recursive: true })
const R = ROOT + '/src/render'
let src = fs.readFileSync(`${R}/landmarks/sf/${rel}`, 'utf8')
const dir = path.dirname(`${R}/landmarks/sf/${rel}`)
const abs = (p: string) => path.resolve(dir, p)
src = src.replace(/from '(\.[^']*)'/g, (_m, p) => { const a = abs(p); return a.endsWith('/tower.ts') ? `from '${scratch}/stub-tower.ts'` : `from '${a}'` })
fs.writeFileSync(`${scratch}/stub-tower.ts`, `export const REC: any[] = []\nexport function tower(out: any, fit: any, spec: any) { REC.push({ fit, spec }) }\nexport function towerRing(): any { throw new Error('towerRing') }\n`)
const copy = `${scratch}/copy-${stem}.ts`
fs.writeFileSync(copy, src)
const mod: any = await import(copy)
const stub: any = await import(`${scratch}/stub-tower.ts`)
const table = mod[exp]
let n = 0
const fmt = (x: number) => (Number.isInteger(x) ? String(x) : String(x))
const rgb = (c: number[]) => `Rgb{${c.map(fmt).join(', ')}}`
class Bad extends Error {}
const FACE_NUM = ['floor', 'pitch', 'solid', 'depth', 'brace']
function face(v: string, f: any, lines: string[]) {
  const ok = new Set(['kind', 'wall', 'glass', ...FACE_NUM, 'continuous', 'arched', 'head', 'bay', 'material'])
  for (const k of Object.keys(f)) if (!ok.has(k)) throw new Bad('face field ' + k)
  let s = `TowerFace ${v}; ${v}.kind = FaceKind::${f.kind}; ${v}.wall = ${rgb(f.wall)};`
  if (f.glass) { s += ` ${v}.glass = ${rgb(f.glass)};`; if (f.glass === f.wall) s += ` ${v}.glassIsWall = true;` }
  for (const k of FACE_NUM) if (f[k] !== undefined) s += ` ${v}.${k} = ${fmt(f[k])};`
  if (f.continuous) s += ` ${v}.continuous = true;`
  if (f.arched) s += ` ${v}.arched = true;`
  if (f.head) s += ` ${v}.head = "${f.head}";`
  if (f.bay) { s += ` ${v}.bay = TowerFace::Bay{};`; if (f.bay.depth !== undefined) s += ` ${v}.bay->depth = ${fmt(f.bay.depth)};`; if (f.bay.round) s += ` ${v}.bay->round = true;` }
  if (f.material) s += ` ${v}.material = "${f.material}";`
  lines.push(s)
}
const CROWN_NUM = ['inset', 'dormers', 'radius', 'drum', 'steps', 'width', 'pitch', 'n']
function crown(v: string, c: any, lines: string[]) {
  const ok = new Set(['kind', 'height', 'colour', 'material', 'pier', 'face', 'cap', ...CROWN_NUM])
  for (const k of Object.keys(c)) if (!ok.has(k)) throw new Bad('crown field ' + k)
  let s = `Crown ${v}; ${v}.kind = "${c.kind}";`
  if (c.height !== undefined) s += ` ${v}.height = ${fmt(c.height)};`
  if (c.colour) s += ` ${v}.colour = ${rgb(c.colour)};`
  if (c.material) s += ` ${v}.material = "${c.material}";`
  if (c.pier !== undefined) s += ` ${v}.pier = ${c.pier};`
  for (const k of CROWN_NUM) if (c[k] !== undefined) s += ` ${v}.${k} = ${fmt(c[k])};`
  if (c.face) { face(v + 'f', c.face, lines); s += ` ${v}.face = ${v}f;` }
  if (c.cap) { crown(v + 'c', c.cap, lines); s += ` ${v}.cap = std::make_shared<Crown>(${v}c);` }
  lines.push(s)
}
function emit(key: string, rec: any): string {
  const { fit, spec } = rec
  const lines: string[] = []
  for (const k of Object.keys(spec)) if (!['height', 'base', 'tiers', 'cornices', 'roof', 'crown', 'penthouse'].includes(k)) throw new Bad('spec field ' + k)
  const same = fit === FIT
  let fitv = 'fit'
  if (!same) {
    for (const k of Object.keys(fit)) if (k !== 'height' && fit[k] !== (FIT as any)[k]) throw new Bad('fit field ' + k)
    for (const k of Object.keys(FIT)) if (k !== 'height' && fit[k] !== (FIT as any)[k]) throw new Bad('fit field ' + k)
    if (fit.height !== FIT.height) { lines.push(`Fit f = fit; f.height = ${fmt(fit.height)};`); fitv = 'f' }
  }
  const parts: string[] = []
  if (spec.base) {
    for (const k of Object.keys(spec.base)) if (!['height', 'face', 'canopy'].includes(k)) throw new Bad('base field ' + k)
    face('bf', spec.base.face, lines)
    lines.push(`BaseSpec base; base.height = ${fmt(spec.base.height)}; base.face = bf;` + (spec.base.canopy ? ` base.canopy = BaseSpec::Canopy{${fmt(spec.base.canopy.depth)}, ${rgb(spec.base.canopy.colour)}};` : ''))
    parts.push('spec.base = base;')
  }
  const tn: string[] = []
  spec.tiers.forEach((t: any, i: number) => {
    for (const k of Object.keys(t)) if (!['to', 'face', 'inset', 'cornice', 'faceOverrides'].includes(k)) throw new Bad('tier field ' + k)
    face(`tf${i}`, t.face, lines)
    let s = `Tier t${i}; t${i}.to = ${fmt(t.to)}; t${i}.face = tf${i};`
    if (t.inset !== undefined) s += ` t${i}.inset = ${fmt(t.inset)};`
    if (t.cornice) s += ` t${i}.cornice = TierCornice{${fmt(t.cornice.depth)}, ${t.cornice.height !== undefined ? fmt(t.cornice.height) : 'std::nullopt'}, ${t.cornice.colour ? rgb(t.cornice.colour) : 'std::nullopt'}};`
    if (t.faceOverrides) t.faceOverrides.forEach((o: any, j: number) => { face(`of${i}_${j}`, o.face, lines); s += ` t${i}.faceOverrides.push_back(FaceOverride{{${o.edges.join(', ')}}, of${i}_${j}});` })
    lines.push(s); tn.push(`t${i}`)
  })
  parts.push(`spec.tiers = {${tn.join(', ')}};`)
  if (spec.cornices) parts.push('spec.cornices = {' + spec.cornices.map((c: any) => `CornicePlace{${fmt(c.at)}, ${fmt(c.depth)}, ${c.height !== undefined ? fmt(c.height) : 'std::nullopt'}, ${c.colour ? rgb(c.colour) : 'std::nullopt'}}`).join(', ') + '};')
  if (spec.roof) parts.push(`spec.roof = ${rgb(spec.roof)};`)
  if (spec.crown) { crown('cr', spec.crown, lines); parts.push('spec.crown = cr;') }
  if (spec.penthouse !== undefined) parts.push(`spec.penthouse = ${fmt(spec.penthouse)};`)
  return `  if (key == "${key}")\n  {\n${lines.map(l => '    ' + l).join('\n')}\n    TowerSpec spec; spec.height = ${fmt(spec.height)}; ${parts.join(' ')}\n    tower(out, ${fitv}, spec);\n    return true;\n  }\n`
}
const FIT: any = { hx: 12, hz: 9, height: 30, ring: [] }
const done: string[] = [], complex: string[] = []
let body = ''
const OUT = new Proxy({}, { get: (_t, p) => { throw new Bad('out.' + String(p)) } })
const ONLY = process.env.ONLY ? new Set(fs.readFileSync(process.env.ONLY, 'utf8').split('\n').filter(Boolean)) : null
for (const [key, fn] of Object.entries(table) as [string, any][]) {
  if (ONLY && !ONLY.has(key)) continue
  stub.REC.length = 0
  try {
    fn(OUT, FIT)
    if (stub.REC.length !== 1) throw new Bad('tower calls ' + stub.REC.length)
    body += emit(key, stub.REC[0]); done.push(key)
  } catch (e: any) { complex.push(key + ' (' + (e.message ?? e) + ')') }
}
const hdr = `// GENERATED by runtime/tools/gen-sf-tower-rows.ts from ${rel} (${exp}) — do not edit. Each row is one tower() call; specs read off the evaluated TS.
#pragma once
#include <memory>
#include <optional>
#include <string>
#include "tower.hpp"

namespace geo {
namespace ${ns} {

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
${body}  return false;
}

inline bool has(const std::string& key) {
  static const char* const KEYS[] = {${done.map(k => `"${k}"`).join(', ')}};
  for (const char* k : KEYS) if (key == k) return true;
  return false;
}

}  // namespace ${ns}
}  // namespace geo
`
fs.writeFileSync(`${process.env.GEN_OUT ?? ROOT + '/runtime/geo/landmarks'}/${stem}.hpp`, hdr)
console.log(JSON.stringify(done))
console.error(`${done.length} done, ${complex.length} complex`)
for (const c of complex) console.error('COMPLEX ' + c)
