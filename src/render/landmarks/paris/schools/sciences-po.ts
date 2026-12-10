import { MeshBuilder } from '../../../buildings.ts'
import { box, type Rgb } from '../../../models.ts'
import { hex, shade } from '../../kit.ts'
import { signText } from '../../parts.ts'
import { into } from '../louvre-palace.ts'
import type { Fit } from '../../fit.ts'
import type { TreeForm } from '../../../../city/tree-forms.ts'
import {
  type Face, type P, type Palette, type Row, type V3, type Win,
  arch, archBand, at, bands, bays, chimney, cornice, dormer, EAST, edgeFace, EUROPE, flag, GLASS_T, hipped, LEAF_T, ledge,
  mansard, METAL_T, NORTH, obox, palette, PLAIN, prism, quoins, railing, rect, rustic, SCPO_RED, sheet, SOUTH, STONE_T,
  TRICOLORE, WEST, window, CONC_T,
} from './sciences-po-kit.ts'

/**
 * SCIENCES PO (Institut d'études politiques de Paris, 7e): its two showpieces, each its own entry and its own frame.
 *
 *  - sciencesPoGuillaume: 27 rue Saint-Guillaume (OSM way/64658247 and the garden wing way/64658259). The street front
 *    with its three round-arched portals behind black scroll grilles, "SciencesPo" on the centre arch's transom, iron
 *    balconies and the flags; the two glass-roofed light courts behind it; the tall west wing and the arcaded gallery
 *    on the garden; the garden wing.
 *  - sciencesPoSaintThomas: 1 Saint-Thomas, the former Dominican novitiate and Hôtel de l'Artillerie (relation/1002118 and
 *    its parts, Le Pavillon way/148485099), reopened 2022. The pavilion on place Saint-Thomas-d'Aquin with its curved
 *    pediment and arched door; the cloister of the Cour Sébastopol; the big court, dug out with its skylights and
 *    planted strips, and the Pavillon de l'Innovation.
 *
 * Measured from IGN LiDAR HD (surface model), the IGN 0.2 m orthophoto and OSM; read from Commons photographs:
 * docs/landmarks/MODEL-SCIENCES-PO.md and refs/sciences-po/PHOTO-NOTES.md. Each site is drawn in its own frame (x along
 * the main axis, z 90° anticlockwise from it) and turned into the plan by a pure rotation.
 */

const deg = Math.PI / 180
const BELOW = -3                         // walls run this far under the door's ground, for the slope
const DARK: Rgb = [0.11, 0.12, 0.13]
const WHITE: Rgb = [0.96, 0.96, 0.94]
const LAWN: Rgb = hex('#5f8a45')
const BOX_HEDGE: Rgb = hex('#3d6431')
const GRAVEL: Rgb = hex('#cbbf9f')
const PAVING: Rgb = hex('#d6cdb8')
/** court floors stand this far over the highest ground under them, so the city's own lawns and paths stay beneath */
export const COURT_LIFT = 0.08
/**
 * THE GROUND, in the frame being built, over the model's base (which the entry puts at the lowest ground under the
 * footprint, less half a metre): set by each entry function from `fit.groundAt` before it builds, 0 in tests.
 */
let ground: (u: number, v: number) => number = () => 0
/** where a court floor goes: just over the highest of its corners and middle */
function floorOver(x0: number, x1: number, z0: number, z1: number): number {
  return Math.max(...[[x0, z0], [x1, z0], [x1, z1], [x0, z1], [(x0 + x1) / 2, (z0 + z1) / 2]].map(([u, v]) => ground(u, v))) + COURT_LIFT
}
/**
 * Build in a frame turned `turn` and seat it: the frame's `door` point (the show entrance) stands on the ground, the
 * courts read the ground through `ground`. Signs are lifted with the geometry.
 */
/** a planted area in the frame being built: the city's park planting grows its trees (MeshBuilder.decks) */
export interface Grove { ring: P[]; form: TreeForm; h: [number, number]; spacing: number }
function seat(out: MeshBuilder, fit: Fit | undefined, turn: number, origin: P, door: P, build: (q: MeshBuilder) => void, groves: Grove[] = []): void {
  const c = Math.cos(turn), s = Math.sin(turn)
  const raw = (u: number, v: number): number => fit?.groundAt?.(origin[0] + u * c - v * s, origin[1] + u * s + v * c) ?? 0
  const lift = raw(door[0], door[1])
  ground = (u, v) => raw(u, v) - lift
  const q = new MeshBuilder()
  try { build(q) } finally { ground = () => 0 }
  const first = out.positions.length / 3, firstSign = out.signs.length
  into(out, q, origin, c, s)
  for (let i = first; i < out.positions.length / 3; i++) out.positions[i * 3 + 1] += lift
  for (let i = firstSign; i < out.signs.length; i++) out.signs[i] = { ...out.signs[i], y: out.signs[i].y + lift }
  for (const g of groves) {
    const cu = g.ring.reduce((a, p) => a + p[0], 0) / g.ring.length, cv = g.ring.reduce((a, p) => a + p[1], 0) / g.ring.length
    out.decks.push({
      ring: g.ring.map(([u, v]) => ({ x: origin[0] + u * c - v * s, z: origin[1] + u * s + v * c })),
      y: raw(cu, cv), keepOff: 2.5, shrubs: false, spacing: g.spacing, form: { form: g.form, h: g.h },
    })
  }
}

