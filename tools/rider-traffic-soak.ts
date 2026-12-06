/**
 * A RIDER riding through the traffic (src/sim/traffic.ts) on a real city's streets, headless: what the owner feels.
 * tools/traffic-soak.ts holds the rider still; this one rides a random walk of driving streets (mostly straight on,
 * some turns), with a simple hands-off ride model that obeys the same holds the game does (`leaderFor`, `weave`,
 * `alongside`), and counts what is annoying:
 *
 *   hits      moving vehicles that hit the rider (`update`'s collisions)
 *   valve     the never-stuck valve: a STANDING vehicle (<2 m/s) the rider was let THROUGH after being held 5 s (`leaderFor`);
 *             the 20 s one behind a moving vehicle is counted apart
 *   lastres   the last resort: stalled STALL s asking to move, every standing vehicle round them let go
 *   held      seconds the rider stood (<0.5 m/s) behind something, and the count of holds over 3 s
 *   standing  share of vehicles within 60 m of the rider standing still (the "nobody moves" picture)
 *
 *   npx vite-node tools/rider-traffic-soak.ts -- sf-mini [seconds=600] [seed=1]
 */
import { readV2, readV2Tile } from './bake-files.ts'
import { Terrain } from '../src/city/terrain.ts'
import { mapEdges } from '../src/city/ridefile.ts'
import { addEdges, exits, resolve, type CityGraph, type Edge } from '../src/city/graph.ts'
import { onSurface } from '../src/city/package.ts'
import { Signals, drives } from '../src/sim/signals.ts'
import { Traffic, type RiderNow } from '../src/sim/traffic.ts'
import { SIZE, boxOf } from '../src/sim/collide.ts'

const args = process.argv.slice(2).filter((a) => a !== '--')
const city = args[0] ?? 'sf-mini'
const seconds = Number(args[1] ?? 600)
let seed = Number(args[2] ?? 1)
const rnd = (): number => { seed = (seed * 1664525 + 1013904223) % 4294967296; return seed / 4294967296 }
// the traffic's own dice too, so a run repeats
Math.random = rnd

/** rider's cruising speed, m/s; braking and pedalling, m/s²; the stall before the last resort, s */
const CRUISE = 6, BRAKE = 3, ACCEL = 1.2, STALL = 8, SIDE = 1.0
const index = readV2(city, false).index
const terrain = new Terrain(null)
const graph: CityGraph = { nodes: new Map(), edges: new Map() }
for (const e of index.tiles) {
  if (Math.hypot((e.tx + 0.5) * 200, (e.tz + 0.5) * 200) > 1400) continue
  const t = readV2Tile(city, e.tx, e.tz)
  if (!t) continue
  addEdges(graph, mapEdges(t.edges.filter((x) => onSurface(x) && !graph.edges.has(x.id)), terrain))
}
const lit = (id: number): boolean => {
  const n = graph.nodes.get(id)
  if (!n) return false
  const arms = n.edges.map((k) => graph.edges.get(k)!).filter((e) => drives(e))
  return arms.length >= 3 && arms.every((e) => e.walk >= 1.2)
}
const signals = new Signals(graph, lit)
const traffic = new Traffic(graph, 'dense', { signals })
traffic.squeeze = true
const edges = [...graph.edges.values()]

/** where along `e` at `s` (from a), the way `dir` faces */
function place(e: Edge, s: number, dir: 1 | -1): { x: number; z: number; h: number } {
  const p = e.points
  let left = Math.max(0, Math.min(e.length, s))
  for (let i = 1; i < p.length; i++) {
    const L = Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)
    if (left <= L || i === p.length - 1) {
      const w = L > 0 ? Math.min(1, left / L) : 0
      const dx = p[i].x - p[i - 1].x, dz = p[i].z - p[i - 1].z
      return { x: p[i - 1].x + dx * w, z: p[i - 1].z + dz * w, h: Math.atan2(dir * dx, dir * dz) }
    }
    left -= L
  }
  return { x: p[0].x, z: p[0].z, h: 0 }
}

// start on the driving edge nearest the origin
let edge = edges.filter(drives).sort((a, b) => Math.hypot(a.points[0].x, a.points[0].z) - Math.hypot(b.points[0].x, b.points[0].z))[0]
let dir: 1 | -1 = 1
let s = edge.length / 2
let lat = Math.max(0.6, edge.width / 2 - 1.2)
let speed = CRUISE
// cast, not annotated: only a closure assigns it, so TS would narrow it to null everywhere else
let plan = null as { edgeId: number; dir: 1 | -1; turn: 'straight' | 'left' | 'right' } | null
let weaveAt: number | null = null
const stats = { hits: 0, valve: 0, valveMoving: 0, lastres: 0, held: 0, holds3: 0, standingN: 0, standingD: 0, km: 0, junctions: 0 }
const passed = new Set<number>()
const hitIds = new Set<number>()
let heldRun = 0, stall = 0
let near: Edge[] = []
const dt = 0.05

function choose(): void {
  const node = dir > 0 ? edge.b : edge.a
  const ex = exits(graph, node, edge.id).filter((x) => drives(graph.edges.get(x.edgeId)!))
  const r = rnd()
  const want = r < 0.6 ? 'straight' : r < 0.8 ? 'left' : 'right'
  const pick = resolve(ex, want)
  if (!pick) { plan = { edgeId: edge.id, dir: (-dir) as 1 | -1, turn: 'straight' }; return }
  const ne = graph.edges.get(pick.edgeId)!
  plan = { edgeId: ne.id, dir: ne.a === node ? 1 : -1, turn: pick.turn }
}
choose()

