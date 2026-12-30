// CARKIT GOLDEN (assetkit/carkit/src: spec.ts, geometry/*, pose.ts): specs, body + wheel geometry, poses, V8 inverse trig, for the C++ port (runtime/geo/carkit).
//   npx vite-node runtime/golden/carkit.ts            (from /Users/dfeldman/cityengine; carkit resolves as the linked package)
// Writes runtime/golden/out/carkit.json:
//   cases[]: archetype x seeds 1..40 (livery none), archetype x every livery x seeds 1..3 (+ trade texts), hand-mutated specs that hit sanitize()'s clamps.
//            each: the input spec, sanitized spec + layout, shapeKey, per-buffer {n, FNV-1a 32 over the LE bytes}, labels, first/last vertex.
//   wheel, pose (slopePose, steerForCurvature, groundPose/wheelDrops/toWorld), atrig (Math.acos/atan/atan2 samples), rng (mulberry32 streams).
import { mkdirSync, statSync, writeFileSync } from 'node:fs'
import { ARCHETYPES, LIVERIES, applyLivery, buildBody, buildWheel, groundPose, painted, randomSpec, rng, sanitize, shapeKey, slopePose, steerForCurvature, toWorld, wheelDrops,
  type CarSpec, type GeometryData } from 'carkit/geometry'

const SEEDS = 40, LIVERY_SEEDS = 3
const AK = '/Users/dfeldman/assetkit/carkit/src/'

function fnv(a: ArrayBufferView): number {
  const b = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < b.length; i++) { h ^= b[i]; h = Math.imul(h, 0x01000193) >>> 0 }
  return h >>> 0
}
const BUFS = ['positions', 'normals', 'colors', 'roles', 'uvs', 'labelIds', 'indices'] as const
function summarize(g: GeometryData) {
  const out: Record<string, unknown> = {}
  for (const k of BUFS) out[k] = { n: g[k].length, fnv: fnv(g[k]) }
  out.labels = g.labels
  const nv = g.positions.length / 3
  const vert = (i: number) => ({ p: Array.from(g.positions.subarray(i * 3, i * 3 + 3)), n: Array.from(g.normals.subarray(i * 3, i * 3 + 3)),
    c: Array.from(g.colors.subarray(i * 4, i * 4 + 4)), r: g.roles[i], uv: Array.from(g.uvs.subarray(i * 2, i * 2 + 2)), l: g.labelIds[i] })
  out.head = [0, 1, 2, 3, 4, 5].filter((i) => i < nv).map(vert)
  out.tail = [nv - 3, nv - 2, nv - 1].filter((i) => i >= 0).map(vert)
  return out
}

const cases: unknown[] = []
const stats = { cases: 0, tris: 0 }
function addCase(id: string, kind: string, spec: CarSpec, extra: Record<string, unknown> = {}) {
  let r
  try { r = buildBody(spec) } catch (e) { console.log('skip', id, String(e).slice(0, 80)); return }
  const g = r.body.build()
  const L = r.layout
  stats.cases++; stats.tris += r.body.triangles
  cases.push({ id, kind, ...extra, spec, shapeKey: shapeKey(spec), sanitized: sanitize(spec), layout: { wheels: L.wheels, wheelbase: L.wheelbase, track: L.track,
    frontAxleZ: L.frontAxleZ, rearAxleZ: L.rearAxleZ, min: L.min, max: L.max, maxSteer: L.maxSteer, spec: L.spec }, geo: summarize(g), alpha: r.body.alpha })
}

// 1. every archetype x seeds, plain
for (const a of ARCHETYPES) for (let seed = 1; seed <= SEEDS; seed++) addCase(`${a}/${seed}/none`, 'plain', randomSpec(a, seed), { a, seed, livery: 'none' })
// 2. every archetype x every livery x a few seeds (the livery changes paint, belt heights, text, and which furniture the body adds)
for (const a of ARCHETYPES) for (const lv of LIVERIES) {
  if (lv === 'none') continue
  for (let seed = 1; seed <= LIVERY_SEEDS; seed++) addCase(`${a}/${seed}/${lv}`, 'livery', randomSpec(a, seed, lv), { a, seed, livery: lv })
}
// 3. trade lettering (delivery text), and an explicit text override on the liveries that letter
for (const a of ['boxtruck', 'stepvan', 'van', 'postvan', 'truckus', 'firetruck', 'sedan']) for (const text of ['BREAD', 'POISSON', 'FRESH BREAD', 'LA BOULANGERIE']) {
  for (const lv of ['delivery', 'police', 'ambulance', 'mail', 'fire'] as const) {
    const spec = { ...randomSpec(a as never, 5, lv), text }
    addCase(`${a}/5/${lv}/${text}`, 'text', spec, { a, seed: 5, livery: lv, text })
  }
}
// 4. the game's call sites: paris/cars.ts taxi-paris with a chosen colour, ratp bus; street-fleet.ts transit bus, taxis
for (let seed = 1; seed <= 12; seed++) {
  const base = randomSpec('sedan', seed)
  const c: [number, number, number] = [0.2 + seed * 0.05, 0.3, 0.9 - seed * 0.04]
  addCase(`paris-taxi/${seed}`, 'game', { ...applyLivery(base, 'taxi-paris'), paint: [...c], paint2: [...c] }, { seed })
  addCase(`ratp/${seed}`, 'game', randomSpec('bus', seed, 'ratp'), { seed })
  addCase(`transit/${seed}`, 'game', randomSpec('bus', seed, 'transit'), { seed })
  addCase(`painted/${seed}`, 'game', painted(randomSpec('hatchback', seed), 'yellow', 'black'), { seed })
}
// 5. hand-mutated specs: sanitize()'s clamps and the awkward body corners (tiny/huge, no room for windows)
for (const a of ARCHETYPES) {
  const b = randomSpec(a, 1)
  addCase(`${a}/stretch`, 'mutate', { ...b, length: b.length * 1.6, height: b.height * 1.5, width: b.width * 1.3 }, { a })
  addCase(`${a}/squash`, 'mutate', { ...b, length: b.length * 0.5, height: b.height * 0.6, wheelRadius: b.wheelRadius * 1.5, hoodLength: b.hoodLength * 3 }, { a })
  addCase(`${a}/windows`, 'mutate', { ...b, sideWindows: 0.4, rearRake: b.rearRake * 4, windscreenRake: b.windscreenRake * 3, cabinLength: b.cabinLength * 2 }, { a })
  addCase(`${a}/wide`, 'mutate', { ...b, sideWindows: 12, tumblehome: b.width * 0.5, clearance: 1, noseHeight: 0.2, beltHeight: 0.4, deckHeight: 3 }, { a })
}
console.log(`cases ${stats.cases}  triangles ${stats.tris}`)

