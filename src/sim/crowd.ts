/**
 * People on the pavement.
 *
 * They are the thing that turns a street from architecture into a place, and they are cheap: a walker is a
 * position along an edge, a side, and a phase in a walk cycle. Same lifecycle as the traffic — spawned on
 * streets as they come into range, retired as they leave — so the count follows what is on screen.
 *
 * Two details earn their keep. **They walk on the pavement, not on the centre line**, offset by half the
 * carriageway plus half the footway, which is what makes a street read as having sides. And **they vary in
 * speed and size**: a crowd where everyone is the same height moving at the same pace reads as a marching
 * band.
 *
 * And **they are not all alone** (user, 2026-09-21): a solo walker is the exception — people go about in
 * couples, families and pairs of colleagues. A group is spawned together and walks together: its first member
 * walks the streets and the rest keep station beside (or, on a narrow pavement, behind) them. **Nobody walks
 * through anybody**: on each pavement, a group meeting another coming the other way sidesteps to its own
 * right, one catching up with a slower group passes on the outside or, with no room, falls in behind. And
 * **some are exercising**: runners on the pavements in athletic kit, cyclists in the road on the right.
 */
import { distance, type Point } from '../city/geo.ts'
import { exits, type CityGraph, type Edge } from '../city/graph.ts'
import { pointAlong } from './navigate.ts'
import { profileAt } from '../city/terrain.ts'

/** fraction of its walking pace a walker keeps on a flight of steps (#282) */
const STEPS_SPEED = 0.4
export interface Walker {
  /**
   * Who this is, for as long as they exist. NOT their position in the crowd's array: walkers are added
   * and retired every frame as the rider moves, and anything that remembered a walker by index was
   * silently handed a different person each time the array shifted — which is how a stranger's avatar-kit
   * body kept jumping to somebody else mid-stride.
   */
  id: number
  edgeId: number
  s: number
  dir: 1 | -1
  /** which pavement: +1 one side, −1 the other */
  side: 1 | -1
  speed: number
  height: number
  /** walk-cycle phase in radians */
  phase: number
  shirt: [number, number, number]
  trousers: [number, number, number]
  skin: [number, number, number]
  hair: [number, number, number]
  /**
   * The same four colours as hex, for the avatar-kit body this walker is given when they come close.
   * One look, two renderings: a walker who changes from a box into a real body keeps their clothes, their
   * skin and their hair, so the change reads as more detail rather than as a different person.
   */
  look: { skin: string; hair: string; top: string; bottom: string }
  at: Point
  heading: number
  /** height, on a raised edge (a bridge's pavement); absent means "on the ground" */
  y?: number
  /** the street's own level here (its profile): see sim/traffic.ts `Vehicle.level` */
  level?: number
  /** on a park's way: stands on the park's own (raw) ground, as its trail is drawn, not the streets' levelled ground */
  park?: boolean
  /** walking, out for a run (athletic kit, running gait), or cycling in the road */
  kind: 'walk' | 'run' | 'cycle'
  /** the walker this one walks with (a group follows its first member), absent for the first/only one */
  leader?: number
  /** within a group: metres behind the leader (single file) and across (abreast) */
  back: number
  across: number
  /** the sidestep being made round somebody, metres across the pavement, eased */
  dodge: number
  /** the offset across the pavement last frame, all of it (`update`: never faster across than a sidestep) */
  offNow?: number
  /** the street's across direction at the walker this frame (where +off moves them), for the rider's dodge */
  nx?: number
  nz?: number
  /** stepping aside for the rider (BUGS.md #42): allowed off the pavement's edge, onto the verge */
  yielding?: boolean
  /** which way they are stepping (±1), fixed for the whole sidestep so it never swaps sides (BUGS.md #49) */
  yieldSide?: number
  /** how far onto the verge they may be, eased toward 0.7 m while yielding and back to 0 after */
  verge?: number
  /** keeping to their own side of a path: the offset now, eased (it is dropped while yielding) */
  keepNow?: number
  /** their place across the group's formation now (`across × dir`), eased: a group turning round at a dead end
   * swapped sides in one frame */
  formNow?: number
  /**
   * A dog on a lead (render/dog-walks.ts draws it): `seed` picks which dog, `side` which hand it is on (+1 the
   * walker's right), `across` its place across the group's formation in the same units as `across`.
   */
  dog?: { seed: number; side: 1 | -1; across: number }
  /** the dog's spot this frame, on the pavement beside them, and how far ahead of that it walks (narrow pavements: in front) */
  dogAt?: Point
  dogLead?: number
  /** rolling in a wheelchair (render/crowd-baked.ts seats them in one); never on a flight of steps */
  chair?: true
  /** pushing a pram (render/crowd-baked.ts): the pram goes ahead of them */
  pram?: true
  /** on a skateboard (render/crowd-baked.ts): a runner's pace, never on steps */
  skate?: true
}

export interface CrowdConfig { perKm: number; range: number }

export const CROWD: Record<'none' | 'some' | 'busy' | 'crowded', CrowdConfig> = {
  none: { perKm: 0, range: 0 },
  some: { perKm: 26, range: 150 },
  busy: { perKm: 58, range: 165 },
  // a Saturday in the Marais: thousands out at once, the far ones as boxes
  crowded: { perKm: 95, range: 260 },
}

// the avatar kit's own palettes (a subset: natural hair, wearable clothes), so both renderings can use them
const SKIN = ['#ffe3d3', '#fdd3bb', '#f3c3a2', '#e9b08b', '#dc9c70', '#c98657',
  '#b06f43', '#935933', '#784528', '#5e341e', '#472616']
const HAIR = ['#16110e', '#2e1f17', '#4b3122', '#704628', '#94421f', '#d8a346', '#ecd394', '#8e8b88', '#e9e7e4']
/*
 * What a city street wears (BUGS.md #13, user: more recolouring): mostly the everyday colours — navy, black,
 * charcoal, grey, white, cream, camel, olive, burgundy, denim — and a quarter bright, rather than the primary
 * colours of a toy box. Each person's also shaded a little (`jitter`), so two strangers in the same garment
 * and the same colour are still not the same.
 */
const TOPS = ['#1c2541', '#101114', '#2b2d31', '#4a4e57', '#8a8f98', '#f2f0ea', '#e8e0cf', '#c8a97e', '#a47148',
  '#5b5f3a', '#6b2737', '#7a1f2b', '#3e5c76', '#6f8faf', '#b9c7d6', '#d9c3a5', '#3b3a36', '#556b2f',
  '#1f6bff', '#e03131', '#ffd42a', '#12a874', '#e5157f', '#f59e0b', '#22c7ee', '#7c3aed']
const BOTTOMS = ['#111111', '#1f2937', '#263066', '#0d1233', '#3b4a63', '#5a6f8f', '#6b7280', '#c8b596', '#8b5a2b',
  '#4b4f3a', '#2e2a26', '#d0d4e0']
/**
 * Paris dresses darker (owner, 2026-10-29: Paris's "outfits on NPCs" are its own; PARIS_PARITY.md §3): navy, black,
 * charcoal, camel, beige and cream, a burgundy or a bottle green, and only now and then a bright colour.
 */