for (let t = 0; t < seconds; t += dt) {
  if (Math.round(t / dt) % 20 === 0) {
    const p = place(edge, s, dir)
    near = edges.filter((e) => e.points.some((q) => Math.hypot(q.x - p.x, q.z - p.z) < 320))
  }
  const c = place(edge, s, dir)
  const rx = Math.cos(c.h), rz = -Math.sin(c.h)
  const at = { x: c.x + rx * lat, z: c.z + rz * lat }
  const toNode = dir > 0 ? edge.length - s : s
  const rider: RiderNow = {
    at, heading: c.h, speed, edgeId: edge.id, s, dir, grade: 0,
    turn: toNode < 30 ? plan?.turn : undefined,
    box: boxOf(at.x, at.z, c.h, SIZE.bike),
  }
  for (const h of traffic.update(dt, rider, near)) if (!hitIds.has(h.vehicle.id)) { hitIds.add(h.vehicle.id); stats.hits++; const v = h.vehicle; if (process.env.WHY) console.log(`hit t=${t.toFixed(0)} ${v.kind} v=${v.speed.toFixed(1)} node=${h.nodeId} why=${v.why ?? '-'} inBox=${v.inBox ? v.inBox.turn : '-'} sameEdge=${v.edgeId === edge.id} sameDir=${v.dir === dir} pass=${v.pass ?? '-'} riderV=${speed.toFixed(1)} toNode=${toNode.toFixed(0)} turn=${plan?.turn} w=${edge.width.toFixed(1)}`) }
  // the weave, inside the street and the cars beside the rider
  const side = traffic.alongside(rider)
  const half = edge.width / 2 - 0.5
  const left = Math.max(side.left, -half - lat), right = Math.min(side.right, half - lat)
  const want = Math.max(0.6, edge.width / 2 - 1.2) - lat
  const shift = traffic.weave(rider, left, right, want, weaveAt === null ? null : weaveAt - lat)
  weaveAt = shift === null || Math.abs(shift) < 0.05 ? null : lat + shift
  if (shift) lat += Math.sign(shift) * Math.min(Math.abs(shift), SIDE * dt)
  const lead = traffic.leaderFor(rider, shift ?? 0)
  for (const v of traffic.all) if (v.passed && !passed.has(v.id)) { passed.add(v.id); if (Math.hypot(v.at.x - at.x, v.at.z - at.z) < 30) { if (v.speed < 2) stats.valve++; else stats.valveMoving++; if (process.env.WHY) console.log(`valve t=${t.toFixed(0)} ${v.kind} v=${v.speed.toFixed(1)} why=${v.why ?? '-'} refused=${v.refused ?? '-'} inBox=${!!v.inBox} sameEdge=${v.edgeId === edge.id} sameDir=${v.dir === dir} riderToNode=${toNode.toFixed(0)} riderTurn=${plan?.turn} w=${edge.width.toFixed(1)}`) } }
  // a speed the rider can stop from before the leader's tail
  const cap = lead ? Math.sqrt(2 * BRAKE * Math.max(0, lead.gap - 0.5)) + Math.max(0, lead.speed) * 0.5 : Infinity
  speed = Math.max(0, Math.min(speed + ACCEL * dt, CRUISE, cap))
  if (cap < speed) speed = cap
  if (speed < 0.5 && lead) { stats.held += dt; heldRun += dt } else { if (heldRun > 3) stats.holds3++; heldRun = 0 }
  stall = speed < 0.3 ? stall + dt : 0
  if (stall > STALL) { stats.lastres++; traffic.squeezeAround(rider); stall = 0 }
  for (const v of traffic.all) if (Math.hypot(v.at.x - at.x, v.at.z - at.z) < 60) { stats.standingD++; if (v.speed < 0.1) stats.standingN++ }
  // ride on, and across the junction onto the planned street
  s += dir * speed * dt
  stats.km += speed * dt / 1000
  if (s < 0 || s > edge.length) {
    const over = s < 0 ? -s : s - edge.length
    const ne = graph.edges.get(plan!.edgeId)!
    if (ne.id !== edge.id) stats.junctions++
    edge = ne; dir = plan!.dir
    s = dir > 0 ? over : edge.length - over
    lat = Math.max(-edge.width / 2 + 0.5, Math.min(edge.width / 2 - 0.5, lat))
    weaveAt = null
    choose()
  }
}
const per10 = (n: number): string => (n / seconds * 600).toFixed(1)
console.log(`${city} ${seconds}s seed ${args[2] ?? 1}: ${stats.km.toFixed(1)} km, ${stats.junctions} junctions`)
console.log(`  hits ${stats.hits} (${per10(stats.hits)}/10min)  valve ${stats.valve} (${per10(stats.valve)}/10min, +${stats.valveMoving} behind moving)  lastres ${stats.lastres}`)
console.log(`  vehicles near avg ${(stats.standingD / (seconds / dt)).toFixed(1)}, total now ${traffic.all.length}`)
console.log(`  held ${stats.held.toFixed(0)} s (${(stats.held / seconds * 100).toFixed(1)}%), holds>3s ${stats.holds3}  standing near ${(stats.standingN / Math.max(1, stats.standingD) * 100).toFixed(1)}%`)
