/*
 * DECK ZONES (2026-11-07, pilot: Pont National's right bank; replaces its `levelPlans` entry). A bridgehead drawn as a BUILDING:
 * a few flat LEVELS (terraces at absolute NGF heights), WALLS where one steps down to the next, and ROUTES laid at the right level.
 * Inside the zone ring no ground post keeps its measured height; outside it the levels fade into the survey over `fade` m.
 * Spans over air (the bridge deck, Bd Poniatowski, the Périphérique slip) are not ground: they are left to the bridge/ramp drawing.
 *
 * regions.json `deckZones[]`:
 *   { name, ring: [lat, lon][], fade?: m (DZ_FADE), noFadeBelow?: NGF m (posts outside lower than this — the riverbed — untouched),
 *     levels: [{ name, alt: NGF m, ring?: [lat, lon][], slope?: { from: [lat, lon], to: [lat, lon], altTo: NGF m } }]
 *                                           first level WITHOUT a ring is the default for the rest of the zone; a slope makes it
 *                                           rise from alt at `from` to altTo at `to` (held level beyond the ends): a quay ramp's ground,
 *     drop?: [{ ways?, kinds? }]            ways inside the ring removed (≥ DZ_DROP_FRAC of their points inside): deck↔quai stubs
 *     pin?: [{ ways?, kinds?, level }]      ways whose points inside take the level's height (eased over `fade` m from the ring)
 *     free?: [{ ways?, kinds? }]            ways left as they are (the deck); every other unpinned way inside takes the ground level
 *     lay?: [{ name, kind, level, from: { at: [lat, lon], way }, via: [lat, lon][], to?: { at, way } }]
 *                                           a route laid as a polyline: an end with `way` splits that way at its nearest point
 *     ramps?: level-plan ramps (level-plans.ts) with from/to [lat, lon, NGF?] — graded after the pins }
 * Heights in the bake are NGF − datum (the CitySpec datum, or the one the bake took). Full bake only for ground, walls and laid
 * routes; `bake --rides` re-pins and re-grades only (DECK_ZONES=0 off).
 */
import type { PackedEdge, QuayWall } from '../../../src/city/package.ts'
import { alignWallLine } from './wall-align.ts'

export const DZ_FADE = 12, DZ_WALL_STEP = 2, DZ_WALL_PROBE = 1.2, DZ_WALL_MIN = 0.8, DZ_WALL_CAP = 0.5, DZ_DROP_FRAC = 0.5
/** a river wall's foot: this far under the zone's riverbed line (noFadeBelow), the same all along, so the faces line up */
const DZ_RIVER_DEPTH = 2
/** past a river segment of the outline, the ground within DZ_RIVER_REACH m goes under the water; a segment is the river's when the
 *  ground DZ_RIVER_PROBE m out from its middle is below the riverbed line */
const DZ_RIVER_REACH = 10, DZ_RIVER_PROBE = 4
/** the parapet along the water (a low stone wall), and along the top of a wall between levels at least DZ_PARAPET_MIN high */
const DZ_RIVER_PARAPET = 0.7, DZ_LEVEL_PARAPET = 1.0, DZ_PARAPET_MIN = 1.5
/** the ground step shipped on the tiles a deck zone touches (the quays' detail is QD_STEP): fine enough that a wall's foot is a wall */
export const DZ_GROUND_STEP = 1
/** (2026-11-09) a zone's ground is shipped on its 1 m detail posts even where the quay detail has none (bake.ts quayDetail.at) */
/** (2026-11-09) a band wall line with no BD TOPO road in sight of a side reads that side off the lidar MNT, and so does the band's ground
 *  there (bake.ts quayDetail.at): 1209 of the band's 1886 wall pieces on pont-national-mini had been dropped for want of a road */
const DZ_WALL_MNT = true
/** BD TOPO walls as runs (DeckZone.runWalls): on; Chaikin passes, and the sharpest bend (degrees) they round; the sides read this far out;
 *  a run holds while the sides differ by KEEP, gaps up to GAP m are filled, runs under RUN_MIN m dropped, top/low smoothed over ±SMOOTH m */