const PARIS_TOPS = ['#1c2541', '#1c2541', '#101114', '#101114', '#2b2d31', '#4a4e57', '#8a8f98', '#f2f0ea', '#e8e0cf',
  '#c8a97e', '#c8a97e', '#a47148', '#d9c3a5', '#6b2737', '#7a1f2b', '#243b2f', '#3e5c76', '#3b3a36', '#e03131', '#1f6bff']
const PARIS_BOTTOMS = ['#111111', '#111111', '#1f2937', '#263066', '#0d1233', '#3b4a63', '#2e2a26', '#4a4e57', '#c8b596']
let tops = TOPS
let bottoms = BOTTOMS
/**
 * DOGS (owner, 2026-11-20): the share of ALL people — runners and cyclists included — out walking a dog. Only a walking
 * group's first member ever has one (runners never do), so the chance per group is the share over the groups per person.
 */
export const DOG_SHARE: Record<string, number> = { paris: 0.05, 'san-francisco': 0.08 }
/** walking groups per person on a street: ~77 % of people walk (1 in 7 cycles, 1 in 12 runs), 2.15 to a group */
const GROUPS_PER_PERSON = 0.36
/** a dog walks this far across from the hand holding it (metres): the pair is this much wider than a person */
export const DOG_GAP = 0.7
/** under this between them across (a narrow pavement), the dog walks in front instead, this far ahead */
const DOG_MIN_GAP = 0.45
const DOG_FRONT = 0.9
let dogShare = 0.08
/**
 * WHEELCHAIRS (owner, 2026-11-28: "very occasional people in wheelchairs on the sidewalk rolling around"): the share of
 * ALL people, given to the first member of a group of one or two on a pavement (never steps), a pace of their own.
 */
export const CHAIR_SHARE = 0.004
/** groups of one or two per person (0.36 groups per person, 70 % of them that small) */
const SMALL_GROUPS_PER_PERSON = 0.25
const CHAIR_PACE: [number, number] = [0.9, 1.25]
let chairShare = CHAIR_SHARE
/** PRAMS (owner, 2026-11-28): the share of ALL people pushing one — the first grown-up of a walking group of one to three */
export const PRAM_SHARE = 0.01
const PRAM_GROUPS_PER_PERSON = 0.32
let pramShare = PRAM_SHARE
/**
 * SKATEBOARDERS (owner, 2026-11-28: "skateboarders occasionally"): this share of the runners is on a board instead, at a board's pace
 * (streets, plazas and park paths alike; never steps).
 */
export const SKATE_OF_RUNNERS = 0.08
const SKATE_PACE: [number, number] = [2.8, 4.2]
let skateShare = SKATE_OF_RUNNERS
/** `?skaters=1`: every runner who could, skates (for shots) */
export function crowdSkaters(share: number): void { skateShare = share }
/** `?prams=1`: every group that could, pushes a pram (for shots) */
export function crowdPrams(share: number): void { pramShare = share }
/** `?chairs=1`: every group of one or two in a chair (for shots) */
export function crowdChairs(share: number): void { chairShare = share }
/** the city's own colours for its people (game.ts, by region): Paris's, or everyone's — and how many walk dogs */
export function crowdLook(region: string | undefined, dogs?: number): void {
  tops = region === 'paris' ? PARIS_TOPS : TOPS
  bottoms = region === 'paris' ? PARIS_BOTTOMS : BOTTOMS
  dogShare = dogs ?? DOG_SHARE[region ?? ''] ?? 0.08
}
/** a little darker or lighter, per person */
const jitter = (r: () => number, hex: string): string => {
  const k = 0.84 + r() * 0.3
  const c = (i: number): string => Math.max(0, Math.min(255, Math.round(parseInt(hex.slice(i, i + 2), 16) * k))).toString(16).padStart(2, '0')
  return `#${c(1)}${c(3)}${c(5)}`
}

const rgb = (hex: string): [number, number, number] =>
  [parseInt(hex.slice(1, 3), 16) / 255, parseInt(hex.slice(3, 5), 16) / 255, parseInt(hex.slice(5, 7), 16) / 255]
const pick = <T>(r: () => number, a: readonly T[]): T => a[Math.floor(r() * a.length)]

let nextWalkerId = 1
/** after the first frame, walkers are only created further away than people are drawn (crowd-baked.ts) */
const SPAWN_BEYOND = 120
/** at an edge's end: an exit within this of dead ahead is "straight on" */
const STRAIGHT_ON = (35 * Math.PI) / 180
/** with nothing straight on, any exit sharper than this is a U-turn in all but name, so they turn round instead */
const MAX_TURN = (150 * Math.PI) / 180

export function rng(seed: number): () => number {
  let a = (seed ^ 0x2545f491) >>> 0
  return () => {
    a = (a + 0x9e3779b9) >>> 0
    let t = a
    t = Math.imul(t ^ (t >>> 15), t | 1)
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61)
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296
  }
}

/**
 * Where a cyclist of the crowd rides: a street's carriageway, or a path or track a bike may use (a park's paths, the
 * Presidio's trails) — not a pavement's footway, not a crossing.
 */
function bikeWay(e: Edge): boolean {
  if (e.crossing) return false
  if (!e.foot) return e.width >= 2.8
  return /^(path|track|cycleway|bridleway)$/.test(e.kind ?? '') && e.width >= 2
}

export class Crowd {
  /**
   * The city's share of cyclists, against the default (game.ts by region): Paris rides — the Vélib's, the bike lanes on
   * every boulevard (owner, 2026-10-29, from street view: "Paris has a lot more … cyclists").
   */
  cycling = 1
  /**
   * The city's own crowding, against the default, everywhere (game.ts by region): Paris's pavements are FULL (owner,
   * 2026-10-29, from street view: "a LOT more pedestrians"). Not a zone factor: a zone over 1.2 reads as a park (its
   * runners) and over 3 as a festival street.
   */
  density = 1
  private readonly g: CityGraph
  private readonly cfg: CrowdConfig
  private readonly walkers: Walker[] = []
  /** the streets a walker is on now, added to `out` (game.ts prunes the map graph's far edges, and never one in use) */
  edgesInUse(out: Set<number>): void { for (const w of this.walkers) out.add(w.edgeId) }
  private readonly populated = new Set<number>()
  /** this frame's sidestep and pace for each group leader (see `update`) */
  private readonly goals = new Map<number, { dodge: number; speed: number }>()
  /** where the rider was last frame: their direction of travel, for stepping out of their way */
  private lastRider: Point | null = null
  private riderDir: Point | null = null

  /** which edges cross water, worked out once per edge; see `bridge` */
  private readonly overWater = new Map<number, boolean>()
  private readonly water: { ring: Point[]; holes: Point[][]; x0: number; x1: number; z0: number; z1: number }[] = []

  /** Water, so a street that crosses it is known to be a bridge. */
  setWater(rings: (Point[] | { ring: Point[]; holes: Point[][] })[]): void {
    for (const item of rings) {
      // an island is a hole in the river: land, where people walk
      const ring = Array.isArray(item) ? item : item.ring
      const holes = Array.isArray(item) ? [] : item.holes
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      this.water.push({ ring, holes, x0, x1, z0, z1 })
    }
    this.overWater.clear()
  }

