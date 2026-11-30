/**
 * GTB's engine adapter (docs/GTB.md): the ONLY file that knows game.ts internals. game.ts hands `createWorld` the
 * closures it needs (getters and small functions, grouped there under `// GTB`) and gets back a GtbWorld.
 */
import type { Scene } from '@babylonjs/core/scene'
import type { Blip, Car, GtbWorld, LatLon, Walker, XZ } from './api.ts'
import type { CityGraph } from '../city/graph.ts'
import type { Position } from '../sim/navigate.ts'
import { planRoute, type Route } from '../sim/route.ts'
import { PLACES } from './content/places.ts'

/** placeName(): how far a named GTB place may be to name a spot with no landmark or street */
const PLACE_NAME_M = 400

/** snap gives up beyond this (metres) */
export const SNAP_MAX = 400
/** tries at a random street point before giving up */
const RANDOM_TRIES = 40
/** the snapping grid's cell (metres) */
const CELL = 50
/** routePath's default spacing (metres) */
const PATH_STEP = 5
/** airborne(): the drop is judged over this window (s)… */
const AIR_WINDOW_S = 0.5
/** …at least this fast (world m/s)… */
const AIR_MIN_SPEED = 5
/** …falling at least this much per metre ridden (a 30% slope: stairs, ramps, kerb steps; Paris streets top out near 15%)… */
const AIR_GRADE = 0.3
/** …and at least this far (m); more than AIR_MAX_DROP or a horizontal hop past AIR_MAX_HOP is a teleport or a lift */
const AIR_MIN_DROP = 0.4, AIR_MAX_DROP = 15, AIR_MAX_HOP = 30

/**
 * Extras beyond the GtbWorld contract (api.ts), on the object createWorld returns: the core feature-detects them
 * (`(world as GtbWorld & Partial<GtbWorldExtras>).energy?.()`), so fakes and tests can leave them out.
 */
export interface GtbWorldExtras {
  /** couch mode's energy bar, 0 empty … 1 full; null without one (trainer, ?dev=1) */
  energy(): number | null
  /** fill the bar and lift the bonk (no-op without one) */
  refillEnergy(): void
  addEnergy?(fraction: number): void
  /** the rider's ground height as drawn (bridges and decks counted) */
  riderY(): number
  heldAhead?(): boolean
  /**
   * True while the rider is dropping steeply at speed. The game has no jumps, so this is the nearest thing: stairs,
   * ramps and kerb steps taken fast. Sampled when called — call it every frame.
   */
  airborne(): boolean
  /**
   * The kerb beside the street nearest p (`side` +1 right of the edge's direction, -1 left): the point just off the
   * carriageway and the street's heading there. null on bridges, footways, crossings, park paths, model decks.
   */
  kerb(p: XZ, side: number): { at: XZ; heading: number } | null
  /** dress the player as someone else (a ZOÉ chapter); null gives back the rider's own look */
  dressRider(look: { skin: string; hair: string; top: string; bottom: string } | null): void
  /** the player's body becomes a story lead's own (gtb/avatars.ts LOOKS) */
  wearRider?(who: 'jm' | 'zoe'): void
  /**
   * The cutscene camera (core/cinema.ts): 'orbit' round the rider, 'two-shot' of the rider and `target`, 'wide'
   * establishing shot; 'off' blends back to the chase camera. Letterbox bars come with any shot. Only the ground
   * chase camera is taken over (not the high view, not aboard).
   */
  cinema(mode: 'off' | 'orbit' | 'two-shot' | 'wide', target?: XZ | null): void
  /**
   * TEST ONLY (tools/gtb-ride-bot.mjs): hold the rider at `mps` world m/s (a PI controller on the watts, capped at the
   * rider's top speed, the energy bar neither spent nor capping it); null hands the pedals back. Never called in play.
   */
  cruise(mps: number | null): void
  /** TEST ONLY: ghostTraffic — cars neither hold, block nor hit the rider. Off until called. */
  testMode(o: { ghostTraffic?: boolean }): void
  /**
   * The hour, changed live and blended over fadeS seconds (src/gtb/mood.ts; content/score.ts MISSION_MOOD): colours,
   * fog, lit windows; the sun's direction stays (baked shadows). null = back to the load-time hour.
   */
  setTimeOfDay(t: 'dawn' | 'day' | 'dusk' | 'night' | null, fadeS?: number): void
}