const DZ_WALL_RUNS = true, DZ_WALL_CHAIKIN = 3, DZ_WALL_CORNER = 50, DZ_WALL_READ = 2.4
const DZ_WALL_SHIPPED = true
const DZ_WALL_KEEP = 0.4, DZ_WALL_GAP = 8, DZ_WALL_RUN_MIN = 6, DZ_WALL_SMOOTH = 6
/** Chaikin corner cutting of an open polyline (flat x, z), ends kept; a vertex bending more than `maxDeg` is kept sharp */
function chaikin(r: number[], passes: number, maxDeg: number): number[] {
  let p = r
  for (let it = 0; it < passes; it++) {
    if (p.length < 6) return p
    const q = [p[0], p[1]]
    for (let i = 2; i + 3 < p.length; i += 2) {
      const ax = p[i - 2], az = p[i - 1], bx = p[i], bz = p[i + 1], cx = p[i + 2], cz = p[i + 3]
      const a1 = Math.atan2(bz - az, bx - ax), a2 = Math.atan2(cz - bz, cx - bx)
      let d = Math.abs(a2 - a1) * 180 / Math.PI; if (d > 180) d = 360 - d
      if (d > maxDeg) { q.push(bx, bz); continue }
      q.push(bx + (ax - bx) * 0.25, bz + (az - bz) * 0.25, bx + (cx - bx) * 0.25, bz + (cz - bz) * 0.25)
    }
    q.push(p[p.length - 2], p[p.length - 1]); p = q
  }
  return p
}
/** a run's values: nulls filled linearly from their neighbours, then a ±w moving average */
function smoothRun(v: (number | null)[], w: number): number[] {
  const n = v.length, f = v.slice()
  const idx = f.map((x, i) => (x === null ? -1 : i)).filter((i) => i >= 0)
  if (!idx.length) return f.map(() => 0)
  for (let i = 0; i < n; i++) if (f[i] === null) {
    const a = [...idx].reverse().find((j) => j < i), b = idx.find((j) => j > i)
    f[i] = a === undefined ? f[b!] : b === undefined ? f[a] : f[a]! + (f[b]! - f[a]!) * (i - a) / (b - a)
  }
  const g = f as number[], o: number[] = []
  for (let i = 0; i < n; i++) { let s = 0, c = 0; for (let j = Math.max(0, i - w); j <= Math.min(n - 1, i + w); j++) { s += g[j]; c++ } o.push(s / c) }
  return o
}
export const DZ_DETAIL_SEED = true
/** a road-tunnel mouth this near a zone's ring is not sunk under the street over it (tunnels.ts sinkRoadMouths) */
export const DZ_SINK_MARGIN = 30
/** BD TOPO mode: a way's end moved to a junction's height is eased back along it over this many m */
export const DZ_NODE_EASE = 15
/** BD TOPO mode: a matched way standing this far over the zone ground somewhere is drawn as a structure (`ramp`), not a bank */
export const DZ_RAMP_ABOVE = 1.5
/** the river band: bridges are free (their deck ends the source at junctions) — false: they ease to BD TOPO's junction heights */
export const DZ_BAND_FREE_DECKS = false
/** the river band: a bridge way that BD TOPO's sol-1 decks match takes their z (weighted by the band) and is HELD at its junctions:
 *  the ways meeting it ease to it, it is never eased to them (Pont de Sully, 2026-11-08: oneDeck landed its south span on the
 *  survey's 33.0 at the island abutment, where BD TOPO's deck reads 35.2-36.1; the junction pass then only fixed the last 9 m) */
export const DZ_BAND_BT_DECKS = true
/** (2026-11-08, sevres-mini) a matched band deck's vertices past BD TOPO's run take the run end's shift, tapered over
 *  max(DZ_DECK_TAIL_MIN, |shift| / DZ_DECK_TAIL_GRADE) m */
export const DZ_DECK_TAIL = true, DZ_DECK_TAIL_MIN = 20, DZ_DECK_TAIL_GRADE = 0.05
/** (2026-11-08) in the band a way end moved to a junction eases back over max(DZ_NODE_EASE, |dh| / DZ_NODE_GRADE) m, not a flat 15 m
 *  (a 2 m move over 15 m was a 13 % ramp at every deck end where BD TOPO and the OSM guess disagree) */
export const DZ_NODE_GRADE = 0.06
/** BD TOPO mode: a ground track next to the zone rising this far over the ground to BD TOPO's rail z is elevated (bridge + heights);
 *  where it meets a deck track the difference between the two is eased away along it over DZ_RAIL_EASE m */
export const DZ_RAIL_ABOVE = 1.5, DZ_RAIL_EASE = 40
/** a ring segment is the river's when the ground at any of these distances (m) out from its middle is under the riverbed line */
const DZ_RIVER_PROBES = [4, 6, 8]
/** THE BAND'S UNMATCHED WAYS (2026-11-08, the owner's zigzag on Quai François Mitterrand's riverside footway: the per-vertex sight
 *  blend flipped between the quai road 34.4, the Terrasse 36-37 and the tunnel 30). An at-grade way BD TOPO does not carry takes
 *  ONE reference for the whole way: the matched ground way (by name; no bridge, tunnel, negative layer or structure) nearest along
 *  most of it — within REF_R m of a vertex, the sight line crossing no BD TOPO wall line — covering REF_COVER of its length. Its
 *  heights are the reference's (nearest point, within REF_REACH; interpolated along the way past it) plus ONE offset, the median of
 *  the lidar MNT's difference between the way and the reference's points (the sight blend's where the MNT has none), refused past
 *  REF_OFF_MAX (another tier); then smoothed along the way over a REF_SMOOTH m triangular window. With no reference: the MNT along
 *  the way (the sight blend where it has none), smoothed the same. Ends ease to the junctions as before (DZ_NODE_EASE). */
export const REF_R = 25, REF_REACH = 60, REF_COVER = 0.4, REF_OFF_MAX = 2.5, REF_SMOOTH = 30
/** a way bridgeHeights lifted toward a deck by distance (`ramp`, not a bridge) is graded the same way (the Quai François Mitterrand
 *  footway was one: 32.8..37.8 beside Pont Royal's end, per vertex); an end at a bridge's node then climbs to the deck's end over
 *  max(DZ_NODE_EASE, dh / REF_DECK_GRADE) m of it; `ramp` stays only where it still stands DZ_RAMP_ABOVE over the ground */
export const REF_RAMPS = true, REF_DECK_GRADE = 0.06
/** the band's stairs: their two ends from the ways they meet, linear between (they connect two levels) */
export const DZ_BAND_STEPS_LINEAR = true
/** the band's highway-type ways are never on the bike ride graph (`noBike`; the owner, 2026-11-08: Pont National's left-bank highway
 *  tunnel "is not functional, that's ok, as long as we make sure the user can't bike through it"): these kinds, and road tunnels */
/** the band holds a bridge with its own levels (bridges.ts OWN_LEVELS: the Passerelle Simone de Beauvoir) as the bridge pass
 *  left it: never matched to BD TOPO's decks, never eased at its junctions (the ways meeting it ease to it) */
export const DZ_BAND_OWN_LEVELS = true
/** the band's unmatched foot bridges keep the bridge pass's heights, but one reversing (> 0.2 m) DZ_FOOT_REV or more times is made
 *  monotone between its two ends (the Passerelle's arm 544 had a 1.6 m hump mid-way on a flat arm) */
