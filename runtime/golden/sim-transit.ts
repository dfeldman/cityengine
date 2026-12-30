/**
 * GOLDEN for runtime/geo/sim/trains.hpp (src/render/life.ts's trains) + Traffic.setTransit: the real Life class on a Babylon NullEngine runs the rails of a city's tiles
 * (tile by tile as game.ts onTile does: addStops, addRails), its transitBodies go to traffic.setTransit the next frame, and the scripted rider rides the street the
 * first street tram runs along. Same driver as sim-traffic.ts otherwise. ONE (city, seed) PER PROCESS (runtime/golden/sim-transit.sh).
 * (header of sim-traffic.ts follows)  GOLDEN for runtime/geo/sim/traffic.hpp: the TS Traffic sim (src/sim/traffic.ts) on a decoded ride graph (the CityGraph stand-in), a few thousand steps from a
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
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { Life } from '../../src/render/life.ts'
import { SF_STOCK } from '../../src/render/sf/trains.ts'
import { PARIS_STOCK } from '../../src/render/paris/trains.ts'
import { adaptTile } from '../../src/map/adapt.ts'
import { Traffic, TRAFFIC, laneOf, type RiderNow } from '../../src/sim/traffic.ts'
import { Crowd, CROWD } from '../../src/sim/crowd.ts'
import { Signals, drives } from '../../src/sim/signals.ts'
import { SIZE, boxOf } from '../../src/sim/collide.ts'
import { SHARES_SF } from '../../src/sim/two-wheelers.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'sf-mini,debussy-mini').split(','), SEED0 = +arg('seed0', '1'), SEEDS = +arg('seeds', '2'), STEPS = +arg('steps', '2400'), DT = +arg('dt', '0.05'), EVERY = +arg('every', '25')

export function mulberry32(seed: number): () => number {
  let a = seed >>> 0
  return () => { a = (a + 0x6D2B79F5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
}
let randomCalls = 0
Math.random = () => { randomCalls++; return 0.5 }  // (Babylon may draw ids from it before the first step: counted, not asserted)
const SRC = ['src/render/life.ts', 'src/sim/traffic.ts', 'src/sim/signals.ts', 'src/sim/collide.ts', 'src/sim/two-wheelers.ts', 'src/city/graph.ts', 'src/sim/navigate.ts']
const mtimes = Object.fromEntries(SRC.map((f) => [f, new Date(statSync(f).mtimeMs).toISOString()]))
const nz = (v: unknown): unknown => (v === undefined ? null : v)
mkdirSync('runtime/golden/out', { recursive: true })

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
  // ---- the transit: the real Life on a NullEngine, fed the city's tiles in index order (game.ts:1778 onTile)
  const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
  const stock = city.startsWith('sf') ? SF_STOCK : PARIS_STOCK
  const engine = new NullEngine(); const scene = new Scene(engine)
  const life = new Life(scene, { rails: [] } as never, { cars: 10, buses: 4, people: 10 }, stock, [], false)
  const terrain = { heightAt: (x: number, z: number) => 0.002 * x - 0.0015 * z + (x * x + z * z) * 1e-6 } as never
  const tiles: unknown[] = []
  const railList: { kind: string; points: number[]; heights?: number[] }[] = []
  for (const t of index.tiles) {
    const p = `${dir}/${t.tx}_${t.ty}.json`
    let a: any
    try { a = adaptTile(JSON.parse(readFileSync(p, 'utf8')), index) } catch { continue }
    const stops = (a.furniture ?? []).filter((f: any) => f.kind === 'tramstop')
    const rails = a.rails ?? []
    if (!stops.length && !rails.length) continue
    life.addStops(stops)
    life.addRails(rails)
    for (const r of rails) railList.push(r)
    tiles.push({ key: `${t.tx}_${t.ty}`, stops: stops.map((f: any) => [f.x, f.z]),
      rails: rails.map((r: any) => ({ id: r.id, kind: r.kind, cable: !!r.cable, light: !!r.light, funicular: !!r.funicular, gondola: !!r.gondola, disused: !!r.disused, points: r.points, heights: r.heights ?? null })) })
  }
  const kindDump = (k: any): unknown => k ? { cars: k.cars, pitch: k.pitch, speed: k.speed, colour: k.colour, shadow: k.shadow, capacity: k.capacity, deck: k.deck ?? null, stops: !!k.stops,
    liveries: k.liveries ?? null, variants: [{ pitch: k.pitch, shadow: k.shadow, liveries: k.liveries ?? null, head: !!k.head, tail: !!k.tail }, ...(k.variants ?? []).map((v: any) => ({ pitch: v.pitch ?? k.pitch, shadow: v.shadow ?? k.shadow, liveries: v.liveries ?? k.liveries ?? null, head: !!v.head, tail: !!v.tail }))] } : null
  put({ k: 'stock', region: city.startsWith('sf') ? 'sf' : 'paris', minLine: stock.minLine, rail: kindDump(stock.rail), metro: kindDump(stock.metro), tram: kindDump(stock.tram), cable: kindDump(stock.cable), light: kindDump(stock.light), gondola: kindDump(stock.gondola) })
  put({ k: 'tiles', tiles })
  const L = life as any
  put({ k: 'rails', rails: L.rails.map((r: any) => [r.kind, r.length, r.points.length, r.stops, r.heights ? 1 : 0]), trains: L.trains.map((t: any) => [t.rail, t.s, t.dir, t.speed, t.variant]) })
  // game.ts:1720 life.trackDirection (the street graph's edges near the track's middle; edgesNear stands as every edge within 60 m of it, in graph order)
  life.trackDirection = (pts) => {
    let n = 0
    for (let i = 1; i < pts.length; i++) n += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
    let acc = 0, mid = pts[0], dir2 = { x: 0, z: 1 }
    for (let i = 1; i < pts.length; i++) {
      const l = Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
      if (acc + l >= n / 2) { const t = (n / 2 - acc) / (l || 1); mid = { x: pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, z: pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t }; dir2 = { x: (pts[i].x - pts[i - 1].x) / (l || 1), z: (pts[i].z - pts[i - 1].z) / (l || 1) }; break }
      acc += l
    }
    let best: { d: number; q: { x: number; z: number }; e?: any } | null = null
    for (const e of edges) {
      if (e.foot) continue
      if (distance(e.points[0], mid) > 400 && distance(e.points[e.points.length - 1], mid) > 400) continue
      for (let i = 1; i < e.points.length; i++) {
        const a = e.points[i - 1], b = e.points[i]
        const dx = b.x - a.x, dz = b.z - a.z
        const t = Math.max(0, Math.min(1, ((mid.x - a.x) * dx + (mid.z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
        const q = { x: a.x + dx * t, z: a.z + dz * t }
        const d = Math.hypot(mid.x - q.x, mid.z - q.z)
        if (d < 12 && (!best || d < best.d)) best = { d, q, e }
      }
    }
    if (!best) return undefined
    if (best.d < 0.5) return { dir: null, d: best.d, lane: best.e ? laneOf(best.e) : 0 }
    if (best.e?.oneway) {
      const ep = best.e.points
      let sx = 0, sz = 0
      for (let i = 1; i < ep.length; i++) { sx += ep[i].x - ep[i - 1].x; sz += ep[i].z - ep[i - 1].z }
      if (best.e.onewayBack) { sx = -sx; sz = -sz }
      return { dir: sx * dir2.x + sz * dir2.z >= 0 ? 1 : -1, d: best.d, lane: best.d, keep: true }
    }
    const side = (mid.x - best.q.x) * dir2.z - (mid.z - best.q.z) * dir2.x
    return { dir: side > 0 ? 1 : -1, d: best.d, lane: best.e ? laneOf(best.e) : 0 }
  }
  // the scripted rider: starts on a long driveable street picked by the seed, rides 5 m/s, stands 100 steps in every 600
  const cand = edges.filter((e) => drives(e) && e.length >= 60)
  const draw = Math.floor(R() * cand.length)  // (the C++ mirror draws it too, so the generator streams stay equal)
  const street = L.rails.find((r: any) => r.kind >= 2 && r.kind <= 4) ?? L.rails[0]
  const sm = street ? street.points[Math.floor(street.points.length / 2)] : { x: 0, z: 0 }
  let rEdge = cand.reduce((b, e) => { const m = e.points[Math.floor(e.points.length / 2)]; return Math.hypot(m.x - sm.x, m.z - sm.z) < Math.hypot(b.points[Math.floor(b.points.length / 2)].x - sm.x, b.points[Math.floor(b.points.length / 2)].z - sm.z) ? e : b }, cand[draw])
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
    traffic.setTransit(life.transitBodies)       // game.ts:4037: the bodies where Life last drew them
    life.riderAboard = false
    const hits = traffic.update(DT, rider, near)
    crowd.update(DT, at, near, traffic.footprints())      // game.ts:4105 order: traffic.update … crowd.update(footprints) → setCyclists(cycleBodies)
    traffic.setCyclists(crowd.cycleBodies())
    life.update(DT, traffic.all, crowd.all, at, undefined, terrain, at)    // game.ts:4167
    const leader = traffic.leaderFor(rider)
    const ahead = boxOf(at.x + Math.sin(h) * 0.5, at.z + Math.cos(h) * 0.5, h, SIZE.bike)
    const wall = traffic.solidAt(rider, ahead)
    const side = traffic.alongside(rider)
    const wv = traffic.weave(rider, side.left, side.right, 0, null, [])
    let sS = 0, sSp = 0, sX = 0, sZ = 0, sH = 0, sId = 0
    for (const v of traffic.all) { sS += v.s; sSp += v.speed; sX += v.at.x; sZ += v.at.z; sH += v.heading; sId += v.id * (v.edgeId % 1000) }
    put({ k: 's', i: step, t: traffic.time, n: traffic.all.length, hits: hits.map((x) => [x.vehicle.id, x.nodeId]), leader: leader ? [leader.gap, leader.speed] : null,
      wall: wall ? wall.id : null, side: [side.left, side.right], weave: wv, sums: [sS, sSp, sX, sZ, sH, sId] })
    let cS = 0, cX = 0, cZ = 0, cP = 0, cY = 0
    for (const w of crowd.all) { cS += w.s; cX += w.at.x; cZ += w.at.z; cP += w.phase; cY += w.dodge + w.id * 1e-3 }
    put({ k: 'c', i: step, n: crowd.all.length, sums: [cS, cX, cZ, cP, cY] })
    {
      const tb = life.transitBodies
      let bx = 0, bz = 0, by = 0, bh = 0, bs = 0, bp = 0
      for (const b of tb) { bx += b.x; bz += b.z; by += b.y; bh += b.heading; bs += b.speed; bp += b.pitch ?? 0 }
      let ts = 0, tv = 0, tw = 0, th = 0, tsh = 0, tsp = 0
      for (const t of L.trains) { ts += t.s; tv += t.v; tw += t.wait; th += t.held ?? 0; tsh += t.shift ?? 0; tsp += t.spin ?? 0 }
      let ax = 0, az = 0, ae = 0, as = 0, ab = 0
      for (const v of traffic.tramViews) { ax += v.at.x; az += v.at.z; ae += v.edgeId; as += v.s; ab += (v.bumped ? 1 : 0) + (v.inBox ? v.inBox.nodeId % 1000 : 0) }
      const ti = life.trainInfo()
      let iy = 0, ihd = 0
      for (const t of ti) { iy += t.y; ihd += t.heading }
      put({ k: 'tr', i: step, nb: tb.length, bsum: [bx, bz, by, bh, bs, bp], nt: L.trains.length, tsum: [ts, tv, tw, th, tsh, tsp], nv: traffic.tramViews.length, vsum: [ax, az, ae, as, ab], info: [ti.length, iy, ihd],
        ids: tb.length ? tb[0].id : null })
    }
    if (step % EVERY === 0) put({ k: 'T', i: step, b: life.transitBodies.map((b) => [b.id, b.x, b.z, b.y, b.heading, b.speed, b.len, b.wid, b.kind, b.pitch ?? null, b.seed ?? null]),
      t: L.trains.map((t: any) => [t.rail, t.s, t.dir, t.speed, t.v, t.wait, t.last, t.variant, t.held ?? 0, t.fixed === undefined ? 'u' : t.fixed, t.shift ?? 0, t.spin ?? null]),
      m: traffic.tramViews.map((v) => [v.edgeId, v.s, v.dir, v.at.x, v.at.z, v.heading, v.y ?? null, v.speed, v.lane, v.inBox ? [v.inBox.nodeId, v.inBox.from] : null, v.bumped ? 1 : 0, v.passed ? 1 : 0, v.transit ?? null]),
      p: life.trainInfo().map((t) => [t.id, t.kind, t.x, t.z, t.y, t.heading, t.v, t.wait, t.stops]) })
    if (step % EVERY === 0) put({ k: 'w', i: step, w: crowd.all.map((w) => [w.id, w.edgeId, w.s, w.dir, w.side, w.speed, w.height, w.phase, w.look.skin, w.look.hair, w.look.top, w.look.bottom,
      w.at.x, w.at.z, w.heading, nz(w.y), nz(w.level), w.park ? 1 : 0, w.kind, nz(w.leader), w.back, w.across, w.dodge, nz(w.offNow), nz(w.nx), nz(w.nz), w.yielding ? 1 : 0, nz(w.yieldSide),
      nz(w.verge), nz(w.keepNow), nz(w.formNow), w.dog ? [w.dog.seed, w.dog.side, w.dog.across] : null, w.dogAt ? [w.dogAt.x, w.dogAt.z] : null, nz(w.dogLead), w.chair ? 1 : 0, w.pram ? 1 : 0, w.skate ? 1 : 0]) })
    if (step % EVERY === 0) put({ k: 'v', i: step, v: traffic.all.map((v) => [v.id, v.edgeId, v.s, v.dir, v.speed, v.lane, v.at.x, v.at.z, v.heading, v.waiting ? 1 : 0, nz(v.still), v.why ?? null, v.refused ?? null,
      v.next ? [v.next.edgeId, v.next.dir, v.next.turn] : null, v.inBox ? [v.inBox.nodeId, v.inBox.from, v.inBox.turn] : null, v.prevBox ? [v.prevBox.nodeId, v.prevBox.from, v.prevBox.turn] : null,
      nz(v.stoppedAt), nz(v.pass), nz(v.lookOff), v.bumped ? 1 : 0, v.passed ? 1 : 0, nz(v.y), nz(v.slope), nz(v.level), v.kind === 'bus' ? 1 : 0, v.taxi ? 1 : 0, v.ride ?? null, v.colour, v.cruise]) })
  }
  put({ k: 'end', randomCalls })
  const f = `runtime/golden/out/sim-transit-${city}-${seed}.jsonl`
  writeFileSync(f, out.join('\n') + '\n')
  console.log(`${f}: ${STEPS} steps, final ${traffic.all.length} vehicles, Math.random calls ${randomCalls}`)
}
