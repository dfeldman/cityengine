/**
 * GOLDEN: runtime/geo/aircraft.hpp <- src/render/aircraft-models.ts (the ten builders) and src/render/aircraft.ts (the sky's traffic).
 *
 *   npx vite-node runtime/golden/aircraft.ts -- [out=runtime/golden/out/aircraft.jsonl]
 *
 * aircraft.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): its Pool (thin-instance buffers on a Babylon Mesh) is replaced by a recorder, cartoonMaterial and
 * the rotor sound by stubs, and the scene by a fake with a moving camera. Scenarios (region, busy, seed, roofAt or not) run for thousands of simulated seconds with the rider orbiting, and at
 * checkpoints dump every pool's instances (matrix 16 floats as Babylon stores them, colour), the counts and `samples()`.
 * One JSON object per line: { kind: 'model', name, nv, ni, sums, mesh? } | { kind: 'scenario', ... } | { kind: 'frame', sc, i, t, counts, samples, pools }.
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { readFileSync } from 'node:fs'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { MeshBuilder } from '../../src/render/buildings.ts'
import * as M from '../../src/render/aircraft-models.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/aircraft.jsonl')
const root = resolve('.')
const lines: string[] = []
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }

// ---- the models
const models: [string, (mb: MeshBuilder) => void][] = [
  ['airliner', M.airliner], ['helicopter', M.helicopter], ['rotor', (mb) => M.rotor(mb)], ['floatPlane', M.floatPlane], ['lightPlane', M.lightPlane],
  ['airship', M.airship], ['propeller', M.propeller], ['hotAirBalloon', (mb) => M.hotAirBalloon(mb)], ['flyingBird', M.flyingBird],
  ['wingR', (mb) => M.flyingWing(mb, 1)], ['wingL', (mb) => M.flyingWing(mb, -1)],
]
for (const [name, f] of models) {
  const m = new MeshBuilder(); f(m)
  lines.push(JSON.stringify({ kind: 'model', name, nv: m.positions.length / 3, ni: m.indices.length,
    sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) },
    mesh: { P: m.positions, N: m.normals, C: m.colors, I: m.indices } }))
}

// ---- the mirror
let src = readFileSync('src/render/aircraft.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
src = src.replace("import { Mesh } from '@babylonjs/core/Meshes/mesh'\n", '')
src = src.replace(/import \{ cartoonMaterial \} from [^\n]+\n/, "const cartoonMaterial = (..._a: any[]) => ({ setFloat() {}, metadata: {} as any })\n")
src = src.replace(/import \{ rotorSound \} from [^\n]+\n/, 'const rotorSound = (..._a: any[]) => {}\n')
const a = src.indexOf('/** one instanced mesh and its per-frame buffers */'), b = src.indexOf('interface Jet {')
if (a < 0 || b < 0) throw new Error('aircraft.ts changed: Pool not found')
src = src.slice(0, a) + `class Pool {
  readonly mesh = {}
  cur: { m: number[]; c: number[] }[] = []
  shown: { m: number[]; c: number[] }[] = []
  constructor(_scene: any, readonly name: string, _build: any, _mat: any, _group: number, readonly max: number) { ((globalThis as any).__pools ??= {})[name] = this }
  push(m: Matrix, c: Rgb): void { if (this.cur.length >= this.max) return; this.cur.push({ m: Array.from(m.m), c: [Math.fround(c[0]), Math.fround(c[1]), Math.fround(c[2])] }) }
  flush(): void { this.shown = this.cur; this.cur = [] }
}
` + src.slice(b)
const patched = resolve(dirname(OUT), 'aircraft-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
;(globalThis as any).window = globalThis
const A: any = await import(patched)

interface Sc { name: string; region: string; origin: [number, number]; busy: number; seed: number; roof: boolean; T: number; dt: number; every: number; spawns: [number, string][] }
const SC: Sc[] = [
  { name: 'sf', region: 'san-francisco', origin: [37.865, -122.51], busy: 1.5, seed: 12345, roof: true, T: 6000, dt: 0.1, every: 120, spawns: [[5, 'soar'], [60, 'balloon'], [90, 'airship'], [200, 'heli-close']] },
  { name: 'paris-pad', region: 'paris', origin: [48.8335, 2.2735], busy: 3, seed: 987654, roof: false, T: 3000, dt: 0.1, every: 60, spawns: [[10, 'heliport'], [100, 'heli'], [300, 'light']] },
  { name: 'sf-busy', region: 'san-francisco', origin: [37.8, -122.43], busy: 6, seed: 424242, roof: true, T: 1500, dt: 0.05, every: 30, spawns: [[2, 'flock'], [50, 'heli-close']] },
]
const surfaceAt = (x: number, z: number): number => 3 * Math.sin(x * 0.002) + 2 * Math.cos(z * 0.003) + 1
const roofAt = (x: number, z: number, r: number): number => 30 + 20 * Math.sin((x + z) * 0.004) + r * 0.1
const riderAt = (t: number): [number, number] => [800 * Math.sin(t * 0.003) + 0.2 * t, 800 * Math.cos(t * 0.003)]
const camAt = (t: number, x: number, z: number) => ({ pos: [x, 3.2 + 0.5 * Math.sin(t), z], dir: [Math.sin(t * 0.002) * 0.9, 0.1, Math.cos(t * 0.002) * 0.9] })
const POOLS = ['jet', 'heli', 'rotor', 'sea', 'prop', 'light', 'lprop', 'airship', 'balloon', 'bird', 'wingR', 'wingL']
for (const sc of SC) {
  lines.push(JSON.stringify({ kind: 'scenario', ...sc }))
  ;(globalThis as any).__pools = {}
  ;(globalThis as any).location = { search: `?aircraftSeed=${sc.seed}` }
  const cam = { globalPosition: new Vector3(0, 3, 0), dir: new Vector3(0, 0, 1), getDirection(_v: any) { return this.dir } }
  const scene: any = { activeCamera: cam }
  const ac = new A.Aircraft(scene, sc.region, { lat: sc.origin[0], lon: sc.origin[1] }, surfaceAt, sc.busy, sc.roof ? roofAt : undefined)
  const steps = Math.round(sc.T / sc.dt), every = Math.round(sc.every / sc.dt)
  const spawns = sc.spawns.map(([t, k]) => [Math.round(t / sc.dt), k] as [number, string])
  for (let i = 1; i <= steps; i++) {
    const t = i * sc.dt, [x, z] = riderAt(t), c = camAt(t, x, z)
    cam.globalPosition = new Vector3(c.pos[0], c.pos[1], c.pos[2]); cam.dir = new Vector3(c.dir[0], c.dir[1], c.dir[2])
    for (const [si, k] of spawns) if (si === i) ac.spawn(k, { x, z })
    ac.update(sc.dt, { x, z })
    if (i % every === 0 || i === 1 || i === steps || spawns.some(([si]) => si === i + 40)) {
      const pools: any = {}
      for (const p of POOLS) { const pl = (globalThis as any).__pools[`aircraft:${p}`]; pools[p] = pl ? pl.shown : null }
      lines.push(JSON.stringify({ kind: 'frame', sc: sc.name, i, t, samples: ac.samples(), pools }))
    }
  }
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines -> ${OUT}`)