/** (round 4) at a band junction the matched CAR roads set the height when there are any (a footway matched to a BD TOPO Sentier
 *  ramping down to the lower quai pulled Quai Aimé Césaire 2.1 m down to the mean at the Passerelle Senghor's foot: 12.9 %) */
export const DZ_NODE_ROAD_FIRST = true
export const DZ_FOOT_MONO = true, DZ_FOOT_REV = 2
/** (round 4) the generic foot bridges' rule counts reversals over DZ_FOOT_REV_DH m and keeps a single maximum (an arch) */
export const DZ_FOOT_REV_DH = 0.3
export const FOOT_KIND = /^(footway|cycleway|path|pedestrian|bridleway)$/
/** THE ROAD BED in the band (2026-11-08, owner: cars floating and holes in the road at Pont National's left abutment). The band's
 *  ground is BD TOPO's sight blend, laid BEFORE the routes; it leaves out sol-1 decks, so at a bridge's end (OSM's bridge starting
 *  later than the real abutment) it smears toward whatever low road it sees (a lower-quai passage) and the at-grade road end stood
 *  2.3 m over it: traffic rides the way, the road surface drapes the ground. After the routes, posts inside a car road's corridor
 *  (StreetGrade: half-width + walk) are RAISED to the way less DZ_BED_TOL; never lowered (the lower-quai ramps run under the ground). */
export const DZ_BED = true, DZ_BED_TOL = 0.15, DZ_BED_FOOT = false
/** (2026-11-10) the band's ground never stands more than DZ_MNT_CAP m over the lidar MNT (null: off); and in the band every way's corridor
 *  (foot ways too) is LOWERED to the way where the ground stands DZ_BED_DOWN m over it: no way under the ground (bake.ts) */
export const DZ_MNT_CAP: number | null = 1.0, DZ_BED_DOWN = 0.15
export const DZ_BAND_NO_BIKE = /^(motorway|trunk)(_link)?$/
/** …but not a SERVICE tunnel: the old expressway's tunnels on the park on the lower quay (the Tunnel des Tuileries) are service roads now,
 *  closed to traffic and ridden by bikes, and with one off the graph the promenade dead-ended at its mouth (2026-11-15) */
export const DZ_BAND_NO_BIKE_TUNNEL_OK = /^(footway|cycleway|path|pedestrian|steps|service)$/
export const DZ_LAY_STEP = 4, DZ_ID0 = 9.7e14, DZ_NODE0 = 9.71e14

export type LLp = [number, number]
type Match = { ways?: string; kinds?: string; /** AND: the way's kind must match too */ kind?: string; /** OR: these OSM edge ids (per-edge override) */ ids?: number[] }
export interface DeckZoneSpec {
  name: string; _doc?: string; ring: LLp[]; fade?: number; noFadeBelow?: number
  levels: { name: string; alt: number; ring?: LLp[]; slope?: { from: LLp; to: LLp; altTo: number } }[]
  drop?: Match[]; pin?: (Match & { level: string })[]; free?: Match[]
  lay?: { name: string; kind: string; level: string; width?: number; from: { at: LLp; way: string }; via: LLp[]; to?: { at: LLp; way: string } }[]
  ramps?: { name: string; ways?: string; kinds?: string; from: number[]; to: number[]; snap?: number }[]
  /** in memory only (survey-roads.ts, BDTOPO_ZONES=1): per-vertex NGF heights for a way, or null where it isn't matched; a
   *  matched way takes these inside the zone instead of its pin or level, and hand ramps naming only matched ways are skipped */
  btz?: (toLocal: LL) => (e: PackedEdge, edges: PackedEdge[]) => (number | null)[] | null
  /** in memory only (BDTOPO_ZONES=1, round 2): the ground's NGF height at a local point (null: no road in sight), replacing the
   *  levels for the ground; `exact` skips the raster (wall probes) */
  btGround?: (toLocal: LL) => (x: number, z: number, exact?: boolean) => number | null
  /** in memory only: BD TOPO Quai / Mur de soutènement lines (open polylines); with btGround the walls stand along these */
  btLines?: LLp[][]
  /** in memory only (round 3): BD TOPO's rail z (NGF) at a local point along a bearing, or null */
  btRail?: (toLocal: LL) => (x: number, z: number, ux: number, uz: number) => number | null
  /** in memory only (2026-11-08): the lidar MNT (NGF) at a local point, or null (the band's unmatched ways: REF_*) */
  btMnt?: (toLocal: LL) => (x: number, z: number) => number | null
  /** in memory only (round 3): [full, ease] m — the band past the ring where matched ways, the ground and the walls take BD TOPO */
  band?: [number, number]
  /** in memory only (2026-11-08, the river band, river-band.ts): a zone whose extent is a distance field, not a ring (`ring`
   *  empty). Inside it the ground and every way are BD TOPO's with no levels; it eases out over band[1]; posts under noFadeBelow
   *  (the riverbed) are left alone; the city's quay walls stay (near() is false) */
  shape?: { out(x: number, z: number): number; inside(x: number, z: number): boolean; box: [number, number, number, number]
    /** the riverbed line (NGF) at a local point, per place (river-band.ts BAND_RIVERBED_OVER); noFadeBelow without it */
    riverbed?(x: number, z: number): number }
}
export type LL = (lat: number, lon: number) => { x: number; z: number }