  private bridge(e: Edge): boolean {
    let v = this.overWater.get(e.id)
    if (v !== undefined) return v
    const mid = pointAlong(e.points, e.length / 2)
    v = this.water.some((w) => mid.x >= w.x0 && mid.x <= w.x1 && mid.z >= w.z0 && mid.z <= w.z1 && inside(w.ring, mid.x, mid.z) && !w.holes.some((h) => inside(h, mid.x, mid.z)))
    this.overWater.set(e.id, v)
    return v
  }

  /*
   * A preset name, or a config of its own — `?crowd=`/`?traffic=` take a NUMBER for a quick density test
   * beyond the named levels (src/game.ts). The presets are what the game ships; a number is for measuring.
   */
  /**
   * How many walkers a place has, by ZONE (owner, 2026-10-02: "parks should have a lot more pedestrians and fewer cars.
   * isolated areas should have few of either"): `ZoneProps.crowd`, a multiplier, 1 outside every zone that says.
   */
  private readonly zoneFactor: (p: { x: number; z: number }) => number

  constructor(graph: CityGraph, level: keyof typeof CROWD | CrowdConfig = 'some', zoneFactor: (p: { x: number; z: number }) => number = () => 1) {
    this.g = graph
    this.cfg = typeof level === 'string' ? CROWD[level] : level
    this.zoneFactor = zoneFactor
  }

  /**
   * Does this path run mostly over water? OSM's quayside footways — the Bassin de l'Arsenal's lower quay,
   * the Seine's banks — often lie on or just inside the water's own outline, and walkers follow the centre
   * line, so a crowd on them walked on the water (user report). The midpoint test in `bridge` missed them,
   * and walkers reached them anyway by walking on from the next edge; this samples the whole length and is
   * part of `walkable`, which the choice of where to walk next also asks.
   */
  private wet(e: Edge): boolean {
    if (this.water.length === 0 || e.bridge) return false
    let wet = 0
    let n = 0
    for (let s = 0; s <= e.length; s += Math.max(2, e.length / 12)) {
      const p = pointAlong(e.points, s)
      n++
      if (this.water.some((w) => p.x >= w.x0 && p.x <= w.x1 && p.z >= w.z0 && p.z <= w.z1 && inside(w.ring, p.x, p.z) && !w.holes.some((h) => inside(h, p.x, p.z)))) wet++
    }
    return n > 0 && wet / n > 0.4
  }

  get all(): readonly Walker[] { return this.walkers }

  /**
   * Somewhere people walk ALONG. Not a crossing — OSM draws a zebra as its own 8–12 m footway straight across
   * the carriageway, and walkers put on one paced back and forth across the road, through the rider, for ever
   * (IMPROVEMENTS §1.6). Not a short footway with a road at both ends either: that is a crossing nobody
   * tagged. Not a road whose pavement is too narrow to walk. Park paths and pedestrian streets keep their people.
   */
  walkable(e: Edge): boolean {
    this.roads()
    let v = this.walkableCache.get(e.id)
    if (v !== undefined) return v
    v = !e.crossing && !(e.foot && this.wet(e)) && (e.foot
      ? !(e.length < 15 && this.touchesRoad(e.a, e.id) && this.touchesRoad(e.b, e.id)) && !this.overRoad(e)
      : e.walk >= 1.2)
    this.walkableCache.set(e.id, v)
    return v
  }
  private readonly walkableCache = new Map<number, boolean>()

  /**
   * Which of an edge's two sides has NO pavement because it faces another carriageway of the same street (owner,
   * 2026-10-26: "on very wide streets, Market but also Lincoln, there are often tons of pedestrians in the middle of the
   * street … it's a dual carriageway so we're interpreting the center as a spot for walking"). OSM maps Market, Geary
   * and Lincoln Way as two one-way ways 10–20 m apart, and each got walkers on both sides, so the inner pavements —
   * the median — carried as many people as the kerbs. A side is a median when, just past where its pavement would be,
   * a road edge runs by within its own half-width (plus a verge), roughly parallel. Bit 1: side +1 (the left normal
   * of a→b), bit 2: side −1.
   */
  private median(e: Edge): number {
    const grid = this.roads()
    let v = this.medianCache.get(e.id)
    if (v !== undefined) return v
    v = 0
    if (!e.foot) {
      // (the street's direction at its middle, and the other road's where it passes: a carriageway that bends where it
      // splits off, its middle POINT at the bend, had the bend's direction and matched nothing)
      const p = e.points
      const a = pointAlong(p, Math.max(0, e.length / 2 - 2)), b = pointAlong(p, Math.min(e.length, e.length / 2 + 2))
      const dx = b.x - a.x, dz = b.z - a.z, l = Math.hypot(dx, dz) || 1
      const ux = dx / l, uz = dz / l, nx = -uz, nz = ux
      const m = pointAlong(p, e.length / 2)
      for (const side of [1, -1] as const) {
        const reach = e.width / 2 + e.walk + 2.5
        const q = { x: m.x + nx * side * reach, z: m.z + nz * side * reach }
        const cx = Math.floor(q.x / 50), cz = Math.floor(q.z / 50)
        let hit = false
        for (let ox = -1; ox <= 1 && !hit; ox++) for (let oz = -1; oz <= 1 && !hit; oz++) {
          for (const r of grid.get(`${cx + ox},${cz + oz}`) ?? []) {
            if (r.id === e.id || r.width < 2.8) continue
            const n = nearest(r.points, q)
            if (Math.abs(n.ux * ux + n.uz * uz) < 0.85) continue
            if (n.d < r.width / 2 + 3) { hit = true; break }
          }
        }
        if (hit) v |= side > 0 ? 1 : 2
      }
    }
    this.medianCache.set(e.id, v)
    return v
  }
  private readonly medianCache = new Map<number, number>()
  /** road edges bucketed by 50 m cell */
  private readonly roadGrid = new Map<string, Edge[]>()
  /** how many of the graph's edges `roadGrid` has seen */
  private gridded = 0

