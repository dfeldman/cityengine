/**
 * GOLDEN for runtime/geo/ride: (A) the decoded ride graph and its queries, (B) the rider run with a seeded generator.
 *   npx vite-node runtime/golden/ride.ts -- [cities=cite-mini,sf-mini] [seeds=4] [steps=3000] [dt=0.05]
 * writes runtime/golden/out/ride-graph-<city>.jsonl and ride-run-<city>.jsonl. Source mtimes are in the first line of each file: if a passing
 * test starts failing, compare them before debugging (other sessions edit src/city/ridegraph.ts and ridebin.ts).
 * Math.random is replaced by the seeded generator for the whole run, and its call count is reported (expected 0: the sim has none).
 */
import { readFileSync, writeFileSync, statSync, mkdirSync, existsSync } from 'node:fs'
import { decodeRide, type RideSide } from '../../src/city/ridebin.ts'
import { rideExits, trunkName, mapEdgeAt, locate, project, type RideGraph } from '../../src/city/ridegraph.ts'
import { exits } from '../../src/city/graph.ts'
import { Navigator } from '../../src/sim/navigate.ts'
import { nearestOnGraph, planRoute, isTunnel, tourEdgeCost } from '../../src/sim/route.ts'
import { RiderFrame, type FrameIn } from './ride-loop.ts'
import { modelLevelAt, onLevels, modelWalkCircles } from '../../src/city/model-walks.ts'
import { region } from '../../src/city/region.ts'
import { Projection } from '../../src/city/geo.ts'
import { rideColumns } from '../../src/city/ridebin.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'cite-mini,sf-mini').split(',')
const SEEDS = +arg('seeds', '4'), STEPS = +arg('steps', '3000'), DT = +arg('dt', '0.05')

/** mulberry32 — integer ops only, so the C++ port (tests/ride_*_test.cpp `Mulberry`) is bit-identical */
export function mulberry32(seed: number): () => number {
  let a = seed >>> 0
  return () => {
    a = (a + 0x6D2B79F5) >>> 0
    let t = a
    t = Math.imul(t ^ (t >>> 15), t | 1)
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61)
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296
  }
}
let randomCalls = 0
let gen: () => number = mulberry32(1)
Math.random = () => { randomCalls++; return gen() }

const SRC = ['src/city/ridegraph.ts', 'src/city/ridebin.ts', 'src/sim/navigate.ts', 'src/sim/ride.ts', 'src/sim/route.ts', 'src/city/graph.ts', 'src/city/geo.ts', 'src/city/terrain.ts']
const mtimes = Object.fromEntries(SRC.map((f) => [f, new Date(statSync(f).mtimeMs).toISOString()]))

const load = (city: string): RideGraph => {
  const dir = `public/cities/${city}/v3`
  const b = readFileSync(`${dir}/ride-bike.bin`)
  const side = JSON.parse(readFileSync(`${dir}/ride-bike.side.json`, 'utf8')) as RideSide
  return decodeRide(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, side)
}
const nz = (v: unknown): unknown => (v === undefined || (typeof v === 'number' && !Number.isFinite(v)) ? null : v)
mkdirSync('runtime/golden/out', { recursive: true })

// whole-city decode summaries (paris-centre, san-francisco): counts and checksums over every edge
for (const city of arg('big', 'paris-centre,san-francisco').split(',').filter(Boolean)) {
  const g = load(city)
  let L = 0, X = 0, H = 0, O = 0, N = 0, ease = 0, lane = 0
  for (const e of g.edges.values()) {
    L += e.length; for (const p of e.points) X += p.x + 3 * p.z; if (e.heights) for (const h of e.heights) H += h
    for (const o of e.over) O += o.id * 1e-3 + o.length; if (e.ease) ease++; if (e.lane !== undefined) lane++
  }
  for (const n of g.nodes.values()) N += n.edges.length + n.at.x
  writeFileSync(`runtime/golden/out/ride-summary-${city}.json`, JSON.stringify({ city, mtimes, edges: g.edges.size, nodes: g.nodes.size, L, X, H, O, N, ease, lane }))
  console.log(`${city}: summary ${g.edges.size} edges`)
}
const TURNS = ['left', 'straight', 'right'] as const
const exJ = (xs: ReturnType<typeof exits>) => xs.map((x) => ({ e: x.edgeId, to: x.to, t: x.turn, a: x.angle }))