const inRing = (r: number[], x: number, z: number): boolean => {
  let c = false
  for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2)
    if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) c = !c
  return c
}
/** distance to the ring's outline and the nearest point on it */
export const nearOnRing = (r: number[], x: number, z: number): { d: number; x: number; z: number } => {
  let best = { d: Infinity, x, z }
  for (let i = 0; i < r.length; i += 2) {
    const j = (i + 2) % r.length, dx = r[j] - r[i], dz = r[j + 1] - r[i + 1]
    const t = Math.max(0, Math.min(1, ((x - r[i]) * dx + (z - r[i + 1]) * dz) / (dx * dx + dz * dz || 1)))
    const px = r[i] + dx * t, pz = r[i + 1] + dz * t, d = Math.hypot(px - x, pz - z)
    if (d < best.d) best = { d, x: px, z: pz }
  }
  return best
}
export const matcher = (ms?: Match[]) => {
  const rs = (ms ?? []).map((m) => ({ n: m.ways ? new RegExp(m.ways) : null, k: m.kinds ? new RegExp(m.kinds) : null, a: m.kind ? new RegExp(m.kind) : null, ids: m.ids ? new Set(m.ids) : null }))
  return (e: PackedEdge): boolean => rs.some(({ n, k, a, ids }) => !!(ids && ids.has(e.id)) || ((!a || a.test(e.kind ?? '')) && !!((n && n.test(e.name ?? '')) || (k && !e.name && k.test(e.kind ?? '')))))
}
export const r2 = (v: number): number => Math.round(v * 100) / 100

