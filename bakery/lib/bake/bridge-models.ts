/**
 * The ways of a city onto its bridge models' decks (lib/city-model/streets/bridge-decks.ts), for the bake: every landmark manifest
 * entry of the region whose `procedural` has declared decks is placed, and the package's ways are conformed to them
 * — on the deck, the deck's height; the chain off it regraded. Mutates the edges' `heights`, `bridge` and `ramp`.
 *
 * Called by the bake once the streets have their heights (after the bridges and the bored tunnels, before the
 * ride graphs and the tiles), and by the bake on a package already baked.
 */
import { existsSync, readFileSync, readdirSync } from 'node:fs'
import { resolve } from 'node:path'
import { BridgeDecks, type ConformReport, type DeckDecl, type GraphEdge, placement } from '../city-model/streets/bridge-decks.ts'
import { Projection } from '../city-model/geo.ts'
import { type PackedEdge, packPoints, unpackPoints } from '../city-model/package.ts'
import { ROOT } from './root.ts'

/** the decks that bridge models declare, by the entry's `procedural` */
export type ModelDecks = Record<string, DeckDecl[]>

export interface Entry { name?: string; procedural?: string; lat?: number; lon?: number; rotateDeg?: number; baseY?: number; scale?: number; offset?: [number, number, number] }

/** The region's bridge decks, placed; empty where the region has none. */
function decksOf(decls: ModelDecks | undefined, region: string, origin: { lat: number; lon: number }): BridgeDecks {
  const decks = new BridgeDecks()
  const dir = resolve(ROOT, 'public', 'landmarks', region)
  if (!decls || !existsSync(dir)) return decks
  const proj = new Projection(origin)
  for (const f of readdirSync(dir).filter((n) => n.endsWith('.json')).sort()) {
    const list = JSON.parse(readFileSync(resolve(dir, f), 'utf8')) as Entry[] | { entries?: Entry[] }
    for (const e of Array.isArray(list) ? list : list.entries ?? []) {
      const d = e.procedural ? decls[e.procedural] : undefined
      if (d && e.lat !== undefined && e.lon !== undefined) decks.add(placement({ ...e, lat: e.lat, lon: e.lon }, proj), d)
    }
  }
  return decks
}

function conformToDecks(decls: ModelDecks | undefined, ridden: [number, number][], region: string, origin: { lat: number; lon: number }, edges: PackedEdge[],
  ground: (x: number, z: number) => number): ConformReport | null {
  const decks = decksOf(decls, region, origin)
  if (decks.size === 0) return null
  // the authored ways' own heights (the bake kept them aside as `_y` while it graded the streets)
  for (const e of edges as (PackedEdge & { _y?: number[][] })[]) {
    if (!e._y) continue
    // each point onto the authored line it lies on, in order (the bake may have put points between the nodes)
    const line = e._y
    const pts = unpackPoints(e.points)
    let seg = 0
    e.heights = pts.map((q) => {
      for (let s = seg; s < line.length - 1; s++) {
        const [ax, az, ay] = line[s], [bx, bz, by] = line[s + 1]
        const dx = bx - ax, dz = bz - az
        const t = ((q.x - ax) * dx + (q.z - az) * dz) / (dx * dx + dz * dz || 1e-9)
        if (t >= -0.01 && t <= 1.01 && Math.hypot(ax + dx * t - q.x, az + dz * t - q.z) < 0.3) {
          seg = s
          return Math.round((ay + (by - ay) * Math.max(0, Math.min(1, t))) * 100) / 100
        }
      }
      return line[Math.min(seg + 1, line.length - 1)][2]
    })
    delete e._y
  }
  // the freeway ramps the region rides, by the nodes at their ends
  const ramps = new Set(ridden.flatMap(([a, b]) => [`${a}-${b}`, `${b}-${a}`]))
  for (const e of edges) if (ramps.has(`${e.a}-${e.b}`)) e.ridden = true
  // (each view has its OWN heights: the conformer writes in place, and a caller keeping what was there — the
  // `--decks` undo — must not find it changed under it)
  const views = edges.map((e) => ({ ...e, points: unpackPoints(e.points), heights: e.heights?.slice(), ...(e.authored ? { fixed: true } : {}) })) as unknown as GraphEdge[]
  const r = decks.conformGraph(views, ground)
  views.forEach((v, i) => {
    if (v.ridden) edges[i].ridden = true
    if (!r.changed.has(v.id)) return
    const e = edges[i]
    e.heights = v.heights
    // (the plan too, where a bulge was brought in onto a model's roadway: `BridgeDecks.snap`)
    const flat = packPoints(v.points)
    if (flat.some((c, k) => c !== e.points[k])) e.points = flat
    if (v.bridge) e.bridge = true
    if (v.ramp) e.ramp = true
    if (v.bore) e.bore = true
    if (v.cut) e.cut = true
    if (v.ridden) e.ridden = true
  })
  alongside(edges, r.changed, decks)
  return r
}

