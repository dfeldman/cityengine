/**
 * GOLDEN: buildings.ts capPolygon / capPolygonWithHoles (+ the maxEdge subdivide) on real rings (docs/archive/NATIVE-PORT-PLAN.md §3, §8 step 1).
 *
 * Inputs are BUILDER-LEVEL, not city-exact: each building's footprint (ring + courts) and each area's ring from a bake's v3
 * tiles, drawn at a fixed y with a fixed tint — what the caps see, without the city.ts call site around them.
 *
 *   npx vite-node runtime/golden/caps.ts -- [city=cite-mini] [max=600] [out=runtime/golden/out/caps.txt]
 *
 * Output is plain text the C++ test reads with strtod (JS number→string round-trips exactly):
 *   case <fn> <nRings> <y> <tint r g b> <kind> <uvScale> <maxEdge|0>
 *   ring <n> x z x z …            (nRings lines)
 *   P <n> …  N <n> …  U <n> …  C <n> …  I <n> …   (the MeshBuilder streams after the call, fresh builder per case)
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { MeshBuilder, capPolygon, capPolygonWithHoles } from '../../src/render/buildings.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini')
const MAX = +arg('max', '600')
const OUT = arg('out', 'runtime/golden/out/caps.txt')
/** tunables: the fixed draw parameters, and the maxEdge used on every Nth case */
const Y = 37.25, TINT: [number, number, number] = [0.8, 0.7, 0.6], KIND = 1, UVS = 2.4, MAX_EDGE = 6, SUBDIV_EVERY = 3

const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
type R = { x: number; z: number }[]
const toRing = (flat: number[]): R => { const r: R = []; for (let i = 0; i + 1 < flat.length; i += 2) r.push({ x: flat[i], z: flat[i + 1] }); return r }
const cases: { fn: string; rings: R[]; maxEdge: number }[] = []
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
  for (const b of t.buildings) {
    const rings = [toRing(b.ring), ...(b.holes ?? []).map(toRing)]
    if (rings[0].length < 3) continue
    if (rings.length === 1) cases.push({ fn: 'cap', rings, maxEdge: 0 })
    cases.push({ fn: 'capHoles', rings, maxEdge: cases.length % SUBDIV_EVERY === 0 ? MAX_EDGE : 0 })
  }
  for (const a of t.areas as unknown as { ring?: number[]; holes?: number[][] }[]) {
    if (!a.ring || a.ring.length < 6) continue
    cases.push({ fn: 'capHoles', rings: [toRing(a.ring), ...(a.holes ?? []).map(toRing)], maxEdge: cases.length % SUBDIV_EVERY === 0 ? MAX_EDGE : 0 })
  }
  if (cases.length >= MAX) break
}

const lines: string[] = []
const s = (a: ArrayLike<number>): string => `${a.length} ${Array.from(a).join(' ')}`
for (const c of cases.slice(0, MAX)) {
  const out = new MeshBuilder()
  if (c.fn === 'cap') capPolygon(out, c.rings[0], Y, TINT, KIND, UVS)
  else capPolygonWithHoles(out, c.rings, Y, TINT, KIND, UVS, c.maxEdge || undefined)
  lines.push(`case ${c.fn} ${c.rings.length} ${Y} ${TINT.join(' ')} ${KIND} ${UVS} ${c.maxEdge}`)
  for (const r of c.rings) lines.push(`ring ${r.length} ${r.map((p) => `${p.x} ${p.z}`).join(' ')}`)
  lines.push(`P ${s(out.positions)}`, `N ${s(out.normals)}`, `U ${s(out.uvs)}`, `C ${s(out.colors)}`, `I ${s(out.indices)}`)
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
const holes = cases.filter((c) => c.rings.length > 1).length, sub = cases.filter((c) => c.maxEdge).length
console.log(`${Math.min(MAX, cases.length)} cases (${holes} with holes, ${sub} subdivided) → ${OUT}`)