/** a square-section bar between two points (handrails, poles) */
function bar(q: MeshBuilder, a: V3, b: V3, r: number, col: Rgb): void {
  const d: V3 = [b[0] - a[0], b[1] - a[1], b[2] - a[2]]
  const l = Math.hypot(...d) || 1
  const up: V3 = Math.abs(d[1] / l) > 0.9 ? [1, 0, 0] : [0, 1, 0]
  const cx = (u: V3, v: V3): V3 => [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
  let e1 = cx(d, up); const l1 = Math.hypot(...e1); e1 = [e1[0] / l1 * r, e1[1] / l1 * r, e1[2] / l1 * r]
  let e2 = cx(d, e1); const l2 = Math.hypot(...e2); e2 = [e2[0] / l2 * r, e2[1] / l2 * r, e2[2] / l2 * r]
  const P = (p: V3, s1: number, s2: number): V3 => [p[0] + e1[0] * s1 + e2[0] * s2, p[1] + e1[1] * s1 + e2[1] * s2, p[2] + e1[2] * s1 + e2[2] * s2]
  const cs: [number, number][] = [[1, 1], [-1, 1], [-1, -1], [1, -1]]
  for (let i = 0; i < 4; i++) {
    const [s1, s2] = cs[i], [t1, t2] = cs[(i + 1) % 4]
    const n: V3 = [e1[0] * (s1 + t1) + e2[0] * (s2 + t2), e1[1] * (s1 + t1) + e2[1] * (s2 + t2), e1[2] * (s1 + t1) + e2[2] * (s2 + t2)]
    const nl = Math.hypot(...n) || 1
    q.quad([P(a, s1, s2), P(a, t1, t2), P(b, t1, t2), P(b, s1, s2)], [n[0] / nl, n[1] / nl, n[2] / nl], [[0, 0], [1, 0], [1, 1], [0, 1]], col, PLAIN)
  }
}
const heading = (f: Face): number => Math.atan2(f.n[0], f.n[1])
function text(q: MeshBuilder, f: Face, s: number, y: number, d: number, t: string, h: number, col: Rgb): void {
  const p = at(f, s, y, d)
  signText(q, t, p[0], p[1], p[2], h, col, { heading: heading(f) })
}

/** One storey profile of a wing: sills and heads, the string courses, the cornice. */
interface Prof { rows: Row[]; bands: number[]; eave: number; pitch: number; mod?: number }
interface ElevOpts {
  /** neighbour-facing: no surrounds, no glazing bars, no balconies */
  plain?: boolean
  /** a ground-floor arcade instead of the first row: arch width, springing, crown */
  arcade?: { w: number; spring: number; top: number }
  dormers?: { brisTop: number; ib: number; every: number; kind?: 'tri' | 'seg' }
  skip?: (s: number, row: number) => boolean
  noCornice?: boolean
}
function elevation(q: MeshBuilder, f: Face, len: number, p: Prof, pal: Palette, o: ElevOpts = {}): void {
  rect(q, f, 0, len, BELOW, p.eave, 0, pal.stone)
  rect(q, f, 0, len, BELOW, 0.45, 0.03, pal.stoneD)
  const cs = bays(0.4, len - 0.4, p.pitch)
  p.rows.forEach((r, i) => {
    if (i === 0 && o.arcade) return
    const win: Win = o.plain ? { w: r.win.w, head: r.win.head, surround: false, panes: 2 } : r.win
    for (const s of cs) if (!o.skip?.(s, i)) window(q, f, s, r.y0, r.y1, win, pal)
  })
  if (o.arcade) arcade(q, f, cs, o.arcade.w, o.arcade.spring, o.arcade.top, pal)
  if (!o.plain) bands(q, f, 0, len, p.bands, pal)
  if (!o.noCornice) cornice(q, f, 0, len, p.eave, pal, o.plain ? 0 : p.mod ?? 0)
  if (o.dormers) {
    const dm = o.dormers
    cs.forEach((s, i) => { if (i % dm.every === Math.floor(dm.every / 2) && s > 1.6 && s < len - 1.6) dormer(q, f, s, p.eave + 0.62, dm.brisTop, dm.ib, pal, dm.kind ?? 'tri') })
  }
}
/** a cloister arcade: dark round-arched openings onto the walk behind, moulded heads, impost blocks */
function arcade(q: MeshBuilder, f: Face, cs: number[], w: number, spring: number, top: number, pal: Palette): void {
  for (const s of cs) {
    arch(q, f, s, w, 0, spring, top, 0.03, [0.16, 0.15, 0.14], PLAIN, 8)
    archBand(q, f, s, w, spring, top, 0.24, 0.05, pal.stoneL, 8)
    for (const sg of [-1, 1]) obox(q, f, s + sg * (w / 2) - 0.2, s + sg * (w / 2) + 0.2, spring - 0.22, spring, 0, 0.1, pal.stoneL)
    obox(q, f, s - 0.15, s + 0.15, top - 0.05, top + 0.32, 0, 0.12, pal.stoneL)
  }
}

// ================================================================================================================
// 27 RUE SAINT-GUILLAUME
// Frame: x along the street toward the north-east (48.7° anticlockwise from east), z toward the street (north-west).
// ================================================================================================================
export const A_TURN = 48.7 * deg
export const A_ORIGIN: P = [0, 0]
// ---- tunable: the street block
export const FX0 = -20, FX1 = 28, FZ0 = 12, FZ1 = 20.5
export const A_LEVELS = [0, 5.2, 9.2, 12.8]  // floor lines: ground, étage noble, second, third
export const A_EAVE = 16.2                   // cornice foot
export const A_BRIS = 20.0, A_TOP = 21.3, A_IB = 1.25, A_IT = 3.3
export const A_PITCH = 48 / 14
export const PORTAL_BAY = 7                  // the centre arch's bay, counted from the left (south-west) end
export const PORTAL_W = [2.2, 2.6, 2.2], PORTAL_SPRING = [3.0, 3.3, 3.0], PORTAL_TOP = [4.15, 4.6, 4.15]
// ---- tunable: the block behind (between the street block and the garden), its light courts
export const MX0 = -18, MX1 = 32, MZ0 = -9
export const MID_EAVE = 15.0, MID_TOP = 18.4, MID_SLOPE = 2.6
export const COURT1 = [-10, -4, 0, 12], COURT2 = [10.5, 17.5, 1, 12]
export const COURT_ROOF = [5.6, 5.2]
// ---- tunable: the west wing and the garden gallery
export const WX0 = -15, WX1 = -3.5, WZ0 = -40, W_TOP = 22.4
export const GX1 = 2, GZ0 = -38, GZ1 = -12, G_TOP = 10
// ---- tunable: the garden wing (way/64658259), two convex pieces of its outline, anticlockwise
export const GARDEN_WING: P[][] = [
  [[23.7, -12.3], [25.6, -21], [33, -23.4], [31.2, -15.6], [30.2, -11]],
  [[31.2, -15.6], [33, -23.4], [35.5, -25.8], [51.8, -21.1], [49.4, -10.3]],
]
export const GW_EAVE = 12.6
// ---- tunable: the garden's trees (the IGN orthophoto shows it under a full canopy): planes to the north, oaks south
export const A_GROVES: Grove[] = [
  { ring: [[3, -12], [22, -12], [24, -22], [30, -28], [33, -39], [4, -41]], form: 'plane', h: [13, 18], spacing: 10 },
  { ring: [[4, -41], [33, -39], [40.5, -64], [6, -72]], form: 'oak', h: [11, 16], spacing: 11 },
]
const PA = palette('#d8cdb0', '#1c1c1c')

/** One of the three portals of no. 27: a moulded round arch, black scroll grille over glazed doors, a grille fanlight. */
function portal(q: MeshBuilder, f: Face, s: number, w: number, spring: number, top: number, main: boolean): void {
  const pal = PA
  arch(q, f, s, w + 0.1, BELOW + 1.2, spring, top + 0.05, 0.015, shade(pal.stone, 0.8))  // the reveal's shadow
  arch(q, f, s, w, 0, spring, top, 0.03, DARK, GLASS_T, 10)
  archBand(q, f, s, w, spring, top, 0.42, 0.07, pal.stoneL, 10)
  for (const sg of [-1, 1]) {
    rect(q, f, s + sg * w / 2 - (sg > 0 ? 0 : 0.42), s + sg * w / 2 + (sg > 0 ? 0.42 : 0), 0.55, spring, 0.07, pal.stoneL)
    obox(q, f, s + sg * (w / 2 + 0.21) - 0.27, s + sg * (w / 2 + 0.21) + 0.27, spring - 0.28, spring, 0, 0.16, pal.stoneL)   // impost
    obox(q, f, s + sg * (w / 2 - 0.05) - 0.16, s + sg * (w / 2 - 0.05) + 0.16, 0, 0.62, 0, 0.32, pal.stoneD)              // chasse-roue
  }
  obox(q, f, s - 0.24, s + 0.24, top - 0.08, top + 0.55, 0, 0.2, pal.stoneL)            // keystone
  // the grille: bars to the springing, three rails, a band of scrolls between the lower two
  for (let x = s - w / 2 + 0.11; x < s + w / 2 - 0.05; x += 0.15) rect(q, f, x - 0.016, x + 0.016, 0, spring, 0.1, pal.iron, PLAIN)
  for (const y of [0.12, 1.05, 1.65, spring - 0.04]) rect(q, f, s - w / 2, s + w / 2, y - 0.035, y + 0.035, 0.11, pal.iron, PLAIN)
  for (let x = s - w / 2 + 0.22; x < s + w / 2 - 0.15; x += 0.3) {
    const y = 1.35
    q.quad([at(f, x, y - 0.22, 0.12), at(f, x + 0.13, y, 0.12), at(f, x, y + 0.22, 0.12), at(f, x - 0.13, y, 0.12)], [f.n[0], 0, f.n[1]], [[0, 0], [1, 0], [1, 1], [0, 1]], pal.iron, PLAIN)
  }
  rect(q, f, s - 0.04, s + 0.04, 0, spring, 0.12, pal.iron, PLAIN)        // the leaves' meeting rail
  // fanlight: radial bars and a half ring
  const r = w / 2, h = top - spring
  for (let i = 1; i < 6; i++) {
    const a = Math.PI * i / 6
    bar(q, at(f, s, spring, 0.1), at(f, s - Math.cos(a) * r * 0.97, spring + Math.sin(a) * h * 0.97, 0.1), 0.018, pal.iron)
  }
  archBand(q, f, s, w * 0.42, spring, spring + h * 0.42, 0.05, 0.11, pal.iron, 6)
  if (main) {
    // the transom bar with the name, white on black, and the round lion-and-book badge beside it
    rect(q, f, s - w / 2, s + w / 2, spring - 0.66, spring - 0.04, 0.13, [0.05, 0.05, 0.06], PLAIN)
    text(q, f, s + 0.3, spring - 0.35, 0.15, 'SciencesPo', 0.3, WHITE)
    arch(q, f, s - w / 2 + 0.32, 0.38, spring - 0.35, spring - 0.35, spring - 0.16, 0.15, [0.78, 0.78, 0.76], PLAIN, 6)
    arch(q, f, s - w / 2 + 0.32, 0.38, spring - 0.35, spring - 0.35, spring - 0.54, 0.15, [0.78, 0.78, 0.76], PLAIN, 6)
  }
}

function frontStreet(q: MeshBuilder): void {
  const pal = PA
  const F = NORTH(FX1, FZ1), len = FX1 - FX0
  const cs = bays(0, len, A_PITCH)
  const [, L1, L2, L3] = A_LEVELS
  rect(q, F, 0, len, BELOW, A_EAVE, 0, pal.stone)
  rect(q, F, 0, len, BELOW, 0.6, 0.04, pal.stoneD)
  rustic(q, F, 0, len, 0.6, L1 - 0.3, pal)
  const portals = new Set([PORTAL_BAY - 1, PORTAL_BAY, PORTAL_BAY + 1])
  cs.forEach((s, i) => {
    if (portals.has(i)) {
      const k = i - PORTAL_BAY + 1
      portal(q, F, s, PORTAL_W[k], PORTAL_SPRING[k], PORTAL_TOP[k], k === 1)
    } else window(q, F, s, 1.2, 4.3, { w: 1.4, head: 'seg', balcony: 'grille', panes: 4 }, pal)
    // étage noble: tall casements on their own iron balconies, each under a little cornice
    window(q, F, s, L1 + 0.55, L2 - 0.6, { w: 1.25, balcony: 'slab', panes: 4 }, pal)
    ledge(q, F, s - 0.95, s + 0.95, L2 - 0.38, L2 - 0.26, 0.24, pal.stoneL)
    window(q, F, s, L2 + 0.5, L3 - 0.65, { w: 1.2, panes: 3 }, pal)
    window(q, F, s, L3 + 0.45, A_EAVE - 0.75, { w: 1.15, panes: 3 }, pal)
    dormer(q, F, s, A_EAVE + 0.62, A_BRIS, A_IB, pal, i % 2 ? 'seg' : 'tri', 1.15)
  })
  ledge(q, F, 0, len, L1 - 0.32, L1, 0.24, pal.stoneL)
  bands(q, F, 0, len, [L2 + 0.05, L3 + 0.05], pal, 0.12, 0.16)
  // a continuous balcony on the third floor, Paris fashion
  obox(q, F, 0.3, len - 0.3, L3 + 0.25, L3 + 0.4, 0, 0.6, pal.stoneL)
  railing(q, F, 0.35, len - 0.35, L3 + 0.4, L3 + 1.35, 0.57, pal)
  cornice(q, F, 0, len, A_EAVE, pal, 0.72)
  // house number, a brass plate, the flags over the door
  const pc = cs[PORTAL_BAY], pl = cs[PORTAL_BAY - 1], pr = cs[PORTAL_BAY + 1]
  text(q, F, pl - PORTAL_W[0] / 2 - 0.85, 2.7, 0.04, '27', 0.42, [0.06, 0.06, 0.06])
  rect(q, F, pr + PORTAL_W[2] / 2 + 0.55, pr + PORTAL_W[2] / 2 + 0.95, 1.5, 1.8, 0.04, hex('#b58f3e'), PLAIN)
  flag(q, F, pc - 0.95, L1 + 0.5, EUROPE, pal)
  flag(q, F, pc, L1 + 0.5, TRICOLORE, pal)
  flag(q, F, pc + 0.95, L1 + 0.5, SCPO_RED, pal)
  // the party-wall ends, plain
  rect(q, WEST(FX0, FZ1), 0, FZ1 - FZ0, BELOW, A_EAVE + 0.6, 0, pal.stone)
  rect(q, EAST(FX1, FZ0), 0, FZ1 - FZ0, BELOW, A_EAVE + 0.6, 0, pal.stone)
  mansard(q, FX0, FX1, FZ0, FZ1, A_EAVE + 0.62, A_BRIS, A_TOP, A_IB, A_IT, pal)
  for (const x of [-16, -6.5, 8, 21]) chimney(q, x, (FZ0 + FZ1) / 2, A_TOP, pal, 1.6, 0.8, 1.7)
}

/** a pitched glass roof over a light court, the ridge along its longer side, with its glazing bars */
function glassRoof(q: MeshBuilder, x0: number, x1: number, z0: number, z1: number, y: number, rise: number, pal: Palette): void {
  const along = x1 - x0 >= z1 - z0
  const glass: Rgb = [0.42, 0.5, 0.56]
  const m = (x0 + x1) / 2, n = (z0 + z1) / 2
  const A: V3[] = along
    ? [[x0, y, z0], [x1, y, z0], [x1, y + rise, n], [x0, y + rise, n]]
    : [[x0, y, z0], [x0, y, z1], [m, y + rise, z1], [m, y + rise, z0]]
  const B: V3[] = along
    ? [[x1, y, z1], [x0, y, z1], [x0, y + rise, n], [x1, y + rise, n]]
    : [[x1, y, z1], [x1, y, z0], [m, y + rise, z0], [m, y + rise, z1]]
  sheet(q, A as [V3, V3, V3, V3], glass, GLASS_T)
  sheet(q, B as [V3, V3, V3, V3], glass, GLASS_T)
  const L = along ? x1 - x0 : z1 - z0
  for (let t = 0; t <= L + 0.01; t += 1.2) {
    // a rafter from each eave up to the ridge
    if (along) for (const ze of [z0, z1]) bar(q, [x0 + t, y + 0.03, ze], [x0 + t, y + rise + 0.03, n], 0.03, pal.iron)
    else for (const xe of [x0, x1]) bar(q, [xe, y + 0.03, z0 + t], [m, y + rise + 0.03, z0 + t], 0.03, pal.iron)
  }
  bar(q, A[3], A[2], 0.06, pal.iron)
}

function behind(q: MeshBuilder): void {
  const pal = PA
  // ---- the middle block: flat-topped, a mansard slope down to the garden
  const pieces: [number, number, number, number][] = [
    [MX0, COURT1[0], MZ0, FZ0], [COURT1[0], COURT1[1], MZ0, COURT1[2]], [COURT1[1], COURT2[0], MZ0, FZ0],
    [COURT2[0], COURT2[1], MZ0, COURT2[2]], [COURT2[1], MX1, MZ0, FZ0],
  ]
  const zTop = MZ0 + MID_SLOPE
  for (const [x0, x1, z0, z1] of pieces) {
    const garden = x1 > WX1
    const zs = garden ? zTop : z0
    sheet(q, [[x0, MID_TOP, zs], [x1, MID_TOP, zs], [x1, MID_TOP, z1], [x0, MID_TOP, z1]], pal.zinc)
    void z0
  }
  sheet(q, [[WX1, MID_EAVE + 0.62, MZ0 - 0.05], [MX1, MID_EAVE + 0.62, MZ0 - 0.05], [MX1, MID_TOP, zTop], [WX1, MID_TOP, zTop]], pal.slate)
  rect(q, WEST(MX0, FZ0), 0, FZ0 - MZ0, BELOW, MID_TOP, 0, pal.stone)
  const prof: Prof = {
    eave: MID_EAVE, pitch: 3.3, bands: [5.0, 8.6, 11.9], mod: 0,
    rows: [
      { y0: 0.8, y1: 4.3, win: { w: 1.5, head: 'round', panes: 4 } },
      { y0: 5.4, y1: 8.0, win: { w: 1.25, balcony: 'slab', panes: 4 } },
      { y0: 9.1, y1: 11.3, win: { w: 1.2, panes: 3 } },
      { y0: 12.4, y1: 14.3, win: { w: 1.1, panes: 3 } },
    ],
  }
  // the garden front (east of the gallery), with dormers on its slope
  const G = SOUTH(GX1, MZ0)
  elevation(q, G, MX1 - GX1, prof, pal)
  rect(q, SOUTH(WX1, MZ0), 0, GX1 - WX1, G_TOP, MID_EAVE + 0.6, 0, pal.stone)
  for (const s of bays(0.4, MX1 - GX1 - 0.4, 3.3)) dormer(q, G, s, MID_EAVE + 0.62, MID_TOP, MID_SLOPE, pal, 'tri', 1.1)
  elevation(q, EAST(MX1, MZ0), FZ0 - MZ0, prof, pal, { plain: true })
  rect(q, NORTH(MX1, FZ0), 0, MX1 - FX1, BELOW, MID_TOP, 0, pal.stone)
  // ---- the light courts: windows round them, a glass roof over the hall below
  const courtProf: Prof = {
    eave: MID_TOP - 0.7, pitch: 2.9, bands: [],
    rows: [{ y0: 7.0, y1: 9.2, win: { w: 1.1, panes: 3 } }, { y0: 10.3, y1: 12.4, win: { w: 1.1, panes: 3 } }, { y0: 13.5, y1: 15.4, win: { w: 1.0, panes: 2 } }],
  }
  ;[COURT1, COURT2].forEach(([x0, x1, z0, z1], k) => {
    const y = COURT_ROOF[k]
    const faces: [Face, number, number][] = [
      [EAST(x0, z0), z1 - z0, MID_TOP], [WEST(x1, z1), z1 - z0, MID_TOP], [NORTH(x1, z0), x1 - x0, MID_TOP], [SOUTH(x0, z1), x1 - x0, A_EAVE + 0.6],
    ]
    for (const [f, len, top] of faces) {
      rect(q, f, 0, len, y - 0.3, top, 0, pal.stone)
      for (const r of courtProf.rows) if (r.y1 < top - 0.4) for (const s of bays(0.3, len - 0.3, courtProf.pitch)) window(q, f, s, r.y0, r.y1, r.win, pal)
      ledge(q, f, 0, len, top - 0.5, top - 0.3, 0.2, pal.stoneL)
    }
    glassRoof(q, x0, x1, z0, z1, y, 1.3, pal)
  })
  // ---- the west wing: taller, flat-roofed, its windows over the gallery
  const W = { eave: W_TOP - 1.1, pitch: 3.4, bands: [] as number[], rows: [
    { y0: 11.4, y1: 14.0, win: { w: 1.4, panes: 3 } as Win }, { y0: 15.2, y1: 17.6, win: { w: 1.4, panes: 3 } as Win }, { y0: 18.6, y1: 20.5, win: { w: 1.3, panes: 2 } as Win },
  ] }
  const WE = EAST(WX1, WZ0)
  rect(q, WE, 0, MZ0 - WZ0, G_TOP - 0.2, W.eave, 0, pal.stone)
  for (const r of W.rows) for (const s of bays(0.4, MZ0 - WZ0 - 0.4, W.pitch)) window(q, WE, s, r.y0, r.y1, r.win, pal)
  cornice(q, WE, 0, MZ0 - WZ0, W.eave, pal)
  const wsProf: Prof = { ...W, rows: [{ y0: 1.0, y1: 4.0, win: { w: 1.4, panes: 3 } }, { y0: 5.2, y1: 7.6, win: { w: 1.3, panes: 3 } }, ...W.rows] }
  elevation(q, SOUTH(WX0, WZ0), WX1 - WX0, wsProf, pal)
  elevation(q, WEST(WX0, MZ0), MZ0 - WZ0, wsProf, pal, { plain: true })
  rect(q, NORTH(WX1, MZ0), 0, WX1 - WX0, MID_TOP - 0.3, W_TOP, 0, pal.stone)
  sheet(q, [[WX0, W_TOP - 0.45, WZ0], [WX1, W_TOP - 0.45, WZ0], [WX1, W_TOP - 0.45, MZ0], [WX0, W_TOP - 0.45, MZ0]], pal.zinc)
  for (const f of [EAST(WX1, WZ0), WEST(WX0, MZ0), SOUTH(WX0, WZ0), NORTH(WX1, MZ0)]) {
    const len = f.t[0] ? WX1 - WX0 : MZ0 - WZ0
    obox(q, f, 0, len, W.eave + 0.6, W_TOP, -0.35, 0, pal.stone)     // the parapet
  }
  for (let z = WZ0 + 4; z < MZ0 - 3; z += 6) box(q, (WX0 + WX1) / 2, W_TOP - 0.1, z, 2.2, 0.35, 1.4, [0.5, 0.56, 0.6], GLASS_T)   // roof lights
  // ---- the gallery on the garden: tall arched windows between pilasters, a balustrade on top
  const GE = EAST(GX1, GZ0), gl = GZ1 - GZ0
  rect(q, GE, 0, gl, BELOW, G_TOP - 1.2, 0, pal.stone)
  rect(q, GE, 0, gl, BELOW, 0.5, 0.04, pal.stoneD)
  const gcs = bays(0, gl, 3.25)
  for (const s of gcs) window(q, GE, s, 1.0, 7.4, { w: 1.9, head: 'round', panes: 5 }, pal)
  for (let i = 0; i <= gcs.length; i++) obox(q, GE, i * gl / gcs.length - 0.3, i * gl / gcs.length + 0.3, 0.5, G_TOP - 1.4, 0, 0.18, pal.stoneL)
  cornice(q, GE, 0, gl, G_TOP - 1.4, pal)
  for (let s = 0.3; s < gl - 0.2; s += 0.42) obox(q, GE, s - 0.07, s + 0.07, G_TOP - 0.78, G_TOP - 0.15, -0.1, 0.1, pal.stoneL)
  obox(q, GE, 0, gl, G_TOP - 0.15, G_TOP + 0.05, -0.15, 0.15, pal.stoneL)
  elevation(q, SOUTH(WX1, GZ0), GX1 - WX1, { eave: G_TOP - 1.4, pitch: 3, bands: [], rows: [{ y0: 1.0, y1: 7.4, win: { w: 1.9, head: 'round', panes: 5 } }] }, pal)
  sheet(q, [[WX1, G_TOP - 0.3, GZ0], [GX1, G_TOP - 0.3, GZ0], [GX1, G_TOP - 0.3, GZ1], [WX1, G_TOP - 0.3, GZ1]], pal.zinc)
  // ---- the garden wing, along the garden's north side
  const gwProf: Prof = { eave: GW_EAVE, pitch: 3.2, bands: [4.0, 7.7], rows: [
    { y0: 0.9, y1: 3.4, win: { w: 1.3, head: 'seg', panes: 3 } }, { y0: 4.6, y1: 7.0, win: { w: 1.2, panes: 3 } }, { y0: 8.3, y1: 10.5, win: { w: 1.15, panes: 3 } },
  ] }
  for (const ring of GARDEN_WING) {
    prism(q, ring, BELOW, GW_EAVE + 0.62, pal.stone, pal.zinc)
    for (let i = 0; i < ring.length; i++) {
      const { f, len } = edgeFace(ring, i)
      if (len > 5) elevation(q, f, len, gwProf, pal, { plain: f.n[1] > 0.5 })
    }
  }
}

export const SCIENCES_PO_GUILLAUME_REFS = ['way/64658247', 'way/64658259']

export function sciencesPoGuillaume(out: MeshBuilder, fit?: Fit): void {
  seat(out, fit, A_TURN, A_ORIGIN, [FX1 - (PORTAL_BAY + 0.5) * A_PITCH, FZ1 + 1.2], (q) => { frontStreet(q); behind(q) }, A_GROVES)
}

// ================================================================================================================
// 1 SAINT-THOMAS
// Frame: x along the main (spine) wing, 56.5° anticlockwise from east (bearing 33.5°, north-north-east); z toward the
// church (west-north-west). The place Saint-Thomas-d'Aquin lies off the north end of the place wing, beside the church.
// ================================================================================================================
export const B_TURN = 56.5 * deg
export const B_ORIGIN: P = [0, 0]
// ---- tunable: the four-storey wings with Paris mansards (lidar 17-19 m)
export const B_EAVE = 12.2, B_BRIS = 16.8, B_TOP = 18.4, B_IB = 1.2, B_IT = 3.2
export const SPINE_W = [-44.3, -3.4, 4.4, 17.5], SPINE_E = [-3.4, 42, 4.4, 12.9]
export const PLACE_W = [-44.4, -32.3, 17.5, 51.7]
export const EAST_W = [-3.6, 9.2, 12.9, 51.2], EAST_END = [2.0, 13.4, 51.2, 60.8]
// ---- tunable: the three-storey hipped wings round the big court, and the low pieces
export const SW_W = [-44.1, -36, -42.1, -6.1], SW_EAVE = 10.8, SW_RISE = 3.3
export const S_W = [-36, 34.8, -53.4, -41.3], S_EAVE = 10.4, S_RISE = 3.8
export const E_W = [34.5, 42.8, -46.9, -6], E_EAVE = 8.2, E_RISE = 2.6
export const LOW: [number, number, number, number, number][] = [
  [-32.3, -3.6, 46.7, 51.1, 9.4],     // on the cloister's north side, against the church
  [35.4, 41.8, -6.1, 4.4, 7.6],
  [-43.7, -35.9, -53.4, -42.1, 9.6],
  [34.7, 43.5, -52.8, -46.3, 8.6],
]
// ---- tunable: the pavilion front on the place (the north end of the place wing)
export const PAV_X0 = -44.4, PAV_X1 = -33.1, PAV_Z = 51.7
export const PED_RISE = 1.9, PED_SPAN = 7.1
// ---- tunable: the courts
export const SEBASTOPOL = [-32.3, -3.6, 17.5, 46.7]
export const BIG_COURT = [-36, 34.5, -41.3, 4.4]
export const SUNKEN = [-23, 7.4, -31.4, -5.7]        // the dug-out garden, skylight bands at both ends
export const PAVILLON = [12.5, 27.5, -30, -3], PAVILLON_FLOORS = [0, 3.4, 6.8, 10.2]
/** the planted north-east court behind the east wing (no buildings in OSM; trees in the orthophoto) */
export const B_GROVES: Grove[] = [{ ring: [[11, 15], [41, 15], [42, 49], [15, 49]], form: 'deciduous', h: [8, 13], spacing: 9 }]
const PB = palette('#cfc3a4', '#3c4040')

const mansardProf: Prof = {
  eave: B_EAVE, pitch: 3.3, bands: [4.6, 8.6], mod: 0.8,
  rows: [
    { y0: 0.9, y1: 4.0, win: { w: 1.5, head: 'round', panes: 4 } },
    { y0: 5.2, y1: 7.9, win: { w: 1.25, panes: 4 } },
    { y0: 9.1, y1: 11.4, win: { w: 1.15, panes: 3 } },
  ],
}
/** the passage side the photographs show: the same, its tall ground-floor windows barred */
const passageProf: Prof = { ...mansardProf, rows: [{ y0: 0.9, y1: 4.0, win: { w: 1.5, head: 'round', balcony: 'grille', panes: 4 } }, ...mansardProf.rows.slice(1)] }
const cloisterProf: Prof = {
  eave: B_EAVE, pitch: 3.0, bands: [4.6, 8.6],
  rows: [
    { y0: 0, y1: 0, win: { w: 0 } },
    { y0: 5.4, y1: 7.6, win: { w: 1.1, panes: 3 } },
    { y0: 9.2, y1: 11.3, win: { w: 1.05, panes: 3 } },
  ],
}
const hippedProf = (eave: number): Prof => ({
  eave, pitch: 3.2, bands: [3.9],
  rows: [
    { y0: 0.9, y1: 3.3, win: { w: 1.3, head: 'seg', panes: 3 } },
    { y0: 4.5, y1: 6.7, win: { w: 1.2, panes: 3 } },
    ...(eave > 9.5 ? [{ y0: 7.8, y1: eave - 0.8, win: { w: 1.1, panes: 2 } as Win }] : []),
  ],
})
const mDormers = { brisTop: B_BRIS, ib: B_IB, every: 2 }

/** the pavilion on the place: arched door up its steps, lettering, quoins, a curved pediment with an oculus */
function placeFront(q: MeshBuilder): void {
  const pal = PB
  const F = NORTH(PAV_X1, PAV_Z), len = PAV_X1 - PAV_X0
  const sc = len / 2
  const cs = [sc - 3.05, sc, sc + 3.05]
  rect(q, F, 0, len, BELOW, B_EAVE, 0, pal.stone)
  rect(q, F, 0, len, BELOW, 0.55, 0.04, pal.stoneD)
  rustic(q, F, 0, len, 0.55, 4.3, pal, 0.5)
  // the door: round-arched, moulded, a shell on the keystone, panelled grey-green leaves, a radial fanlight
  const dw = 1.7, sp = 2.85, top = 3.7, y0 = 0.62
  arch(q, F, sc, dw + 0.12, y0, sp, top + 0.06, 0.015, shade(pal.stone, 0.75))
  rect(q, F, sc - dw / 2, sc + dw / 2, y0, sp, 0.04, pal.door, PLAIN)
  for (const sg of [-1, 1]) {
    rect(q, F, sc + sg * 0.42 - 0.3, sc + sg * 0.42 + 0.3, y0 + 0.25, y0 + 0.95, 0.06, shade(pal.door, 1.25), PLAIN)
    rect(q, F, sc + sg * 0.42 - 0.3, sc + sg * 0.42 + 0.3, y0 + 1.15, sp - 0.2, 0.06, shade(pal.door, 1.25), PLAIN)
  }
  rect(q, F, sc - 0.025, sc + 0.025, y0, sp, 0.07, shade(pal.door, 0.6), PLAIN)
  arch(q, F, sc, dw, sp, sp, top, 0.04, pal.glass, GLASS_T, 8)
  for (let i = 1; i < 6; i++) {
    const a = Math.PI * i / 6
    bar(q, at(F, sc, sp, 0.07), at(F, sc - Math.cos(a) * dw / 2, sp + Math.sin(a) * (top - sp), 0.07), 0.016, [0.9, 0.9, 0.88])
  }
  archBand(q, F, sc, dw, sp, top, 0.32, 0.08, pal.stoneL, 10)
  for (const sg of [-1, 1]) rect(q, F, sc + sg * dw / 2 - (sg > 0 ? 0 : 0.32), sc + sg * dw / 2 + (sg > 0 ? 0.32 : 0), y0, sp, 0.08, pal.stoneL)
  obox(q, F, sc - 0.28, sc + 0.28, top - 0.05, top + 0.55, 0, 0.24, pal.stoneL)
  arch(q, F, sc, 0.5, top + 0.2, top + 0.2, top + 0.5, 0.26, shade(pal.stoneL, 0.95), STONE_T, 6)
  // the steps and their iron rails
  for (let i = 0; i < 4; i++) obox(q, F, sc - 1.45 + i * 0.06, sc + 1.45 - i * 0.06, -0.3, 0.15 * (i + 1), 0, 1.6 - i * 0.38, pal.stoneD)
  for (const sg of [-1, 1]) {
    const s = sc + sg * 1.25
    bar(q, at(F, s, 1.05, 1.5), at(F, s, 1.6, 0.05), 0.025, pal.iron)
    bar(q, at(F, s, 0.15, 1.5), at(F, s, 1.05, 1.5), 0.02, pal.iron)
    bar(q, at(F, s, 0.62, 0.3), at(F, s, 1.55, 0.3), 0.02, pal.iron)
  }
  // the entablature over the door
  ledge(q, F, sc - 1.35, sc + 1.35, 4.05, 4.3, 0.18, pal.stoneL)
  ledge(q, F, sc - 1.5, sc + 1.5, 4.3, 4.5, 0.34, pal.stoneL)
  // left: a second arched door, closed, in grey; right: a barred window; the lettering and the plaques
  arch(q, F, cs[0], 1.45, 0.25, 2.6, 3.32, 0.04, hex('#6b6e6d'), PLAIN, 8)
  archBand(q, F, cs[0], 1.45, 2.6, 3.32, 0.25, 0.06, pal.stoneL, 8)
  rect(q, F, cs[0] - 0.02, cs[0] + 0.02, 0.25, 2.6, 0.06, shade(hex('#6b6e6d'), 0.6), PLAIN)
  window(q, F, cs[2], 2.55, 3.75, { w: 1.2, head: 'seg', balcony: 'grille', panes: 2 }, pal)
  text(q, F, cs[2], 1.85, 0.04, 'SciencesPo', 0.4, [0.36, 0.37, 0.39])
  text(q, F, cs[2], 1.35, 0.04, '1 SAINT-THOMAS', 0.2, [0.36, 0.37, 0.39])
  rect(q, F, sc + 1.05, sc + 1.4, 3.0, 3.3, 0.04, hex('#1f3f86'), PLAIN)
  text(q, F, sc + 1.225, 3.06, 0.06, '1', 0.2, WHITE)
  rect(q, F, 0.45, 2.2, 3.9, 4.35, 0.04, hex('#1f3f86'), PLAIN)
  text(q, F, 1.32, 4.04, 0.06, "PLACE SAINT-THOMAS D'AQUIN", 0.1, WHITE)
  // the first floor: the tall arched window on its balcony with the flag, plainer ones either side
  window(q, F, sc, 5.25, 8.3, { w: 1.3, head: 'round', balcony: 'slab', panes: 4 }, pal)
  flag(q, F, sc + 0.85, 5.55, TRICOLORE, pal)
  for (const s of [cs[0], cs[2]]) window(q, F, s, 5.4, 7.9, { w: 1.15, panes: 4, shutters: undefined }, pal)
  for (const s of cs) window(q, F, s, 9.2, 11.3, { w: 1.1, panes: 3 }, pal)
  bands(q, F, 0, len, [4.6, 8.75], pal)
  quoins(q, F, 0, 1, 0, B_EAVE, pal)
  quoins(q, F, len, -1, 0, B_EAVE, pal)
  cornice(q, F, 0, len, B_EAVE, pal, 0.7)
  // the curved pediment: tympanum with a relief and an oculus, its moulded arc and the slate over it
  const y = B_EAVE + 0.62, w = PED_SPAN
  arch(q, F, sc, w, y, y, y + PED_RISE, 0.22, pal.stoneL, STONE_T, 12)
  archBand(q, F, sc, w, y, y + PED_RISE, 0.3, 0.42, pal.stone, 12)
  arch(q, F, sc, w * 0.7, y + 0.15, y + 0.15, y + PED_RISE * 0.72, 0.28, shade(pal.stoneL, 0.92), STONE_T, 10)
  const oy = y + PED_RISE * 0.45, orad = 0.42
  for (const sgn of [1, -1]) {
    arch(q, F, sc, orad * 2, oy, oy, oy + sgn * orad, 0.33, DARK, GLASS_T, 8)
    archBand(q, F, sc, orad * 2, oy, oy + sgn * orad, sgn * 0.14, 0.36, pal.stoneL, 8)
  }
  for (let i = 0; i < 12; i++) {
    const a0 = Math.PI * i / 12, a1 = Math.PI * (i + 1) / 12, r = w / 2 + 0.3, h = PED_RISE + 0.3
    const p = (a: number, d: number): V3 => at(F, sc - Math.cos(a) * r, y + Math.sin(a) * h, d)
    sheet(q, [p(a0, 0.5), p(a1, 0.5), p(a1, -1.8), p(a0, -1.8)], pal.slate)
  }
  // an œil-de-bœuf on the slope to the left, chimneys
  dormer(q, F, 1.5, B_EAVE + 0.62, B_BRIS, B_IB, pal, 'oval')
  dormer(q, F, len - 1.5, B_EAVE + 0.62, B_BRIS, B_IB, pal, 'oval')
  // the gate across the passage beside the pavilion: a pier with a stone ball, an iron gate
  const gx0 = PAV_X0 - 4.1, gz = PAV_Z - 0.2
  box(q, gx0, 1.6, gz, 0.4, 1.6 + 0.3, 0.4, pal.stoneL, STONE_T)
  box(q, gx0, 3.55, gz, 0.48, 0.08, 0.48, pal.stone, STONE_T)
  box(q, gx0, 3.9, gz, 0.26, 0.26, 0.26, pal.stoneL, STONE_T)
  const GF: Face = { o: [gx0 + 0.4, gz], t: [1, 0], n: [0, 1] }
  for (let s = 0.1; s < PAV_X0 - gx0 - 0.4; s += 0.14) rect(q, GF, s - 0.015, s + 0.015, 0, 2.6 + 0.25 * Math.sin(Math.PI * s / (PAV_X0 - gx0 - 0.4)), 0, pal.iron, PLAIN)
  for (const yy of [0.15, 1.2, 2.4]) rect(q, GF, 0, PAV_X0 - gx0 - 0.4, yy - 0.04, yy + 0.04, 0.01, pal.iron, PLAIN)
}

function wings(q: MeshBuilder): void {
  const pal = PB
  // ---- roofs of the mansard wings; the joining wings run their roofs into the spine so the valleys close
  mansard(q, SPINE_W[0], SPINE_W[1] + 0.2, SPINE_W[2], SPINE_W[3], B_EAVE + 0.62, B_BRIS, B_TOP, B_IB, B_IT, pal)
  mansard(q, SPINE_E[0] - 0.2, SPINE_E[1], SPINE_E[2], SPINE_E[3], B_EAVE + 0.62, B_BRIS, B_TOP - 0.02, B_IB, B_IT, pal)
  mansard(q, PLACE_W[0], PLACE_W[1], PLACE_W[2] - 8, PLACE_W[3], B_EAVE + 0.62, B_BRIS, B_TOP + 0.02, B_IB, B_IT, pal)
  mansard(q, EAST_W[0], EAST_W[1], EAST_W[2] - 5, EAST_W[3], B_EAVE + 0.62, B_BRIS, B_TOP + 0.04, B_IB, B_IT, pal)
  mansard(q, EAST_END[0], EAST_END[1], EAST_END[2] - 4, EAST_END[3], B_EAVE + 0.62, B_BRIS, B_TOP + 0.06, B_IB, B_IT, pal)
  for (const [x, z] of [[-40, 11], [-24, 11], [-8, 11], [10, 8.6], [26, 8.6], [-38.4, 30], [-38.4, 44], [2.8, 26], [2.8, 42]] as P[]) chimney(q, x, z, B_TOP, pal, 1.5, 0.75)
  // ---- the place wing's long side on the passage, carrying on as the spine's west end
  elevation(q, WEST(PLACE_W[0], PAV_Z), PAV_Z - SPINE_W[2], passageProf, pal, { dormers: mDormers })
  // ---- the Cour Sébastopol: the cloister arcade, two rows above, pedimented dormers
  const [cx0, cx1, cz0, cz1] = SEBASTOPOL
  const arc = { w: 2.2, spring: 2.6, top: 3.7 }
  elevation(q, NORTH(cx1, cz0), cx1 - cx0, cloisterProf, pal, { arcade: arc, dormers: mDormers })
  elevation(q, EAST(cx0, cz0), cz1 - cz0, cloisterProf, pal, { arcade: arc, dormers: mDormers })
  elevation(q, WEST(cx1, cz1), cz1 - cz0, cloisterProf, pal, { arcade: arc, dormers: mDormers })
  const lowN: Prof = { eave: LOW[0][4] - 0.9, pitch: 3.0, bands: [4.6], rows: [{ y0: 0, y1: 0, win: { w: 0 } }, { y0: 5.4, y1: 7.6, win: { w: 1.1, panes: 3 } }] }
  const LN = SOUTH(cx0, cz1)
  elevation(q, LN, cx1 - cx0, lowN, pal, { arcade: arc })
  for (let s = 0.3; s < cx1 - cx0 - 0.2; s += 0.42) obox(q, LN, s - 0.07, s + 0.07, lowN.eave + 0.62, lowN.eave + 1.25, -0.1, 0.1, pal.stoneL)
  obox(q, LN, 0, cx1 - cx0, lowN.eave + 1.25, lowN.eave + 1.42, -0.15, 0.15, pal.stoneL)
  // the parterre: gravel, four lawns edged in box, a path down the middle
  const cy = floorOver(cx0, cx1, cz0, cz1)
  box(q, (cx0 + cx1) / 2, cy - 1, (cz0 + cz1) / 2, (cx1 - cx0) / 2, 1, (cz1 - cz0) / 2, GRAVEL, STONE_T)
  const mx = (cx0 + cx1) / 2, mz = (cz0 + cz1) / 2
  for (const [ax, bx] of [[cx0 + 3.2, mx - 1.6], [mx + 1.6, cx1 - 3.2]]) for (const [az, bz] of [[cz0 + 3.2, mz - 1.3], [mz + 1.3, cz1 - 3.2]]) {
    sheet(q, [[ax, cy + 0.08, az], [bx, cy + 0.08, az], [bx, cy + 0.08, bz], [ax, cy + 0.08, bz]], LAWN, PLAIN)
    for (const [x0, x1, z0, z1] of [[ax, bx, az, az + 0.4], [ax, bx, bz - 0.4, bz], [ax, ax + 0.4, az, bz], [bx - 0.4, bx, az, bz]]) box(q, (x0 + x1) / 2, cy + 0.28, (z0 + z1) / 2, (x1 - x0) / 2, 0.28, (z1 - z0) / 2, BOX_HEDGE, LEAF_T)
  }
  box(q, mx, cy + 1.4, mz, 0.9, 1.4, 0.9, hex('#2f5233'), LEAF_T)   // the conifer, clipped
  // ---- the big court's elevations
  const [, , bz0, bz1] = BIG_COURT
  elevation(q, SOUTH(SPINE_W[0], bz1), LOW[1][0] - SPINE_W[0], mansardProf, pal, { dormers: mDormers })
  elevation(q, EAST(SW_W[1], SW_W[2]), SW_W[3] - SW_W[2], hippedProf(SW_EAVE), pal)
  elevation(q, NORTH(SW_W[1], SW_W[3]), SW_W[1] - SW_W[0], hippedProf(SW_EAVE), pal)
  elevation(q, NORTH(S_W[1], bz0), S_W[1] - S_W[0], hippedProf(S_EAVE), pal)
  elevation(q, WEST(E_W[0], E_W[3]), E_W[3] - E_W[2], hippedProf(E_EAVE), pal)
  // the other faces: the passage, the north-east garden, the neighbours (plain)
  elevation(q, WEST(SW_W[0], SW_W[3]), SW_W[3] - SW_W[2], hippedProf(SW_EAVE), pal)
  elevation(q, NORTH(SPINE_E[1], SPINE_E[3]), SPINE_E[1] - EAST_W[1], mansardProf, pal, { dormers: mDormers })
  elevation(q, EAST(EAST_W[1], SPINE_E[3]), EAST_W[3] - SPINE_E[3], mansardProf, pal, { dormers: mDormers })
  elevation(q, EAST(SPINE_E[1], SPINE_E[2]), SPINE_E[3] - SPINE_E[2], mansardProf, pal, { plain: true })
  elevation(q, SOUTH(S_W[0], S_W[2]), S_W[1] - S_W[0], hippedProf(S_EAVE), pal, { plain: true })
  elevation(q, EAST(E_W[1], E_W[2]), E_W[3] - E_W[2], hippedProf(E_EAVE), pal, { plain: true })
  elevation(q, NORTH(EAST_END[1], EAST_END[3]), EAST_END[1] - EAST_END[0], mansardProf, pal, { plain: true })
  elevation(q, EAST(EAST_END[1], EAST_END[2]), EAST_END[3] - EAST_END[2], mansardProf, pal, { plain: true })
  hipped(q, SW_W[0], SW_W[1], SW_W[2], SW_W[3] + 0.0, SW_EAVE + 0.62, SW_RISE, pal)
  hipped(q, S_W[0], S_W[1], S_W[2], S_W[3], S_EAVE + 0.62, S_RISE, pal)
  hipped(q, E_W[0], E_W[1], E_W[2], E_W[3], E_EAVE + 0.62, E_RISE, pal)
  for (const [x0, x1, z0, z1, h] of LOW) {
    for (const f of [SOUTH(x0, z0), NORTH(x1, z1), EAST(x1, z0), WEST(x0, z1)]) {
      const len = f.t[0] ? x1 - x0 : z1 - z0
      rect(q, f, 0, len, BELOW, h, 0, pal.stone)
      cornice(q, f, 0, len, h - 0.6, pal)
    }
    sheet(q, [[x0, h + 0.02, z0], [x1, h + 0.02, z0], [x1, h + 0.02, z1], [x0, h + 0.02, z1]], pal.zinc)
  }
  // the gateway from the passage into the big court: two piers with stone balls, an iron gate
  const GZ = [SW_W[3], SPINE_W[2]]
  for (const z of GZ) { box(q, SW_W[0] + 0.1, 1.7, z, 0.45, 1.7 + 0.3, 0.45, pal.stoneL, STONE_T); box(q, SW_W[0] + 0.1, 4.0, z, 0.28, 0.28, 0.28, pal.stoneL, STONE_T) }
  const GG: Face = { o: [SW_W[0] + 0.1, GZ[0] + 0.45], t: [0, 1], n: [-1, 0] }
  const gl = GZ[1] - GZ[0] - 0.9
  for (let s = 0.1; s < gl; s += 0.14) rect(q, GG, s - 0.016, s + 0.016, 0, 2.7, 0, pal.iron, PLAIN)
  for (const yy of [0.15, 1.3, 2.55]) rect(q, GG, 0, gl, yy - 0.04, yy + 0.04, 0.01, pal.iron, PLAIN)
}

/** the big court: paved, the dug-out garden with its skylight bands and planted strips, the Pavillon de l'Innovation */
function bigCourt(q: MeshBuilder): void {
  const pal = PB
  const [bx0, bx1, bz0, bz1] = BIG_COURT
  const cy = floorOver(bx0, bx1, bz0, bz1)
  box(q, (bx0 + bx1) / 2, cy - 1, (bz0 + bz1) / 2, (bx1 - bx0) / 2, 1, (bz1 - bz0) / 2, PAVING, STONE_T)
  const [sx0, sx1, sz0, sz1] = SUNKEN
  // skylights over the library below: long glass bands with their bars
  for (const [z0, z1] of [[sz0, sz0 + 4.1], [sz1 - 4.1, sz1]]) {
    box(q, (sx0 + sx1) / 2, cy + 0.25, (z0 + z1) / 2, (sx1 - sx0) / 2, 0.25, (z1 - z0) / 2, [0.4, 0.5, 0.56], GLASS_T)
    for (let x = sx0 + 1.5; x < sx1; x += 1.5) box(q, x, cy + 0.52, (z0 + z1) / 2, 0.04, 0.03, (z1 - z0) / 2, pal.iron, PLAIN)
  }
  // the planted strips running down into the dig, stone steps (the bleachers) between them
  const n = 5, w = (sx1 - sx0 - 2) / n
  for (let i = 0; i < n; i++) {
    const x = sx0 + 1 + w * (i + 0.5)
    box(q, x, cy + 0.3, (sz0 + sz1) / 2, w * 0.33, 0.3, (sz1 - sz0) / 2 - 4.3, LAWN, LEAF_T)
    for (let k = 0; k < 3; k++) box(q, x + w * 0.5, cy + 0.12 + k * 0.12, (sz0 + sz1) / 2, w * (0.17 - k * 0.04), 0.12 + k * 0.12, (sz1 - sz0) / 2 - 4.3, pal.stoneL, STONE_T)
  }
  // the parapet along the dig's long sides
  for (const x of [sx0, sx1]) box(q, x, cy + 0.45, (sz0 + sz1) / 2, 0.18, 0.45, (sz1 - sz0) / 2, pal.stoneL, STONE_T)
  const pv0 = q.positions.length / 3
  // ---- the Pavillon de l'Innovation: thin bevelled slabs, a glass skin set back, the columns behind it
  const [px0, px1, pz0, pz1] = PAVILLON
  const fl = PAVILLON_FLOORS, top = fl[fl.length - 1]
  const conc: Rgb = hex('#e3e0d8'), skin: Rgb = [0.36, 0.44, 0.5]
  for (let i = 0; i < fl.length - 1; i++) {
    const y0 = fl[i] + 0.35, y1 = fl[i + 1]
    for (const f of [SOUTH(px0 + 0.7, pz0 + 0.7), NORTH(px1 - 0.7, pz1 - 0.7), EAST(px1 - 0.7, pz0 + 0.7), WEST(px0 + 0.7, pz1 - 0.7)]) {
      const len = f.t[0] ? px1 - px0 - 1.4 : pz1 - pz0 - 1.4
      rect(q, f, 0, len, y0, y1, 0, skin, GLASS_T)
      for (let s = 0; s <= len + 0.01; s += len / Math.round(len / 1.5)) rect(q, f, s - 0.03, s + 0.03, y0, y1, 0.02, [0.2, 0.22, 0.24], PLAIN)
      for (let s = len / Math.round(len / 3) / 2; s < len; s += len / Math.round(len / 3)) rect(q, f, s - 0.18, s + 0.18, y0, y1, 0.01, shade(conc, 0.82), CONC_T)
      // a pivoting pane or two left open
      for (let k = 0; k < 2; k++) { const s = len * (0.23 + 0.41 * k + 0.07 * i); rect(q, f, s, s + 1.4, y0 + 0.4, y1 - 0.3, 0.12, [0.5, 0.6, 0.66], GLASS_T) }
    }
  }
  for (const y of fl) {
    if (y === 0) { box(q, (px0 + px1) / 2, 0.18, (pz0 + pz1) / 2, (px1 - px0) / 2 + 0.2, 0.18, (pz1 - pz0) / 2 + 0.2, conc, CONC_T); continue }
    // the slab: a square edge over a chamfer back to the skin
    box(q, (px0 + px1) / 2, y + 0.1, (pz0 + pz1) / 2, (px1 - px0) / 2, 0.15, (pz1 - pz0) / 2, conc, CONC_T)
    const r = (i: number, yy: number): V3[] => [[px0 + i, yy, pz0 + i], [px1 - i, yy, pz0 + i], [px1 - i, yy, pz1 - i], [px0 + i, yy, pz1 - i]]
    const a = r(0, y - 0.05), b = r(0.6, y - 0.4)
    for (let k = 0; k < 4; k++) {
      const j = (k + 1) % 4
      const u: V3 = [a[j][0] - a[k][0], 0, a[j][2] - a[k][2]], l = Math.hypot(u[0], u[2])
      const nn: V3 = [u[2] / l * 0.5, -0.86, -u[0] / l * 0.5]
      q.quad([a[k], a[j], b[j], b[k]], nn, [[0, 0], [1, 0], [1, 1], [0, 1]], shade(conc, 0.85), CONC_T)
    }
  }
  // the roof: a planted rim round a pale terrace, a glass rail
  const rim = 1.4
  sheet(q, [[px0 + rim, top + 0.27, pz0 + rim], [px1 - rim, top + 0.27, pz0 + rim], [px1 - rim, top + 0.27, pz1 - rim], [px0 + rim, top + 0.27, pz1 - rim]], hex('#d9d4c6'), CONC_T)
  for (const [x0, x1, z0, z1] of [[px0, px1, pz0, pz0 + rim], [px0, px1, pz1 - rim, pz1], [px0, px0 + rim, pz0 + rim, pz1 - rim], [px1 - rim, px1, pz0 + rim, pz1 - rim]]) {
    box(q, (x0 + x1) / 2, top + 0.4, (z0 + z1) / 2, (x1 - x0) / 2 - 0.05, 0.2, (z1 - z0) / 2 - 0.05, hex('#6f8f4a'), LEAF_T)
  }
  void bx1; void bz1
  // the glazed stair down into the dig beside the pavilion, as a small canopy
  box(q, px0 - 2.2, 1.3, (pz0 + pz1) / 2, 1.4, 0.06, 2.4, [0.5, 0.58, 0.62], GLASS_T)
  for (const dz of [-2.2, 2.2]) for (const dx of [-1.25, 1.25]) bar(q, [px0 - 2.2 + dx, 0, (pz0 + pz1) / 2 + dz], [px0 - 2.2 + dx, 1.25, (pz0 + pz1) / 2 + dz], 0.04, pal.iron)
  for (let i = pv0; i < q.positions.length / 3; i++) q.positions[i * 3 + 1] += cy - COURT_LIFT
  void METAL_T
}

export const SCIENCES_PO_SAINT_THOMAS_REFS = [
  'relation/1002118', 'way/148485099',
  'way/338610244', 'way/338610246', 'way/338610248', 'way/338610249', 'way/338610250',
  'way/338613289', 'way/338613290', 'way/338613291', 'way/338613292', 'way/338613293',
]

export function sciencesPoSaintThomas(out: MeshBuilder, fit?: Fit): void {
  seat(out, fit, B_TURN, B_ORIGIN, [(PAV_X0 + PAV_X1) / 2, PAV_Z + 1.8], (q) => { placeFront(q); wings(q); bigCourt(q) }, B_GROVES)
}
