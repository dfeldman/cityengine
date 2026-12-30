/**
 * GOLDEN: runtime/geo/moored.hpp + runtime/geo/boats.hpp <- src/render/{moored,boats}.ts, render/paris/{moored,named-boats}.ts, render/sf/moored.ts.
 *
 *   npx vite-node runtime/golden/boats.ts -- [city=seine-centre-mini] [out=runtime/golden/out/boats-<city>.jsonl]
 *
 * Writes two files:
 *  boats-builders.jsonl   every builder (Paris kinds, SF kinds, the named boats) over a few sizes and seeds: deck height, vertex / index counts, weighted sums
 *                         ({P,N,U,C,I}), and the whole mesh for the first of each; plus the name -> named-boat index table and kindOf over a size grid.
 *  boats-<city>.jsonl     the layer (boats.ts boatsLayer.build, a MIRROR run from a patched copy, src/ untouched: its Babylon tail is replaced by a hook)
 *                         for every tile of the bake that has boats or hand boats: { tile, nv, ni, sums, mesh? } over an analytic terrain (HEIGHT below, also in the C++ test).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { Projection } from '../../src/city/geo.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { MOORED, MOORED_SIZES } from '../../src/render/paris/moored.ts'
import { NAMED_BOATS, namedBoat } from '../../src/render/paris/named-boats.ts'
import { SF_MOORED, SF_SIZES, SF_BOATS } from '../../src/render/sf/moored.ts'
import PARIS_HAND_BOATS from '../../src/render/paris/hand-boats.json'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'seine-centre-mini'), OUT = arg('out', `runtime/golden/out/boats-${CITY}.jsonl`)
const root = resolve('.')
mkdirSync(dirname(OUT), { recursive: true })
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const sums = (m: MeshBuilder) => ({ P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) })
const meshOf = (m: MeshBuilder) => ({ P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices })

// ---- builders ----
{
  const lines: string[] = []
  const seeds = [1, 7, 42, 1234, 98765, 7001, 7132, 618752764, 1197724247, 233604300]
  const run = (lib: string, kind: string, b: (o: MeshBuilder, L: number, B: number, s: number) => number, sz: { L: [number, number]; B: number } | { L0: number }): void => {
    const s0 = sz as { L: [number, number]; B: number }
    const Ls = [s0.L[0], (s0.L[0] + s0.L[1]) / 2, s0.L[1]]
    let first = true
    for (const L of Ls) for (const B of [s0.B, s0.B * 1.3]) for (const seed of seeds) {
      const m = new MeshBuilder()
      const deck = b(m, L, B, seed)
      const o: any = { lib, kind, L, B, seed, deck, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m) }
      if (first) { o.mesh = meshOf(m); first = false }
      lines.push(JSON.stringify(o))
    }
  }
  for (const k of Object.keys(MOORED)) run('paris', k, (MOORED as any)[k], (MOORED_SIZES as any)[k])
  for (const k of Object.keys(SF_MOORED)) run('sf', k, (SF_MOORED as any)[k], (SF_SIZES as any)[k])
  // the named boats: fitted to their own footprint, sizes from the research note
  NAMED_BOATS.forEach((n, i) => {
    if (!n.build) return
    const sizes: [number, number][] = [[41, 7.6], [70, 8], [40, 10.5], [25, 7], [82, 20], [40, 11.4], [108, 16.7], [20, 8], [12, 6]]
    let first = true
    for (const [L, B] of sizes) for (const seed of [3, 99, 1234]) {
      const m = new MeshBuilder()
      const deck = n.build(m, L, B, seed)
      const o: any = { lib: 'named', kind: String(i), L, B, seed, deck, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m) }
      if (first) { o.mesh = meshOf(m); first = false }
      lines.push(JSON.stringify(o))
    }
  })
  // name -> named-boat index (-1 none), including accented capitals
  const names = ['Joséphine Baker', 'JOSÉPHINE BAKER', 'Batofar', 'Le Bateau Phare', 'Asile Flottant', 'Louise-Catherine', 'Petit Bain', 'Le Petit Bain', 'Dame de Canton', 'Off Paris Seine', 'Fluctuart',
    'Annette K', 'Brigade fluviale', 'Centre de Secours La Monnaie', "L'île aux oiseaux", "L'ÎLE PRAIRIE", 'La Seine', 'Bateaux-Mouches', 'Bateaux Parisiens', 'Vedettes du Pont Neuf', 'Rosa Bonheur', 'PÉNICHE Marcounet',
    'Péniche', 'Café Barge', 'Ponton Concorde', 'Bateau Ivre', 'Le Flow', 'Mazette', 'El Alamein', 'Pelican', 'Pélican', 'Houseboat', 'Taj Mahal', 'Quai de la photo']
  lines.push(JSON.stringify({ names: names.map((n) => { const x = namedBoat(n); return [n, x ? NAMED_BOATS.indexOf(x) : -1] }) }))
  writeFileSync(resolve(dirname(OUT), 'boats-builders.jsonl'), lines.join('\n') + '\n')
  console.log(`${lines.length} builder lines`)
}

// ---- the layer: the patched mirror of render/boats.ts ----
let src = readFileSync('src/render/boats.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = 'if (out.triangles === 0) return []'
if (!src.includes(hook)) throw new Error('boats.ts changed: hook line not found')
src = src.replace(hook, "(globalThis as any).__boatLast = { out }\n      return []")
const patched = resolve(dirname(OUT), 'boats-mirror.ts')
writeFileSync(patched, src)
const B: any = await import(patched)

const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const region: string = index.region
const proj = new Projection(index.origin)
const lib = region === 'paris' ? B.PARIS_BOATS : SF_BOATS
const hand = region === 'paris' ? (PARIS_HAND_BOATS as any[]).flatMap((t: any, i: number) => t.boats.map((h: any, j: number) => {
  const a = proj.toLocal({ lat: h.a[0], lon: h.a[1] }), b = proj.toLocal({ lat: h.b[0], lon: h.b[1] })
  return { ax: a.x, az: a.z, bx: b.x, bz: b.z, w: h.w, kind: h.kind, seed: 7001 + i * 131 + j * 17 }
})) : []
/** the terrain both sides use: the water's own level (the Seine lies near -6 m in the Paris bakes) + 0.3..5.6 m, so the quay stands in the hut window */
const LEVEL0 = Number(arg('level0', '-6'))
const HEIGHT = (x: number, z: number): number => LEVEL0 + 0.3 + 2.65 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1) * 2
const terrain: any = { heightAt: HEIGHT }
const layer = B.boatsLayer(null, terrain, lib, hand)

const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const source = new MemoryTiles(map)
const T: number = index.tile
const lines: string[] = []
let nMesh = 0
for (const k of [...map.keys()].sort()) {
  const near = nearOf(source, k, (kk) => map.has(kk))
  if (!near) continue
  const [tx, tz] = k.split(',').map(Number)
  const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
  ;(globalThis as any).__boatLast = null
  layer.build(near, rect)
  const last = (globalThis as any).__boatLast
  if (!last) continue
  const m = last.out as MeshBuilder
  const o: any = { tile: k, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m) }
  if (nMesh++ < 2) o.mesh = meshOf(m)
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with boats -> ${OUT} (level0=${LEVEL0})`)
