/**
 * GOLDEN: runtime/geo/people.hpp <- src/render/beach-crowd.ts, buskers.ts, cable-riders.ts and avatarkit src/props/beach.ts.
 *   npx vite-node runtime/golden/people.ts   -> runtime/golden/out/people.json
 * The classes' own code runs on bare objects of their prototypes (no scene, no bodies): BeachCrowd.layer and Buskers.layer build tiles of a made-up shore and of cite-mini, CableRiders.update and
 * Buskers.update fill the instance buffers of variants without meshes. buskers.ts's instrument builders are not exported: cut out of the file verbatim into a module next to the output.
 */
import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Scene } from '@babylonjs/core/scene'
import { beachChair, beachUmbrella, towel } from '/Users/dfeldman/avatarkit/src/props/beach.ts'
import { MemoryTiles, nearOf } from '../../src/city/tiles.ts'
import { adaptTile } from '../../src/map/adapt.ts'
import { BeachCrowd } from '../../src/render/beach-crowd.ts'
import { beachRuns, inBeachZone, shoreFrame } from '../../src/render/beach-surf.ts'
import { Buskers } from '../../src/render/buskers.ts'
import { CableRiders } from '../../src/render/cable-riders.ts'

const scene = new Scene(new NullEngine()), root = resolve('.')
const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT, rawHeightAt: HEIGHT }
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const rec = (m: any) => ({ nv: m.positions.length / 3, ni: m.indices.length, P: wsum(m.positions), N: wsum(m.normals), C: wsum(m.colors), I: wsum(m.indices) })
const G: any = {}

// ---- the beach: a wavy shore, sea to the west
const ring: number[] = [-600, -500]; for (let z = -500; z <= 500; z += 25) ring.push(Math.sin(z * 0.02) * 20, z); ring.push(-600, 500)
const zone: any = { ring: [-120, -450, 180, -450, 180, 450, -120, 450], bbox: [-120, -450, 180, 450], props: { water: 'beach' } }
const pts = (f: number[]) => Array.from({ length: f.length / 2 }, (_, i) => ({ x: f[2 * i], z: f[2 * i + 1] }))
const seaRings: any[] = [{ ring: pts(ring), holes: [] }], runs = beachRuns([zone], seaRings)
const sand = { kind: 'sand', ring: [-10, -430, 120, -430, 120, 430, -10, 430], holes: [[40, -50, 60, -50, 60, 50, 40, 50]] }
const bc: any = Object.create(BeachCrowd.prototype); Object.assign(bc, { scene, variants: [], byTile: new Map(), dirty: false })
const layer = bc.layer(terrain, shoreFrame(runs), inBeachZone([zone]))
G.shore = { ring: ring, zone: zone.ring, sand, runs: runs.length }
G.beach = []
for (const [x0, z0] of [[0, -400], [0, -200], [0, 0], [0, 200], [-200, 0]]) {
  const ms = layer.build({ tile: { areas: [sand] } } as any, { x0, z0, x1: x0 + 200, z1: z0 + 200 } as any)
  const m = ms[0]
  G.beach.push({ rect: [x0, z0], people: (bc.byTile.get(`${x0},${z0}`) ?? []).map((p: any) => [p.variant, p.x, p.y, p.z, p.yaw, p.phase, ...p.skin, ...p.top, ...p.bottom, ...p.hair]),
    pos: m ? { n: m.getVerticesData('position')!.length, P: wsum(m.getVerticesData('position')!), N: wsum(m.getVerticesData('normal')!) } : null })
}

// ---- the cable cars: the buffers update() fills for bodiless variants with lift 0
const variants = [0, 1, 2, 3].map((i) => ({ meshes: [], manager: {}, fps: 5, standing: i % 2 === 0, lift: 0 }))
G.cable = []
for (const car of [{ len: 8.5, seed: 1, heading: 0.4, pitch: 0 }, { len: 8.5, seed: 33, heading: 2.7, pitch: 0.15 }, { len: 9.2, seed: 64, heading: -1.2, pitch: -0.2 }, { len: 9.2, seed: 157, heading: 5, pitch: 0.05 }]) {
  const cr: any = Object.create(CableRiders.prototype); Object.assign(cr, { scene, variants, buf: [], time: 0 })
  const groups: any[] = []
  cr.update(0, [{ id: 'c', x: 12.5, z: -30.25, y: 41.5, kind: 3, ...car }], { x: 0, z: 0 })
  cr.buf.forEach((b: any, v: number) => { for (let i = 0; i < b.cap; i++) if (b.settings[i * 4 + 1]) groups.push([v, ...b.matrices.slice(i * 16, i * 16 + 16), b.settings[i * 4 + 2], ...b.colours.top.slice(i * 4, i * 4 + 3), ...b.colours.bottom.slice(i * 4, i * 4 + 3), ...b.colours.hair.slice(i * 4, i * 4 + 3)]) })
  G.cable.push({ car, groups })
}