  /**
   * The road grid, brought up to date with the graph. The game's graph GROWS tile by tile as the rider moves
   * (src/game.ts `addEdges`), and the grid used to be built once, from the first tiles in: everywhere the ride went after
   * that it held no roads at all, so no side of any street was a median and no footway lay over a road (owner,
   * 2026-10-27: "still far too many NPCs walking in the middle of the street … busy arterials don't normally have dozens
   * of people walking in them" — the day after the median rule went in). Edges are only ever added, in order, so the
   * new ones are the last; and what was worked out against the old grid is worked out again.
   */
  private roads(): Map<string, Edge[]> {
    if (this.g.edges.size === this.gridded) return this.roadGrid
    let i = 0
    /** the cells new roads went into, as numbers (`cellKey`) */
    const fresh = new Set<number>()
    for (const r of this.g.edges.values()) {
      if (i++ < this.gridded) continue
      // a new footway's own ends may meet an old road (`touchesRoad`), so its cells count too
      for (const p of r.points) fresh.add(cellKey(Math.floor(p.x / 50), Math.floor(p.z / 50)))
      if (r.foot) continue
      const seen = new Set<string>()
      for (let s = 0; s <= r.length; s += 25) {
        const p = pointAlong(r.points, s)
        const k = `${Math.floor(p.x / 50)},${Math.floor(p.z / 50)}`
        fresh.add(cellKey(Math.floor(p.x / 50), Math.floor(p.z / 50)))
        if (seen.has(k)) continue
        seen.add(k)
        let list = this.roadGrid.get(k)
        if (!list) this.roadGrid.set(k, (list = []))
        list.push(r)
      }
    }
    this.gridded = this.g.edges.size
    /*
     * Forget only what the new roads could change: the edges within REGRID_REACH cells of a cell they went into. Clearing
     * every answer each time the graph grew re-tested every footway in the city against the roads on every tile that
     * arrived — quadratic in the network, 11 GB of garbage in a three-minute flight over Paris (2026-11-06).
     */
    for (const cache of [this.walkableCache, this.medianCache] as Map<number, unknown>[]) {
      for (const id of cache.keys()) {
        const e = this.g.edges.get(id)
        if (!e || nearCells(e.points, fresh)) cache.delete(id)
      }
    }
    return this.roadGrid
  }

  /**
   * A footway that lies on a carriageway anywhere along it: a crossing drawn diagonally, or a sidewalk
   * mapped as its own way where the street's width puts the road over it. Walking it puts people on the road.
   *
   * Or one that runs ALONG a carriageway's kerb for 12 m or more: a sidewalk mapped as its own way with its line on the
   * kerb, or just inside or outside it (Hoff Street, Geary at Masonic, Irving at 19th) — each walker keeps to their own
   * side of a path, so half of its people walked in the road. That side's people are on the street's own pavement.
   * Crossing a road square-on is not running along it: a park path over a drive keeps its people.
   */
  private overRoad(e: Edge): boolean {
    const grid = this.roads()
    const step = Math.max(1, e.length / 8)
    for (let s = 0; s <= e.length; s += step) {
      const p = pointAlong(e.points, s)
      const cx = Math.floor(p.x / 50)
      const cz = Math.floor(p.z / 50)
      for (let dx = -1; dx <= 1; dx++) {
        for (let dz = -1; dz <= 1; dz++) {
          for (const r of grid.get(`${cx + dx},${cz + dz}`) ?? []) {
            if (distanceToLine(r.points, p) < r.width / 2 - 0.3) return true
          }
        }
      }
    }
    let run = 0
    for (let s = 0; s <= e.length; s += 2) {
      const p = pointAlong(e.points, s)
      const p0 = pointAlong(e.points, Math.max(0, s - 1)), p1 = pointAlong(e.points, Math.min(e.length, s + 1))
      const fx = p1.x - p0.x, fz = p1.z - p0.z, fl = Math.hypot(fx, fz) || 1
      const cx = Math.floor(p.x / 50)
      const cz = Math.floor(p.z / 50)
      let along = false
      for (let dx = -1; dx <= 1 && !along; dx++) {
        for (let dz = -1; dz <= 1 && !along; dz++) {
          for (const r of grid.get(`${cx + dx},${cz + dz}`) ?? []) {
            if (r.width < 2.8) continue
            const n = nearest(r.points, p)
            if (n.d < r.width / 2 + e.width / 2 && Math.abs(fx * n.ux + fz * n.uz) / fl > 0.87) { along = true; break }
          }
        }
      }
      run = along ? run + 2 : 0
      if (run >= 12) return true
    }
    return false
  }

  private touchesRoad(nodeId: number, except: number): boolean {
    const n = this.g.nodes.get(nodeId)
    return !!n && n.edges.some((id) => id !== except && !this.g.edges.get(id)!.foot)
  }
  private generation = 0

  /**
   * At the end of an edge a walker carries on along the street — onto the exit closest to straight on,
   * within 35°, that people walk along — rather than turning round. Turning round at the end of every
   * short edge made people pace a few metres of pavement like sentries, and on a crossing it walked them
   * across the road. Only with nowhere to go on do they turn back.
   */
  private carryOn(w: Walker, e: Edge): void {
    const atB = w.s > e.length
    const over = atB ? w.s - e.length : -w.s
    const node = atB ? e.b : e.a
    const xs = exits(this.g, node, e.id).filter((x) => {
      const ne = this.g.edges.get(x.edgeId)!
      if (w.kind === 'cycle') return bikeWay(ne)
      if (!this.walkable(ne)) return false
      if ((w.chair || w.pram || w.skate) && ne.kind === 'steps') return false
      /*
       * …and not onto a dual carriageway's median: the side they would carry on along must have a pavement. Only the
       * spawn asked, and walkers coming on from the next edge — where a two-way street splits into its one-way
       * carriageways, or from a stretch where the other carriageway is further off — walked down the middle of Market.
       */
      const side = w.side * w.dir * (ne.a === node ? 1 : -1)
      return !(this.median(ne) & (side > 0 ? 1 : 2))
    })
    /*
     * No way straight on: turn the corner rather than turn round. Turning round whenever the street did not go
     * straight on had runners doing shuttle drills on a few metres of pavement between two T-junctions, or
     * between two corners whose straight-on was a crossing. Left or right is the walker's habit at that node
     * (stable, so a group's members agree). Only a dead end — nothing short of a U-turn — sends them back.
     */
    let next = xs.length > 0 && Math.abs(xs[0].angle) < STRAIGHT_ON ? xs[0] : null
    if (!next) {
      const turns = xs.filter((x) => Math.abs(x.angle) < MAX_TURN)
      if (turns.length > 0) {
        const left = ((Math.imul(w.id, 0x9e3779b1) ^ node) & 1) === 0
        next = turns.find((x) => (x.angle < 0) === left) ?? turns[0]
      }
    }
    if (!next) {
      w.dir = (-w.dir) as 1 | -1
      w.s = Math.max(0, Math.min(e.length, w.s))
      return
    }
    const ne = this.g.edges.get(next.edgeId)!
    const dir: 1 | -1 = ne.a === node ? 1 : -1
    /*
     * `side` is relative to the street's stored direction (a→b), so it survives turning round on one edge.
     * Onto a NEW edge it must keep the same side relative to the WALKER: entering the next edge against its
     * stored direction flips which way a→b points, so the side flips with it — or they would step across
     * the street at every junction.
     */
    w.side = (w.side * w.dir * dir) as 1 | -1
    w.dir = dir
    w.edgeId = ne.id
    w.s = dir > 0 ? Math.min(ne.length, over) : Math.max(0, ne.length - over)
    this.populated.add(ne.id)
  }
  private first = true

  /** where the cycling leaders ride, for the traffic to brake for */
  cycleBodies(): CycleBody[] {
    const out: CycleBody[] = []
    for (const w of this.walkers) {
      if (w.kind !== 'cycle') continue
      const e = this.g.edges.get(w.edgeId)
      if (e) out.push({ edgeId: w.edgeId, s: w.s, dir: w.dir, speed: this.goals.get(w.id)?.speed ?? w.speed, lane: this.cycleLane(e) })
    }
    return out
  }

