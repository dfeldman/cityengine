/**
 * GOLDEN: runtime/geo/river_traffic.hpp + runtime/geo/ships.hpp <- src/render/{river-traffic,ships}.ts, render/paris/boats.ts, render/sf/{boats,big-ships}.ts.
 *
 *   npx vite-node runtime/golden/river-traffic.ts
 *
 * Writes runtime/golden/out/traffic.jsonl, one JSON object per line:
 *   {b: ...}   a builder: ships.ts containerShip / cruiseShip over sizes, seeds and looks; every kind of PARIS_FLEET and of every SF route's fleet over a few seeds:
 *              {name, seed, L, B, nv, ni, sums:{P,N,U,C,I}, mesh? (the first of each kind, small ones)}
 *   {sim: ...} RiverTraffic (river-traffic.ts, a MIRROR run from a patched copy, src/ untouched: Mesh, the materials and the vertex-data upload are stubbed) over the
 *              paris-centre river line with PARIS_FLEET, and over each of SF_ROUTES (projected from the san-francisco origin) with its fleet: each boat's body / wake sums
 *              and its state after N steps of a fixed dt, the rider moving between points of the line every 300 s, the water an analytic function of (x, z) (null in places).
 *              Two hours of simulated time, so every boat has turned at both ends.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { Projection } from '../../src/city/geo.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { containerShip, cruiseShip } from '../../src/render/ships.ts'
import { PARIS_FLEET } from '../../src/render/paris/boats.ts'
import { SF_ROUTES } from '../../src/render/sf/boats.ts'

const OUT = 'runtime/golden/out/traffic.jsonl'
const root = resolve('.')
mkdirSync(dirname(OUT), { recursive: true })
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const sums = (m: MeshBuilder) => ({ P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) })
const meshOf = (m: MeshBuilder) => ({ P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices })
const lines: string[] = []

// ---- builders ----
for (const [L, B] of [[110, 11.4], [160, 25], [290, 32], [360, 51], [40, 8]]) for (const seed of [1, 7, 42, 7919, 98765]) {
  const m = new MeshBuilder(); containerShip(m, L, B, seed)
  lines.push(JSON.stringify({ b: { name: 'container', L, B, seed, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m), mesh: seed === 1 && L < 200 ? meshOf(m) : undefined } }))
}
for (const [L, B] of [[120, 19], [240, 30], [330, 40], [100, 15]]) for (const only of [undefined, 'modern', 'classic', 'expedition']) for (const seed of [1, 7, 42, 7919]) {
  const m = new MeshBuilder(); cruiseShip(m, L, B, seed, only as any)
  lines.push(JSON.stringify({ b: { name: 'cruise:' + (only ?? 'any'), L, B, seed, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m), mesh: seed === 1 && L < 200 && only !== undefined ? meshOf(m) : undefined } }))
}
const kinds = new Map<string, any>()
for (const k of PARIS_FLEET) kinds.set(k.name, k)
for (const r of SF_ROUTES) for (const k of r.fleet) kinds.set(k.name, k)
for (const [name, k] of kinds) {
  let first = true
  for (const seed of [7919, 15838, 23757, 1, 99]) {
    const m = new MeshBuilder(); const { L, B } = k.build(m, seed)
    lines.push(JSON.stringify({ b: { name: 'kind:' + name, L, B, seed, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m), mesh: first && m.indices.length < 60000 ? meshOf(m) : undefined } }))
    first = false
  }
}

// ---- the mover: the patched mirror of river-traffic.ts ----
let src = readFileSync('src/render/river-traffic.ts', 'utf8')
src = src.replace("import { keepGeometry } from './keep-geometry.ts'", 'const keepGeometry = () => true')
  .replace("import { Mesh } from '@babylonjs/core/Meshes/mesh'", `class Mesh { name: string; position = { set: (x: number, y: number, z: number) => { this.pos = [x, y, z] } }; rotation = { set: (x: number, y: number, z: number) => { this.rot = [x, y, z] } }
  pos = [0, 0, 0]; rot = [0, 0, 0]; en = true; parent: any; geometry: any; renderingGroupId = 0; isPickable = true; material: any; __mb: any; __wk: any
  constructor(name: string, _s: any) { this.name = name } setEnabled(b: boolean) { this.en = b } isEnabled() { return this.en } }`)
  .replace("import { cartoonMaterial } from './cartoon-material.ts'", 'const cartoonMaterial = (..._a: any[]) => null')
  .replace("import { waterMaterial } from './fountains.ts'", 'const waterMaterial = (..._a: any[]) => null')
  .replace('out.toVertexData().applyToMesh(mesh)', ';(mesh as any).__mb = out')
  .replace('w.toVertexData().applyToMesh(wm)', ';(mesh as any).__wk = w')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`)
if (src.includes('toVertexData')) throw new Error('river-traffic.ts changed: upload lines not patched')
const patched = resolve(dirname(OUT), 'traffic-mirror.ts')
writeFileSync(patched, src)
const RT: any = await import(patched)

const river = JSON.parse(readFileSync('public/cities/paris-centre/v3/river.json', 'utf8')).points as number[]
const sfIndex = JSON.parse(readFileSync('public/cities/san-francisco/v3/index.json', 'utf8'))
const proj = new Projection(sfIndex.origin)
const DT = 0.05, STEPS = 144000
const CHECK = [1, 40, 400, 4000, 40000, 144000]
const waterAt = (x: number, z: number): number | null => ((Math.floor(x / 50) + Math.floor(z / 50)) % 9 === 0 ? null : 1.5 + 0.001 * x)
function sim(name: string, pts: number[], fleet: any[]): void {
  const rt = new RT.RiverTraffic({}, pts, waterAt, fleet)
  const boats = (rt as any).boats as any[]
  const info = boats.map((b) => ({ kind: b.kind, half: b.half, nv: b.mesh.__mb.positions.length / 3, ni: b.mesh.__mb.indices.length, sums: sums(b.mesh.__mb), wnv: b.mesh.__wk.positions.length / 3, wsums: sums(b.mesh.__wk), s: b.s, dir: b.dir, speed: b.speed, lane: b.lane, phase: b.phase, hideEnds: b.hideEnds }))
  const n = pts.length / 2
  const checks: any[] = []
  for (let step = 1; step <= STEPS; step++) {
    const k = Math.floor((step - 1) / 6000)
    const idx = (k * 37) % n
    rt.update(DT, { x: pts[idx * 2], z: pts[idx * 2 + 1] })
    if (CHECK.includes(step)) checks.push({ step, t: (rt as any).t, rows: boats.map((b) => [b.x, b.z, b.heading, b.s, b.dir, b.mesh.en ? 1 : 0, ...b.mesh.pos, ...b.mesh.rot]) })
  }
  lines.push(JSON.stringify({ sim: { name, points: pts.length / 2, length: rt.length, dt: DT, boats: info, checks } }))
}
sim('paris', river, PARIS_FLEET)
for (const r of SF_ROUTES) sim(r.name, r.points.flatMap(([lat, lon]: number[]) => { const q = proj.toLocal({ lat, lon }); return [q.x, q.z] }), r.fleet)
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines -> ${OUT}`)