const PATHS = new Set(['footway', 'path', 'cycleway', 'pedestrian', 'steps'])
/** narrowest a carriageway is drawn when it has to give way to a neighbour (two lanes) */
const MIN_ROAD = 6
/** a footway on a structure stands this much above the carriageway beside it: the kerb */
const KERB = 0.15

/**
 * SIDE BY SIDE ON ONE STRUCTURE (owner, 2026-10-02, the Golden Gate's south approach: "the path goes right through the
 * bottom of the bridge, and the user is stuck inside the bridge deck for quite a while"). Off a model's deck, every
 * way of a chain is graded on its own, down to its own landing — and OSM's carriageways are drawn as wide as their
 * width tag says. On the curved approach the two carriageways (12.6 m each, 9.8 m apart) overlapped each other, the
 * east one's deck and parapet reached over the sidewalk 7.3 m from its middle, and the sidewalk, graded to its own
 * end, ran 1.8 m under the road's surface: the rider rode inside the deck, through its parapet, head showing.
 *
 * So, for the ways the conform changed, off a model's own roadway, where two on the same level run alongside:
 *   1. a CARRIAGEWAY is drawn no wider than leaves room for its neighbour (never under `MIN_ROAD`);
 *   2. a FOOTWAY or cycleway beside a carriageway is at the carriageway's height, a kerb above it — blended back to
 *      its own as the two part, so where it leaves for its own landing it still gets there.
 */