export interface WorldDeps {
  scene: Scene
  rides: CityGraph
  /** edges never to snap onto (the gondola, lifts) */
  skipEdge: (e: { id: number; name?: string }) => boolean
  pos(): XZ
  heading(): number
  speed(): number
  time(): number
  travelled(): number
  toLocal(ll: LatLon): XZ
  toLatLon(p: XZ): LatLon
  /** landmarks with their world positions, for names */
  landmarks(): { x: number; z: number; name: string }[]
  groundY(p: XZ): number
  /** the GPS: set or clear the GTB-owned destination */
  setWaypoint(p: XZ | null, label?: string): void
  /** metres left on the GPS route to the GTB waypoint, null without one */
  waypointDistance(): number | null
  /** the ride's base speedup multiplied by f */
  setSpeedFactor(f: number): void
  halt(): void
  hold(on: boolean): void
  teleport(p: XZ): void
  setBikeColour(frame: string, accent?: string): void
  standingBike?(spot: { x: number; z: number; heading: number }, look: { frame: string; accent?: string }): { move(s: { x: number; z: number; heading: number }): void; remove(): void }
  swapBike?(bikeAt: { x: number; z: number; heading: number }, look: { frame: string; accent?: string }): Promise<{ move(s: { x: number; z: number; heading: number }): void; remove(): void } | null | false>
  locomotion?(): 'bike' | 'foot'
  walkers(): readonly Walker[]
  cars(): readonly Car[]
  setBlips(b: Blip[]): void
  banner(title: string, sub?: string, ms?: number): void
  note(text: string): void
  action(text: string | null, tap?: () => void): void
  paused(): boolean
  energy(): number | null
  refillEnergy(): void
  addEnergy?(fraction: number): void
  riderY(): number
  heldAhead?(): boolean
  dressRider?(look: { skin: string; hair: string; top: string; bottom: string } | null): void
  wearRider?(who: 'jm' | 'zoe'): void
  cinema?(mode: 'off' | 'orbit' | 'two-shot' | 'wide', target?: XZ | null): void
  cruise?(mps: number | null): void
  testMode?(o: { ghostTraffic?: boolean }): void
  setTimeOfDay?(t: 'dawn' | 'day' | 'dusk' | 'night' | null, fadeS?: number): void
}

type OnGraph = { edgeId: number; s: number; at: XZ; d: number; seg: number }

