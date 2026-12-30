/**
 * GOLDEN: runtime/geo/signs.hpp <- src/render/signs.ts (Signs.build: fascias, invented names, hanging blades, corner plaques / street blades,
 * wayfinding panels, landmark plates) with src/render/sign-slots.ts and src/city/shopnames.ts, run on every tile of a bake (or a window of it).
 *
 *   npx vite-node runtime/golden/signs.ts -- [city=cite-mini] [out=runtime/golden/out/signs-<city>.jsonl] [win=tx,tz,r] [full=1]
 *
 * signs.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): Babylon (DynamicTexture, ShaderMaterial, Mesh),
 * city.ts (DRAWN_WALLS) and shop-interiors.ts are stubbed; PageOut.meshes hands back each page's MeshBuilder. Inputs both sides rebuild the same way:
 *  - terrain: the analytic HEIGHT below (also in the C++ test);
 *  - DRAWN_WALLS: each building's walls recorded by the real recordWalls + buildBuilding, built on first use with planFacade(style, id, {levels, height,
 *    minHeight, noShops}, region palettes) — the plan signs.ts planOf makes — at HEIGHT(ring[0]) + 0.16, a rotating street variant (awnings) and arch per
 *    wall; every building whose |id| % 13 === 5 has none (a landmark's, a suburban house's: `unrecorded`);
 *  - junctions: game.ts:1250 over the bake's ride graph (decodeRide), compared by the test with its own;
 *  - destinations (wayfinding) and the Chinatown rings: emitted here (stations.ts, region shopDistricts projected), read by the test;
 *  - atlases shared across tiles, each tile released three tiles later (the cells' free lists are exercised).
 * Line 1: { head: { tiles, junctions, destinations, districts } }; then one line a tile: { tile, counts, hung, meshes: [{name, nv, ni, sums, mesh?}] };
 * last line: { walls: { id: DrawnWall[] } } for every building asked for.
 */
import { readFileSync, readdirSync, existsSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { region } from '../../src/city/region.ts'
import { Projection } from '../../src/city/geo.ts'
import { decodeRide, type RideSide } from '../../src/city/ridebin.ts'
import { rideExits } from '../../src/city/ridegraph.ts'
import { departureBearing } from '../../src/city/graph.ts'
import { stationsFor } from '../../src/game/stations.ts'
import { MeshBuilder, buildBuilding, recordWalls, setWallGround, type DrawnWall } from '../../src/render/buildings.ts'
import { planFacade } from '../../src/city/facade.ts'
import { unpackPoints } from '../../src/city/package.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/signs-${CITY}.jsonl`), FULL = arg('full', '0') === '1', WIN = arg('win', '')
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const reg = region(index.region)

// ---- the patched mirror of render/signs.ts
let src = readFileSync('src/render/signs.ts', 'utf8')
const rep = (a: string, b: string): void => { if (!src.includes(a)) throw new Error(`signs.ts changed: "${a}" not found`); src = src.replace(a, b) }
rep(`import { Constants } from '@babylonjs/core/Engines/constants'`, `const Constants = { LEQUAL: 515 }`)
rep(`import { LOOKS_ON, lookFor } from '../city/appearance.ts'`, `const LOOKS_ON = false; const lookFor = (..._a: any[]): any => null`)
rep(`import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'`, `const __ctx: any = new Proxy({}, { get: (_t, p) => p === 'measureText' ? () => ({ width: 0 }) : () => {}, set: () => true })
class DynamicTexture { hasAlpha = false; constructor(..._a: any[]) {} getContext(): any { return __ctx } update(): void {} }`)
rep(`import { Effect } from '@babylonjs/core/Materials/effect'`, `const Effect: any = { ShadersStore: {} }`)
rep(`import { Mesh } from '@babylonjs/core/Meshes/mesh'`, `class Mesh { material: any = null; renderingGroupId = 0; isPickable = true; alwaysSelectAsActiveMesh = true; constructor(..._a: any[]) {} }`)
rep(`import { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'`, `class ShaderMaterial { backFaceCulling = true; depthFunction = 0; zOffset = 0; zOffsetUnits = 0; constructor(..._a: any[]) {} setTexture(): void {} setColor3(): void {} setFloat(): void {} }`)
rep(`import { DAYLIGHT, NIGHT } from './facade-material.ts'`, `const DAYLIGHT: any = { fogColour: null, fogDensity: 0 }; const NIGHT = 0`)
rep(`import { Terrain } from '../city/terrain.ts'`, `type Terrain = any`)
rep(`import { DRAWN_WALLS, onSurface } from './city.ts'`, `const DRAWN_WALLS: any = (globalThis as any).__DRAWN; import { onSurface } from '../city/package.ts'`)
rep(`import type { TileLayer } from './city.ts'`, `type TileLayer = any`)
rep(`import { dropShopFronts, registerShopFront, shopFrontsChanged } from './shop-interiors.ts'`, `const dropShopFronts = (..._a: any[]): void => {}; const registerShopFront = (..._a: any[]): void => {}; const shopFrontsChanged = (): void => {}`)
rep(`b.toVertexData().applyToMesh(m)`, `;(globalThis as any).__signOut.push({ name: \`\${name}:\${page}\`, b })`)
rep(`const pr = projectingSigns(this.scene, this.words, k, hung, this.probe)`, `;(globalThis as any).__hung = hung\n    const pr = projectingSigns(this.scene, this.words, k, hung, this.probe)`)
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const patched = resolve(dirname(OUT), 'signs-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)

/** the terrain both sides use */
const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }

// ---- the tiles (a window of a big bake)
const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
let files = readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))
if (WIN) {
  const [cx, cz, r] = WIN.split(',').map(Number)
  files = files.filter((f) => { const [x, z] = f.replace('.json', '').split('_').map(Number); return Math.abs(x - cx) <= r && Math.abs(z - cz) <= r })
}
for (const f of files) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const source = new MemoryTiles(map)
const T: number = index.tile