  /** a cyclist's distance from the centre line, on the right of its way (same formula as the placement in `update`) */
  private cycleLane(e: Edge): number {
    return e.foot || e.park ? Math.max(0.7, e.width / 2 - 0.9) : Math.max(CYCLE_LANE_MIN, e.width / 2 - CYCLE_KERB_GAP)
  }

  update(dt: number, rider: Point, edgesNear: Iterable<Edge>, vehicles: readonly CarFootprint[] = []): void {
    if (this.cfg.perKm === 0) return

    for (const e of edgesNear) {
      if (this.populated.has(e.id)) continue
      // a crossing, or a lane with no real pavement, has nobody on it — but a road with no pavement still has its
      // cyclists (Golden Gate Park's drives had nobody at all)
      const onFoot = this.walkable(e)
      if (!onFoot && !bikeWay(e)) continue
      this.populated.add(e.id)
      /*
       * Nobody on a footway over water. OSM maps a bridge's sidewalks as separate ways, and where they are
       * does not reliably match the deck that is drawn — people walking them stood on the river beside the
       * bridge. The deck's own edges (a road over water, see `bridge`) are where a bridge's people walk.
       */
      if (e.foot && this.bridge(e)) continue
      const mid = e.points[Math.floor(e.points.length / 2)]
      if (distance(mid, rider) > this.cfg.range) { this.populated.delete(e.id); continue }

      // a different draw each time the street is populated: the same seed twice gave exact clones
      const r = rng(e.id ^ 0x51ed270b ^ Math.imul(++this.generation, 0x9e3779b9))
      // (the city's crowding on its streets, not its parks: "the bois doesn't have THAT many NPCs... a lot but we're showing
      //  hundreds")
      const want = (e.length / 1000) * this.cfg.perKm * this.zoneFactor(mid) * (e.park ? 1 : this.density)
      let n = Math.floor(want)
      if (r() < want - n) n++
      for (let i = 0; i < n; i++) {
        const dir: 1 | -1 = r() < 0.5 ? 1 : -1
        /*
         * Out of sight. Once the ride is under way nobody is created where the rider can see them — only
         * beyond the distance people are drawn at — so a street fills from its far end rather than people
         * materialising on the pavement ahead. The very first population, at load, may go anywhere.
         */
        let s0 = r() * e.length
        if (!this.first) {
          let tries = 0
          while (tries < 8 && distance(pointAlong(e.points, s0), rider) < SPAWN_BEYOND) { s0 = r() * e.length; tries++ }
          if (tries === 8) continue
        }
        let side = (r() < 0.75 ? dir : (-dir as 1 | -1)) as 1 | -1
        const roll = r()
        const road = !e.foot && e.width >= 2.8 && !e.crossing
        // (nobody on the median of a dual carriageway: the side facing the other carriageway has no pavement)
        const med = this.median(e)
        if (med === 3 && roll >= 0.15) continue
        if (med & (side > 0 ? 1 : 2)) side = (-side) as 1 | -1
        const base = { edgeId: e.id, s: s0, dir, at: { x: 0, z: 0 }, heading: 0, back: 0, across: 0, dodge: 0 }
        /*
         * MORE OF THEM (owner, 2026-10-29: "given the nature of the game, there should be more NPC cyclists and runners
         * than there are now"): a cyclist in a quarter of a road's draws, was 0.15, and on a park path or a track now too
         * (`bikeWay`), where there were none; a runner in the next 0.14 on a street, was 0.09. By head count (a draw that is
         * neither is a group of one to four) about one in seven people on a street is on a bike and one in twelve running,
         * was one in thirteen and one in twenty.
         */
        // (not more on a festival street: Fisherman's Wharf's throng strolls, below)
        const cycling = (road ? (this.zoneFactor(mid) >= 3 ? 0.15 : 0.25) : bikeWay(e) ? 0.15 : 0) * this.cycling
        if (roll < cycling) {
          /*
           * a cyclist, in the road on their RIGHT, at a town pace. The offset is along the edge's left normal (-dz, dx)
           * of a→b, so riding a→b (dir +1) their right is side −1: `side = −dir` (owner, 2026-10-17: "npc cyclists are
           * almost always on the left side of the road from their perspective" — it was `side = dir`)
           */
          this.walkers.push({ ...base, id: nextWalkerId++, side: (-dir) as 1 | -1, kind: 'cycle', speed: 4 + r() * 2.5,
            height: 0.95 + r() * 0.15, phase: r() * Math.PI * 2, ...dressed(r, true) })
          continue
        }
        if (!onFoot) continue
        /*
         * a runner, alone, in athletic kit — more of them, and quicker, on the paths and in the parks (owner,
         * 2026-10-02: "runners - people in athletic clothing moving faster through the parks and trails especially";
         * at a jog's 2.6–3.5 m/s they read as people walking briskly)
         */
        const trail = e.foot || this.zoneFactor(mid) > 1.2
        /*
         * (A zone of 3 or more is a FESTIVAL street, not a park — Fisherman's Wharf, owner 2026-10-17: "a fair/festival
         * atmosphere", "so many people": a sightseeing throng strolls, and nobody jogs through it.)
         */
        const festival = this.zoneFactor(mid) >= 3
        if (roll < cycling + (festival ? 0.02 : trail ? 0.35 : 0.14)) {
          // (a stable draw from the runner's own id, so the street's other draws stay as they were)
          const skateDraw = ((Math.imul(nextWalkerId ^ 0x1b873593, 0xcc9e2d51) >>> 0) % 100000) / 100000
          const skate = e.kind !== 'steps' && skateDraw < skateShare
          this.walkers.push({ ...base, id: nextWalkerId++, side, kind: 'run', speed: trail ? 3.2 + r() * 1.4 : 2.6 + r() * 0.9,
            height: 0.95 + r() * 0.15, phase: r() * Math.PI * 2, ...dressed(r, !skate) })
          if (skate) {
            const w = this.walkers[this.walkers.length - 1]
            w.skate = true
            w.speed = SKATE_PACE[0] + ((skateDraw * 7919) % 1) * (SKATE_PACE[1] - SKATE_PACE[0])
          }
          continue
        }
        // a group: alone a quarter of the time, a couple most often, then threes and fours (a family)
        const g = r()
        const size = g < 0.25 ? 1 : g < 0.7 ? 2 : g < 0.9 ? 3 : 4
        let pace = 1.0 + r() * 0.4
        // a stable draw from the group's own id, so the rest of the street's draws stay as they were
        const chairDraw = ((Math.imul(nextWalkerId ^ 0x27d4eb2f, 0x165667b1) >>> 0) % 100000) / 100000
        const chair = size <= 2 && e.kind !== 'steps' && chairDraw < Math.min(1, chairShare / SMALL_GROUPS_PER_PERSON)
        const pramDraw = ((Math.imul(nextWalkerId ^ 0x7feb352d, 0x846ca68b) >>> 0) % 100000) / 100000
        const pram = !chair && size <= 3 && e.kind !== 'steps' && pramDraw < Math.min(1, pramShare / PRAM_GROUPS_PER_PERSON)
        if (chair) pace = CHAIR_PACE[0] + ((chairDraw * 7919) % 1) * (CHAIR_PACE[1] - CHAIR_PACE[0])
        // abreast where the pavement takes it, else one behind another
        const abreast = e.foot ? e.width >= 2.2 : e.walk >= 2.2
        const leader = nextWalkerId
        for (let k = 0; k < size; k++) {
          const child = size >= 3 && k === size - 1
          this.walkers.push({
            ...base, id: nextWalkerId++, side, kind: 'walk',
            speed: pace,
            height: child ? 0.62 + r() * 0.1 : 0.9 + r() * 0.22,
            phase: r() * Math.PI * 2,
            ...dressed(r),
            ...(k > 0 ? { leader } : {}),
            back: abreast ? (r() - 0.5) * 0.3 : k * (chair ? 1.3 : 0.9),
            across: abreast ? (k - (size - 1) / 2) * (chair ? 0.8 : 0.62) : 0,
            ...(chair && k === 0 ? { chair: true as const } : {}),
            ...(pram && k === 0 ? { pram: true as const } : {}),
          })
        }
        /*
         * A dog, held by the group's first member on the group's outside (+across is the walker's LEFT, so the first
         * member of an abreast group is its right-hand end). The people keep their places — shifting them over by half
         * the dog's gap put them in one another's way (tests/crowd.test.ts) — and the dog is kept inside the pavement
         * below, or put in front of them where it is too narrow.
         */
        if (!chair && !pram && r() < Math.min(1, dogShare / GROUPS_PER_PERSON)) {
          const seed = Math.floor(r() * 1e6)
          const side: 1 | -1 = abreast && size > 1 ? 1 : r() < 0.5 ? 1 : -1
          const lead = this.walkers[this.walkers.length - size]
          lead.dog = { seed, side, across: lead.across - side * DOG_GAP }
        }
      }
    }

    // ---- who is near whom: the leaders (a group moves as its leader) by pavement, for the sidesteps
    const byId = new Map<number, Walker>()
    for (const w of this.walkers) byId.set(w.id, w)
    const lanes = new Map<string, Walker[]>()
    for (const w of this.walkers) {
      if (w.leader !== undefined && byId.has(w.leader)) continue
      const k = `${w.edgeId}|${w.kind === 'cycle' ? 'road' : w.side}`
      const list = lanes.get(k)
      if (list) list.push(w)
      else lanes.set(k, [w])
    }
    const width = new Map<number, number>()      // a group's half-width across
    for (const w of this.walkers) {
      const lid = w.leader !== undefined && byId.has(w.leader) ? w.leader : w.id
      width.set(lid, Math.max(width.get(lid) ?? 0.3, Math.abs(w.across) + (w.chair || w.pram ? 0.4 : 0.3), w.dog ? Math.abs(w.dog.across) + 0.35 : 0))
    }
    for (const list of lanes.values()) {
      if (list.length < 2) { for (const w of list) this.goals.set(w.id, { dodge: 0, speed: w.speed }); continue }
      for (const w of list) {
        let dodge = 0
        let speed = w.speed
        const hw = width.get(w.id) ?? 0.3
        for (const o of list) {
          if (o === w) continue
          // ahead of w, along w's own direction, and close
          const gap = (o.s - w.s) * w.dir
          if (gap <= 0 || gap > 5) continue
          const room = hw + (width.get(o.id) ?? 0.3) + 0.25
          const across = Math.abs(o.dodge - w.dodge)
          if (o.dir !== w.dir) {
            // oncoming: step to one's own right (in street terms: −dir), enough to clear them
            dodge = -w.dir * room * 0.55
          } else if (w.speed > o.speed + 0.1) {
            // catching up: pass on the outside if there is room, else fall in behind at their pace
            if (gap < 2.5 && across < room) speed = Math.min(speed, o.speed)
            dodge = w.dir * room * 0.6
          }
        }
        this.goals.set(w.id, { dodge, speed })
      }
    }

    /*
     * CARS (owner, 2026-11-27: "NPCs can bike through cars"): a crowd cyclist never looked at the traffic. One whose lane
     * has a car just ahead of it, going its way, now falls in behind at the car's pace (stopping at CYCLE_CAR_GAP clear),
     * and the traffic in turn brakes for the cyclist (`cycleBodies` -> `Traffic.setCyclists`). Cars are bucketed by
     * edge once per update; the check is O(cyclists x cars on their own edge).
     */
    if (vehicles.length) {
      const byEdge = new Map<number, CarFootprint[]>()
      for (const c of vehicles) { const l = byEdge.get(c.edgeId); if (l) l.push(c); else byEdge.set(c.edgeId, [c]) }
      for (const w of this.walkers) {
        if (w.kind !== 'cycle' || (w.leader !== undefined && byId.has(w.leader))) continue
        const cars = byEdge.get(w.edgeId)
        const e = this.g.edges.get(w.edgeId)
        if (!cars || !e) continue
        const lat = this.cycleLane(e)
        const goal = this.goals.get(w.id) ?? { dodge: 0, speed: w.speed }
        for (const c of cars) {
          if (c.dir !== w.dir || Math.abs(c.lane - lat) > c.halfWid + CYCLE_HALF_WID + CYCLE_CAR_SIDE) continue
          const centre = (c.s - w.s) * w.dir
          const clear = centre - c.halfLen - CYCLE_HALF_LEN
          if (centre <= 0 || clear > CYCLE_CAR_LOOK) continue
          goal.speed = clear <= CYCLE_CAR_GAP ? Math.min(goal.speed, clear < 0 ? 0 : Math.max(0, c.speed - 0.5))
            : Math.min(goal.speed, c.speed + (clear - CYCLE_CAR_GAP) * CYCLE_CAR_EASE)
        }
        this.goals.set(w.id, goal)
      }
    }

    /*
     * Out of the rider's way (BUGS.md #42). Nobody collides with anybody here — but a rider going through a
     * crowd that does not move feels like they are mowing people down. So a leader ahead of the rider (within
     * 14 m, under 1.6 m off their line) steps away from the line, as far as the pavement or path allows and a
     * little onto the verge; if even that leaves them in the way, they stop and wait for the rider to pass.
     */
    if (this.lastRider) {
      const mx = rider.x - this.lastRider.x
      const mz = rider.z - this.lastRider.z
      const m = Math.hypot(mx, mz)
      if (m > 0.02) this.riderDir = { x: mx / m, z: mz / m }
    }
    this.lastRider = { x: rider.x, z: rider.z }
    const u = this.riderDir
    for (const w of this.walkers) {
      /*
       * Hysteresis (BUGS.md #49). Stepping aside takes them out past the 1.6 m that set them yielding, and with
       * one threshold they stopped yielding the next frame, snapped back into the line, yielded again: a
       * flicker between the sidestep and the path, every frame. Once yielding they go on until the rider is
       * well past or well clear, and to the same side throughout.
       */
      const was = w.yielding === true
      w.yielding = false
      if (!u || w.kind === 'cycle' || !w.at || w.nx === undefined || (w.leader !== undefined && byId.has(w.leader))) { w.yieldSide = undefined; continue }
      const rx = w.at.x - rider.x
      const rz = w.at.z - rider.z
      const ahead = rx * u.x + rz * u.z
      const lat = rx * -u.z + rz * u.x
      const enter = ahead >= -1.5 && ahead <= 14 && Math.abs(lat) <= 1.6
      const stay = was && ahead >= -3 && ahead <= 16 && Math.abs(lat) <= 3.5
      if (!enter && !stay) { w.yieldSide = undefined; continue }
      const e = this.g.edges.get(w.edgeId)
      if (!e) continue
      // away from the rider's line, measured along the walker's own across axis — chosen once
      const away = w.yieldSide ?? (rx * w.nx! + rz * w.nz! >= 0 ? 1 : -1)
      w.yieldSide = away
      const halfWalk = e.foot ? Math.max(0.3, e.width / 2 - 0.3) : Math.max(0.2, e.walk / 2 - 0.25)
      const target = away * (halfWalk + 0.7)
      const goal = this.goals.get(w.id) ?? { dodge: 0, speed: w.speed }
      // the leader's own formation offset is part of where they stand
      goal.dodge = target - w.across * w.dir
      // no room to clear the rider (a narrow path, the rider down its middle): stand aside and wait
      const clear = Math.abs(lat + away * Math.abs(target - (w.dodge + w.across * w.dir))) > 1.1
      if (!clear && ahead < 6) goal.speed = 0
      this.goals.set(w.id, goal)
      w.yielding = true
    }

    const gone = new Set<number>()
    for (let i = this.walkers.length - 1; i >= 0; i--) {
      const w = this.walkers[i]
      const e = this.g.edges.get(w.edgeId)
      if (!e) { this.walkers.splice(i, 1); continue }

      const lead = w.leader !== undefined ? byId.get(w.leader) : undefined
      if (lead) {
        // keeping station with the leader: their street, their direction and pavement, a step behind or beside
        const le = this.g.edges.get(lead.edgeId)
        if (!le) { this.walkers.splice(i, 1); continue }
        w.edgeId = lead.edgeId
        w.dir = lead.dir
        w.side = lead.side
        w.s = Math.max(0, Math.min(le.length, lead.s - lead.dir * w.back))
        w.dodge = lead.dodge
        w.yielding = lead.yielding
        w.phase += dt * (this.goals.get(lead.id)?.speed ?? lead.speed) * 4.4
      } else {
        const goal = this.goals.get(w.id) ?? { dodge: 0, speed: w.speed }
        // eased: a sidestep over about a second, not a jump — quicker when it is the rider coming
        const rate = w.yielding ? 2.2 : 0.8
        w.dodge += Math.max(-dt * rate, Math.min(dt * rate, goal.dodge - w.dodge))
        // on a flight of steps everyone slows to a climb, runners most of all (#282)
        const onSteps = e.kind === 'steps' ? STEPS_SPEED : 1
        w.s += w.dir * goal.speed * onSteps * dt
        // the legs swing at a rate that suits the speed, or the walk looks like skating; a runner's faster
        w.phase += dt * goal.speed * (e.kind === 'steps' ? STEPS_SPEED : 1) * (w.kind === 'run' ? 3.2 : w.kind === 'cycle' ? 1.6 : 4.4)
        if (w.s < 0 || w.s > e.length) this.carryOn(w, e)
      }
      // they may have walked onto the next street; that street is theirs now, and so is its geometry
      const eNow = this.g.edges.get(w.edgeId)!

      const p = pointAlong(eNow.points, w.s)
      /*
       * The street's own direction here, a→b, from a short chord that stays on the edge at both ends.
       * Everything below is measured from it rather than from the direction of travel. Measured from travel
       * it went wrong twice: a walker going b→a was given the heading of the chord REVERSED again, and so
       * walked backwards (half the crowd), and the pavement offset flipped sides whenever a walker turned
       * round at the end of an edge, so they jumped across the street.
       */
      const s0 = Math.max(0, Math.min(eNow.length - 1.2, w.s - 0.6))
      const a = pointAlong(eNow.points, s0)
      const b = pointAlong(eNow.points, Math.min(eNow.length, s0 + 1.2))
      let dx = b.x - a.x
      let dz = b.z - a.z
      const len = Math.hypot(dx, dz) || 1
      dx /= len
      dz /= len
      w.heading = w.dir > 0 ? Math.atan2(dx, dz) : Math.atan2(-dx, -dz)
      /*
       * On a bridge, the pavement is the edge of the deck, not a strip beyond the carriageway: offset to
       * where a pavement would be, walkers on the Pont Marie stood on the Seine beside it. On a footpath
       * they walk down the middle of it; on a street, out on the pavement.
       */
      const lane = w.kind === 'cycle' ? this.cycleLane(eNow)
        : eNow.foot ? 0
        : this.bridge(eNow) ? Math.max(0.6, eNow.width / 2 - 0.5) : eNow.width / 2 + eNow.walk * 0.5
      // the group's formation and the sidestep, kept inside the pavement (or the path) — and a little past its
      // edge when stepping out of the rider's way
      // (the verge allowance and the keep-to-your-side offset eased in and out, not switched: switched, the clamp
      // put a walker back in the line the frame they stopped yielding — BUGS.md #49)
      const vergeGoal = w.yielding ? 0.7 : 0
      w.verge = (w.verge ?? 0) + Math.max(-dt * 1.2, Math.min(dt * 1.2, vergeGoal - (w.verge ?? 0)))
      const halfWalk = (w.kind === 'cycle' ? 0.4 : eNow.foot ? Math.max(0.3, eNow.width / 2 - 0.3) : Math.max(0.2, eNow.walk / 2 - 0.25))
        + w.verge
      /*
       * Not down the middle of a path: each keeps to their own side of it (their `side`), a third of the way
       * out, as people do — so a rider down the middle already misses most of them (BUGS.md #42).
       */
      const keepGoal = eNow.foot && w.kind !== 'cycle' && !w.yielding ? w.side * Math.max(0, eNow.width / 2 - 0.3) * 0.55 : 0
      w.keepNow = w.keepNow === undefined ? keepGoal : w.keepNow + Math.max(-dt * 1.2, Math.min(dt * 1.2, keepGoal - w.keepNow))
      const keep = w.keepNow
      const formGoal = w.across * w.dir
      w.formNow = w.formNow === undefined ? formGoal : w.formNow + Math.max(-dt * 1.2, Math.min(dt * 1.2, formGoal - w.formNow))
      // (all of it together no quicker across than a quick sidestep, 3 m/s: the sidestep and the drift back to their
      // own side, each eased on its own, added up to 3.4 m/s when they ran the same way)
      let offGoal = Math.max(-halfWalk, Math.min(halfWalk, keep + w.dodge + w.formNow))
      // a street cyclist never drifts kerbwards of its lane (the side the kerb bays' cars stand): a sidestep or riding
      // abreast goes out into the road instead (owner, 2026-11-28: "NPCs on bikes sometimes go through parked cars")
      if (w.kind === 'cycle' && !eNow.foot && !eNow.park && offGoal * w.side > CYCLE_KERB_DRIFT) offGoal = CYCLE_KERB_DRIFT * w.side
      const off = w.offNow === undefined || dt <= 0 ? offGoal : w.offNow + Math.max(-2.95 * dt, Math.min(2.95 * dt, offGoal - w.offNow))
      w.offNow = off
      // onto the pavement: `side` is relative to the STREET, so it does not change when they turn round
      const l = lane * w.side + off
      w.at = { x: p.x - dz * l, z: p.z + dx * l }
      if (w.dog) {
        // the dog beside them, inside the same pavement; squeezed against them by a narrow one, it goes in front
        const dogOff = Math.max(-halfWalk, Math.min(halfWalk, off + (w.dog.across - w.across) * w.dir))
        const ld = lane * w.side + dogOff
        const front = Math.abs(dogOff - off) < DOG_MIN_GAP
        w.dogAt = front ? w.at : { x: p.x - dz * ld, z: p.z + dx * ld }
        w.dogLead = front ? DOG_FRONT : 0
      }
      w.nx = -dz
      w.nz = dx
      // on a bridge, the pavement is 0.15 m above the deck's own height (render/bridges.ts)
      // (and on a model's own paved level, whose ground is sunk under it: the Trocadéro's parvis, city/model-walks.ts)
      w.y = eNow.raised || eNow.onModel ? profileAt(eNow.points, eNow.heights, w.s).y + (eNow.foot ? 0.05 : 0.15) : undefined
      w.level = eNow.heights?.length ? profileAt(eNow.points, eNow.heights, w.s).y : undefined
      w.park = !!eNow.park

      /*
       * A street's people leave with the STREET, all together, once it is well out of range — never one by
       * one. Retiring a single walker used to mark the whole street unpopulated, and it was then populated
       * again next frame on top of everybody still on it: on the long Brooklyn Bridge Promenade that
       * stacked copy after copy into a solid column of people.
       */
      const mid = eNow.points[Math.floor(eNow.points.length / 2)]
      if (distance(mid, rider) > this.cfg.range * 1.4) {
        this.walkers.splice(i, 1)
        gone.add(eNow.id)
      }
    }
    for (const id of gone) this.populated.delete(id)
    this.first = false
  }
}