export function createWorld(d: WorldDeps): GtbWorld & GtbWorldExtras {
  const g = d.rides
  /*
   * A grid of the graph's segments, so snapping is a few cells' work rather than a scan of every edge (60k in
   * paris-centre: 25 ms a snap). Rebuilt when the streamed graph has grown.
   */
  let grid: Map<number, number[]> | null = null
  let segs: { e: number; i: number; run: number }[] = []
  let gridEdges = -1
  const key = (cx: number, cz: number): number => (cx + 32768) * 65536 + (cz + 32768)
  const build = (): void => {
    grid = new Map()
    segs = []
    for (const e of g.edges.values()) {
      if (d.skipEdge(e)) continue
      let run = 0
      for (let i = 1; i < e.points.length; i++) {
        const a = e.points[i - 1]
        const b = e.points[i]
        const n = segs.push({ e: e.id, i, run }) - 1
        run += Math.hypot(b.x - a.x, b.z - a.z)
        const x0 = Math.floor(Math.min(a.x, b.x) / CELL), x1 = Math.floor(Math.max(a.x, b.x) / CELL)
        const z0 = Math.floor(Math.min(a.z, b.z) / CELL), z1 = Math.floor(Math.max(a.z, b.z) / CELL)
        for (let cx = x0; cx <= x1; cx++) for (let cz = z0; cz <= z1; cz++) {
          const k = key(cx, cz)
          const l = grid.get(k)
          if (l) l.push(n); else grid.set(k, [n])
        }
      }
    }
    gridEdges = g.edges.size
  }
  const near = (p: XZ): OnGraph | null => {
    if (!grid || gridEdges !== g.edges.size) build()
    const cx = Math.floor(p.x / CELL), cz = Math.floor(p.z / CELL)
    let best: OnGraph | null = null
    const seen = new Set<number>()
    for (let ring = 0; ring <= Math.ceil(SNAP_MAX / CELL) + 1; ring++) {
      // nothing in a further ring can beat what is already found
      if (best && (ring - 1) * CELL > best.d) break
      for (let ix = -ring; ix <= ring; ix++) for (let iz = -ring; iz <= ring; iz++) {
        if (Math.max(Math.abs(ix), Math.abs(iz)) !== ring) continue
        for (const n of grid!.get(key(cx + ix, cz + iz)) ?? []) {
          if (seen.has(n)) continue
          seen.add(n)
          const sg = segs[n]
          const pts = g.edges.get(sg.e)!.points
          const a = pts[sg.i - 1]
          const b = pts[sg.i]
          const dx = b.x - a.x, dz = b.z - a.z
          const len = Math.hypot(dx, dz) || 1e-6
          const t = Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / (len * len)))
          const q = { x: a.x + dx * t, z: a.z + dz * t }
          const dd = Math.hypot(q.x - p.x, q.z - p.z)
          if (!best || dd < best.d) best = { edgeId: sg.e, s: sg.run + len * t, at: q, d: dd, seg: n }
        }
      }
    }
    return best
  }
  /** the better of setting off either way along the start's street */
  const plan = (from: XZ, to: XZ): Route | null => {
    const a = near(from)
    const b = near(to)
    if (!a || !b || a.d > SNAP_MAX || b.d > SNAP_MAX) return null
    let best: Route | null = null
    for (const reversed of [false, true]) {
      const start: Position = { edgeId: a.edgeId, s: a.s, reversed }
      const r = planRoute(g, start, b.at, b)
      if (r && (!best || r.length < best.length)) best = r
    }
    return best
  }
  const resample = (line: XZ[], step: number): XZ[] => {
    if (line.length < 2) return line.map((p) => ({ x: p.x, z: p.z }))
    const out: XZ[] = [{ x: line[0].x, z: line[0].z }]
    let carry = 0
    for (let i = 1; i < line.length; i++) {
      const a = line[i - 1]
      const b = line[i]
      const l = Math.hypot(b.x - a.x, b.z - a.z)
      let s = step - carry
      while (s <= l) {
        const t = s / l
        out.push({ x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t })
        s += step
      }
      carry = l - (s - step)
    }
    const last = line[line.length - 1]
    const end = out[out.length - 1]
    if (Math.hypot(end.x - last.x, end.z - last.z) > 0.5) out.push({ x: last.x, z: last.z })
    return out
  }
  const placeName = (p: XZ): string => {
    let best: { name: string; d: number } | null = null
    for (const l of d.landmarks()) {
      const dd = Math.hypot(l.x - p.x, l.z - p.z)
      if (dd < 150 && (!best || dd < best.d)) best = { name: l.name, d: dd }
    }
    if (best) return best.name.replace(/ — .*$/, '')
    const on = near(p)
    const street = on && on.d < 150 ? g.edges.get(on.edgeId)?.name : undefined
    if (street) return street
    // no landmark or named street (La Défense's deck, a park): the nearest named GTB place within PLACE_NAME_M
    if (!placeXZ) placeXZ = Object.values(PLACES).map(pl => ({ name: pl.name, p: d.toLocal(pl) }))
    let pb: { name: string; d: number } | null = null
    for (const q of placeXZ) {
      const dd = Math.hypot(q.p.x - p.x, q.p.z - p.z)
      if (dd < PLACE_NAME_M && (!pb || dd < pb.d)) pb = { name: q.name, d: dd }
    }
    return pb ? pb.name : 'somewhere'
  }
  let placeXZ: { name: string; p: XZ }[] | null = null

  // airborne(): a short history of where the rider was and how high
  let hist: { t: number; x: number; z: number; y: number }[] = []
  const airborne = (): boolean => {
    const t = d.time(), p = d.pos(), y = d.riderY()
    const last = hist[hist.length - 1]
    if (last && (t < last.t || Math.hypot(p.x - last.x, p.z - last.z) > AIR_MAX_HOP)) hist = []
    if (!last || t > last.t) hist.push({ t, x: p.x, z: p.z, y })
    while (hist.length > 2 && t - hist[1].t >= AIR_WINDOW_S) hist.shift()
    const a = hist[0]
    if (!a || d.speed() < AIR_MIN_SPEED) return false
    const drop = a.y - y, run = Math.hypot(p.x - a.x, p.z - a.z)
    return drop >= AIR_MIN_DROP && drop <= AIR_MAX_DROP && run > 0.5 && drop / run >= AIR_GRADE
  }

  return {
    scene: d.scene,
    pos: () => d.pos(),
    heading: () => d.heading(),
    speed: () => d.speed(),
    time: () => d.time(),
    travelled: () => d.travelled(),
    toLocal: (ll) => d.toLocal(ll),
    toLatLon: (p) => d.toLatLon(p),
    snap(p) {
      const on = near(p)
      return on && on.d <= SNAP_MAX ? { x: on.at.x, z: on.at.z } : null
    },
    routeLength(from, to) { return plan(from, to)?.length ?? null },
    routePath(from, to, step = PATH_STEP) {
      const r = plan(from, to)
      if (!r) return null
      // the line starts at the street's point nearest `from`; make sure it does
      const a = near(from)
      const line = a && r.line.length && Math.hypot(r.line[0].x - a.at.x, r.line[0].z - a.at.z) > 1 ? [a.at, ...r.line] : r.line
      return resample(line, Math.max(0.5, step))
    },
    randomStreetPoint(at, min, max) {
      // a random spot in the annulus, then a random point on a segment in its grid cell
      if (!grid || gridEdges !== g.edges.size) build()
      for (let t = 0; t < RANDOM_TRIES; t++) {
        const ang = Math.random() * Math.PI * 2
        const r = Math.sqrt(min * min + Math.random() * (max * max - min * min))
        const cell = grid!.get(key(Math.floor((at.x + Math.sin(ang) * r) / CELL), Math.floor((at.z + Math.cos(ang) * r) / CELL)))
        if (!cell?.length) continue
        const sg = segs[cell[Math.floor(Math.random() * cell.length)]]
        const pts = g.edges.get(sg.e)!.points
        const a = pts[sg.i - 1]
        const b = pts[sg.i]
        const u = Math.random()
        const p = { x: a.x + (b.x - a.x) * u, z: a.z + (b.z - a.z) * u }
        const dd = Math.hypot(p.x - at.x, p.z - at.z)
        if (dd >= min && dd <= max) return p
      }
      return null
    },
    kerb(p, side) {
      const on = near(p)
      if (!on || on.d > 30) return null
      const e = g.edges.get(on.edgeId)
      if (!e || e.raised || e.foot || e.crossing || e.park || e.onModel || e.noBike) return null
      const sg = segs[on.seg]
      const a = e.points[sg.i - 1], b = e.points[sg.i]
      const len = Math.hypot(b.x - a.x, b.z - a.z)
      if (len < 0.5) return null
      const fx = (b.x - a.x) / len, fz = (b.z - a.z) / len
      // right of travel (x east, z north) is (fz, -fx); stand just past the carriageway, on the pavement's edge
      const off = Math.max(1.2, (e.width || 4) / 2 + (e.walk >= 1 ? 0.6 : -0.3))
      const sd = side < 0 ? -1 : 1
      return { at: { x: on.at.x + fz * off * sd, z: on.at.z - fx * off * sd }, heading: Math.atan2(fx, fz) }
    },
    placeName,
    groundY: (p) => d.groundY(p),
    setWaypoint: (p, label) => d.setWaypoint(p, label),
    waypointDistance: () => d.waypointDistance(),
    setSpeedFactor: (f) => d.setSpeedFactor(f),
    halt: () => d.halt(),
    hold: (on) => d.hold(on),
    teleport: (p) => d.teleport(p),
    setBikeColour: (frame, accent) => d.setBikeColour(frame, accent),
    ...(d.standingBike ? { standingBike: (s, l) => d.standingBike!(s, l) } : {}),
    ...(d.swapBike ? { swapBike: (s, l) => d.swapBike!(s, l) } : {}),
    ...(d.locomotion ? { locomotion: () => d.locomotion!() } : {}),
    walkers: () => d.walkers(),
    cars: () => d.cars(),
    setBlips: (b) => d.setBlips(b),
    banner: (title, sub, ms) => d.banner(title, sub, ms),
    note: (text) => d.note(text),
    action: (text, tap) => d.action(text, tap),
    paused: () => d.paused(),
    energy: () => d.energy(),
    refillEnergy: () => d.refillEnergy(),
    addEnergy: (f) => d.addEnergy?.(f),
    riderY: () => d.riderY(),
    heldAhead: () => d.heldAhead?.() ?? false,
    dressRider: (look) => d.dressRider?.(look),
    wearRider: (who) => d.wearRider?.(who),
    cinema: (mode, target) => d.cinema?.(mode, target),
    cruise: (mps) => d.cruise?.(mps),
    testMode: (o) => d.testMode?.(o),
    setTimeOfDay: (t, fadeS) => d.setTimeOfDay?.(t, fadeS),
    airborne,
  }
}