// ---- DRAWN_WALLS, built on first use
const byId = new Map<number, any>()
for (const t of map.values()) for (const b of t.buildings) if (!byId.has(b.id)) byId.set(b.id, b)
const atlas = JSON.parse(readFileSync('public/facades/atlas.json', 'utf8'))
const STREETS: any[] = [null, { rate: 0.3, main: true, rise: 0.1, pavement: 4.5 }, null, { rate: 0.6, main: false, rise: -0.2, pavement: null }, { rate: 0.3, main: false, rise: 0, pavement: 3 }]
const asked = new Map<number, DrawnWall[] | null>()
const wallsFor = (id: number): DrawnWall[] | undefined => {
  if (asked.has(id)) return asked.get(id) ?? undefined
  const b = byId.get(id)
  if (!b || Math.abs(id) % 13 === 5) { asked.set(id, null); return undefined }
  const ring = unpackPoints(b.ring)
  const plan = planFacade(b.style, b.id, { levels: b.levels, height: b.height, minHeight: b.minHeight, noShops: b.noShops }, reg.palettes[b.style])
  const k = Math.abs(b.id) % 35
  const drawn: DrawnWall[] = []
  recordWalls(drawn)
  setWallGround(null)
  buildBuilding(new MeshBuilder(), ring, plan, atlas, b.id, HEIGHT(ring[0].x, ring[0].z) + 0.16,
    { shape: b.roof, height: b.roofHeight, direction: b.roofDirection, colour: b.roofColour }, reg.roofscape,
    (i: number) => STREETS[(k + i) % STREETS.length], (b.holes ?? []).map(unpackPoints),
    (i: number) => { if ((k + i) % 7 !== 3) return []; const p = ring[i], q = ring[(i + 1) % ring.length], len = Math.hypot(q.x - p.x, q.z - p.z); return len > 8 ? [{ t: len / 2, half: 1.8, top: 4.2 }] : [] })
  recordWalls(null)
  asked.set(id, drawn)
  return drawn
}
;(globalThis as any).__DRAWN = { get: wallsFor, has: (id: number) => wallsFor(id) !== undefined, set: () => {}, delete: () => {} }
;(globalThis as any).window = {}
;(globalThis as any).__signOut = []
const S: any = await import(patched)