/**
 * How far in from the kerb a crowd cyclist on a street rides (2026-11-17, #164): the kerb bays' parked cars (about 2 m deep) are
 * where the old 0.9 m put them, so they rode through the cars. Paths and park ways keep 0.9.
 */
const CYCLE_KERB_GAP = 2.5
/** a street cyclist's least distance from the centre line (a one-way street of 5.6 m has bays on its left kerb, their cars' inner sides 0.85 m out) */
const CYCLE_LANE_MIN = 0.4
/** metres a street cyclist may drift kerbwards of its lane (sidestep, riding abreast): the bays' cars' inner sides are ~0.55 m past its wheels */
const CYCLE_KERB_DRIFT = 0.1
/** crowd cyclist vs cars (the cyclist's half length / width; clear metres at which it stops behind a car; how far ahead it looks; lateral slack; m/s of speed allowed per spare metre) */
const CYCLE_HALF_LEN = 0.9
const CYCLE_HALF_WID = 0.3
const CYCLE_CAR_GAP = 1.2
const CYCLE_CAR_LOOK = 12
const CYCLE_CAR_SIDE = 0.4
const CYCLE_CAR_EASE = 0.8

/** a car as the crowd's cyclists see it (`Traffic.footprints`) */
export interface CarFootprint { edgeId: number; s: number; dir: 1 | -1; speed: number; lane: number; halfLen: number; halfWid: number }
/** a crowd cyclist as the traffic sees it (`Crowd.cycleBodies`) */
export interface CycleBody { edgeId: number; s: number; dir: 1 | -1; speed: number; lane: number }

