/**
 * GOLDEN: runtime/geo/paris_houses.hpp <- src/render/paris-houses.ts (parisHousesLayer.build -> drawHouse), run on every tile of a bake that has a
 * `parishouse` building of its own.
 *
 *   npx vite-node runtime/golden/paris-houses.ts -- [city=versailles-mini] [out=runtime/golden/out/houses-<city>.jsonl] [full=1]
 *
 * paris-houses.ts is imported as is (drawHouse is exported); the layer's build() is mirrored here up to its Babylon tail (the house filter, `others`,
 * `streets`, the per-house try). The terrain is a fixed analytic function (HEIGHT below, also in the C++ test).
 * One JSON object per tile: { tile, houses, hv:[vertex count after each house], nv, ni, sums:{P,N,U,C,I}, mesh? }
 * (sums position-weighted; mesh {P,N,U,C,I} in full when full=1, or always for the first 2 tiles).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { unpackPoints } from '../../src/city/package.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { drawHouse, isParisHouse } from '../../src/render/paris-houses.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'versailles-mini'), OUT = arg('out', `runtime/golden/out/houses-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))

/** the terrain both sides use */
const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }

const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const source = new MemoryTiles(map)
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
mkdirSync(dirname(OUT), { recursive: true })
const lines: string[] = []
let nMesh = 0, nHouses = 0, nTris = 0
for (const k of [...map.keys()].sort()) {
  const near = nearOf(source, k, (kk) => map.has(kk))
  if (!near) continue
  // paris-houses.ts:182-189 (the layer's build up to its Babylon tail)
  const houses = near.tile.buildings.filter((b: any) => isParisHouse(b) && (b.minHeight ?? 0) < 2)
  if (houses.length === 0) continue
  const out = new MeshBuilder()
  const others = near.around.buildings.filter((b: any) => (b.minHeight ?? 0) < 2).map((b: any) => ({ id: b.id, ring: unpackPoints(b.ring), house: isParisHouse(b), h: b.height ?? 9 }))
  const streets = near.around.edges.filter((e: any) => !e.foot && !e.park && e.width > 2).map((e: any) => ({ e, pts: unpackPoints(e.points) }))
  const hv: number[] = []
  for (const b of houses) {
    try { drawHouse(out, b, others, streets as any, terrain) } catch { /* a bad outline is one house missing, not a tile */ }
    hv.push(out.positions.length / 3)
  }
  const m = out
  const o: any = { tile: k, houses: houses.length, hv, nv: m.positions.length / 3, ni: m.indices.length }
  o.sums = { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) }
  if (FULL || nMesh++ < 2) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  nHouses += houses.length; nTris += m.indices.length / 3
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles, ${nHouses} houses, ${nTris} triangles -> ${OUT}`)