for (const city of CITIES) {
  const g = load(city)
  const R = mulberry32(12345)
  gen = R
  const out: string[] = []
  const put = (o: unknown): void => { out.push(JSON.stringify(o)) }
  const edges = [...g.edges.values()], nodes = [...g.nodes.values()]
  put({ k: 'meta', city, mtimes, edges: edges.length, nodes: nodes.length })
  for (const e of edges) {
    const ex = e as unknown as Record<string, unknown>
    const flat: number[] = []
    for (const p of e.points) flat.push(p.x, p.z)
    put({
      k: 'edge', id: e.id, a: e.a, b: e.b, length: e.length, width: nz(e.width), walk: nz(e.walk), surface: nz(e.surface), name: nz(e.name), kind: nz(e.kind),
      service: nz(e.service), foot: !!e.foot, oneway: !!e.oneway, onewayBack: !!e.onewayBack, tunnel: !!e.tunnel, bore: !!e.bore, raised: !!e.raised,
      bridge: !!e.bridge, trail: !!e.trail, crossing: !!e.crossing, passage: !!e.passage, noBike: !!e.noBike, authored: !!ex.authored, ridden: !!ex.ridden,
      lane: nz(e.lane), layer: nz(e.layer), ease: nz(e.ease), heights: nz(e.heights), points: flat, over: e.over.map((o) => [o.id, o.reversed ? 1 : 0, o.length]),
    })
  }
  for (const n of nodes) put({ k: 'node', id: n.id, at: [n.at.x, n.at.z], edges: n.edges })
  for (const n of nodes) for (const arr of [null, ...n.edges]) put({ k: 'exits', node: n.id, arr, ride: exJ(rideExits(g, n.id, arr)), plain: exJ(exits(g, n.id, arr)) })
  const names = new Set<string>(['', 'Rue de Rivoli', 'Broadway Street', 'Market St', 'Rue  du  Bac  Ave', 'A St', 'Île de la Cité', 'ÉCOLE Road', 'X', 'Embarcadero',
    'Saint-Germain Boulevard ', "Rue Saint-Louis en l'Île", '😀 Way', 'Lane', ' Lane', 'Rue Lane', 'Great Highway Dr', 'Place de la Concorde'])
  for (const e of edges) if (e.name) names.add(e.name)
  for (const nm of names) put({ k: 'trunk', name: nm, v: nz(trunkName(nm || undefined)) })
  const bb = { x0: Infinity, x1: -Infinity, z0: Infinity, z1: -Infinity }
  for (const n of nodes) { bb.x0 = Math.min(bb.x0, n.at.x); bb.x1 = Math.max(bb.x1, n.at.x); bb.z0 = Math.min(bb.z0, n.at.z); bb.z1 = Math.max(bb.z1, n.at.z) }
  const rp = () => ({ x: bb.x0 - 50 + R() * (bb.x1 - bb.x0 + 100), z: bb.z0 - 50 + R() * (bb.z1 - bb.z0 + 100) })
  for (const e of edges) {
    for (const s of [-5, 0.37 * e.length, e.length * 1.2]) put({ k: 'mapEdgeAt', edge: e.id, s, v: mapEdgeAt(e, s) })
    const p = rp()
    const pr = project(e.points, p)
    put({ k: 'project', edge: e.id, p: [p.x, p.z], r: [pr.d, pr.s, pr.t] })
    const ls = R() * e.length
    const l = locate(g, g, e.id, ls)
    put({ k: 'locate', edge: e.id, s: ls, r: l ? [l.edgeId, l.s, l.reversed] : null })
  }
  for (let i = 0; i < 300; i++) {
    const p = rp()
    const skip = i % 3 === 0
    const r = nearestOnGraph(g, p, skip ? (e) => (e.name ?? '').startsWith('R') : undefined)
    put({ k: 'nearest', p: [p.x, p.z], skip, r: r ? [r.edgeId, r.s, r.at.x, r.at.z, r.d] : null })
  }
  for (let i = 0; i < 80; i++) {
    const e = edges[Math.floor(R() * edges.length)]
    const from = { edgeId: e.id, s: R() * e.length, reversed: R() < 0.5 }
    const to = rp()
    const tour = i % 2 === 1
    const r = tour ? planRoute(g, from, to, nearestOnGraph(g, to, isTunnel), tourEdgeCost) : planRoute(g, from, to)
    const line: number[] = []
    if (r) for (const q of r.line) line.push(q.x, q.z)
    put({ k: 'route', from: [from.edgeId, from.s, from.reversed], to: [to.x, to.z], tour,
      r: r ? { target: [r.target.edgeId, r.target.s, r.target.at.x, r.target.at.z], turnRound: r.turnRound, nodes: r.nodes, leave: [...r.leave.entries()].sort((p, q) => p[0] - q[0]), line, length: r.length } : null })
  }
  put({ k: 'end', randomCalls })
  writeFileSync(`runtime/golden/out/ride-graph-${city}.jsonl`, out.join('\n') + '\n')
  console.log(`${city}: graph golden ${out.length} lines`)

  // ---- (B) the rider ----
  // game.ts:474-487: the loaded graph's foot walks near a model take its levels (the graph dump above is the bake's; a city with no modelWalks is untouched)
  {
    const index = JSON.parse(readFileSync(`public/cities/${city}/v3/index.json`, 'utf8'))
    const specs = region(index.region).modelWalks
    const pr = new Projection(index.origin), modelLevel = modelLevelAt(specs, pr)
    if (modelLevel) {
      const circles = modelWalkCircles(specs, pr), c = rideColumns(g)
      for (let i = 0; i < c.ids.length; i++) {
        let near = false
        for (let p = c.pOff[i]; p < c.pOff[i + 1] && !near; p++) for (const k of circles) if (Math.hypot(c.px[p] - k.x, c.pz[p] - k.z) <= k.r) { near = true; break }
        if (!near) continue
        const e = g.edges.get(c.ids[i])
        if (e?.foot && e.heights) { const r = onLevels(modelLevel, e.points, e.heights); if (r) { e.heights = r.heights; e.onModel = true } }
      }
    }
  }
  const run: string[] = []
  const cov: Record<string, number> = { steps: 0, crossed: 0, turnArounds: 0, arcSteps: 0, jogSteps: 0, late: 0, replans: 0, arrivals: 0, uTurns: 0, walls: 0, holds: 0,
    leaderLimit: 0, cornerLimit: 0, surfaceLimit: 0, easeEdgeSteps: 0, laneEdgeSteps: 0, committedSteps: 0, backUps: 0, requestEdgeSteps: 0, passThrough: 0, routeSteps: 0 }
  for (let seed = 1; seed <= SEEDS; seed++) {
    const rr = mulberry32(seed * 7919 + city.length)
    gen = rr
    const fast = seed % 2 === 0, gps = seed % 3 !== 0, tourMode = seed % 2 === 1
    let e0 = edges[Math.floor(rr() * edges.length)]
    let start = { edgeId: e0.id, s: rr() * e0.length, reversed: rr() < 0.5 }
    // some seeds start where a rarely visited branch is: a dead end ahead, an eased merge, a boulevard lane
    const pick = (f: (e: (typeof edges)[number]) => boolean): void => {
      const c = edges.filter(f)
      if (!c.length) return
      e0 = c[Math.floor(rr() * c.length)]
      start = { edgeId: e0.id, s: rr() * e0.length, reversed: rr() < 0.5 }
    }
    const deg = (id: number): number => g.nodes.get(id)!.edges.length
    if (seed % 5 === 0) { pick((e) => deg(e.a) === 1 || deg(e.b) === 1); const toB = deg(e0.b) === 1; start = { edgeId: e0.id, s: toB ? e0.length * 0.8 : e0.length * 0.2, reversed: !toB } }
    else if (seed % 5 === 1) pick((e) => !!e.ease)
    else if (seed % 5 === 2) pick((e) => !!e.lane)
    else if (seed % 5 === 3 && edges.some((e) => e.onModel)) pick((e) => !!e.onModel)  // a graph with model levels: start on one
    const nav = new Navigator(g, start, rideExits)
    nav.fast = fast
    const frame = new RiderFrame(g, nav)
    frame.ride.speedup = seed % 4 === 3 ? 2.5 : 1
    frame.tourMode = tourMode
    run.push(JSON.stringify({ k: 'run', city, seed, fast, gps, tourMode, speedup: frame.ride.speedup, start, dt: DT, steps: STEPS, mtimes }))
    let pwr = 0, holdLeft = 0
    let lastTurnedAt: number | null = null
    for (let i = 0; i < STEPS; i++) {
      const R2 = rr
      const now = i * DT * 1000
      // ---- the driver (MIRROR in tests/ride_run_test.cpp) ----
      if (i % 40 === 0) { const a = R2(), b = R2(); pwr = a < 0.08 ? 0 : a < 0.12 ? -60 : 120 + b * 250 }
      const u = R2()
      let did = ''
      if (u < 0.003) { const k = Math.floor(R2() * 3); nav.request(TURNS[k]); frame.ownChoiceAt = nav.next()?.nodeId ?? null; did = 'request' }
      else if (u < 0.004) { nav.cycle(R2() < 0.5 ? -1 : 1); did = 'cycle' }
      else if (u < 0.0045) { nav.turnAround(); did = 'turnAround' }
      else if (u < 0.007) { nav.nudge((Math.floor(R2() * 3) - 1) as -1 | 0 | 1); did = 'nudge' }
      else if (u < 0.009) { const w = R2(); nav.weaveTo(w < 0.3 ? null : (R2() - 0.5) * 4); did = 'weave' }
      else if (u < 0.01) { const a = R2(), b = R2(); nav.fence(a < 0.5 ? null : -1, b < 0.5 ? null : 1.5); did = 'fence' }
      if (fast) {
        if (i % 25 === 0) { nav.hold((Math.floor(R2() * 3) - 1) as -1 | 0 | 1); did += '+hold' }
        if (R2() > 0.97) { nav.tap(R2() < 0.5 ? -1 : 1); did += '+tap' }
      }
      if (gps && !frame.destination && !frame.tour) {
        const n = 1 + Math.floor(R2() * 3)
        const left: { x: number; z: number }[] = []
        for (let q = 0; q < n; q++) { const nd = nodes[Math.floor(R2() * nodes.length)]; left.push({ x: nd.at.x, z: nd.at.z }) }
        frame.tour = { left, of: n }
        frame.nextWaypoint()
        frame.routedAt = now
        did += '+goto'
      }
      const lq = R2()
      const leader = lq < 0.03 ? { speed: 2 + R2() * 3, gap: R2() * 25 } : null
      if (holdLeft > 0) holdLeft--
      else if (R2() < 0.004) holdLeft = 20 + Math.floor(R2() * 40)
      const hold = holdLeft > 0
      const wq = R2()
      const wall: [boolean, boolean] = [wq < 0.001, R2() < 0.5]
      const c0 = nav.at()
      const fin: FrameIn = {
        dt: DT, now, power: pwr, hold, leader, wall,
        usualRoom: 7.5 - 4 * (0.5 + 0.5 * Math.sin(0.05 * c0.x)),
        through: Math.max(0, Math.sin(0.1 * c0.z)) * 0.5,
        vaultH: Math.sin(0.07 * c0.x) > 0.8 ? 3.2 : null,
        surfaceOf: (id) => (id % 7 === 0 ? 'cobblestone' : id % 11 === 0 ? 'gravel' : undefined),
        heightAt: (x, z) => 28 + 3 * Math.sin(x * 0.02) + 2 * Math.cos(z * 0.03),
      }
      // ---- one frame ----
      const lateBefore = (nav as unknown as { committed: unknown; intent: unknown })
      const f = frame.step(fin)
      cov.steps++
      cov.crossed += (f.crossed as number[]).length
      if (nav.turnedAroundAt !== lastTurnedAt) { cov.turnArounds++; lastTurnedAt = nav.turnedAroundAt }
      const priv = nav as unknown as { arcAhead: unknown; jog: unknown; committed: unknown; intent: unknown; jogDistance(): number | null }
      if (priv.arcAhead) cov.arcSteps++
      if (priv.jogDistance()) cov.jogSteps++
      if (priv.committed !== null && priv.intent !== priv.committed) cov.late++
      if (priv.committed !== null) cov.committedSteps++
      if (hold) cov.holds++
      if (f.limit === 'leader') cov.leaderLimit++
      if (f.limit === 'corner') cov.cornerLimit++
      if (f.limit === 'surface') cov.surfaceLimit++
      if (nav.edge.ease) cov.easeEdgeSteps++
      if (nav.edge.lane) cov.laneEdgeSteps++
      if (nav.edge.onModel) cov.onModelSteps = (cov.onModelSteps ?? 0) + 1
      if (nav.requestedEdge !== null) cov.requestEdgeSteps++
      if (frame.route) cov.routeSteps++
      if ((f.reverse as number) > 0) cov.backUps++
      void lateBefore
      const j = nav.next()
      if (j.passThrough) cov.passThrough++
      put2(run, {
        k: 'step', i, did, in: { pwr, hold, leader, wall, usualRoom: fin.usualRoom, through: fin.through, vaultH: fin.vaultH },
        nav: { edgeId: nav.position.edgeId, s: nav.position.s, reversed: nav.position.reversed, requested: nav.requested, isCommitted: nav.isCommitted,
          requestedEdge: nav.requestedEdge, travelled: nav.travelled, sideOffset: nav.sideOffset, lastJunction: nav.lastJunction, turnedAroundAt: nav.turnedAroundAt,
          at: nav.at(), ridePoint: nav.ridePoint(), heading: nav.heading(), elevation: nav.elevation(), mapEdge: nav.mapEdgeId(), preferShift: nav.preferShift,
          room: nav.room,
          next: { nodeId: j.nodeId, ahead: j.ahead, deadEnd: j.deadEnd, passThrough: j.passThrough, turns: [...j.turns].sort(), exits: j.exits.map((x) => [x.edgeId, x.turn, x.angle]), names: j.names },
          arc: priv.arcAhead ? 1 : 0, jog: priv.jog ? 1 : 0 },
        f, dest: frame.destination, route: frame.route ? { len: frame.route.length, nodes: frame.route.nodes.length, turnRound: frame.route.turnRound } : null,
      })
    }
    cov.replans += frame.replans; cov.arrivals += frame.arrivals; cov.uTurns += frame.uTurns; cov.walls += frame.walls
    run.push(JSON.stringify({ k: 'runend', seed, replans: frame.replans, arrivals: frame.arrivals, uTurns: frame.uTurns, walls: frame.walls, randomCalls }))
  }
  run.push(JSON.stringify({ k: 'coverage', ...cov }))
  writeFileSync(`runtime/golden/out/ride-run-${city}.jsonl`, run.join('\n') + '\n')
  console.log(`${city}: run golden ${run.length} lines; Math.random calls ${randomCalls}; coverage ${JSON.stringify(cov)}`)
}

function put2(a: string[], o: unknown): void {
  // JSON.stringify writes NaN/Infinity as null; undefined fields are dropped, so make absent ones explicit
  a.push(JSON.stringify(o, (_k, v) => (v === undefined ? null : v)))
}
void existsSync
