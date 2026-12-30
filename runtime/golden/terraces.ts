/**
 * GOLDEN: runtime/geo/terraces.hpp <- src/render/terraces.ts (buildTerraces), run on every tile of a bake that has a food POI with a street-facing wall.
 *
 *   npx vite-node runtime/golden/terraces.ts -- [city=cite-mini] [out=runtime/golden/out/terraces-<city>.jsonl] [full=1]
 *
 * terraces.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): the Babylon tail (`new Mesh`, cartoonMaterial) is replaced by a hook that
 * hands back the MeshBuilder. The scene has no meshes (the ground sampler then answers terrain.heightAt + 0.15, the TS's own fallback, which the C++ side's `ground` is)
 * and the terrain is the fixed analytic HEIGHT below (also in the C++ test).
 * One JSON object per tile: { tile, n, seats:[[x,y,z,yaw]], nv, ni, sums:{P,N,U,C,I}, mesh? } (sums position-weighted so a reordered vertex or index shows).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/terraces-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))

let src = readFileSync('src/render/terraces.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = 'if (n === 0) return null'
if (!src.includes(hook)) throw new Error('terraces.ts changed: hook line not found')
src = src.replace(hook, '(globalThis as any).__terLast = { out, n }\n  return null')
const patched = resolve(dirname(OUT), 'terraces-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const A: any = await import(patched)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }
const scene: any = { meshes: [] }

const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const source = new MemoryTiles(map)
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
let nMesh = 0
for (const k of [...map.keys()].sort()) {
  const near = nearOf(source, k, (kk) => map.has(kk))
  if (!near) continue
  if (!near.tile.pois.some((p: any) => p.kind === 'food')) continue
  ;(globalThis as any).__terLast = null
  const seats: any[] = []
  A.buildTerraces(scene, { edges: near.around.edges, buildings: near.around.buildings, pois: near.tile.pois }, terrain, `terraces:${k}`, seats)
  const last = (globalThis as any).__terLast
  const m = last.out
  const o: any = { tile: k, n: last.n, seats: seats.map((s) => [s.x, s.y, s.z, s.yaw]), nv: m.positions.length / 3, ni: m.indices.length }
  o.sums = { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) }
  if (last.n > 0 && (FULL || nMesh++ < 2)) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with food POIs -> ${OUT}`)