// ---- the junctions (game.ts:1250), the destinations (game.ts:1270) and Chinatown (game.ts:1260)
const rb = readFileSync(`${dir}/ride-bike.bin`)
const rides = decodeRide(rb.buffer.slice(rb.byteOffset, rb.byteOffset + rb.byteLength) as ArrayBuffer, JSON.parse(readFileSync(`${dir}/ride-bike.side.json`, 'utf8')) as RideSide)
const junctions: any[] = []
for (const [id, node] of rides.nodes) {
  if (!node.edges.some((arr) => rideExits(rides, id, arr).length >= 2)) continue
  const arms = node.edges.map((eid) => rides.edges.get(eid)!).filter((e) => e.name)
    .map((e) => ({ name: e.name!, bearing: departureBearing(rides, e.id, id), width: e.width, walk: e.walk }))
  if (arms.length > 0) junctions.push({ at: node.at, arms })
}
const pr = new Projection(index.origin)
const destinations = index.region === 'paris' ? stationsFor('paris').map((st) => ({ name: st.name, ...pr.toLocal({ lat: st.lat, lon: st.lon }) })) : []
const districts = (reg.shopDistricts ?? []).map((d) => d.ring.map(([lat, lon]) => pr.toLocal({ lat, lon })))
const inRing = (r: { x: number; z: number }[], x: number, z: number): boolean => {
  let c = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c
  return c
}
const signs = new S.Signs(null, index.id ?? CITY, reg, terrain, junctions, new Set(), () => false, (x: number, z: number) => districts.some((r) => inRing(r, x, z)) ? 'zh' : null)
signs.destinations = destinations.map((d) => ({ name: d.name, x: d.x, z: d.z }))

const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const keys = [...map.keys()].sort()
const lines: string[] = [JSON.stringify({ head: { city: index.id ?? CITY, tiles: keys, junctions: junctions.length, junctionsSample: junctions.slice(0, 50), destinations: signs.destinations, districts } })]
let nMesh = 0
const built: string[] = []
for (const k of keys) {
  const near = nearOf(source, k, (kk) => map.has(kk))
  if (!near) continue
  const [tx, tz] = k.split(',').map(Number)
  const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
  ;(globalThis as any).__signOut = []
  ;(globalThis as any).__hung = []
  signs.build(near, rect)
  const c = signs.counts.get(k)
  const out = (globalThis as any).__signOut as { name: string; b: any }[]
  const hung = (globalThis as any).__hung as any[]
  const o: any = {
    tile: k, counts: c,
    hung: hung.map((h) => ({ x: h.spot.x, z: h.spot.z, nx: h.spot.nx, nz: h.spot.nz, w: h.spot.width, b: h.spot.building, t: h.slot.t, y: h.slot.y, sw: h.slot.width, name: h.name, ink: h.ink ?? 0, real: h.real })),
    meshes: out.map(({ name, b }) => {
      const m: any = { name, nv: b.positions.length / 3, ni: b.indices.length, sums: { P: wsum(b.positions), N: wsum(b.normals), U: wsum(b.uvs), C: wsum(b.colors), I: wsum(b.indices) } }
      return m
    }),
  }
  if (out.length > 0 && (FULL || nMesh++ < 3)) o.meshes.forEach((m: any, i: number) => { const b = out[i].b; m.mesh = { P: b.positions, N: b.normals, U: b.uvs, C: b.colors, I: b.indices } })
  lines.push(JSON.stringify(o))
  built.push(k)
  if (built.length > 3) signs.release(built[built.length - 4])
}
const walls: any = {}
for (const [id, w] of asked) walls[id] = w
lines.push(JSON.stringify({ walls }))
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${built.length} tiles, ${junctions.length} junctions, ${asked.size} buildings' walls -> ${OUT}`)
