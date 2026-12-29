/**
 * WHICH IS ON TOP WHERE A STREET MEETS A RAILWAY (owner, 2026-10-30: "all train tracks from OSM are in bad shape vertically. most
 * are sunken or on embankments, with almost zero grade crossings"; "a lot of overpasses that are not on OSM at all", 48.830189,
 * 2.335043). The lidar has the embankments and the cuttings. What bare earth has not got is the bridge: where a street goes under
 * an embankment the ground dips to the street, a track laid on the ground dives down with it, and they cross at grade. So at every
 * crossing the ground either side says which is which: a track whose shoulders stand clear over the street is on a bridge, tagged or
 * not, and runs straight from shoulder to shoulder.
 */
import { type PackedRail, unpackPoints } from '../../../src/city/package.ts'
import { bedLines } from './rail-beds.ts'
import { liftViaducts } from './rail-viaducts.ts'
import { type OverLine, type Pt, bridgesOverStreets, spanOverRailways } from './rails-over-streets.ts'

/** how near a track's centre a foot way counts as on it: the ties and the ballast */
const ON_TRACK = 3
/** …for this share of its length, and at least this far */
const ON_TRACK_SHARE = 0.4
const ON_TRACK_LEAST = 6

/**
 * PEOPLE ON THE TRACKS (owner, 2026-10-30, the place over the station's tracks, 48.878789, 2.323370: "there are NPCs walking on the tracks"). OSM's foot
 * ways round the Gare Saint-Lazare, its platforms and its service paths among them, are drawn at the ground the tracks lie on, with no
 * platform under them, and the crowd walked them. A foot way on the surface that runs along a track for much of its length is
 * not somewhere to walk. Returns their ids; a foot bridge over the tracks, or a tunnel under them, is not in it.
 */