/** A zone projected: the level (bake height) at a point inside, and the fade outside. */
export class DeckZone {
  readonly ring: number[]; readonly fade: number; readonly floor: number
  readonly levels: { name: string; y: number; ring: number[] | null; slope: { ax: number; az: number; bx: number; bz: number; yb: number } | null }[]
  readonly spec: DeckZoneSpec; readonly datum: number; readonly zOf: ((e: PackedEdge, edges: PackedEdge[]) => (number | null)[] | null) | null
  readonly gOf: ((x: number, z: number, exact?: boolean) => number | null) | null; readonly lines: number[][]
  readonly band: [number, number]; readonly rOf: ((x: number, z: number, ux: number, uz: number) => number | null) | null
  constructor(spec: DeckZoneSpec, toLocal: LL, datum: number) {
    this.spec = spec; this.datum = datum; this.zOf = spec.btz ? spec.btz(toLocal) : null
    this.gOf = spec.btGround ? spec.btGround(toLocal) : null; this.band = spec.band ?? [0, 0]
    this.rOf = spec.btRail ? spec.btRail(toLocal) : null
    this.mOf = spec.btMnt ? spec.btMnt(toLocal) : null
    this.shape = spec.shape ?? null
    const loc = (r: LLp[]) => r.flatMap(([lat, lon]) => { const q = toLocal(lat, lon); return [q.x, q.z] })
    this.lines = (spec.btLines ?? []).map(loc)
    // (BD TOPO's wall lines moved onto the lidar's step, as the ground pass has them: wall-align.ts)
    if (this.mOf) {
      const m = this.mOf
      this.lines = this.lines.map((r) => { const pts: { x: number; z: number }[] = []; for (let i = 0; i + 1 < r.length; i += 2) pts.push({ x: r[i], z: r[i + 1] }); return alignWallLine(pts, m).line.flatMap((q) => [q.x, q.z]) })
    }
    this.ring = loc(spec.ring); this.fade = spec.fade ?? DZ_FADE; this.floor = (spec.noFadeBelow ?? -Infinity) - datum
    this.levels = spec.levels.map((l) => {
      const a = l.slope && toLocal(l.slope.from[0], l.slope.from[1]), b = l.slope && toLocal(l.slope.to[0], l.slope.to[1])
      return { name: l.name, y: l.alt - datum, ring: l.ring ? loc(l.ring) : null, slope: l.slope ? { ax: a!.x, az: a!.z, bx: b!.x, bz: b!.z, yb: l.slope.altTo - datum } : null }
    })
  }
  readonly shape: DeckZoneSpec['shape'] | null = null
  readonly mOf: ((x: number, z: number) => number | null) | null = null
  /** (the band, DZ_WALL_MNT) the lidar MNT at a post in the band that no road is in sight of and that is not the riverbed: null elsewhere */
  mntAt(x: number, z: number, h: number): number | null {
    if (!DZ_WALL_MNT || !this.shape || !this.mOf || h < (this.shape.riverbed ? this.shape.riverbed(x, z) - this.datum : this.floor)) return null
    if (this.bandW(x, z) <= 0) return null
    const m = this.mOf(x, z); return m === null ? null : m - this.datum
  }
  inside(x: number, z: number): boolean { return this.shape ? this.shape.inside(x, z) : inRing(this.ring, x, z) }
  /** the band's weight at a point: 1 inside and out to band[0] m, easing to 0 over band[1] m more (0 with no band) */
  bandW(x: number, z: number): number {
    if (this.inside(x, z)) return 1
    const [a, b] = this.band; if (!a && !b) return 0
    const d = this.shape ? this.shape.out(x, z) : nearOnRing(this.ring, x, z).d
    return d <= a ? 1 : d >= a + b ? 0 : 1 - (d - a) / b
  }
  distOut(x: number, z: number): number { return this.inside(x, z) ? 0 : this.shape ? this.shape.out(x, z) : nearOnRing(this.ring, x, z).d }
  /** inside, or within m of the outline (never for the band: the city's quay walls stand in it) */
  near(x: number, z: number, m: number): boolean { return !this.shape && (this.inside(x, z) || nearOnRing(this.ring, x, z).d < m) }
  level(name: string): number { const l = this.levels.find((v) => v.name === name); if (!l) throw new Error(`deck zone ${this.spec.name}: no level ${name}`); return l.y }
  /** a level's height at a point: `alt`, or along its `slope` from `alt` at `from` to `altTo` at `to` (held level beyond either end) */
  private yOf(l: DeckZone['levels'][number], x: number, z: number): number {
    const s = l.slope
    if (!s) return l.y
    const dx = s.bx - s.ax, dz = s.bz - s.az, t = Math.max(0, Math.min(1, ((x - s.ax) * dx + (z - s.az) * dz) / (dx * dx + dz * dz || 1)))
    return l.y + (s.yb - l.y) * t
  }
  levelYAt(name: string, x: number, z: number): number { this.level(name); return this.yOf(this.levels.find((v) => v.name === name)!, x, z) }
  /** the level's height at a point inside the zone (a ringed level first, else the default) */
  levelAt(x: number, z: number, exact = false): number {
    if (this.gOf) { const g = this.gOf(x, z, exact); if (g !== null) return g - this.datum; return this.yOf(this.levels.find((l) => !l.ring) ?? this.levels[0], x, z) }
    for (const l of this.levels) if (l.ring && inRing(l.ring, x, z)) return this.yOf(l, x, z)
    return this.yOf(this.levels.find((l) => !l.ring) ?? this.levels[0], x, z)
  }
  /** the ground at a post: the level inside, eased back to `h` over the fade outside; null where it leaves the post alone */
  groundAt(x: number, z: number, h: number): number | null {
    if (this.shape) {
      // the band: no levels; the BD TOPO ground where a road is in sight, eased out at the edge; the riverbed and the rest left alone
      if (h < (this.shape.riverbed ? this.shape.riverbed(x, z) - this.datum : this.floor) || !this.gOf) return null
      const w = this.bandW(x, z); if (w <= 0) return null
      const g = this.gOf(x, z); if (g === null) return null
      const y = g - this.datum + (h - (g - this.datum)) * (1 - w)
      // (DZ_MNT_CAP, 2026-11-10: the BD TOPO blend plateaus at the height of ramps BD TOPO calls ground — the A4 Bretelles at 5.4–6.0 by
      //  Pont National, over an MNT of 3.0 — and stood 3 m over the lidar's open ground, over the bike path beside them)
      if (DZ_MNT_CAP !== null && this.mOf) { const m = this.mOf(x, z); if (m !== null && y > m - this.datum + DZ_MNT_CAP) return m - this.datum + DZ_MNT_CAP }
      return y
    }
    if (this.inside(x, z)) return this.levelAt(x, z)
    if (h < this.floor) return null
    const n = nearOnRing(this.ring, x, z)
    if (n.d >= Math.max(this.fade, this.band[0] + this.band[1])) return null
    // (out past a river wall: the riverbed, under the water — not the old bank faded back in, a grass slope standing out of the river)
    if (this.river.length && n.d < DZ_RIVER_REACH && nearOnSegs(this.river, x, z) < n.d + 0.5) return Math.min(h, this.floor - DZ_RIVER_DEPTH)
    // BD TOPO mode, the band: the sight-blended ground in full, then eased back to the map's own
    if (this.gOf && this.band[0] + this.band[1] > 0) {
      const g = this.gOf(x, z), w = this.bandW(x, z)
      if (g !== null) return g - this.datum + (h - (g - this.datum)) * (1 - w)
    }
    if (n.d >= this.fade) return null
    // the level just inside the nearest outline point
    const ix = n.x + (n.x - x) / (n.d || 1) * 0.5, iz = n.z + (n.z - z) / (n.d || 1) * 0.5
    const L = this.levelAt(ix, iz), k = n.d / this.fade
    return L + (h - L) * k
  }
  /** The RIVER walls: along the zone's own outline where the ground outside is the riverbed (below `noFadeBelow`), from the level
   *  inside down to it. They replace the city's quay walls inside the zone (the bake), which stood on the old bank. */
  /** the zone's box with its fade, local metres */
  box(): [number, number, number, number] {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (let i = 0; i < this.ring.length; i += 2) { x0 = Math.min(x0, this.ring[i]); x1 = Math.max(x1, this.ring[i]); z0 = Math.min(z0, this.ring[i + 1]); z1 = Math.max(z1, this.ring[i + 1]) }
    const r = Math.max(this.fade, this.band[0] + this.band[1])
    if (this.shape) { const [a, b, c, d] = this.shape.box, q = this.band[0] + this.band[1] + 2; return [a - q, b - q, c + q, d + q] }
    return [x0 - r, z0 - r, x1 + r, z1 + r]
  }
  /** the outline's segments with the river outside them (ring point index pairs, flat x, z), from the ground before levelling */
  private river: number[] = []
  markRiver(ground: (x: number, z: number) => number): number {
    const r = this.ring
    for (let i = 0; i < r.length; i += 2) {
      const j = (i + 2) % r.length, L = Math.hypot(r[j] - r[i], r[j + 1] - r[i + 1]) || 1, ux = (r[j] - r[i]) / L, uz = (r[j + 1] - r[i + 1]) / L
      const mx = (r[i] + r[j]) / 2, mz = (r[i + 1] + r[j + 1]) / 2, sgn = this.inside(mx - uz * DZ_RIVER_PROBE, mz + ux * DZ_RIVER_PROBE) ? -1 : 1
      // (several probes: a ring drawn a few metres off the quay's edge read the old bank's slope at 4 m, and the river wall came in pieces)
      if (DZ_RIVER_PROBES.some((p) => ground(mx - uz * p * sgn, mz + ux * p * sgn) < this.floor)) this.river.push(r[i], r[i + 1], r[j], r[j + 1])
    }
    return this.river.length / 4
  }
  riverWalls(ground: (x: number, z: number) => number): QuayWall[] {
    const out: QuayWall[] = [], r = this.ring
    for (let i = 0; i < r.length; i += 2) {
      const j = (i + 2) % r.length, L = Math.hypot(r[j] - r[i], r[j + 1] - r[i + 1]), n = Math.max(1, Math.round(L / DZ_WALL_STEP))
      const ux = (r[j] - r[i]) / (L || 1), uz = (r[j + 1] - r[i + 1]) / (L || 1)
      for (let k = 0; k < n; k++) {
        const ax = r[i] + (r[j] - r[i]) * k / n, az = r[i + 1] + (r[j + 1] - r[i + 1]) * k / n
        const bx = r[i] + (r[j] - r[i]) * (k + 1) / n, bz = r[i + 1] + (r[j + 1] - r[i + 1]) * (k + 1) / n
        const mx = (ax + bx) / 2, mz = (az + bz) / 2, lx = mx - uz * DZ_WALL_PROBE, lz = mz + ux * DZ_WALL_PROBE, rx = mx + uz * DZ_WALL_PROBE, rz = mz - ux * DZ_WALL_PROBE
        const leftIn = this.inside(lx, lz)
        if (leftIn === this.inside(rx, rz)) continue
        const [ix, iz, ox, oz] = leftIn ? [lx, lz, rx, rz] : [rx, rz, lx, lz]
        // (a second probe further out: at 1.2 m the 1 m ground interpolates with the posts inside on an oblique edge, and the wall came in pieces)
        const fx = ox + (ox - ix) / (2 * DZ_WALL_PROBE) * (DZ_RIVER_PROBE - DZ_WALL_PROBE), fz = oz + (oz - iz) / (2 * DZ_WALL_PROBE) * (DZ_RIVER_PROBE - DZ_WALL_PROBE)
        if (!(ground(ox, oz) < this.floor) && !(this.river.length && nearOnSegs(this.river, mx, mz) < 0.5 && ground(fx, fz) < this.floor)) continue
        const top = this.levelAt(ix, iz), low = Number.isFinite(this.floor) ? this.floor - DZ_RIVER_DEPTH : ground(ox, oz)
        // the low side (the river) on the LEFT of a → b
        if (leftIn) out.push({ ax: r2(bx), az: r2(bz), bx: r2(ax), bz: r2(az), top: r2(top), low: r2(low), cap: DZ_WALL_CAP, parapet: DZ_RIVER_PARAPET })
        else out.push({ ax: r2(ax), az: r2(az), bx: r2(bx), bz: r2(bz), top: r2(top), low: r2(low), cap: DZ_WALL_CAP, parapet: DZ_RIVER_PARAPET })
      }
    }
    return out
  }
  /** THE BD TOPO WALLS AS RUNS (DZ_WALL_RUNS, 2026-11-09; owner: "they stop and start too often and dont curve with the quai"). Each line
   *  is smoothed (Chaikin, corners under DZ_WALL_CORNER only) and cut into DZ_WALL_STEP pieces; each piece's sides are read
   *  DZ_WALL_READ m out (the ground the renderer reads beside the stone, city/wall-ground.ts); a run starts where they differ by
   *  DZ_WALL_MIN and carries on while they differ by DZ_WALL_KEEP the same way; gaps up to DZ_WALL_GAP m between runs facing the same
   *  way are filled, runs under DZ_WALL_RUN_MIN m dropped, and top and low smoothed along each run over ±DZ_WALL_SMOOTH m. */
  private runWalls(tally: (k: string, x: number, z: number) => void, shipped?: (x: number, z: number) => number): QuayWall[] {
    const out: QuayWall[] = []
    // (DZ_WALL_SHIPPED: the sides off the ground as shipped — the band's, a hand zone's over it, the road bed — not the BD TOPO blend alone:
    //  a wall measured on the blend stood where the shipped ground had no step, or none where it had)
    const side = (x: number, z: number, exact: boolean): number | null => {
      if (DZ_WALL_SHIPPED && shipped) return shipped(x, z)
      const g = this.gOf!(x, z, exact) ?? (DZ_WALL_MNT && this.mOf ? this.mOf(x, z) : null)
      return g === null ? null : g - this.datum
    }
    for (const raw of this.lines) {
      const r = chaikin(raw, DZ_WALL_CHAIKIN, DZ_WALL_CORNER)
      // the pieces along the whole line, evenly
      const cum = [0]; for (let i = 2; i < r.length; i += 2) cum.push(cum[cum.length - 1] + Math.hypot(r[i] - r[i - 2], r[i + 1] - r[i - 1]))
      const L = cum[cum.length - 1], n = Math.max(1, Math.round(L / DZ_WALL_STEP))
      if (L < 0.5) continue
      let seg = 0
      const at = (d: number): [number, number] => {
        while (seg < cum.length - 2 && cum[seg + 1] < d) seg++
        const t = (d - cum[seg]) / ((cum[seg + 1] - cum[seg]) || 1)
        return [r[seg * 2] + (r[seg * 2 + 2] - r[seg * 2]) * t, r[seg * 2 + 1] + (r[seg * 2 + 3] - r[seg * 2 + 1]) * t]
      }
      const P: { ax: number; az: number; bx: number; bz: number; mx: number; mz: number; ok: boolean; yl: number; yr: number }[] = []
      let prev = at(0)
      for (let k = 0; k < n; k++) {
        const b = at(L * (k + 1) / n), [ax, az] = prev, [bx, bz] = b; prev = b
        const len = Math.hypot(bx - ax, bz - az) || 1, ux = (bx - ax) / len, uz = (bz - az) / len
        const mx = (ax + bx) / 2, mz = (az + bz) / 2, lx = mx - uz * DZ_WALL_READ, lz = mz + ux * DZ_WALL_READ, rx = mx + uz * DZ_WALL_READ, rz = mz - ux * DZ_WALL_READ
        let ok = true, yl = 0, yr = 0
        if (!(this.inside(lx, lz) && this.inside(rx, rz)) && !(this.distOut(lx, lz) < this.band[0] && this.distOut(rx, rz) < this.band[0])) { tally('outside', mx, mz); ok = false }
        else {
          const l = this.shape || !this.inside(lx, lz) ? side(lx, lz, true) : this.levelAt(lx, lz, true), q = this.shape || !this.inside(rx, rz) ? side(rx, rz, true) : this.levelAt(rx, rz, true)
          if (l === null || q === null) { tally('noGround', mx, mz); ok = false } else { yl = l; yr = q }
        }
        P.push({ ax, az, bx, bz, mx, mz, ok, yl, yr })
      }
      // hysteresis: +1 high on the right, −1 on the left, 0 none
      const dir = new Array<number>(n).fill(0)
      for (let k = 0, cur = 0; k < n; k++) {
        const p = P[k], d = p.ok ? p.yr - p.yl : 0
        if (cur && p.ok && d * cur >= DZ_WALL_KEEP) dir[k] = cur
        else { cur = p.ok && Math.abs(d) >= DZ_WALL_MIN ? Math.sign(d) : 0; dir[k] = cur }
      }
      // (backwards too: a run's start eases in as its end does)
      for (let k = n - 1, cur = 0; k >= 0; k--) {
        const p = P[k], d = p.ok ? p.yr - p.yl : 0
        if (dir[k]) { cur = dir[k]; continue }
        if (cur && p.ok && d * cur >= DZ_WALL_KEEP) dir[k] = cur; else cur = 0
      }
      // fill short gaps between runs facing the same way
      const gapN = Math.round(DZ_WALL_GAP / (L / n))
      for (let k = 0; k < n; k++) {
        if (dir[k] || k === 0 || !dir[k - 1]) continue
        let e = k; while (e < n && !dir[e]) e++
        if (e < n && e - k <= gapN && dir[e] === dir[k - 1]) { for (let j = k; j < e; j++) { dir[j] = dir[k - 1]; P[j].ok = false } }
        k = e - 1
      }
      // the runs: drop the short, smooth top and low, emit
      const runN = Math.round(DZ_WALL_RUN_MIN / (L / n)), sm = Math.max(0, Math.round(DZ_WALL_SMOOTH / (L / n)))
      for (let k = 0; k < n; k++) {
        if (!dir[k]) continue
        let e = k; while (e < n && dir[e] === dir[k]) e++
        const D = dir[k]
        if (e - k < Math.max(1, runN)) { for (let j = k; j < e; j++) tally('short', P[j].mx, P[j].mz); k = e - 1; continue }
        // top and low per piece (gap pieces: none yet), then filled across the gaps and smoothed
        const top: (number | null)[] = [], low: (number | null)[] = []
        for (let j = k; j < e; j++) { const p = P[j]; top.push(p.ok ? Math.max(p.yl, p.yr) : null); low.push(p.ok ? Math.min(p.yl, p.yr) : null) }
        const T = smoothRun(top, sm), Lo = smoothRun(low, sm)
        for (let j = k; j < e; j++) {
          const p = P[j], t = T[j - k], lo = Math.min(Lo[j - k], t - DZ_WALL_KEEP), parapet = t - lo >= DZ_PARAPET_MIN ? DZ_LEVEL_PARAPET : 0
          tally('kept', p.mx, p.mz)
          if (D > 0) out.push({ ax: r2(p.ax), az: r2(p.az), bx: r2(p.bx), bz: r2(p.bz), top: r2(t), low: r2(lo), cap: DZ_WALL_CAP, parapet })
          else out.push({ ax: r2(p.bx), az: r2(p.bz), bx: r2(p.ax), bz: r2(p.az), top: r2(t), low: r2(lo), cap: DZ_WALL_CAP, parapet })
        }
        k = e - 1
      }
    }
    return out
  }
  /** The walls between levels: along every ringed level's outline, where the two sides inside the zone differ by DZ_WALL_MIN;
   *  the low side on the LEFT of a → b (render/quays.ts: the water's side). */
  walls(why?: { near: (x: number, z: number) => boolean; n: Record<string, number> } | null, shipped?: (x: number, z: number) => number): QuayWall[] {
    const out: QuayWall[] = []
    const tally = (k: string, x: number, z: number): void => { if (why && why.near(x, z)) why.n[k] = (why.n[k] ?? 0) + 1 }
    // BD TOPO mode: walls along the Quai / Mur lines (open polylines) where the ground either side differs
    if (this.gOf && DZ_WALL_RUNS) out.push(...this.runWalls(tally, shipped))
    else if (this.gOf) for (const r of this.lines) {
      for (let i = 0; i + 3 < r.length; i += 2) {
        const L = Math.hypot(r[i + 2] - r[i], r[i + 3] - r[i + 1]), n = Math.max(1, Math.round(L / DZ_WALL_STEP))
        const ux = (r[i + 2] - r[i]) / (L || 1), uz = (r[i + 3] - r[i + 1]) / (L || 1)
        for (let k = 0; k < n; k++) {
          const ax = r[i] + (r[i + 2] - r[i]) * k / n, az = r[i + 1] + (r[i + 3] - r[i + 1]) * k / n
          const bx = r[i] + (r[i + 2] - r[i]) * (k + 1) / n, bz = r[i + 1] + (r[i + 3] - r[i + 1]) * (k + 1) / n
          const mx = (ax + bx) / 2, mz = (az + bz) / 2, lx = mx - uz * DZ_WALL_PROBE, lz = mz + ux * DZ_WALL_PROBE, rx = mx + uz * DZ_WALL_PROBE, rz = mz - ux * DZ_WALL_PROBE
          // (inside the ring, or out in the band's full part: a wall line just past the ring stands too)
          if (!(this.inside(lx, lz) && this.inside(rx, rz)) && !(this.distOut(lx, lz) < this.band[0] && this.distOut(rx, rz) < this.band[0])) { tally('outside', mx, mz); continue }
          let yl = this.levelAt(lx, lz, true), yr = this.levelAt(rx, rz, true)
          if (this.shape || !this.inside(lx, lz) || !this.inside(rx, rz)) { const gl = this.gOf(lx, lz, true) ?? (DZ_WALL_MNT && this.mOf ? this.mOf(lx, lz) : null), gr = this.gOf(rx, rz, true) ?? (DZ_WALL_MNT && this.mOf ? this.mOf(rx, rz) : null); if (gl === null || gr === null) { tally('noGround', mx, mz); continue } yl = gl - this.datum; yr = gr - this.datum }
          if (Math.abs(yl - yr) < DZ_WALL_MIN) { tally('flat', mx, mz); continue }
          tally('kept', mx, mz)
          const top = Math.max(yl, yr), low = Math.min(yl, yr), parapet = top - low >= DZ_PARAPET_MIN ? DZ_LEVEL_PARAPET : 0
          if (yl < yr) out.push({ ax: r2(ax), az: r2(az), bx: r2(bx), bz: r2(bz), top: r2(top), low: r2(low), cap: DZ_WALL_CAP, parapet })
          else out.push({ ax: r2(bx), az: r2(bz), bx: r2(ax), bz: r2(az), top: r2(top), low: r2(low), cap: DZ_WALL_CAP, parapet })
        }
      }
    }
    if (!this.gOf) for (const l of this.levels) {
      if (!l.ring) continue
      const r = l.ring
      for (let i = 0; i < r.length; i += 2) {
        const j = (i + 2) % r.length, L = Math.hypot(r[j] - r[i], r[j + 1] - r[i + 1]), n = Math.max(1, Math.round(L / DZ_WALL_STEP))
        const ux = (r[j] - r[i]) / (L || 1), uz = (r[j + 1] - r[i + 1]) / (L || 1)
        for (let k = 0; k < n; k++) {
          const ax = r[i] + (r[j] - r[i]) * k / n, az = r[i + 1] + (r[j + 1] - r[i + 1]) * k / n
          const bx = r[i] + (r[j] - r[i]) * (k + 1) / n, bz = r[i + 1] + (r[j + 1] - r[i + 1]) * (k + 1) / n
          const mx = (ax + bx) / 2, mz = (az + bz) / 2, lx = mx - uz * DZ_WALL_PROBE, lz = mz + ux * DZ_WALL_PROBE, rx = mx + uz * DZ_WALL_PROBE, rz = mz - ux * DZ_WALL_PROBE
          if (!this.inside(lx, lz) || !this.inside(rx, rz)) continue
          const yl = this.levelAt(lx, lz), yr = this.levelAt(rx, rz)
          if (Math.abs(yl - yr) < DZ_WALL_MIN) continue
          const top = Math.max(yl, yr), low = Math.min(yl, yr), parapet = top - low >= DZ_PARAPET_MIN ? DZ_LEVEL_PARAPET : 0
          if (yl < yr) out.push({ ax: r2(ax), az: r2(az), bx: r2(bx), bz: r2(bz), top: r2(top), low: r2(low), cap: DZ_WALL_CAP, parapet })
          else out.push({ ax: r2(bx), az: r2(bz), bx: r2(ax), bz: r2(az), top: r2(top), low: r2(low), cap: DZ_WALL_CAP, parapet })
        }
      }
    }
    // the same piece from two rings: keep one
    const seen = new Set<string>()
    return out.filter((w) => { const k = [Math.round((w.ax + w.bx) * 2), Math.round((w.az + w.bz) * 2)].join(','); if (seen.has(k)) return false; seen.add(k); return true })
  }
}

