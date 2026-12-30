/**
 * GOLDEN: runtime/geo/birds.hpp <- assetkit/birdkit (geometry, pose, behaviour, draw's bookkeeping) and src/render/birds.ts.
 *
 *   npx vite-node runtime/golden/birds.ts -- [out=runtime/golden/out/birds.jsonl]
 *
 * birds.ts runs as a MIRROR from a patched copy (written next to the output; src/ untouched): its BirdDrawer (Babylon meshes) is a recorder that does the same bookkeeping with the real writePose.
 * Lines: { kind:'preset', name, parts:[{nv,ni,sp,sn,sc,si}], dims } | { kind:'pose', name, i, mats } | { kind:'flock', name, i, birds } | { kind:'city', ... } | { kind:'scenario', ... } | { kind:'frame', sc, i, ... }.
 */
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { PRESETS, buildBird, dims, PARTS, writePose, restPose, Flock } from 'birdkit'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/birds.jsonl')
const root = resolve('.')
const lines: string[] = []
const emit = (o: unknown) => lines.push(JSON.stringify(o))
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }

// ---- every preset's geometry
for (const [key, spec] of Object.entries(PRESETS)) {
  const g = buildBird(spec)
  const parts = PARTS.map((p) => ({ nv: g[p].positions.length / 3, ni: g[p].indices.length, sp: wsum(g[p].positions), sn: wsum(g[p].normals), sc: wsum(g[p].colors), si: wsum(g[p].indices) }))
  emit({ kind: 'preset', name: key, parts, dims: dims(spec) })
}

// ---- poses
const poseSet: Partial<ReturnType<typeof restPose>>[] = [
  {}, { x: 1.5, y: 0.2, z: -2, heading: 1.1, size: 0.7 }, { heading: 2.5, peck: 1, bob: 0.03, look: 0.5, step: 0.3, stride: 1 }, { open: 1, flap: 0.8, tuck: 1, fan: 0.4, pitch: -0.2, heading: -1 },
  { open: 0.5, flap: -0.5, tuck: 0.4, step: 0.7, stride: 0.6, hop: true, lift: 0.05 }, { peck: 0.4, look: -0.8, heading: 0.3, x: -3, z: 4 }, { open: 1, flap: 0.95, heading: 3, y: 8, tuck: 1 }, { step: 0.9, stride: 1, bob: 0.02, heading: -2.2, size: 1.2 },
]
for (const name of ['pigeon', 'crow', 'heron', 'gullWestern', 'hummingbird' in PRESETS ? 'hummingbird' : 'sparrow']) {
  const spec = (PRESETS as any)[name], d = dims(spec)
  poseSet.forEach((ps, i) => {
    const out = PARTS.map(() => new Float32Array(16 * 2))
    writePose(d, { ...restPose(), ...ps }, spec.shape.stance, out, 1)
    emit({ kind: 'pose', name, i, mats: out.map((a) => Array.from(a.slice(16))) })
  })
}

// ---- a flock on an analytic world
const worldFor = (cx: number, cz: number) => ({
  ground: (x: number, z: number) => (Math.hypot(x - cx, z - cz) > 25 || (Math.floor(x / 3) + Math.floor(z / 3)) % 7 === 0 ? null : 1 + 0.3 * Math.sin(x * 0.2)),
  perch: (x: number, z: number, r: number, kind: string, rnd: () => number) => {
    const a = rnd() * Math.PI * 2
    if (kind === 'tree') rnd()
    if (rnd() < 0.2) return null
    return { x: x + Math.cos(a) * 5, y: 6, z: z + Math.sin(a) * 5 }
  },
})
const FLOCKS = ['pigeon', 'sparrow', 'redMasked', 'heron', 'crow', 'blackbird']
FLOCKS.forEach((name, fi) => {
  const spec = (PRESETS as any)[name]
  const variants = name === 'pigeon' ? [[PRESETS.pigeon, 0.55], [PRESETS.pigeonChecker, 0.25], [PRESETS.pigeonDark, 0.1], [PRESETS.pigeonPale, 0.1]] as [any, number][] : undefined
  const f = new Flock(spec, 4, -3, 100 + fi * 17, worldFor(4, -3) as any, fi === 4 ? 6 : undefined, variants)
  const dt = 0.05
  for (let s = 0; s <= 2400; s++) {
    const t = s * dt
    const threats = t > 20 && Math.floor(t / 25) % 2 === 0 ? [{ x: 4 + Math.cos(t * 0.4) * 12, z: -3 + Math.sin(t * 0.4) * 12, speed: 5 }] : []
    if (s > 0) f.update(dt, threats)
    if (s % 150 === 0) emit({ kind: 'flock', name, i: s, n: f.birds.length, birds: f.birds.map((b) => {
      const p = b.pose
      return { spec: b.spec.name, mode: b.mode, tint: b.tint, p: [p.x, p.y, p.z, p.heading, p.pitch, p.lift, p.step, p.stride, p.hop ? 1 : 0, p.bob, p.peck, p.look, p.open, p.flap, p.tuck, p.fan, p.size] }
    }) })
  }
})