// ---- the buskers: cite-mini's tiles, then their drawing
const dir = 'public/cities/cite-mini/v3', index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8')), map = new Map<string, any>(), warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const source = new MemoryTiles(map), bk: any = Object.create(Buskers.prototype); Object.assign(bk, { scene, terrain, region: 'paris', byTile: new Map() })
const bl = bk.layer(); for (const k of [...map.keys()].sort()) { const near = nearOf(source, k, (kk) => map.has(kk)); if (near) bl.build(near as any, null as any) }
G.busk = [...bk.byTile.entries()].map(([tile, l]: any) => ({ tile, spots: l.map((s: any) => [s.x, s.y, s.z, s.yaw, ['guitar', 'accordion', 'trumpet'].indexOf(s.what), s.h]) }))
const pool = () => { const log: any[] = []; return { log, begin() {}, end() {}, push(m: any, c: any) { log.push([...m.m, ...c]) } } }
const all = [...bk.byTile.values()].flat() as any[]
G.layout = all.slice(0, 40).map((s) => {
  const vs = new Map<string, any>(); for (const k of ['guitar', 'accordion', 'trumpet', 'crowd']) vs.set(k, { meshes: [], manager: {}, fps: 5, lift: 0, used: 0, matrices: new Float32Array(16 * 128), settings: new Float32Array(4 * 128), colours: Object.fromEntries(['skin', 'top', 'bottom', 'hair'].map((p) => [p, new Float32Array(4 * 128)])) })
  const ground: any = { gcase: pool(), tcase: pool(), hat: pool() }, held = new Map<string, any>([['guitar', pool()], ['accordion', pool()], ['trumpet', pool()]])
  const b: any = Object.create(Buskers.prototype); Object.assign(b, { scene, terrain, region: 'paris', variants: vs, byTile: new Map(), ground, held, accordion: { centre: new Vector3(0.01, 1.1, 0.3), width: 0.4 }, near: [s], blocked: new Map(), at: { x: 0, z: 0 }, dirty: false, time: 3.21, pinned: { x: 0, z: 0 } })
  b.update(0.1, { x: 0, z: 0 })
  const bodies: any[] = []; [...vs.values()].forEach((v, k) => { for (let i = 0; i < v.used; i++) bodies.push([k, ...v.matrices.slice(i * 16, i * 16 + 16), v.settings[i * 4 + 2], ...v.colours.top.slice(i * 4, i * 4 + 3)]) })
  return { bodies, held: [...held.values()].flatMap((p) => p.log), ground: Object.values(ground).flatMap((p: any) => p.log) }
})

// ---- the meshes
const SRC = readFileSync('src/render/buskers.ts', 'utf8').split('\n'), line = (s: string): number => { const i = SRC.findIndex((l) => l.startsWith(s)); if (i < 0) throw new Error('buskers.ts changed: ' + s); return i }
const cut = (a: string, b: string): string => SRC.slice(line(a), line(b)).join('\n')
mkdirSync('runtime/golden/out', { recursive: true })
const mirror = resolve('runtime/golden/out/buskers-mirror.ts')
writeFileSync(mirror, `import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { MeshBuilder } from '${root}/src/render/buildings.ts'
import { BODY, FIXED, box, type Rgb } from '${root}/src/render/models.ts'
${cut("/** the trumpet's mouthpiece", '/** a spot this close')}
${cut('const BRASS: Rgb', 'const hash')}
interface Grip { handR: Vector3; handL: Vector3; head: Vector3; foreR: Vector3; foreL: Vector3 }
type V3 = [number, number, number]
${cut('const v3 = ', 'export class Buskers')}
export { guitarMesh, accordionMesh, trumpetMesh, groundMeshes }
`)
const B: any = await import(mirror), V = (x: number, y: number, z: number) => new Vector3(x, y, z)
const grip = { handR: V(-0.12, 1.02, 0.31), handL: V(0.34, 1.21, 0.38), head: V(0.01, 1.52, 0.03), foreR: V(-0.27, 1.1, 0.08), foreL: V(0.28, 1.13, 0.17) }, acc = B.accordionMesh(grip), gm = B.groundMeshes()
G.meshes = [rec(B.guitarMesh(grip)), rec(acc.mesh), rec(B.trumpetMesh(grip)), rec(gm.gcase), rec(gm.hat), rec(gm.tcase)]
G.accordion = [acc.centre.x, acc.centre.y, acc.centre.z, acc.width]
const W = [0.9, 0.2, 0.2], C = [0.96, 0.95, 0.9]
G.props = [rec(towel({ colors: [W, C] as any, stripes: 5, seed: 1 })), rec(beachUmbrella({ colors: [[0.92, 0.2, 0.18], [0.97, 0.96, 0.92]] })), rec(beachChair({ color: [0.2, 0.45, 0.8] }))]
writeFileSync('runtime/golden/out/people.json', JSON.stringify(G))
console.log('people golden: beach', G.beach.map((b: any) => b.people.length).join('+'), 'cable', G.cable.map((c: any) => c.groups.length).join('+'), 'buskers', all.length)
process.exit(0)
