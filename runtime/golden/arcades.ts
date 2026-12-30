/**
 * GOLDEN: runtime/geo/arcades.hpp <- src/render/arcades.ts (buildArcades, frontArcade) and src/city/arcade-fronts.ts (findArcades, straightWalls),
 * run on every tile of a bake that has an arcaded strip in its 3x3 neighbourhood.
 *
 *   npx vite-node runtime/golden/arcades.ts -- [city=louvre-mini] [out=runtime/golden/out/arcades-<city>.jsonl] [full=1]
 *
 * arcades.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): its Babylon tail (`new Mesh`, cartoonMaterial) is
 * replaced by a hook that hands back the MeshBuilder and the lantern lights. The terrain is a fixed analytic function (HEIGHT below, also in the C++ test): the
 * arcades read only terrain.heightAt, and the real ground varies on a scale the strips' baseY already carries.
 * One JSON object per tile: { tile, fronts:[{id, under, fronts:[{a,b,n,raise,depth,footAt,end}]}], stats, lights:[[x,z,h,r]], nv, ni, sums:{P,N,U,C,I}, mesh? }
 * (sums: position-weighted so a reordered vertex or index shows; mesh {P,N,U,C,I} in full when full=1, or always for the first 2 tiles).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { findArcades } from '../../src/city/arcade-fronts.ts'
import { setHandOrigin } from '../../src/city/hand-looks.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'louvre-mini'), OUT = arg('out', `runtime/golden/out/arcades-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
if (index.origin) setHandOrigin(index.origin)

// ---- the patched mirror of render/arcades.ts
let src = readFileSync('src/render/arcades.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = "if (!drew || out.triangles === 0) return []"
if (!src.includes(hook)) throw new Error('arcades.ts changed: hook line not found')
src = src.replace(hook, "(globalThis as any).__arcLast = { out, lights, drew }\n  return []")
const patched = resolve(dirname(OUT), 'arcades-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const A: any = await import(patched)

/** the terrain both sides use */
const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }

const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const source = new MemoryTiles(map)
const T: number = index.tile
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
let nMesh = 0
for (const k of [...map.keys()].sort()) {
  const near = nearOf(source, k, (kk) => map.has(kk))
  if (!near) continue
  const found = findArcades(near.around.buildings, near.around.edges)
  if (found.length === 0) continue
  const [tx, tz] = k.split(',').map(Number)
  const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
  const S = A.ARCADE_STATS
  S.arcades = 0; S.piers = 0; S.dropped = 0; S.slid = 0; S.lanterns = 0; S.minClear = Infinity; S.triangles = 0
  ;(globalThis as any).__arcLast = null
  A.buildArcades(null, near.around, terrain, index.region, rect, `arcades:${k}`)
  const last = (globalThis as any).__arcLast
  const o: any = {
    tile: k,
    fronts: found.map((a) => ({ id: a.id, under: a.under, fronts: a.fronts.map((f) => ({ a: [f.a.x, f.a.z], b: [f.b.x, f.b.z], n: [f.n.x, f.n.z], raise: f.raise, depth: f.depth, footAt: f.footAt, end: f.end })) })),
    stats: { arcades: S.arcades, piers: S.piers, dropped: S.dropped, slid: S.slid, lanterns: S.lanterns, minClear: S.minClear },
    drew: !!(last && last.drew && last.out.triangles > 0),
  }
  if (o.drew) {
    const m = last.out
    o.lights = last.lights.map((l: any) => [l.x, l.z, l.h, l.r])
    o.nv = m.positions.length / 3; o.ni = m.indices.length
    o.sums = { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) }
    if (FULL || nMesh++ < 2) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  }
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with arcades -> ${OUT}`)