function alongside(edges: PackedEdge[], changed: Set<number>, decks: BridgeDecks): void {
  interface Seg { e: PackedEdge; ax: number; az: number; bx: number; bz: number; ha: number; hb: number }
  const CELL = 25
  const grid = new Map<string, Seg[]>()
  const cands = edges.filter((e) => changed.has(e.id) && (e.bridge || e.ramp) && !e.tunnel && e.heights)
  const pts = new Map<PackedEdge, { x: number; z: number }[]>()
  for (const e of cands) {
    const p = unpackPoints(e.points)
    pts.set(e, p)
    for (let i = 1; i < p.length; i++) {
      const s: Seg = { e, ax: p[i - 1].x, az: p[i - 1].z, bx: p[i].x, bz: p[i].z, ha: e.heights![i - 1], hb: e.heights![i] }
      for (let gx = Math.floor(Math.min(s.ax, s.bx) / CELL); gx <= Math.floor(Math.max(s.ax, s.bx) / CELL); gx++) {
        for (let gz = Math.floor(Math.min(s.az, s.bz) / CELL); gz <= Math.floor(Math.max(s.az, s.bz) / CELL); gz++) {
          const k = `${gx},${gz}`
          const l = grid.get(k)
          if (l) l.push(s); else grid.set(k, [s])
        }
      }
    }
  }
  const road = (e: PackedEdge): boolean => !e.foot && !PATHS.has(e.kind)
  /** the nearest point of each OTHER way running the same way as `dir` near (x, z), with its height and distance */
  const neighbours = (self: PackedEdge, x: number, z: number, dx: number, dz: number): Map<PackedEdge, { d: number; h: number }> => {
    const out = new Map<PackedEdge, { d: number; h: number }>()
    const gx = Math.floor(x / CELL), gz = Math.floor(z / CELL)
    for (let i = -1; i <= 1; i++) for (let j = -1; j <= 1; j++) for (const s of grid.get(`${gx + i},${gz + j}`) ?? []) {
      if (s.e === self || (s.e.layer ?? 0) !== (self.layer ?? 0)) continue
      const ux = s.bx - s.ax, uz = s.bz - s.az
      const L = Math.hypot(ux, uz) || 1e-9
      // parallel only: a way crossing over or under is not alongside
      if (Math.abs((ux * dx + uz * dz) / L) < 0.9) continue
      const t = Math.max(0, Math.min(1, ((x - s.ax) * ux + (z - s.az) * uz) / (L * L)))
      const d = Math.hypot(s.ax + ux * t - x, s.az + uz * t - z)
      const was = out.get(s.e)
      if (!was || d < was.d) out.set(s.e, { d, h: s.ha + (s.hb - s.ha) * t })
    }
    return out
  }
  const halfOf = (e: PackedEdge): number => e.width / 2 + (road(e) ? Math.max(e.walk ?? 0, 0) : 0)
  // 1. widths
  const narrowest = new Map<PackedEdge, number>()
  for (const e of cands) {
    const p = pts.get(e)!
    for (let i = 0; i < p.length; i++) {
      if (decks.covers(p[i].x, p[i].z)) continue
      const a = p[Math.max(0, i - 1)], b = p[Math.min(p.length - 1, i + 1)]
      const l = Math.hypot(b.x - a.x, b.z - a.z) || 1e-9
      for (const [n, { d }] of neighbours(e, p[i].x, p[i].z, (b.x - a.x) / l, (b.z - a.z) / l)) {
        if (!road(n)) continue
        // the room n leaves e here: half the gap between two carriageways, all of it beside a path
        const room = road(e) ? d / 2 - 0.2 : d - halfOf(e) - 0.35
        if (room < halfOf(n)) narrowest.set(n, Math.min(narrowest.get(n) ?? Infinity, room))
      }
    }
  }
  for (const [n, half] of narrowest) {
    const w = Math.max(MIN_ROAD, Math.round(2 * (half - Math.max(n.walk ?? 0, 0)) * 10) / 10)
    if (w < n.width) n.width = w
  }
  // 2. a path's heights beside a carriageway
  for (const e of cands) {
    if (road(e)) continue
    const p = pts.get(e)!
    const h = e.heights!
    for (let i = 0; i < p.length; i++) {
      if (decks.covers(p[i].x, p[i].z)) continue
      const a = p[Math.max(0, i - 1)], b = p[Math.min(p.length - 1, i + 1)]
      const l = Math.hypot(b.x - a.x, b.z - a.z) || 1e-9
      let best: { d: number; h: number; reach: number } | null = null
      for (const [n, v] of neighbours(e, p[i].x, p[i].z, (b.x - a.x) / l, (b.z - a.z) / l)) {
        if (!road(n)) continue
        const reach = halfOf(n) + halfOf(e) + 1
        if (v.d < reach + 2 && (!best || v.d - reach < best.d - best.reach)) best = { ...v, reach }
      }
      if (!best) continue
      // wholly alongside within `reach`, back to its own over the next two metres apart
      const w = Math.max(0, Math.min(1, (best.reach + 2 - best.d) / 2))
      h[i] = Math.round((h[i] + (best.h + KERB - h[i]) * w) * 100) / 100
    }
  }
}

/** what a way was before it was conformed — all that `conformToDecks` changes of it */
type DeckUndo = Record<string, { heights?: number[]; points?: number[]; width?: number; bridge?: boolean; ramp?: boolean; bore?: boolean; cut?: boolean }>

/** `conformToDecks`, and what it changed as it was before — written beside the package as `decks-undo.json`. */
export function conformWithUndo(decls: ModelDecks | undefined, ridden: [number, number][], region: string, origin: { lat: number; lon: number }, edges: PackedEdge[],
  ground: (x: number, z: number) => number): { report: ConformReport; undo: DeckUndo } | null {
  const before = new Map(edges.map((e) => [e.id, { heights: e.heights, points: e.points, width: e.width, bridge: e.bridge, ramp: e.ramp, bore: e.bore, cut: e.cut }]))
  const report = conformToDecks(decls, ridden, region, origin, edges, ground)
  if (!report) return null
  const undo: DeckUndo = {}
  for (const id of report.changed) undo[id] = before.get(id)!
  return { report, undo }
}

export const describe = (r: ConformReport): string =>
  `${r.pinned} ways on a modelled deck, ${r.regraded} regraded off them (${r.flagged} newly structures, ${r.heldUp} crossings held up, `
  + `${r.bored} tunnel ways bored, ${r.snapped} points brought onto a roadway); steepest ${(r.steepest.grade * 100).toFixed(1)}% on ${r.steepest.id}`