function nearOnSegs(s: number[], x: number, z: number): number {
  let d = Infinity
  for (let i = 0; i < s.length; i += 4) {
    const dx = s[i + 2] - s[i], dz = s[i + 3] - s[i + 1], t = Math.max(0, Math.min(1, ((x - s[i]) * dx + (z - s[i + 1]) * dz) / (dx * dx + dz * dz || 1)))
    d = Math.min(d, Math.hypot(s[i] + dx * t - x, s[i + 1] + dz * t - z))
  }
  return d
}

export const deckZonesOf = (specs: DeckZoneSpec[] | undefined, toLocal: LL, datum: number): DeckZone[] => (specs ?? []).map((s) => new DeckZone(s, toLocal, datum))

/** Level a ground grid in place (row-major, post (r, c) at (x0 + c·step, z0 + r·step)). Returns the posts changed. */
export function levelGroundGrid(zones: DeckZone[], h: ArrayLike<number> & { [i: number]: number }, cols: number, rows: number, x0: number, z0: number, step: number): number {
  let n = 0
  for (const zn of zones) {
    const [bx0, bz0, bx1, bz1] = zn.box()
    const c0 = Math.max(0, Math.floor((bx0 - x0) / step)), c1 = Math.min(cols - 1, Math.ceil((bx1 - x0) / step))
    const r0 = Math.max(0, Math.floor((bz0 - z0) / step)), r1 = Math.min(rows - 1, Math.ceil((bz1 - z0) / step))
    for (let r = r0; r <= r1; r++) for (let c = c0; c <= c1; c++) {
      const i = r * cols + c, y = zn.groundAt(x0 + c * step, z0 + r * step, h[i])
      if (y !== null) { h[i] = r2(y); n++ }
    }
  }
  return n
}

export const usable = (e: PackedEdge): boolean => !!e.heights && e.heights.length * 2 === e.points.length