// the shared wheel
const wheel = buildWheel()
const wheelGeo = { ...summarize(wheel.build()), alpha: wheel.alpha, triangles: wheel.triangles }

// poses
const pr = rng(2024)
const R = (lo: number, hi: number) => lo + (hi - lo) * pr()
const slope: unknown[] = []
for (let i = 0; i < 400; i++) {
  const grade = i < 8 ? [0, 0.2, -0.2, 1, -1, 0.0001, 5, -5][i] : R(-0.35, 0.35), bank = i % 3 === 0 ? 0 : R(-0.1, 0.1)
  const p = slopePose(R(-500, 500), R(0, 80), R(-500, 500), R(-7, 7), grade, bank)
  slope.push({ in: [p.x, p.y, p.z, p.yaw, grade, bank], out: p })
}
const steer: unknown[] = []
const gh = (x: number, z: number) => 0.8 * Math.sin(x * 0.11) + 0.5 * Math.cos(z * 0.07 + x * 0.03) + 0.05 * x
const ground: unknown[] = []
for (const a of ['sedan', 'bus', 'boxtruck', 'smart', 'pickup', 'firetruck']) {
  const L = buildBody(randomSpec(a as never, 3)).layout
  for (let i = 0; i < 40; i++) {
    const k = R(-0.3, 0.3)
    steer.push({ a, k, out: steerForCurvature(L, k) })
    const x = R(-300, 300), z = R(-300, 300), yaw = R(-7, 7)
    const gp = groundPose(L, x, z, yaw, gh)
    const lx = R(-2, 2), lz = R(-5, 5), dy = R(-0.2, 0.2)
    const tw = toWorld(x, z, yaw, lx, lz)
    const wd = wheelDrops(L, { x, y: gp.y + dy, z, yaw, pitch: gp.pitch * 0.5, roll: gp.roll * 1.5 }, gh)
    ground.push({ a, in: [x, z, yaw, lx, lz, dy], out: gp, tw, wd })
  }
}
// V8 inverse trig (the system libm differs in the last place on 6-25% of arguments)
const atrig: { acos: number[][]; atan: number[][]; atan2: number[][] } = { acos: [], atan: [], atan2: [] }
const ar = rng(77)
for (let i = 0; i < 6000; i++) {
  const x = i < 5 ? [-1, 1, 0, 0.5, -0.5][i] : ar() * 2 - 1
  atrig.acos.push([x, Math.acos(x)])
  const y = i % 3 === 0 ? (ar() * 2 - 1) * 1e-3 : i % 3 === 1 ? (ar() * 2 - 1) * 10 : (ar() * 2 - 1) * Math.pow(10, ar() * 24 - 6)
  atrig.atan.push([y, Math.atan(y)])
  const a2 = [(ar() * 2 - 1) * 5, (ar() * 2 - 1) * 5]
  if (i % 7 === 0) a2[1] = 0
  atrig.atan2.push([a2[0], a2[1], Math.atan2(a2[0], a2[1])])
}
const rngs = [1, 2, 42, 7919 * 123456 + 17, 2 ** 32 + 5, 0xffffffff, 17 + 104729 * 17, 5e9].map((s) => { const r = rng(s); return { seed: s, out: Array.from({ length: 12 }, () => r()) } })

const mt = (f: string) => statSync(AK + f).mtime.toISOString()
const sources = Object.fromEntries(['spec.ts', 'pose.ts', 'geometry/body.ts', 'geometry/builder.ts', 'geometry/wheel.ts'].map((f) => [f, mt(f)]))
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/carkit.json', JSON.stringify({ sources, seeds: SEEDS, archetypes: ARCHETYPES, liveries: LIVERIES, cases, wheel: wheelGeo,
  pose: { slope, steer, ground }, atrig, rng: rngs }))
console.log('wrote runtime/golden/out/carkit.json')
