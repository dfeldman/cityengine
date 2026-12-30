/**
 * GOLDEN: runtime/geo/critters.hpp <- assetkit/critterkit (geometry, pose, behaviour, draw's bookkeeping) and src/render/critters.ts.
 *
 *   npx vite-node runtime/golden/critters.ts -- [out=runtime/golden/out/critters.jsonl]
 *
 * critters.ts runs as a MIRROR from a patched copy (written next to the output; src/ untouched): its CritterDrawer (Babylon meshes) is a recorder that does the same bookkeeping with the real writePose.
 * Lines: { kind:'preset', name, parts, dims } | { kind:'pose', name, i, p, mats } | { kind:'group', name, i, critters } | { kind:'city', ... } | { kind:'scenario', ... } | { kind:'frame', sc, i, ... }.
 */
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { PRESETS, buildCritter, dims, PARTS, writePose, restPose, Group } from 'critterkit'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/critters.jsonl')
const root = resolve('.')
const lines: string[] = []
const emit = (o: unknown) => lines.push(JSON.stringify(o))
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }

// ---- every preset's geometry
for (const [key, spec] of Object.entries(PRESETS)) {
  const g = buildCritter(spec)
  const parts = PARTS.map((p) => ({ nv: g[p].positions.length / 3, ni: g[p].indices.length, sp: wsum(g[p].positions), sn: wsum(g[p].normals), sc: wsum(g[p].colors), si: wsum(g[p].indices) }))
  emit({ kind: 'preset', name: key, parts, dims: dims(spec) })
}

// ---- poses: every posture and gait blend, on a few species
const POSE_KEYS = ['x', 'y', 'z', 'heading', 'surface', 'spin', 'phase', 'stride', 'move', 'lift', 'pitch', 'crouch', 'sit', 'up', 'lie', 'sniff', 'look', 'lookUp', 'chew', 'groom', 'dig', 'ears', 'earTurn', 'tailUp', 'tailWave', 'air', 'clock', 'size'] as const
const poseSet: [string, any][] = [
  ['slow', {}], ['slow', { x: 1.5, y: 0.2, z: -2, heading: 1.1, size: 0.7 }], ['slow', { phase: 0.3, stride: 0.5, move: 1, clock: 1.3 }], ['quick', { phase: 0.77, stride: 0.9, move: 1, tailUp: 0.4, tailWave: 0.3, clock: 2.2 }],
  ['run', { phase: 0.45, stride: 1.8, move: 1, tailUp: -1.1, ears: -0.8, clock: 0.7 }], ['slow', { crouch: 1, ears: -0.7, look: 0.6 }], ['slow', { sit: 1, tailWave: 0.25, tailUp: -0.3, look: -0.5 }],
  ['slow', { sit: 1, up: 1, ears: 1, lookUp: -0.35, chew: 1, clock: 0.4 }], ['slow', { lie: 1, lookUp: -0.15, tailWave: 0.12, clock: 3 }], ['slow', { sniff: 1, ears: 0.3, phase: 0.6, stride: 0.3, move: 0.5 }],
  ['slow', { sit: 1, groom: 0.9, look: 0.15, clock: 1.1 }], ['slow', { sniff: 0.7, dig: 1, tailUp: 0.2, clock: 0.9 }], ['quick', { lift: 0.4, air: 1, pitch: 0.5, ears: 1, tailUp: 0.4 }],
  ['slow', { surface: -Math.PI / 2, y: 2, tailUp: -0.6, phase: 0.2, stride: 0.2, move: 1 }], ['slow', { surface: Math.PI / 2, spin: 0.8, heading: 3.1, y: 1.5, tailUp: 0.3 }], ['slow', { sit: 0.5, up: 0.5, lie: 0.3, sniff: 0.4, crouch: 0.3, earTurn: 0.3, look: 0.9 }],
]
for (const name of ['greySquirrel', 'rabbit', 'redFox', 'catCalico', 'coyote', 'jackrabbit', 'catTabby']) {
  const spec = (PRESETS as any)[name], d = dims(spec)
  poseSet.forEach(([gk, ps], i) => {
    const out = PARTS.map(() => new Float32Array(16 * 2))
    const pose = { ...restPose(), ...ps, gait: spec.habits[gk] }
    writePose(spec, d, pose, out, 1)
    emit({ kind: 'pose', name, i, gait: pose.gait, p: Object.fromEntries(POSE_KEYS.map((k) => [k, (pose as any)[k]])), mats: out.map((a) => Array.from(a.slice(16))) })
  })
}

