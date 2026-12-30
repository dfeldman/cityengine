/**
 * GOLDEN: the FLOWER_GARDENS wiring of GardenTiles (src/render/garden.ts:445-515 constructor, flatsIn, plant 814-844) against
 * runtime/geo/garden_tiles.hpp + garden_plant.hpp. A synthetic PackedGarden is laid out INSIDE each FLOWER_GARDENS ring (a narrow bed,
 * a wide bed, a small lawn, a big lawn, a rimmed bed), plus a bed and a lawn outside every ring, with a Projection at (48.86, 2.28).
 *
 *   npx vite-node runtime/golden/garden-roses.ts -- [out=runtime/golden/out/garden-roses.jsonl]
 *
 * One line: { k:'garden', origin, garden, tiles:[{tx,tz,flats:[{ring,kind}],mesh:{P,N,U,C,I}}] }
 */
import { writeFileSync } from 'node:fs'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { GardenTiles } from '../../src/render/garden.ts'
import { Projection } from '../../src/city/geo.ts'
import { FLOWER_GARDENS } from '../../src/render/flower-gardens.ts'
import { insideRing } from '../../src/render/roses.ts'

const OUT = process.argv.find((a) => a.startsWith('out='))?.slice(4) ?? 'runtime/golden/out/garden-roses.jsonl'
const origin = { lat: 48.86, lon: 2.28 }
const proj = new Projection(origin)
const TILE = 200
type Pt = { x: number; z: number }
const rect = (c: Pt, w: number, d: number, rot: number): Pt[] => {
  const co = Math.cos(rot), si = Math.sin(rot)
  return [[-w, -d], [w, -d], [w, d], [-w, d]].map(([a, b]) => ({ x: c.x + (a * co - b * si) / 2, z: c.z + (a * si + b * co) / 2 }))
}
const flat = (r: Pt[]): number[] => r.flatMap((p) => [p.x, p.z])

const flats: { ring: number[]; kind: string; rim?: true }[] = []
const topiary: number[] = []
let n = 0
for (const g of FLOWER_GARDENS) {
  const local = g.ring.map(([lat, lon]) => proj.toLocal({ lat, lon }))
  const cx = local.reduce((s, p) => s + p.x, 0) / local.length, cz = local.reduce((s, p) => s + p.z, 0) / local.length
  // (candidate centres: each vertex pulled toward the centroid, kept where the whole bed stays inside)
  const cands = local.flatMap((p) => [0.3, 0.5, 0.7].map((t) => ({ x: p.x + (cx - p.x) * t, z: p.z + (cz - p.z) * t }))).filter((c) => rect(c, 3, 3, 0).every((q) => insideRing(local, q.x, q.z)))
  const shapes: [number, number, string, boolean][] = [[2, 10, 'bed', false], [8, 8, 'bed', true], [5, 4, 'lawn', false], [11, 9, 'lawn', false]]
  shapes.forEach(([w, d, kind, rim], i) => {
    const c = cands[(i * 7 + n) % Math.max(1, cands.length)]
    if (!c) return
    flats.push({ ring: flat(rect(c, w, d, 0.3 * (i + 1))), kind, ...(rim ? { rim: true as const } : {}) })
  })
  flats.push({ ring: flat(local), kind: 'gravel' })
  n++
}
// outside every ring: an ordinary bed, a lawn, a rimmed bed; topiary and a yew
const far = proj.toLocal({ lat: 48.8625, lon: 2.285 })
flats.push({ ring: flat(rect(far, 7, 5, 0.2)), kind: 'bed' }, { ring: flat(rect({ x: far.x + 30, z: far.z }, 9, 9, 0)), kind: 'lawn' }, { ring: flat(rect({ x: far.x, z: far.z + 30 }, 6, 6, 0.5)), kind: 'bed', rim: true })
topiary.push(far.x + 5, far.z + 40, 1.4, 0, far.x + 8, far.z + 40, 1.0, 1)
const garden = { hedges: [], flats, topiary, formal: [] }

const gt = new GardenTiles(garden as never, TILE, proj)
const keys = new Set<string>()
for (const f of flats) {
  const xs = [], zs = []
  for (let i = 0; i < f.ring.length; i += 2) { xs.push(f.ring[i]); zs.push(f.ring[i + 1]) }
  for (let tz = Math.floor(Math.min(...zs) / TILE); tz <= Math.floor(Math.max(...zs) / TILE); tz++) for (let tx = Math.floor(Math.min(...xs) / TILE); tx <= Math.floor(Math.max(...xs) / TILE); tx++) keys.add(`${tx},${tz}`)
}
const tiles = [...keys].map((k) => {
  const [tx, tz] = k.split(',').map(Number)
  const m = new MeshBuilder()
  gt.plant(m, tx, tz)
  return { tx, tz, flats: gt.flatsIn(tx, tz), mesh: { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices } }
})
writeFileSync(OUT, JSON.stringify({ k: 'garden', origin, garden, tiles }) + '\n')
console.log(`${tiles.length} tiles, ${flats.length} flats, ${tiles.reduce((s, t) => s + t.mesh.I.length / 3, 0)} triangles -> ${OUT}`)
