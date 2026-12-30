/**
 * GOLDEN for runtime/geo/sim/traffic.hpp: the TS Traffic sim (src/sim/traffic.ts) on a decoded ride graph (the CityGraph stand-in), a few thousand steps from a
 * seeded start, with a scripted rider that couples to it (leaderFor, solidAt, alongside, weave, collisions).
 *   npx vite-node runtime/golden/sim-traffic.ts -- [cities=cite-mini,sf-mini] [seed0=1] [seeds=2] [steps=3000] [dt=0.05] [every=25]
 * ONE (city, seed) PER PROCESS (runtime/golden/sim-traffic.sh): crowd.ts keeps `nextWalkerId` in a module global, and the chair/pram/skate draws hash it,
 * so a second run in the same process starts from other ids than the C++ port does.
 * writes runtime/golden/out/sim-traffic-<city>-<seed>.jsonl. The driver below (MIRROR) is replicated line for line in tests/sim_traffic_test.cpp.
 * Math.random is replaced by a counting seeded generator (expected 0 calls: the sim seeds its own streams).
 */
import { readFileSync, writeFileSync, statSync, mkdirSync } from 'node:fs'
import { decodeRide, type RideSide } from '../../src/city/ridebin.ts'
import { exits } from '../../src/city/graph.ts'
import { distance } from '../../src/city/geo.ts'
import { pointAlong } from '../../src/sim/navigate.ts'
import { Traffic, TRAFFIC, type RiderNow } from '../../src/sim/traffic.ts'
import { Crowd, CROWD } from '../../src/sim/crowd.ts'
import { Signals, drives } from '../../src/sim/signals.ts'
import { SIZE, boxOf } from '../../src/sim/collide.ts'
import { SHARES_SF } from '../../src/sim/two-wheelers.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'cite-mini,sf-mini').split(','), SEED0 = +arg('seed0', '1'), SEEDS = +arg('seeds', '2'), STEPS = +arg('steps', '3000'), DT = +arg('dt', '0.05'), EVERY = +arg('every', '25')