// ---- groups on an analytic world, with a rider circling them (and a fast pass)
const TREES = [{ x: 12, z: 0, y: 1.2, height: 12, r: 0.3 }, { x: -6, z: -8, y: 1.1, height: 6, r: 0.2 }, { x: 20, z: -20, y: 1.3, height: 3, r: 0.15 }]
const worldFor = (cx: number, cz: number, withTree: boolean) => ({
  ground: (x: number, z: number) => (Math.hypot(x - cx, z - cz) > 60 || (Math.floor(x / 3) + Math.floor(z / 3)) % 11 === 0 ? null : 1 + 0.3 * Math.sin(x * 0.2)),
  ...(withTree ? { tree: (x: number, z: number, r: number) => { let best: any = null, bd = r; for (const t of TREES) { const d = Math.hypot(t.x - x, t.z - z); if (d < bd) { bd = d; best = t } } return best } } : {}),
})
const GROUPS = ['greySquirrel', 'redSquirrel', 'rabbit', 'brushRabbit', 'redFox', 'coyote', 'catTabby', 'jackrabbit']
GROUPS.forEach((name, gi) => {
  const spec = (PRESETS as any)[name]
  const variants = name === 'catTabby' ? [[PRESETS.catTabby, 3], [PRESETS.catBlack, 2.5], [PRESETS.catCalico, 0.8], [PRESETS.catTuxedo, 1.5]] as [any, number][] : name === 'greySquirrel' ? [[PRESETS.greySquirrel, 0.65], [PRESETS.foxSquirrel, 0.35]] as [any, number][] : undefined
  const f = new Group(spec, 4, -3, 100 + gi * 17, worldFor(4, -3, gi !== 3 && gi !== 4) as any, gi === 7 ? 5 : undefined, variants)
  const dt = 0.05
  for (let s = 0; s <= 3200; s++) {
    const t = s * dt
    const threats = t > 10 && Math.floor(t / 20) % 2 === 0 ? [{ x: 4 + Math.cos(t * 0.5) * 14, z: -3 + Math.sin(t * 0.5) * 14, speed: gi % 2 ? 9 : 4 }] : []
    if (s > 0) f.update(dt, threats)
    if (s % 100 === 0) emit({ kind: 'group', name, i: s, n: f.critters.length, critters: f.critters.map((c: any) => ({ spec: c.spec.name, state: c.state, tint: c.tint, gait: c.pose.gait, p: POSE_KEYS.map((k) => c.pose[k]), t: c.t, v: c.v, tree: c.tree ? 1 : 0 })) })
  }
})

// ---- the whole Critters on a synthetic city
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
// the patched critters.ts
let src = readFileSync(resolve(root, 'src/render/critters.ts'), 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
src = src.replace('import { CritterDrawer, Group, PRESETS, CAT_COATS, rng, type CritterSpec, type CritterWorld, type Tree } from \'critterkit\'',
  `import { Group, PRESETS, CAT_COATS, rng, writePose, dims as cdims, type CritterSpec, type CritterWorld, type Tree } from 'critterkit'
class CritterDrawer {
  drawn = 0
  last = new Map<string, { n: number; mats: Float32Array[]; colors: Float32Array; dims: any }>()
  constructor(_s: any, _o: any) { (globalThis as any).__drawer = this }
  draw(groups: Iterable<Group>, show?: (x: number, z: number) => number): void {
    this.last = new Map(); this.drawn = 0
    for (const f of groups) for (const b of f.critters) {
      let k = this.last.get(b.spec.name)
      if (!k) { k = { n: 0, mats: Array.from({ length: 20 }, () => new Float32Array(16 * 4096)), colors: new Float32Array(4 * 4096), dims: cdims(b.spec) }; this.last.set(b.spec.name, k) }
      const size = show ? show(b.pose.x, b.pose.z) : 1
      if (size <= 0) continue
      b.pose.size = size
      writePose(b.spec, k.dims, b.pose, k.mats, k.n)
      k.colors.set([b.tint[0], b.tint[1], b.tint[2], 1], k.n * 4)
      k.n++; this.drawn++
    }
  }
}
`)
src = src.replace("import type { Scene } from '@babylonjs/core/scene'\n", 'type Scene = any\n')
const patched = resolve(dirname(OUT), 'critters-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const B: any = await import(patched)
const SC = [
  { name: 'paris-cats', region: 'paris', lat: 48.8861, lon: 2.3303, dense: false, T: 300 },
  { name: 'sf-dense', region: 'san-francisco', lat: 37.80, lon: -122.41, dense: true, T: 300 },
  { name: 'paris-dense', region: 'paris', lat: 48.86, lon: 2.34, dense: true, T: 300 },
  { name: 'sf-sparse', region: 'san-francisco', lat: 37.7957, lon: -122.3935, dense: false, T: 300 },
]
for (const sc of SC) {
  emit({ kind: 'scenario', name: sc.name, region: sc.region, lat: sc.lat, lon: sc.lon, dense: sc.dense, T: sc.T })
  const bd = new B.Critters(null, city, sc.region, { lat: sc.lat, lon: sc.lon }, sc.dense)
  const dt = 0.05
  for (let s = 0; s * dt <= sc.T; s++) {
    const t = s * dt
    const at = { x: Math.cos(t * 0.05) * 150 + t * 0.9 - 100, z: Math.sin(t * 0.05) * 150 }
    bd.update(dt, at)
    if (s % 300 === 0) {
      const d = (globalThis as any).__drawer
      const kinds: any = {}
      for (const [nm, k] of d.last) kinds[nm] = { n: k.n, mats: wsum(k.mats.map((m: Float32Array) => wsum(m.subarray(0, k.n * 16)))), cs: wsum(k.colors.subarray(0, k.n * 4)) }
      emit({ kind: 'frame', sc: sc.name, i: s, at, drawn: bd.drawnCount, ngroups: bd.groups.length, groups: bd.groups.map((f: any) => ({ spec: f.spec.name, x: f.x, z: f.z, critters: f.critters.map((b: any) => [b.spec.name, b.state, b.pose.x, b.pose.y, b.pose.z, b.pose.heading, b.pose.surface, b.pose.sit]) })), kinds })
    }
  }
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines -> ${OUT}`)
