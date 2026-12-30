/**
 * GOLDEN: runtime/geo/building_ivy.hpp <- src/render/building-ivy.ts (hasIvy, buildingIvy) and src/render/landmarks/ivy.ts (ivyWall).
 *
 *   npx vite-node runtime/golden/building-ivy.ts -- [city=paris-centre] [mult=8] [out=runtime/golden/out/building-ivy-<city>.jsonl] [full=1]
 *
 * building-ivy.ts is a MIRROR run from a patched copy (src/ untouched): `?ivy=N` (the multiplier) comes from the `mult` argument, which the first line of the file records,
 * so a sparse city still has walls to check. The buildings are the city's real ones (id, ring, style); the things buildingIvy asks the city for are fixed analytic functions
 * (also in the C++ test): groundAt = HEIGHT, streetOf = (id + 7 i) % 3 == 0, clear = sin(3.1 x + 1.7 z) > -0.8, height = 6 + id % 13, noShops = id even, foot y = 2.16.
 * One JSON per tile with ivy: { tile, n (buildings with ivy), nv, ni, sums:{P,N,U,C,I}, mesh? }; the last line `picks` runs the six IVY_PICKS ids over the first tile's first ring.
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'paris-centre'), MULT = Number(arg('mult', '8')), OUT = arg('out', `runtime/golden/out/building-ivy-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))

let src = readFileSync('src/render/building-ivy.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = "const MULT = PARAM === null ? 1 : Number(PARAM) || 0"
if (!src.includes(hook)) throw new Error('building-ivy.ts changed: MULT line not found')
src = src.replace(hook, `const MULT = ${MULT}`)
const patched = resolve(dirname(OUT), 'building-ivy-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const I: any = await import(patched)
const { MeshBuilder } = await import(`${root}/src/render/buildings.ts`)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const clear = (x: number, z: number): boolean => Math.sin(3.1 * x + 1.7 * z) > -0.8
const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const ringOf = (flat: number[]) => { const r = []; for (let i = 0; i < flat.length; i += 2) r.push({ x: flat[i], z: flat[i + 1] }); return r }
const run = (out: any, b: any, id: number, style: string, ring: any[]): void => {
  I.buildingIvy(out, id, style, ring, 2.16, 6 + (id % 13), id % 2 === 0, (i: number) => (id + 7 * i) % 3 === 0, HEIGHT, clear)
}
const lines: string[] = [JSON.stringify({ mult: MULT })]
let nMesh = 0, first: any = null
for (const k of [...map.keys()].sort()) {
  const t = map.get(k)
  const out = new MeshBuilder()
  let n = 0
  for (const b of t.buildings) {
    if (b.ring.length < 6) continue
    if (!I.hasIvy(b.id, b.style)) continue
    const ring = ringOf(b.ring)
    if (!first) first = ring
    const t0 = out.indices.length
    run(out, b, b.id, b.style, ring)
    if (out.indices.length > t0) n++
  }
  if (!out.indices.length) continue
  const o: any = { tile: k, n, nv: out.positions.length / 3, ni: out.indices.length, sums: { P: wsum(out.positions), N: wsum(out.normals), U: wsum(out.uvs), C: wsum(out.colors), I: wsum(out.indices) } }
  if (FULL || nMesh++ < 2) o.mesh = { P: out.positions, N: out.normals, U: out.uvs, C: out.colors, I: out.indices }
  lines.push(JSON.stringify(o))
}
// the picks, over a fixed ring
const pk = new MeshBuilder()
for (const id of Object.keys(I.IVY_PICKS).map(Number)) run(pk, null, id, 'brick', first)
lines.push(JSON.stringify({ tile: 'picks', n: Object.keys(I.IVY_PICKS).length, nv: pk.positions.length / 3, ni: pk.indices.length, sums: { P: wsum(pk.positions), N: wsum(pk.normals), U: wsum(pk.uvs), C: wsum(pk.colors), I: wsum(pk.indices) }, mesh: { P: pk.positions, N: pk.normals, U: pk.uvs, C: pk.colors, I: pk.indices } }))
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length - 2} tiles with ivy -> ${OUT}`)
