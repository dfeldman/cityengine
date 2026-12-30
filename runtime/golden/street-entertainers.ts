/**
 * GOLDEN: runtime/geo/street_entertainers.hpp <- src/render/street-entertainers.ts + entertainer-spots.ts.
 *   npx vite-node runtime/golden/street-entertainers.ts -- [city=cite-mini] [what=spots|layout|props]
 *   -> runtime/golden/out/street-entertainers-spots-<city>.jsonl   (what=spots)  one row per tile with acts: { tile, spots:[{x,y,z,yaw,act,at?}] }, last row { why }
 *   -> runtime/golden/out/street-entertainers-layout.jsonl         (what=layout) synthetic spots drawn at several clocks: the events StreetEntertainers.update pushes
 *   -> runtime/golden/out/street-entertainers-props.jsonl          (what=props)  propMeshes() and frameMesh(): vertex counts and position-weighted sums
 * The TS is run as a MIRROR: line ranges of street-entertainers.ts are cut verbatim into a module next to the output (src/ untouched) with the Babylon-only imports left out.
 *  spots:  the tunables/hash/Spot, then `// ---- placement ----` to the class; the layer's build callback is copied below as `layerBuild`. Terrain = the analytic HEIGHT of terraces.ts's golden.
 *  layout: the body of update()'s `for (const s of this.near)` loop runs in a harness whose Pools and body() record their pushes (Babylon Matrix is the real one: Float32Array, so the
 *          C++ side keeps float matrices).
 *  props:  propMeshes() and frameMesh() cut out as they are.
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { nearOf, MemoryTiles } from '../../src/city/tiles.ts'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), WHAT = arg('what', 'spots')
const root = resolve('.')
const SRC = readFileSync('src/render/street-entertainers.ts', 'utf8').split('\n')
const line = (starts: string, from = 0): number => { const i = SRC.findIndex((l, k) => k >= from && l.startsWith(starts)); if (i < 0) throw new Error('street-entertainers.ts changed: ' + starts); return i }
const dirOut = 'runtime/golden/out'
mkdirSync(dirOut, { recursive: true })

const TYPES = `export type Act = 'mime' | 'juggler' | 'painter' | 'statue' | 'slackline' | 'unicycle'
const ACTS: Act[] = ['mime', 'juggler', 'painter', 'statue', 'slackline', 'unicycle']
type Kind = Act | 'crowd'
`
const IMPORTS = `import type { Rgb } from '${root}/src/render/models.ts'
import type { TileLayer } from '${root}/src/render/city.ts'
import type { Terrain } from '${root}/src/city/terrain.ts'
import { unpackPoints } from '${root}/src/city/package.ts'
import { inside } from '${root}/src/city/park-planting.ts'
`
const tunables = SRC.slice(line('// ---- tunables: placement ----'), line('const SKINS')).join('\n')
const palettes = SRC.slice(line('const SKINS'), line('/** One act: where')).join('\n')
const spotType = SRC.slice(line('/** One act: where'), line('// ---- the derived clips ----')).join('\n')

if (WHAT === 'spots') {
  const place = SRC.slice(line('// ---- placement ----'), line('export class StreetEntertainers')).join('\n')
  const body = `${IMPORTS}import { HOTSPOTS } from '${root}/src/render/entertainer-spots.ts'
import { Projection } from '${root}/src/city/geo.ts'
${TYPES}${tunables}\n${palettes}\n${spotType}
${place}
export function hotsFor(region: string, origin: { lat: number; lon: number }) {
  const proj = new Projection(origin)
  return (HOTSPOTS[region] ?? []).map((h) => ({ ...proj.toLocal({ lat: h.lat, lon: h.lon }), name: h.name, acts: h.acts, r: h.r ?? 30, way: h.way }))
}
// street-entertainers.ts layer().build, as it is (its tail, byTile/dirty bookkeeping, left out)
export function layerBuild(near: any, rect: any, hot: any[], region: string, terrain: any): Spot[] {
  const g = groundOf(near)
  const spots: Spot[] = []
  for (const h of hot) {
    if (h.x < rect.x0 || h.x >= rect.x1 || h.z < rect.z0 || h.z >= rect.z1) continue
    let cx = h.x, cz = h.z
    const ways = h.way ? near.around.edges.filter((e: any) => e.name === h.way) : []
    if (ways.length) {
      let sx = 0, sz = 0, n = 0
      for (const e of ways) for (let i = 0; i + 1 < e.points.length; i += 2) { sx += e.points[i]; sz += e.points[i + 1]; n++ }
      if (n && Math.hypot(sx / n - h.x, sz / n - h.z) < 300) { cx = sx / n; cz = sz / n }
    }
    spots.push(...hotspotSpots(h.name, cx, cz, h.acts, h.r, g, terrain))
  }
  for (const a of near.tile.areas) {
    if (a.kind !== 'paved' || a.parking) continue
    spots.push(...squareSpots(unpackPoints(a.ring), g, region, terrain, spots))
  }
  return spots
}
`
  const patched = resolve(dirOut, 'street-entertainers-spots-mirror.ts')
  writeFileSync(patched, body)
  const A: any = await import(patched)
  const OUT = arg('out', `${dirOut}/street-entertainers-spots-${CITY}.jsonl`)
  const dir = `public/cities/${CITY}/v3`
  const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
  const region = index.region ?? 'paris'
  const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
  const terrain: any = { heightAt: HEIGHT }
  const map = new Map<string, any>()
  const warn = console.warn; console.warn = () => {}
  for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
  console.warn = warn
  const source = new MemoryTiles(map)
  const hot = A.hotsFor(region, index.origin)
  const TILE = 200
  const lines: string[] = []
  let n = 0
  for (const k of [...map.keys()].sort()) {
    const near = nearOf(source, k, (kk) => map.has(kk))
    if (!near) continue
    const [tx, tz] = k.split(',').map(Number)
    const spots = A.layerBuild(near, { x0: tx * TILE, z0: tz * TILE, x1: (tx + 1) * TILE, z1: (tz + 1) * TILE }, hot, region, terrain)
    if (!spots.length) continue
    n += spots.length
    lines.push(JSON.stringify({ tile: k, spots: spots.map((s: any) => ({ x: s.x, y: s.y, z: s.z, yaw: s.yaw, act: s.act, at: s.at ?? null })) }))
  }
  lines.push(JSON.stringify({ why: A.WHY, region }))
  writeFileSync(OUT, lines.join('\n') + '\n')
  console.log(`${CITY}: ${lines.length - 1} tiles with acts, ${n} spots -> ${OUT}`)
} else if (WHAT === 'clips') {
  // addActClips on the raw clip library (ual.json, as golden/ride-clips.ts): the five Act_* clips' rot / hips as base64 float64
  const derived = SRC.slice(line('// ---- the derived clips ----'), line('const CLIP: Record')).join('\n')
  const body = `import { Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import type { ClipSet, Clip } from '/Users/dfeldman/avatarkit/src/index.ts'
${TYPES}${tunables}
const TAU = Math.PI * 2
${derived}
export { addActClips }
`
  const patched = resolve(dirOut, 'street-entertainers-clips-mirror.ts')
  writeFileSync(patched, body)
  const A: any = await import(patched)
  const set = JSON.parse(readFileSync('/Users/dfeldman/avatarkit/public/mh/anim/ual.json', 'utf8'))
  A.addActClips(set)
  const b64 = (a: number[]): string => Buffer.from(new Float64Array(a).buffer).toString('base64')
  const out: Record<string, unknown> = {}
  for (const name of ['Act_Mime', 'Act_Juggle', 'Act_Paint', 'Act_Balance', 'Act_Unicycle']) {
    const c = set.clips[name]
    out[name] = c ? { frames: c.frames, loop: c.loop, nrot: c.rot.length, rot: b64(c.rot), hips: b64(c.hips) } : null
  }
  writeFileSync(`${dirOut}/street-entertainers-clips.json`, JSON.stringify(out))
  console.log('clips:', Object.keys(out).join(','))
} else if (WHAT === 'props') {
  const WOOD = SRC.slice(line('const WOOD: Rgb'), line('/** The unicycle\'s fork')).join('\n')
  const frame = SRC.slice(line('/** The unicycle\'s fork'), line('// ---- placement ----')).join('\n')
  const body = `import { MeshBuilder } from '${root}/src/render/buildings.ts'
import { BODY, FIXED, box, strut, wheel, type Rgb } from '${root}/src/render/models.ts'
${TYPES}${tunables}\n${palettes}
${WOOD}
${frame}
export { propMeshes, frameMesh }
`
  const patched = resolve(dirOut, 'street-entertainers-props-mirror.ts')
  writeFileSync(patched, body)
  const A: any = await import(patched)
  const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
  const rec = (name: string, m: any): string => JSON.stringify({ name, nv: m.positions.length / 3, ni: m.indices.length, sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) } })
  const lines: string[] = []
  const P = A.propMeshes()
  for (const k of ['plinth', 'easel', 'gallery', 'hat', 'ball', 'slack', 'wheel', 'beret', 'torch']) lines.push(rec(k, P[k]))
  for (const [sy, sz] of [[0.55, 0.03], [0.62, -0.05], [0.7, 0.12]]) lines.push(JSON.stringify({ ...JSON.parse(rec('frame', A.frameMesh(sy, sz))), saddleY: sy, saddleZ: sz }))
  writeFileSync(`${dirOut}/street-entertainers-props.jsonl`, lines.join('\n') + '\n')
  console.log(`props: ${lines.length} meshes`)
} else {
  // the update() loop's body
  const a = line('    const t = this.time'), b = line('    for (const p of Object.values(P)) p.end()')
  const loop = SRC.slice(a, b).join('\n')
  const f0 = line('  private floorAt('), f1 = line('  }', f0)
  const floorAt = SRC.slice(f0, f1 + 1).join('\n')
  const body = `import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
${IMPORTS}${TYPES}${tunables}\n${palettes}\n${spotType}
${SRC[line('const WOOD: Rgb')]}
export class Harness {
  time = 0
  near: Spot[] = []
  variants = new Map<string, any>()
  terrain: any
  out: any[] = []
  frame = { push: (m: Matrix, c: Rgb) => { this.out.push(['uniframe', Array.from(m.m), c]) } }
  rec(name: string) { return { push: (m: Matrix, c: Rgb) => { this.out.push([name, Array.from(m.m), c]) } } }
  body(kind: string, m: Matrix, offset: number, speed: number, look: any): void { this.out.push(['body:' + kind, Array.from(m.m), offset, speed, look]) }
${floorAt}
  // the stand test's fake probe (golden/street_entertainers_test: FAKE_TOP): bands of deck, wall, water and no surface across the plane, on the act's floor s.y
  fakeTop(y: number, x: number, z: number): number {
    const k = (((x * 0.31 + z * 0.17) % 7) + 7) % 7
    return k < 3 ? y + 0.1 : k < 4 ? y + 1 : k < 5 ? y - 2 : NaN
  }
  stands(s: Spot, _i: number, px: number, pz: number): boolean { return standsOn(s.y, this.fakeTop(s.y, px, pz), this.terrain.heightAt(px, pz)) }
  run(): any[] {
    this.out = []
    const P: any = {}
    for (const n of ['plinth', 'easel', 'gallery', 'hat', 'ball', 'slack', 'wheel', 'beret', 'torch']) P[n] = this.rec(n)
${loop}
    return this.out
  }
}
`
  const patched = resolve(dirOut, 'street-entertainers-layout-mirror.ts')
  writeFileSync(patched, body)
  const A: any = await import(patched)
  const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
  let st = 4242
  const rnd = () => { st = (Math.imul(st, 1664525) + 1013904223) >>> 0; return st / 4294967296 }
  const ACTS = ['mime', 'juggler', 'painter', 'statue', 'slackline', 'unicycle']
  const mk = (flip: boolean) => {
    const V = (x: number, y: number, z: number) => new Vector3(x, y, z)
    const v = (lift: number, hub: [number, number, number], fps: number, frames: number) => ({ lift, head: V(0, 1.72 + lift, 0.03), handR: V(-0.2, flip ? 1.5 : 0.9, 0.3), handL: V(0.2, flip ? 0.9 : 1.5, 0.28), hub: V(...hub), hips: V(0, 0.95 + lift, 0.02), fps, frames })
    const m = new Map<string, any>()
    ACTS.forEach((k, i) => m.set(k, v(0.155 + i * 0.002, [0, 0.33 + lift0(i), 0.06], 16 + i, 16 + 8 * i)))
    m.set('crowd', v(0.151, [0, 0.3, 0.06], 12, 16))
    return m
  }
  const lift0 = (i: number) => i * 0.001
  const lines: string[] = []
  for (const flip of [false, true]) {
    const h = new A.Harness()
    h.terrain = { heightAt: HEIGHT }
    h.variants = mk(flip)
    h.near = []
    for (let i = 0; i < 40; i++) {
      const x = (rnd() - 0.5) * 9000, z = (rnd() - 0.5) * 9000
      const y = HEIGHT(x, z) + (i % 5 === 0 ? 3.5 : 0)
      h.near.push({ x, y, z, yaw: (rnd() - 0.5) * 6.4, act: ACTS[i % 6] })
    }
    for (const t of [0, 1.7, 33.3, 250.125]) {
      h.time = t
      const out = h.run()
      lines.push(JSON.stringify({ flip, t, spots: h.near.map((s: any) => [s.x, s.y, s.z, s.yaw, s.act]), meas: [...h.variants].map(([k, v]: any) => [k, v.lift, v.head.asArray(), v.handR.asArray(), v.handL.asArray(), v.hub.asArray(), v.hips.asArray(), v.fps, v.frames]), events: out }))
    }
  }
  writeFileSync(`${dirOut}/street-entertainers-layout.jsonl`, lines.join('\n') + '\n')
  console.log(`layout: ${lines.length} rows`)
}