export function footWaysOnTracks(edges: { id: number; points: number[]; foot?: boolean; bridge?: boolean; tunnel?: boolean; layer?: number }[], rails: PackedRail[]): Set<number> {
  const CELL = 20
  const grid = new Map<string, { a: Pt; b: Pt }[]>()
  for (const r of rails) {
    // (nobody runs a train on the Petite Ceinture, and in the 15e and the 12e the walk beside its rails is the point)
    if (r.kind !== 'rail' || r.disused) continue
    const q = unpackPoints(r.points)
    for (let i = 1; i < q.length; i++) {
      const L = Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z), n = Math.ceil(L / CELL) || 1
      const seg = { a: q[i - 1], b: q[i] }
      const keys = new Set<string>()
      for (let k = 0; k <= n; k++) {
        const x = q[i - 1].x + ((q[i].x - q[i - 1].x) * k) / n, z = q[i - 1].z + ((q[i].z - q[i - 1].z) * k) / n
        for (const dx of [-ON_TRACK, ON_TRACK]) for (const dz of [-ON_TRACK, ON_TRACK]) keys.add(`${Math.floor((x + dx) / CELL)},${Math.floor((z + dz) / CELL)}`)
      }
      for (const k of keys) (grid.get(k) ?? grid.set(k, []).get(k)!).push(seg)
    }
  }
  const onTrack = (x: number, z: number): boolean => (grid.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`) ?? []).some(({ a, b }) => {
    const dx = b.x - a.x, dz = b.z - a.z, t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
    return Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < ON_TRACK
  })
  const out = new Set<number>()
  for (const e of edges) {
    if (!e.foot || e.bridge || e.tunnel || (e.layer ?? 0) !== 0) continue
    const p = unpackPoints(e.points)
    let on = 0, all = 0
    for (let i = 1; i < p.length; i++) {
      const L = Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z), n = Math.max(1, Math.ceil(L))
      for (let k = 0; k < n; k++) {
        const t = (k + 0.5) / n
        all += L / n
        if (onTrack(p[i - 1].x + (p[i].x - p[i - 1].x) * t, p[i - 1].z + (p[i].z - p[i - 1].z) * t)) on += L / n
      }
    }
    if (on >= ON_TRACK_LEAST && on >= ON_TRACK_SHARE * all) out.add(e.id)
  }
  return out
}

/*
 * ---- THE AUDIT OF EVERY LINE (owner, 2026-10-31: "take a look at all the train tracks. I'm pretty sure many of the tunnels and overpasses
 * are wrong"; tools/rail-audit.ts is the list). What follows is the city rail stage whole, so the bake and the audit's dry run are one code.
 */

type RailFate = 'buried' | 'sunk' | 'open'

/**
 * What OSM's tags say of a way of the old city. A tunnel or a covered way is under something. `layer` below zero, `level` below zero or `cutting=yes` is NOT
 * (2026-10-31, the throat of the Gare du Nord, 48.8895, 2.3575: nine tracks of layer=-1 side by side in the open with the layer=0 ones, and 15 km of
 * main line like them, dropped as tunnels, in the photograph as plain as their neighbours): it is below something, somewhere along it. `lyingSunk`
 * looks at the ground.
 */
function railFate(t: { tunnel?: string; covered?: string; layer?: string; level?: string; cutting?: string }): RailFate {
  if ((t.tunnel && t.tunnel !== 'no') || t.covered === 'yes') return 'buried'
  const layer = parseInt(t.layer ?? '', 10)
  if (layer < 0) return 'sunk'
  return !(layer >= 0) && (parseFloat(t.level ?? '') < 0 || t.cutting === 'yes') ? 'sunk' : 'open'
}

/**
 * A the old city way as a track, and which list it goes on. Beyond `railFate`:
 *  - a métro line's way that is neither a tunnel nor tagged a bridge is the ramp between the two (2026-10-31: Colonel-Fabien's 186 m, Barbès's 128 m, Passy's 43 m, the two
 *    either side of Austerlitz's 136 m: 40 ways). Undrawn, every viaduct came down to the ground and stopped short of its tunnel: part of the viaduct's chain now, down to the ground at its mouth;
 *  - the métro's own yards and its open trenches (Bel-Air, Bastille) are track in the open: drawn as track, no train;
 *  - short ways are kept: OSM's last 20 m to a junction left a gap in the line (the bake's `len < 30` is for the hills's scraps of yard).
 */
export function railRecord(t: Record<string, string | undefined>, id: number, points: number[]): { fate: RailFate; rail: PackedRail } | { fate: 'buried'; rail?: undefined; buried: boolean } {
  const fate = railFate(t)
  const r = t.railway
  if (fate === 'buried') return { fate, buried: r === 'rail' || r === 'disused' }
  const subway = r === 'subway'
  const yard = subway && !!t.service
  const trench = subway && fate === 'sunk'
  const layer = parseInt(t.layer ?? '', 10)
  const bridge = (!!t.bridge && t.bridge !== 'no') || (subway && !yard && !trench)
  return { fate, rail: {
    id, points,
    kind: r === 'tram' || r === 'light_rail' ? 'tram' : (subway && !yard && !trench) ? 'subway' : 'rail',
    ...(r === 'light_rail' ? { light: true as const } : {}),
    ...(r === 'funicular' ? { funicular: true as const } : {}),
    ...(r === 'disused' || yard || trench ? { disused: true as const } : {}),
    ...(bridge ? { bridge: true } : {}),
    ...(Number.isFinite(layer) && layer !== 0 ? { layer } : {}),
  } }
}

/** how far either side of a sunk track its banks are looked for */
const BANKS = [12, 18, 25, 40, 60, 80]
/** a cutting the ground has: this deep at the median */
const CUTTING = 3
/** a track in the bed of its neighbours: within this of a track in the open, for this share of it */
const BUNDLE = 12
const BUNDLE_SHARE = 0.6

/**
 * Which sunk ways are drawn, and which are under something. A way in a cutting the ground has lies in it (the median depth to the lower of its
 * two banks), and a way alongside tracks in the open is in their bed whatever its layer says. The rest are roofed, or the lidar reads their roof:
 * the RER C under the trees of the Quai André-Citroën (48.8495, 2.2815), a concrete deck in the photograph, stays undrawn. No way counts another
 * sunk way as its neighbour, or a double track in a covered trench would vouch for itself.
 */
function lyingSunk(sunk: PackedRail[], open: PackedRail[], ground: (x: number, z: number) => number): { lying: PackedRail[]; roofed: PackedRail[] } {
  const CELL = 20
  const grid = new Map<string, { a: Pt; b: Pt }[]>()
  for (const r of open) {
    if (r.kind !== 'rail') continue
    const q = unpackPoints(r.points)
    for (let i = 1; i < q.length; i++) {
      const n = Math.ceil(Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z) / CELL) || 1
      const keys = new Set<string>()
      for (let k = 0; k <= n; k++) keys.add(`${Math.floor((q[i - 1].x + ((q[i].x - q[i - 1].x) * k) / n) / CELL)},${Math.floor((q[i - 1].z + ((q[i].z - q[i - 1].z) * k) / n) / CELL)}`)
      for (const k of keys) (grid.get(k) ?? grid.set(k, []).get(k)!).push({ a: q[i - 1], b: q[i] })
    }
  }
  const beside = (x: number, z: number): boolean => {
    const cx = Math.floor(x / CELL), cz = Math.floor(z / CELL)
    for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) for (const { a: p, b: q } of grid.get(`${cx + a},${cz + b}`) ?? []) {
      const dx = q.x - p.x, dz = q.z - p.z, t = Math.max(0, Math.min(1, ((x - p.x) * dx + (z - p.z) * dz) / (dx * dx + dz * dz || 1)))
      if (Math.hypot(p.x + dx * t - x, p.z + dz * t - z) < BUNDLE) return true
    }
    return false
  }
  const lying: PackedRail[] = [], roofed: PackedRail[] = []
  for (const r of sunk) {
    const ps = unpackPoints(r.points)
    const depths: number[] = []
    let near = 0, all = 0
    for (let i = 1; i < ps.length; i++) {
      const dx = ps[i].x - ps[i - 1].x, dz = ps[i].z - ps[i - 1].z, len = Math.hypot(dx, dz)
      for (let d = 7; d < len; d += 15) {
        const x = ps[i - 1].x + (dx / len) * d, z = ps[i - 1].z + (dz / len) * d
        const side = (s: number): number => Math.max(...BANKS.map((o) => ground(x + (s * dz / len) * o, z - (s * dx / len) * o)))
        depths.push(Math.min(side(1), side(-1)) - ground(x, z))
        all++
        if (beside(x, z)) near++
      }
    }
    depths.sort((a, b) => a - b)
    if ((depths.length && depths[depths.length >> 1] >= CUTTING) || (all && near / all >= BUNDLE_SHARE)) lying.push(r)
    else roofed.push(r)
  }
  return { lying, roofed }
}

/** The ground tiles a surface railway needs at 4 m: within `reach` of its centre line. */
export function railFineTiles(rails: { points: number[]; kind: string }[], tile: number, reach = 30): Set<string> {
  const out = new Set<string>()
  for (const r of rails) {
    if (r.kind !== 'rail') continue
    const p = r.points
    for (let i = 2; i < p.length; i += 2) {
      const n = Math.ceil(Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]) / 20) || 1
      for (let k = 0; k <= n; k++) {
        const x = p[i - 2] + ((p[i] - p[i - 2]) * k) / n, z = p[i - 1] + ((p[i + 1] - p[i - 1]) * k) / n
        for (const dx of [-reach, 0, reach]) for (const dz of [-reach, 0, reach]) out.add(`${Math.floor((x + dx) / tile)},${Math.floor((z + dz) / tile)}`)
      }
    }
  }
  return out
}

interface RailStage { rails: PackedRail[]; roofed: PackedRail[]; spans: number; over: number; flat: number; holes: number; straight: number; dips: number; viaducts: number; eased: number; lying: number; posts: number }

/**
 * The the old city rail stage, from the ways as tagged to the tracks as drawn. `ground` reads the 4 m ground: every surface railway's tile ships it (`railFineTiles`). `layBed` lays its posts to the tracks' level
 * and returns how many it moved; `ground` reads them afterwards.
 */
export function levelRailsByGround(open: PackedRail[], sunk: PackedRail[], buried: { points: number[] }[], streets: OverLine[], ground: (x: number, z: number) => number,
  layBed: (beds: { x: number; z: number; y: number }[]) => number, nextId: () => number, underRoof?: (x: number, z: number) => boolean): RailStage {
  const { lying, roofed } = lyingSunk(sunk, open, ground)
  const bed = bedLines([...open, ...lying], ground, nextId, { roofed: underRoof })
  const posts = layBed(bed.beds)
  const levelled = bed.levelled
  const got = bridgesOverStreets(bed.rails, streets, ground, levelled, nextId)
  const lifted = liftViaducts(got.rails.filter((r) => r.bridge && !r.funicular && !levelled.has(r)), ground, streets)
  // (the roofed ways are as much under the streets as the tunnels are)
  const dips = spanOverRailways(streets.filter((e) => !(e as { authored?: boolean }).authored), [...buried, ...roofed], got.rails.filter((r) => r.kind === 'rail'), ground)
  return { rails: got.rails, roofed, spans: got.spans, over: got.over, flat: got.flat, holes: bed.holes, straight: bed.decks, dips, viaducts: lifted.ways, eased: lifted.eased, lying: lying.length, posts }
}

/**
 * The shells of the viaducts' stations (2026-10-31; ortho and shot at Dupleix, 48.85062, 2.29294): OSM's outline of a station's long canopy, height 24-28 m by its levels, came out as a glass office block
 * standing on the Boulevard de Grenelle with the viaduct through it; the viaduct draws its own canopy (render/bridges.ts `cityViaduct`). Near a station, and not a great hall (the Gare d'Austerlitz is one), with
 * the viaduct inside it for a good length. A building the line really goes through (Passy's, on the Rue de l'Alboni) is not at a station's canopy, or stands wider than one.
 */
export function stationShells(buildings: { id: number; ring: number[]; minHeight?: number }[], rails: PackedRail[], stations: Pt[]): Set<number> {
  const out = new Set<number>()
  const decks = rails.filter((r) => r.kind === 'subway' && r.heights)
  for (const b of buildings) {
    const r = b.ring
    let a2 = 0, cx = 0, cz = 0
    for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) { a2 += r[j] * r[i + 1] - r[i] * r[j + 1]; cx += r[i]; cz += r[i + 1] }
    cx /= r.length / 2
    cz /= r.length / 2
    if (Math.abs(a2) / 2 > SHELL_AREA || !stations.some((s) => Math.hypot(s.x - cx, s.z - cz) < SHELL_NEAR)) continue
    const inside = (x: number, z: number): boolean => {
      let on = false
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) on = !on
      return on
    }
    let run = 0
    for (const d of decks) {
      const p = d.points
      for (let i = 2; i < p.length; i += 2) {
        const L = Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]), n = Math.ceil(L / 2) || 1
        for (let k = 0; k < n; k++) if (inside(p[i - 2] + ((p[i] - p[i - 2]) * (k + 0.5)) / n, p[i - 1] + ((p[i + 1] - p[i - 1]) * (k + 0.5)) / n)) run += L / n
      }
    }
    if (run >= SHELL_RUN) out.add(b.id)
  }
  return out
}
/** a station's shell: no bigger than a long canopy, this near its station, and with this much of the viaducts (both tracks' worth) inside it */
const SHELL_AREA = 2500
const SHELL_NEAR = 70
const SHELL_RUN = 12
