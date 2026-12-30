/**
 * GOLDEN: render/buildings.ts buildBuilding end to end (walls, features, arches, caps, roofs, roofscape, weathering channel)
 * on real buildings (docs/archive/NATIVE-PORT-PLAN.md §3).
 *
 * Builder-level inputs, not city-exact (the city.ts call site — terrain foot, looks, street index, deck caps — is workstream B):
 * planFacade(style, id, {levels, height, minHeight, stretch, noShops}, region palettes) as runtime/golden/facade.ts does, the
 * baked roof, the region's roofscape, courts as holes, and a rotating street/arch variant per wall. Ground and wall sinks off.
 *
 *   npx vite-node runtime/golden/building.ts -- [city=cite-mini] [max=800] [out=runtime/golden/out/building.jsonl]
 *
 * One JSON object a line: { id, style, osm, palettes, ring, holes, baseY, roofSpec, roofscape, streets: [StreetFacing|null],
 *   arches: [Arch[]], plan, mesh: {P,N,U,C,I,U2} }   (`plan` as planned, for the C++ to check its own planFacade first)
 */
import { readFileSync, readdirSync, mkdirSync, openSync, writeSync, closeSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { MeshBuilder, buildBuilding, type Arch, type StreetFacing } from '../../src/render/buildings.ts'
import { planFacade, type StyleId } from '../../src/city/facade.ts'
import regions from '../../bakery/lib/city-model/regions.json' with { type: 'json' }

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), MAX = +arg('max', '800'), OUT = arg('out', 'runtime/golden/out/building.jsonl')
/** tunables: street variants per wall, how often a wall carries an arch */
const STREETS: (StreetFacing | null)[] = [null, { rate: 0.3, main: true, rise: 0.1, pavement: 4.5 }, null,
  { rate: 0.1, main: false, rise: -0.2, pavement: null }, { rate: 0, main: false, rise: 0, pavement: 2, alley: true }]
const ARCH_EVERY = 7

const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const atlas = JSON.parse(readFileSync('public/facades/atlas.json', 'utf8'))
const R = regions as unknown as Record<string, { palettes?: Record<string, unknown[]>; roofscape?: unknown }>
const palettes: Record<string, unknown[]> = { ...(R.default.palettes ?? {}), ...(R[index.region]?.palettes ?? {}) }
const roofscape = (R[index.region]?.roofscape ?? R.default.roofscape) as never
type P = { x: number; z: number }
const toRing = (f: number[]): P[] => { const r: P[] = []; for (let i = 0; i + 1 < f.length; i += 2) r.push({ x: f[i], z: f[i + 1] }); return r }

mkdirSync(dirname(OUT), { recursive: true })
const fd = openSync(OUT, 'w')
let n = 0, written = 0
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
  for (const b of t.buildings) {
    if (n >= MAX) break
    const k = n++
    const ring = toRing(b.ring), holes = (b.holes ?? []).map(toRing)
    if (ring.length < 3) continue
    const osm = { levels: b.levels, height: b.height, minHeight: b.minHeight, stretch: b.stretch, noShops: b.noShops }
    const pal = b.palette ? [b.palette] : palettes[b.style]
    const plan = planFacade(b.style as StyleId, b.id, osm, pal as never)
    const baseY = b.baseY ?? 0
    const roofSpec = { shape: b.roof, height: b.roofHeight, direction: b.roofDirection, colour: b.roofColour }
    const streets = ring.map((_, i) => STREETS[(k + i) % STREETS.length])
    const arches: Arch[][] = ring.map((p, i) => {
      if ((k + i) % ARCH_EVERY !== 3) return []
      const q = ring[(i + 1) % ring.length], len = Math.hypot(q.x - p.x, q.z - p.z)
      return len > 8 ? [{ t: len / 2, half: 1.8, top: 4.2 }] : []
    })
    const out = new MeshBuilder()
    buildBuilding(out, ring, plan, atlas, b.id, baseY, roofSpec, roofscape, (i) => streets[i], holes, (i) => arches[i])
    written++
    writeSync(fd, JSON.stringify({ id: b.id, style: b.style, osm, palettes: pal ?? null, ring, holes, baseY, roofSpec, roofscape, streets, arches, plan,
      mesh: { P: out.positions, N: out.normals, U: out.uvs, C: out.colors, I: out.indices, U2: out.uvs2 } }) + '\n')
  }
  if (n >= MAX) break
}
closeSync(fd)
console.log(`${written} buildings → ${OUT}`)
