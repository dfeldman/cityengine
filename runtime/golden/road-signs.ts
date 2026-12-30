/**
 * GOLDEN: runtime/geo/road_signs.hpp <- src/render/road-signs.ts (RoadSigns.build), run on every tile that has its 3x3 neighbourhood.
 *
 *   npx vite-node runtime/golden/road-signs.ts -- [city=cite-mini] [out=runtime/golden/out/road-signs-<city>.jsonl] [full=1]
 *
 * road-signs.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): the FaceAtlas (a Babylon DynamicTexture painted by the canvas) is
 * replaced by the uv rects of runtime/assets/roadsigns/<catalogue>.json (the same layout, baked by runtime/tools/road-signs-atlas.mjs), and the Babylon tail (`new Mesh`) by
 * a hook that hands back the MeshBuilder. Stand-ins both sides share: the terrain is the analytic HEIGHT below; the traffic sim's lit junctions are `id % 6 === 0` (all
 * decided); no park. The street graph is the game's map graph (mapEdges over every tile, in key order, addEdges) and the control the real sim/signals.ts Signals.
 * One JSON object per tile: { tile, count:{why:n}, posts:[[x,z,why,face]], nv, ni, sums:{P,N,U,C,I}, mesh? } (sums position-weighted; mesh in full for the first 2 tiles, or all with full=1).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { setHandOrigin } from '../../src/city/hand-looks.ts'
import { region as regionOf } from '../../src/city/region.ts'
import { mapEdges } from '../../src/city/ridefile.ts'
import { addEdges, type CityGraph } from '../../src/city/graph.ts'
import { Signals } from '../../src/sim/signals.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/road-signs-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
if (index.origin) setHandOrigin(index.origin)

// ---- the patched mirror of render/road-signs.ts
let src = readFileSync('src/render/road-signs.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = 'if (out.triangles === 0) return []'
const atlasLine = 'this.atlas = new FaceAtlas(scene, cat)'
if (!src.includes(hook) || !src.includes(atlasLine)) throw new Error('road-signs.ts changed: hook lines not found')
src = src.replace(hook, ';(globalThis as any).__rsLast = { out }\n    return []').replace(atlasLine, 'this.atlas = (globalThis as any).__rsAtlas(cat)')
const patched = resolve(dirname(OUT), 'road-signs-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const R: any = await import(patched)

const reg: any = regionOf(index.region)
if (!reg.roadSigns) { writeFileSync(OUT, ''); console.log(`${CITY}: region ${index.region} has no road signs`); process.exit(0) }
const baked = JSON.parse(readFileSync(`runtime/assets/roadsigns/${reg.roadSigns.catalogue}.json`, 'utf8'))
;(globalThis as any).__rsAtlas = (cat: any) => {
  const front = new Map<string, any>(), back = new Map<string, any>()
  for (const f of baked.faces) {
    front.set(f.id, { u0: f.front[0], v0: f.front[1], u1: f.front[2], v1: f.front[3] })
    back.set(f.id, { u0: f.back[0], v0: f.back[1], u1: f.back[2], v1: f.back[3] })
  }
  if (baked.faces.length !== cat.faces.length) throw new Error('baked atlas is stale: run node runtime/tools/road-signs-atlas.mjs')
  return { front, back, pole: { u0: baked.poleUV[0], v0: baked.poleUV[1], u1: baked.poleUV[0], v1: baked.poleUV[1] }, mat: null }
}

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }
const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const keys = [...map.keys()].sort()
const graph: CityGraph = { nodes: new Map(), edges: new Map() }
for (const k of keys) addEdges(graph, mapEdges(map.get(k).edges, terrain))
const signals = new Signals(graph, (id) => id % 6 === 0, () => true)
const rs = new R.RoadSigns(null, reg, terrain, graph, (id: number) => signals.control(id), () => false)
const source = new MemoryTiles(map)
const T: number = index.tile
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
let nMesh = 0
for (const k of keys) {
  const near = nearOf(source, k, (kk) => map.has(kk))
  if (!near) continue
  const [tx, tz] = k.split(',').map(Number)
  const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
  const before = rs.posts.length
  ;(globalThis as any).__rsLast = null
  rs.build(near, rect)
  const last = (globalThis as any).__rsLast
  const o: any = { tile: k, count: rs.counts.get(k), posts: rs.posts.slice(before) }
  if (last && last.out.triangles > 0) {
    const m = last.out
    o.nv = m.positions.length / 3; o.ni = m.indices.length
    o.sums = { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) }
    if (FULL || nMesh++ < 2) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  }
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles, ${rs.posts.length} posts -> ${OUT}`)