/** One person's colours, in both forms. */
const SPORT_TOPS = ['#1f6bff', '#22c7ee', '#e03131', '#e5157f', '#ffd42a', '#12a874', '#ffffff', '#111111']
const SPORT_BOTTOMS = ['#111111', '#1f2937', '#263066']

export function dressed(r: () => number, sport = false): Pick<Walker, 'shirt' | 'trousers' | 'skin' | 'hair' | 'look'> {
  const look = { skin: pick(r, SKIN), hair: pick(r, HAIR), top: jitter(r, pick(r, sport ? SPORT_TOPS : tops)),
    bottom: jitter(r, pick(r, sport ? SPORT_BOTTOMS : bottoms)) }
  return { look, skin: rgb(look.skin), hair: rgb(look.hair), shirt: rgb(look.top), trousers: rgb(look.bottom) }
}

function distanceToLine(points: Point[], p: Point): number {
  let best = Infinity
  for (let i = 1; i < points.length; i++) {
    const a = points[i - 1]
    const q = points[i]
    const dx = q.x - a.x
    const dz = q.z - a.z
    const l2 = dx * dx + dz * dz || 1
    const t = Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2))
    best = Math.min(best, Math.hypot(p.x - a.x - dx * t, p.z - a.z - dz * t))
  }
  return best
}