// ---- the whole Birds on a synthetic city
const terr = { heightAt: (x: number, z: number) => 2 + Math.sin(x * 0.01) + Math.cos(z * 0.013) }
const edges: any[] = []
let eid = 0
for (let k = -8; k <= 8; k++) for (const axis of [0, 1]) {
  const pts: number[] = []
  for (let u = -800; u <= 800; u += 40) pts.push(...(axis === 0 ? [k * 100 + (u % 80 === 0 ? 0 : 3), u] : [u, k * 100 + (u % 80 === 0 ? 0 : 3)]))
  const n = eid++
  const e: any = { id: n, points: pts, width: n % 3 === 0 ? 9 : 6, walk: n % 4 === 3 ? 1 : 2.6, foot: n % 7 === 5, park: n % 5 === 4, onModel: n % 11 === 10 }
  if (n % 6 === 1) e.heights = pts.filter((_, i) => i % 2 === 0).map((x, i) => terr.heightAt(x, pts[i * 2 + 1]) + (i > 12 && i < 20 ? 6 : 0.2))
  edges.push(e)
}
const trees: { x: number; z: number; height: number }[] = []
for (let i = 0; i < 400; i++) trees.push({ x: Math.round(Math.sin(i * 12.9898) * 43758 % 1 * 1600 - 800), z: Math.round(Math.sin(i * 78.233) * 24634 % 1 * 1600 - 800), height: 5 + (i % 9) })
const blds: any[] = []
for (let i = 0; i < 120; i++) {
  const cx = (i % 12) * 130 - 780, cz = Math.floor(i / 12) * 150 - 700, w = 10 + (i % 5) * 3, h = 8 + (i % 7) * 5
  blds.push({ id: i, ring: [cx, cz, cx + w, cz, cx + w, cz + w, cx, cz + w], style: 0, height: i % 13 === 0 ? undefined : h, minHeight: i % 17 === 0 ? 10 : undefined })
}
emit({ kind: 'city', edges, trees, buildings: blds })
const wetAt = (x: number, z: number) => Math.hypot(x - 300, z + 200) < 120
const city = {
  edgeObjectsNear: (x: number, z: number) => edges.filter((e) => e.points.some((_: number, i: number) => i % 2 === 0 && Math.hypot(e.points[i] - x, e.points[i + 1] - z) < 400)),
  treesNear: (x: number, z: number, r: number) => trees.filter((t) => Math.hypot(t.x - x, t.z - z) < r),
  buildingsNear: (x: number, z: number) => blds.filter((b) => Math.hypot(b.ring[0] - x, b.ring[1] - z) < 300),
  dryAt: (x: number, z: number) => !wetAt(x, z),
  areaKindsAt: (x: number, z: number) => (x < 0 && z < 0 ? ['wood'] : x > 250 ? ['sand'] : []),
  terrain: terr as any,
}
// the patched birds.ts
let src = readFileSync(resolve(root, 'src/render/birds.ts'), 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
src = src.replace('import { BirdDrawer, Flock, PRESETS, rng, type BirdSpec, type BirdWorld, type Spot } from \'birdkit\'',
  `import { Flock, PRESETS, rng, writePose, dims as bdims, type BirdSpec, type BirdWorld, type Spot } from 'birdkit'
class BirdDrawer {
  drawn = 0
  last = new Map<string, { n: number; mats: Float32Array[]; colors: Float32Array; dims: any }>()
  constructor(_s: any, _o: any) { (globalThis as any).__drawer = this }
  draw(flocks: Iterable<Flock>, show?: (x: number, z: number) => number): void {
    this.last = new Map(); this.drawn = 0
    for (const f of flocks) for (const b of f.birds) {
      let k = this.last.get(b.spec.name)
      if (!k) { k = { n: 0, mats: Array.from({ length: 10 }, () => new Float32Array(16 * 4096)), colors: new Float32Array(4 * 4096), dims: bdims(b.spec) }; this.last.set(b.spec.name, k) }
      const size = show ? show(b.pose.x, b.pose.z) : 1
      if (size <= 0) continue
      b.pose.size = size
      writePose(k.dims, b.pose, b.spec.shape.stance, k.mats, k.n)
      k.colors.set([b.tint[0], b.tint[1], b.tint[2], 1], k.n * 4)
      k.n++; this.drawn++
    }
  }
}
`)
src = src.replace("import type { Scene } from '@babylonjs/core/scene'\n", 'type Scene = any\n')
const patched = resolve(dirname(OUT), 'birds-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const B: any = await import(patched)
const SC = [
  { name: 'paris', region: 'paris', lat: 48.86, lon: 2.34, dense: false, T: 400 },
  { name: 'sf-dense', region: 'san-francisco', lat: 37.80, lon: -122.41, dense: true, T: 400 },
  { name: 'sf-sparse', region: 'san-francisco', lat: 37.7957, lon: -122.3935, dense: false, T: 400 },
]
for (const sc of SC) {
  emit({ kind: 'scenario', name: sc.name, region: sc.region, lat: sc.lat, lon: sc.lon, dense: sc.dense, T: sc.T })
  const bd = new B.Birds(null, city, sc.region, { lat: sc.lat, lon: sc.lon }, sc.dense)
  const dt = 0.05
  for (let s = 0; s * dt <= sc.T; s++) {
    const t = s * dt
    const at = { x: Math.cos(t * 0.05) * 150 + t * 0.9 - 100, z: Math.sin(t * 0.05) * 150 }
    bd.update(dt, at)
    if (s % 400 === 0) {
      const d = (globalThis as any).__drawer
      const kinds: any = {}
      for (const [nm, k] of d.last) kinds[nm] = { n: k.n, mats: wsum(k.mats.map((m: Float32Array) => wsum(m.subarray(0, k.n * 16)))), cs: wsum(k.colors.subarray(0, k.n * 4)) }
      emit({ kind: 'frame', sc: sc.name, i: s, at, drawn: bd.drawnCount, nflocks: bd.flocks.length, flocks: bd.flocks.map((f: any) => ({ spec: f.spec.name, x: f.x, z: f.z, birds: f.birds.map((b: any) => [b.spec.name, b.mode, b.pose.x, b.pose.y, b.pose.z, b.pose.heading, b.pose.open, b.pose.peck]) })), kinds })
    }
  }
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines -> ${OUT}`)
