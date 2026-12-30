/**
 * GOLDEN: runtime/geo/street_mosaics.hpp <- src/render/street-mosaics.ts StreetMosaics.build (town-hall, mapped and paved-square pieces on every tile of a bake).
 *
 *   npx vite-node runtime/golden/street-mosaics.ts -- [city=paris-centre] [out=runtime/golden/out/street-mosaics-<city>.jsonl] [full=1]
 *
 * street-mosaics.ts is a MIRROR run from a patched copy (src/ untouched): the constructor (a DynamicTexture, an Effect) is bypassed by building the object with the fields build() reads
 * (the atlas UVs come from runtime/assets/mosaics/atlas.json, tools/mosaics-atlas.mjs; `given` is the constructor's own row projection), and `new Mesh` at the end is a hook handing back the MeshBuilder.
 * The terrain is a fixed analytic HEIGHT (also in the C++ test). One JSON per tile with a piece: { tile, spots:[[x,z,design,why,size,angle]], nv, ni, sums:{P,N,U,C,I}, mesh? }.
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { Projection } from '../../src/city/geo.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'paris-centre'), OUT = arg('out', `runtime/golden/out/street-mosaics-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))

let src = readFileSync('src/render/street-mosaics.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = "const m = new Mesh(`mosaics:${near.key}`, this.scene)"
if (!src.includes(hook)) throw new Error('street-mosaics.ts changed: hook line not found')
src = src.replace(hook, '(globalThis as any).__mosLast = out; return []\n    const m = new Mesh(`mosaics:${near.key}`, this.scene)')
const patched = resolve(dirname(OUT), 'street-mosaics-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const S: any = await import(patched)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const atlas = JSON.parse(readFileSync('runtime/assets/mosaics/atlas.json', 'utf8'))
const data = JSON.parse(readFileSync('runtime/data/cities/paris-centre/places/street-mosaics.json', 'utf8'))
const proj = new Projection(index.origin)
const m: any = Object.create(S.StreetMosaics.prototype)
m.why = {}; m.samples = []; m.terrain = { heightAt: HEIGHT }
m.names = atlas.names; m.uv = new Map(Object.entries(atlas.uv))
m.given = data.rows.filter((r: number[]) => r[4] === 1).map((r: number[]) => {
  const p = proj.toLocal({ lat: r[0], lon: r[1] })
  return { x: p.x, z: p.z, design: data.designs[r[2]], size: r[3], hall: r[6] === 1, id: r[5] }
})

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
  const [tx, tz] = k.split(',').map(Number)
  const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
  ;(globalThis as any).__mosLast = null
  m.samples.length = 0
  m.build(near, rect)
  const out = (globalThis as any).__mosLast
  if (!out || !out.indices.length) continue
  const o: any = { tile: k, nv: out.positions.length / 3, ni: out.indices.length, sums: { P: wsum(out.positions), N: wsum(out.normals), U: wsum(out.uvs), C: wsum(out.colors), I: wsum(out.indices) } }
  if (FULL || nMesh++ < 2) o.mesh = { P: out.positions, N: out.normals, U: out.uvs, C: out.colors, I: out.indices }
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with mosaics -> ${OUT}`)