/** how many 50 m cells round an edge a new road can change its answers from: `overRoad` looks one cell out, `median` one cell past a ~15 m reach */
const REGRID_REACH = 2
// (15 bits each: a small integer, not a boxed double)
const cellKey = (cx: number, cz: number): number => ((cx & 0x7fff) << 15) | (cz & 0x7fff)
/** does any cell within REGRID_REACH of the edge's box hold one of `cells`? */
function nearCells(points: readonly { x: number; z: number }[], cells: ReadonlySet<number>): boolean {
  let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
  for (const p of points) { if (p.x < x0) x0 = p.x; if (p.x > x1) x1 = p.x; if (p.z < z0) z0 = p.z; if (p.z > z1) z1 = p.z }
  const cx0 = Math.floor(x0 / 50) - REGRID_REACH, cx1 = Math.floor(x1 / 50) + REGRID_REACH
  const cz0 = Math.floor(z0 / 50) - REGRID_REACH, cz1 = Math.floor(z1 / 50) + REGRID_REACH
  for (let cx = cx0; cx <= cx1; cx++) for (let cz = cz0; cz <= cz1; cz++) if (cells.has(cellKey(cx, cz))) return true
  return false
}

/** How far a point is from a line, and the line's direction (a unit vector along its points) where it is nearest. */
function nearest(points: Point[], p: Point): { d: number; ux: number; uz: number } {
  let best = { d: Infinity, ux: 1, uz: 0 }
  for (let i = 1; i < points.length; i++) {
    const a = points[i - 1]
    const q = points[i]
    const dx = q.x - a.x
    const dz = q.z - a.z
    const l2 = dx * dx + dz * dz || 1
    const t = Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2))
    const d = Math.hypot(p.x - a.x - dx * t, p.z - a.z - dz * t)
    if (d < best.d) { const l = Math.sqrt(l2); best = { d, ux: dx / l, uz: dz / l } }
  }
  return best
}

function inside(ring: Point[], x: number, z: number): boolean {
  let hit = false
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
    const a = ring[i]
    const b = ring[j]
    if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit
  }
  return hit
}