export function mulberry32(seed: number): () => number {
  let a = seed >>> 0
  return () => { a = (a + 0x6D2B79F5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
}
let randomCalls = 0
Math.random = () => { randomCalls++; return 0.5 }
const SRC = ['src/sim/traffic.ts', 'src/sim/signals.ts', 'src/sim/collide.ts', 'src/sim/two-wheelers.ts', 'src/city/graph.ts', 'src/sim/navigate.ts']
const mtimes = Object.fromEntries(SRC.map((f) => [f, new Date(statSync(f).mtimeMs).toISOString()]))
const nz = (v: unknown): unknown => (v === undefined ? null : v)
mkdirSync('runtime/golden/out', { recursive: true })

/** MIRROR (tests/sim_traffic_test.cpp stallsFor): stalls every 6 m along each street edge near the rider, kerb ones 3.2 m right of the line, every 11th across the lane (a car park's), every 13th on a level */
function stallsFor(near: { id: number; length: number; points: { x: number; z: number }[] }[], at: { x: number; z: number }) {
  const out: { x: number; z: number; heading: number; id: number; y?: number; kerb: boolean }[] = []
  for (const e of near) {
    if (e.length < 5) continue
    const n = Math.floor(e.length / 6)
    for (let i = 0; i < n; i++) {
      const a = pointAlong(e.points, i * 6 + 3), b = pointAlong(e.points, i * 6 + 4)
      const h = Math.atan2(b.x - a.x, b.z - a.z)
      const kerb = i % 11 !== 5, off = kerb ? 3.2 : 0.5
      const x = a.x + Math.cos(h) * off, z = a.z - Math.sin(h) * off
      if (Math.hypot(x - at.x, z - at.z) >= 80) continue
      out.push({ x, z, heading: kerb ? h : h + Math.PI / 2, id: e.id * 1000 + i, y: i % 13 === 7 ? 5 : undefined, kerb })
    }
  }
  return out
}

for (const city of CITIES) for (let seed = SEED0; seed < SEED0 + SEEDS; seed++) {
  const dir = `public/cities/${city}/v3`
  const b = readFileSync(`${dir}/ride-bike.bin`)
  const g = decodeRide(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, JSON.parse(readFileSync(`${dir}/ride-bike.side.json`, 'utf8')) as RideSide)
  const R = mulberry32(seed * 7919)
  const out: string[] = []
  const put = (o: unknown): void => { out.push(JSON.stringify(o)) }
  const edges = [...g.edges.values()]
  put({ k: 'meta', city, seed, mtimes, edges: edges.length, dt: DT, steps: STEPS, every: EVERY })
  // MIRROR: signals and the traffic options the C++ test replicates
  const signals = new Signals(g, (id) => id % 3 === 0, () => true)
  const traffic = new Traffic(g, TRAFFIC.dense, {
    signals, zoneFactor: () => 1, carFree: (e) => e.id % 53 === 0, closed: (e) => e.id % 61 === 7, edgeFactor: (e) => (e.id % 7 === 0 ? 0.5 : 1), twoWheelers: SHARES_SF,
  })
  const crowd = new Crowd(g, CROWD.busy, () => 1)
  // the scripted rider: starts on a long driveable street picked by the seed, rides 5 m/s, stands 100 steps in every 600
  const cand = edges.filter((e) => drives(e) && e.length >= 60)
  let rEdge = cand[Math.floor(R() * cand.length)]
  let rDir: 1 | -1 = 1, rs = 10
  const plan = (): { turn: 'left' | 'straight' | 'right'; edgeId: number } | null => {
    const node = rDir > 0 ? rEdge.b : rEdge.a
    const xs = exits(g, node, rEdge.id)
    if (xs.length === 0) return null
    const x = xs[Math.floor(R() * xs.length)]
    return { turn: x.turn, edgeId: x.edgeId }
  }
  let rplan = plan()
  for (let step = 0; step < STEPS; step++) {
    const stand = step % 600 >= 500
    const speed = stand ? 0 : 5
    if (!stand) {
      rs += rDir * speed * DT
      const over = rDir > 0 ? rs - rEdge.length : -rs
      if (over > 0) {
        if (rplan) {
          const n = g.edges.get(rplan.edgeId)!
          const node = rDir > 0 ? rEdge.b : rEdge.a
          rDir = n.a === node ? 1 : -1
          rEdge = n
          rs = rDir > 0 ? over : n.length - over
        } else { rDir = (-rDir) as 1 | -1; rs = rDir > 0 ? 0 : rEdge.length }
        rplan = plan()
      }
    }
    const c0 = pointAlong(rEdge.points, Math.max(0, Math.min(rEdge.length, rs)))
    const c1 = pointAlong(rEdge.points, Math.max(0, Math.min(rEdge.length, rs + rDir * 1.5)))
    let h = Math.atan2(c1.x - c0.x, c1.z - c0.z)
    if (!(Math.abs(c1.x - c0.x) + Math.abs(c1.z - c0.z) > 1e-6)) h = 0
    const at = { x: c0.x + Math.cos(h) * 1.5, z: c0.z - Math.sin(h) * 1.5 }
    const rider: RiderNow = {
      at, heading: h, speed, edgeId: rEdge.id, s: rs, dir: rDir, grade: rEdge.id % 5 === 0 ? -0.06 : 0,
      box: boxOf(at.x, at.z, h, SIZE.bike), turn: rplan?.turn,
    }
    const near = edges.filter((e) => distance(e.points[0], at) < 400 || distance(e.points[e.points.length - 1], at) < 400)
    const hits = traffic.update(DT, rider, near)
    crowd.update(DT, at, near, traffic.footprints())      // game.ts:4105 order: traffic.update … crowd.update(footprints) → setCyclists(cycleBodies)
    traffic.setCyclists(crowd.cycleBodies())
    // MIRROR: the parked cars (game.ts:4163 parkClock: refreshed once a second, after traffic.update; stalls laid along the street edges near the rider)
    if (step % 20 === 0) traffic.setParked(stallsFor(near, at))
    const leader = traffic.leaderFor(rider)
    const ahead = boxOf(at.x + Math.sin(h) * 0.5, at.z + Math.cos(h) * 0.5, h, SIZE.bike)
    const wall = traffic.solidAt(rider, ahead)
    const side = traffic.alongside(rider)
    const wv = traffic.weave(rider, side.left, side.right, 0, null, [])
    const nudged = (step % 7) * 0.1 - 0.2
    const park = traffic.parkedLine(rider, nudged)                      // traffic.ts:607
    const sq = step % 137 === 100 ? traffic.squeezeAround(rider) : null  // :584 lets the standing cars round the rider through
    const creep = traffic.creeping(rider.box)                            // :595
    const parked = [...(traffic as unknown as { parked: Map<number, { at: { x: number; z: number }; heading: number; y?: number; why?: string; passed?: boolean; bumped?: boolean }> }).parked.entries()]
    let sS = 0, sSp = 0, sX = 0, sZ = 0, sH = 0, sId = 0
    for (const v of traffic.all) { sS += v.s; sSp += v.speed; sX += v.at.x; sZ += v.at.z; sH += v.heading; sId += v.id * (v.edgeId % 1000) }
    put({ k: 's', i: step, t: traffic.time, n: traffic.all.length, hits: hits.map((x) => [x.vehicle.id, x.nodeId]), leader: leader ? [leader.gap, leader.speed] : null,
      wall: wall ? wall.id : null, side: [side.left, side.right], weave: wv, sums: [sS, sSp, sX, sZ, sH, sId], park, sq, creep: creep ? 1 : 0, np: parked.length })
    let cS = 0, cX = 0, cZ = 0, cP = 0, cY = 0
    for (const w of crowd.all) { cS += w.s; cX += w.at.x; cZ += w.at.z; cP += w.phase; cY += w.dodge + w.id * 1e-3 }
    put({ k: 'c', i: step, n: crowd.all.length, sums: [cS, cX, cZ, cP, cY] })
    if (step % EVERY === 0) put({ k: 'w', i: step, w: crowd.all.map((w) => [w.id, w.edgeId, w.s, w.dir, w.side, w.speed, w.height, w.phase, w.look.skin, w.look.hair, w.look.top, w.look.bottom,
      w.at.x, w.at.z, w.heading, nz(w.y), nz(w.level), w.park ? 1 : 0, w.kind, nz(w.leader), w.back, w.across, w.dodge, nz(w.offNow), nz(w.nx), nz(w.nz), w.yielding ? 1 : 0, nz(w.yieldSide),
      nz(w.verge), nz(w.keepNow), nz(w.formNow), w.dog ? [w.dog.seed, w.dog.side, w.dog.across] : null, w.dogAt ? [w.dogAt.x, w.dogAt.z] : null, nz(w.dogLead), w.chair ? 1 : 0, w.pram ? 1 : 0, w.skate ? 1 : 0]) })
    if (step % EVERY === 0) put({ k: 'p', i: step, p: parked.map(([id, v]) => [id, v.at.x, v.at.z, v.heading, nz(v.y), v.why ?? null, v.passed ? 1 : 0, v.bumped ? 1 : 0]) })
    if (step % EVERY === 0) put({ k: 'v', i: step, v: traffic.all.map((v) => [v.id, v.edgeId, v.s, v.dir, v.speed, v.lane, v.at.x, v.at.z, v.heading, v.waiting ? 1 : 0, nz(v.still), v.why ?? null, v.refused ?? null,
      v.next ? [v.next.edgeId, v.next.dir, v.next.turn] : null, v.inBox ? [v.inBox.nodeId, v.inBox.from, v.inBox.turn] : null, v.prevBox ? [v.prevBox.nodeId, v.prevBox.from, v.prevBox.turn] : null,
      nz(v.stoppedAt), nz(v.pass), nz(v.lookOff), v.bumped ? 1 : 0, v.passed ? 1 : 0, nz(v.y), nz(v.slope), nz(v.level), v.kind === 'bus' ? 1 : 0, v.taxi ? 1 : 0, v.ride ?? null, v.colour, v.cruise]) })
  }
  put({ k: 'end', randomCalls })
  const f = `runtime/golden/out/sim-traffic-${city}-${seed}.jsonl`
  writeFileSync(f, out.join('\n') + '\n')
  console.log(`${f}: ${STEPS} steps, final ${traffic.all.length} vehicles, Math.random calls ${randomCalls}`)
}
