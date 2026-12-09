/**
 * THE PAGODE DE VINCENNES (Institut international bouddhique): the Cameroun pavilion of the 1931 Exposition coloniale
 * (architects Louis-Hippolyte Boileau and Léon Carrière), rebuilt as a temple in 1977. A hall of pale woven-reed panels
 * under one huge steep thatch/shingle roof shaped like a bullet: a rounded apse at the front, a hip behind, the apex
 * well back of the middle; two lower conical roofs over the side arms of its cross plan rise against it. The bowed front
 * is a screen of tall slim timber posts standing out from the wall under the eave, round a tall glazed bay with a gilt
 * dharma wheel and a red gate at the door. Next door, KAGYU-DZONG (1985): a white two-storey Tibetan temple, red-and-gold
 * painted eaves and frieze, red columns at the porch, a gilt dharma wheel on the roof, with a white stupa beside it.
 * Plans: OSM w62819091 (Pagode), w180597886 (Kagyu-Dzong). Heights: IGN lidar MNS (docs/landmarks/MODEL-PAGODE-VINCENNES.md):
 * apex 22 m about 6 m behind the footprint centre, front slope long and near 45°, flanks bulging (≈19 m 4.5 m off the
 * axis), back eave ~9–10 m, side-arm roofs ~14 m. Refs: Commons (docs/landmarks/refs/vincennes/pagode/).
 * Local frame: front at −z, origin at the footprint centre. The plan is written in (F, L): F forward (toward the front),
 * L across (+L to the right as one faces the front); local x = −L, z = −F.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { block, hex, prism, type Rgb } from '../../kit.ts'
import { quadN } from '../venues/bowl.ts'

const THATCH: Rgb = hex('#6f685c'), THATCH_EDGE: Rgb = hex('#4e4840'), REED: Rgb = hex('#cdb47c'), TIMBER: Rgb = hex('#5e4c3c'),
  POST: Rgb = hex('#7a6a58'), GLASS: Rgb = hex('#2c323c'), WHITE: Rgb = hex('#e8e4da'), RED: Rgb = hex('#a8302a'),
  GOLD: Rgb = hex('#d4a640'), BLUE: Rgb = hex('#2f5a78')

// ── the plan (F, L), metres, from OSM w62819091 measured in the building's own axes
const HW = 8.2                    // main body half width (L)
const F_BACK = -14.2              // back wall
const F_BOW = 5.6                 // where the side walls turn into the bowed front
const BOW_DEPTH = 8.6             // bow reaches F_BOW + BOW_DEPTH (the front, F 14.2)
const BOW_N = 2.6                 // superellipse exponent of the bow (2 = ellipse, higher = squarer)
const BOW_SAMPLES = 26
// ── the main roof (lidar)
const APEX_F = -6, APEX_L = 0, APEX_Y = 22
const OVER = 1.7                  // eave overhang beyond the walls
const EAVE_FRONT = 6.4, EAVE_BACK = 9.2   // eave height at the bow and at the back wall
const P_FRONT = 1.2, P_SIDE = 2.0, P_BACK = 1.1   // roof profile exponents: 1 straight, higher bulges more (rounded flanks)
const ROOF_RINGS = 9
const FASCIA = 0.35               // the thatch's cut edge at the eave
// ── side arms (cross plan): walls, and a conical roof each
const ARM_F0 = -7.5, ARM_F1 = 5.6, ARM_L = 13.1, ARM_WALL = 8.3
const ARM_APEX_F = -1, ARM_APEX_L = 6.5, ARM_APEX_Y = 17, ARM_OVER = 0.9, ARM_P = 1.5, ARM_INNER = 2
// ── the bowed front
const POST_OUT = 1.15, POSTS = 15, POST_W = 0.16, POST_ARC = 0.86   // posts stand out from the wall; fraction of the bow they span
const BEAM_H = 0.55, RAIL_Y = 5.2                                     // ring beam at the posts' top; the mid rail
const BAY_HW = 2.8, BAY_Y0 = 0.6, BAY_Y1 = 6.0                        // the glazed bay
const WHEEL_Y = 4.0, WHEEL_R = 1.45, WHEEL_SPOKES = 8
const GATE_HW = 1.9, GATE_OUT = 2.4, GATE_H = 3.3                     // the red gate before the door
const LOWER_PANEL: [number, number][] = [[3.3, 5.0], [5.3, 7.0]]      // white panels either side of the door (|L| ranges)

type V3 = [number, number, number]
const P = (F: number, L: number, y: number): V3 => [-L, y, -F]

/** The bow's front half: F at a given L on the wall (|L| ≤ HW), offset outward by `o` (scaled superellipse). */
function bowF(L: number, o: number): number {
  const a = HW + o, b = BOW_DEPTH + o, u = Math.min(1, Math.abs(L) / a)
  return F_BOW + b * Math.pow(1 - Math.pow(u, BOW_N), 1 / BOW_N)
}

/** The main body's outline, offset outward by `o`, anticlockwise seen from above in (F, L): back-right corner first. */
function mainRing(o: number): [number, number][] {
  const r: [number, number][] = [[F_BACK - o, HW + o], [F_BOW, HW + o]]
  for (let i = 1; i < BOW_SAMPLES; i++) {
    const th = Math.PI / 2 - (Math.PI * i) / BOW_SAMPLES        // +90° (right) to −90° (left)
    const c = Math.cos(th), s = Math.sin(th)
    const a = HW + o, b = BOW_DEPTH + o
    const e = 2 / BOW_N
    r.push([F_BOW + b * Math.sign(c) * Math.pow(Math.abs(c), e), a * Math.sign(s) * Math.pow(Math.abs(s), e)])
  }
  r.push([F_BOW, -HW - o], [F_BACK - o, -HW - o])
  return r
}

const smooth = (t: number): number => { const u = Math.max(0, Math.min(1, t)); return u * u * (3 - 2 * u) }
const eaveAt = (F: number): number => EAVE_BACK + (EAVE_FRONT - EAVE_BACK) * smooth((F - F_BACK) / (F_BOW + 4 - F_BACK))

/**
 * A tent roof from an apex down to an eave ring, each ray bowed by `1 − (1 − t)^p` (p from the ray's direction), closed
 * ring. Also the fascia below the eave and a soffit back to the wall ring (so it is not see-through from beneath).
 */
function tentRoof(out: MeshBuilder, y0: number, ring: [number, number][], wall: [number, number][], eave: (i: number) => number,
                  apex: V3, pOf: (dF: number, dL: number) => number, wallTop: (i: number) => number, tag: number): void {
  const n = ring.length
  const pts: V3[][] = ring.map(([F, L], i) => {
    const dF = apex[0] - F, dL = apex[1] - L, d = Math.hypot(dF, dL) || 1, p = pOf(-dF / d, -dL / d), yE = eave(i)
    const col: V3[] = []
    for (let k = 0; k <= ROOF_RINGS; k++) {
      const t = k / ROOF_RINGS, s = 1 - Math.pow(1 - t, p)
      col.push(P(F + dF * t, L + dL * t, y0 + yE + (apex[2] - yE) * s))
    }
    return col
  })
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n, a = pts[i], b = pts[j]
    const [F0, L0] = ring[i], [F1, L1] = ring[j]
    // outward normal hint: perpendicular to the edge, away from the apex, tilted up
    const mF = (F0 + F1) / 2 - apex[0], mL = (L0 + L1) / 2 - apex[1]
    const want = P(mF, mL, Math.hypot(mF, mL))
    for (let k = 0; k < ROOF_RINGS; k++) quadN(out, [a[k], b[k], b[k + 1], a[k + 1]], want, THATCH, tag)
    const ya = y0 + eave(i), yb = y0 + eave(j)
    quadN(out, [P(F0, L0, ya - FASCIA), P(F1, L1, yb - FASCIA), P(F1, L1, yb), P(F0, L0, ya)], P(mF, mL, 0), THATCH_EDGE)
    const [wF0, wL0] = wall[i], [wF1, wL1] = wall[j]
    quadN(out, [P(F0, L0, ya - FASCIA), P(F1, L1, yb - FASCIA), P(wF1, wL1, y0 + wallTop(j)), P(wF0, wL0, y0 + wallTop(i))],
      [0, -1, 0], THATCH_EDGE)
  }
}

/** Walls straight up from the ground along a polyline (F, L), outward from `inside`. */
function walls(out: MeshBuilder, y0: number, line: [number, number][], top: (i: number) => number, c: Rgb, tag: number,
               inside: [number, number], closed = true): void {
  const n = line.length
  for (let i = 0; i < (closed ? n : n - 1); i++) {
    const j = (i + 1) % n, [F0, L0] = line[i], [F1, L1] = line[j]
    const mF = (F0 + F1) / 2 - inside[0], mL = (L0 + L1) / 2 - inside[1]
    quadN(out, [P(F0, L0, y0), P(F1, L1, y0), P(F1, L1, y0 + top(j)), P(F0, L0, y0 + top(i))], P(mF, mL, 0), c, tag)
  }
}

/** A strip laid on the bow's wall face between |L| bounds L0..L1 (signed), y0..y1, standing `o` out from the wall. */
function onBow(out: MeshBuilder, L0: number, L1: number, y0: number, y1: number, o: number, c: Rgb, tag = 0): void {
  const steps = Math.max(1, Math.ceil(Math.abs(L1 - L0) / 0.8))
  for (let i = 0; i < steps; i++) {
    const la = L0 + ((L1 - L0) * i) / steps, lb = L0 + ((L1 - L0) * (i + 1)) / steps
    const fa = bowF(la, o), fb = bowF(lb, o)
    quadN(out, [P(fa, la, y0), P(fb, lb, y0), P(fb, lb, y1), P(fa, la, y1)], P(1, (la + lb) / 2 / HW, 0), c, tag)
  }
}

/** A flat bar in the front's plane (facing +F) from (L0, y0) to (L1, y1), width w, at F. */
function bar(out: MeshBuilder, F: number, L0: number, y0: number, L1: number, y1: number, w: number, c: Rgb): void {
  const dl = L1 - L0, dy = y1 - y0, len = Math.hypot(dl, dy) || 1, nl = (-dy / len) * w / 2, ny = (dl / len) * w / 2
  quadN(out, [P(F, L0 + nl, y0 + ny), P(F, L1 + nl, y1 + ny), P(F, L1 - nl, y1 - ny), P(F, L0 - nl, y0 - ny)], P(1, 0, 0), c)
}

export function pagodeVincennes(out: MeshBuilder, fit: Fit): void {
  const y = fit.grade ?? 0
  const REEDS = surfaceTag('planks'), SHINGLE = surfaceTag('tile')

  // ── side arms first: walls on their three outer sides, then their conical roofs
  for (const sd of [1, -1]) {
    const wl: [number, number][] = [[ARM_F0, sd * HW], [ARM_F0, sd * ARM_L], [ARM_F1, sd * ARM_L], [ARM_F1, sd * HW]]
    walls(out, y, wl, () => ARM_WALL + 0.3, REED, REEDS, [(ARM_F0 + ARM_F1) / 2, sd * HW], false)
    block(out, Math.min(-sd * HW, -sd * ARM_L) - 0.05, Math.max(-sd * HW, -sd * ARM_L) + 0.05, -ARM_F1 - 0.05, -ARM_F0 + 0.05,
      y + ARM_WALL - 0.5, y + ARM_WALL, TIMBER)                                                   // plate under the eave
    const o = ARM_OVER, ring: [number, number][] = sd > 0
      ? [[ARM_F0 - o, sd * ARM_INNER], [ARM_F0 - o, sd * (ARM_L + o)], [ARM_F1 + o, sd * (ARM_L + o)], [ARM_F1 + o, sd * ARM_INNER]]
      : [[ARM_F1 + o, sd * ARM_INNER], [ARM_F1 + o, sd * (ARM_L + o)], [ARM_F0 - o, sd * (ARM_L + o)], [ARM_F0 - o, sd * ARM_INNER]]
    const wring = ring.map(([F, L]): [number, number] => [Math.max(ARM_F0, Math.min(ARM_F1, F)), Math.abs(L) > ARM_L ? sd * ARM_L : L])
    tentRoof(out, y, ring, wring, () => ARM_WALL, [ARM_APEX_F, sd * ARM_APEX_L, ARM_APEX_Y], () => ARM_P, () => ARM_WALL + 0.3, SHINGLE)
  }

  // ── the main hall: walls round its outline, the bullet roof
  const wall = mainRing(0), eaveR = mainRing(OVER)
  const top = (i: number): number => eaveAt(wall[i][0]) + 0.3
  walls(out, y, wall, top, REED, REEDS, [0, 0])
  tentRoof(out, y, eaveR, wall, (i) => eaveAt(eaveR[i][0]), [APEX_F, APEX_L, APEX_Y],
    (dF, dL) => (dF > 0 ? P_SIDE + (P_FRONT - P_SIDE) * dF * dF : P_SIDE + (P_BACK - P_SIDE) * dF * dF), top, SHINGLE)
  prism(out, -APEX_L, -APEX_F, y + APEX_Y - 0.3, y + APEX_Y + 0.5, 0.45, 8, THATCH_EDGE, 0, 0.12)   // the ridge cap

  // ── the bowed front: wall bands, the glazed bay and its wheel, the post screen, the red gate
  const yW = EAVE_FRONT + 0.3
  onBow(out, -HW + 0.2, HW - 0.2, yW - 0.7, yW, 0.06, TIMBER)                                      // wall plate
  onBow(out, -HW + 0.2, HW - 0.2, 0, 0.45, 0.06, TIMBER)                                           // plinth
  onBow(out, -BAY_HW, BAY_HW, BAY_Y0, BAY_Y1, 0.08, GLASS, surfaceTag('glass'))
  const fFront = bowF(0, 0.12)
  for (let m = -3; m <= 3; m++) bar(out, fFront, m * BAY_HW / 3.5, BAY_Y0, m * BAY_HW / 3.5, BAY_Y1, 0.12, TIMBER)   // mullions
  bar(out, fFront, -BAY_HW, BAY_Y1 - 0.1, BAY_HW, BAY_Y1 - 0.1, 0.25, TIMBER)
  const fw = fFront + 0.06
  for (let i = 0; i < 20; i++) {                                                                    // the wheel: rim
    const a0 = (i / 20) * Math.PI * 2, a1 = ((i + 1) / 20) * Math.PI * 2
    bar(out, fw, Math.cos(a0) * WHEEL_R, WHEEL_Y + Math.sin(a0) * WHEEL_R, Math.cos(a1) * WHEEL_R, WHEEL_Y + Math.sin(a1) * WHEEL_R, 0.22, GOLD)
  }
  for (let i = 0; i < WHEEL_SPOKES; i++) {                                                          // spokes, hub, knobs
    const a = (i / WHEEL_SPOKES) * Math.PI * 2, c = Math.cos(a), s = Math.sin(a)
    bar(out, fw, c * 0.3, WHEEL_Y + s * 0.3, c * WHEEL_R, WHEEL_Y + s * WHEEL_R, 0.1, GOLD)
    bar(out, fw, c * (WHEEL_R + 0.05), WHEEL_Y + s * (WHEEL_R + 0.05), c * (WHEEL_R + 0.3), WHEEL_Y + s * (WHEEL_R + 0.3), 0.18, GOLD)
  }
  bar(out, fw + 0.01, -0.35, WHEEL_Y, 0.35, WHEEL_Y, 0.7, RED)
  for (const sd of [1, -1]) for (const [a, b] of LOWER_PANEL) {                                     // red-framed white panels
    onBow(out, sd * a - 0.12, sd * b + 0.12, 0.45, 2.75, 0.07, RED)
    onBow(out, sd * a, sd * b, 0.6, 2.6, 0.1, WHITE, surfaceTag('stucco'))
  }
  // posts out on the bow, a ring beam on them and a rail half-way
  const postPts: [number, number][] = []
  for (let i = 0; i < POSTS; i++) {
    const th = Math.PI / 2 * POST_ARC * (1 - (2 * i) / (POSTS - 1))
    const c = Math.cos(th), s = Math.sin(th), e = 2 / BOW_N, a = HW + POST_OUT, b = BOW_DEPTH + POST_OUT
    postPts.push([F_BOW + b * Math.pow(Math.abs(c), e), a * Math.sign(s) * Math.pow(Math.abs(s), e)])
  }
  for (const [F, L] of postPts) box(out, -L, y + yW / 2, -F, POST_W, yW / 2, POST_W, POST, 0)
  for (let i = 0; i + 1 < postPts.length; i++) {
    const [F0, L0] = postPts[i], [F1, L1] = postPts[i + 1], want = P((F0 + F1) / 2 - F_BOW, (L0 + L1) / 2, 0)
    for (const [ya, yb] of [[yW - BEAM_H, yW], [RAIL_Y - 0.12, RAIL_Y + 0.12]]) {
      quadN(out, [P(F0, L0, y + ya), P(F1, L1, y + ya), P(F1, L1, y + yb), P(F0, L0, y + yb)], want, TIMBER)
      quadN(out, [P(F0, L0, y + ya), P(F1, L1, y + ya), P(F1, L1, y + yb), P(F0, L0, y + yb)], [-want[0], 0, -want[2]], TIMBER)
    }
  }
  // the red gate: two posts and a lintel with upturned ends, out in front of the door
  const fg = bowF(0, 0) + GATE_OUT
  for (const sd of [1, -1]) box(out, -sd * GATE_HW, y + GATE_H / 2, -fg, 0.17, GATE_H / 2, 0.17, RED, 0)
  block(out, -GATE_HW - 0.7, GATE_HW + 0.7, -fg - 0.22, -fg + 0.22, y + GATE_H - 0.1, y + GATE_H + 0.3, RED)
  block(out, -GATE_HW - 0.3, GATE_HW + 0.3, -fg - 0.15, -fg + 0.15, y + GATE_H - 0.75, y + GATE_H - 0.5, RED)
  for (const sd of [1, -1]) block(out, sd * (GATE_HW + 0.45) - 0.25, sd * (GATE_HW + 0.45) + 0.25, -fg - 0.22, -fg + 0.22,
    y + GATE_H + 0.3, y + GATE_H + 0.55, RED)
  block(out, -GATE_HW, GATE_HW, -bowF(0, 0) - 0.02, -bowF(0, 0) + 0.3, y, y + 2.9, RED)                // the door leaves
}

const STUCCO = surfaceTag('stucco')
/** A white rendered block: tagged stucco so the landmark shader does not dress it as ashlar. */
function wblock(out: MeshBuilder, x0: number, x1: number, z0: number, z1: number, y0: number, y1: number): void {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, WHITE, STUCCO)
}

// Kagyu-Dzong: half length (x), half depth (z), storeys, frieze
const K_HX = 7.5, K_HZ = 5, K_H1 = 4, K_H2 = 8, K_TOP = 10.5, K_EAVE = 0.9
const STUPA_X = -K_HX - 5, STUPA_H = 7

export function kagyuDzong(out: MeshBuilder, fit: Fit): void {
  const y = fit.grade ?? 0
  wblock(out, -K_HX, K_HX, -K_HZ, K_HZ, y, y + K_H2)
  for (const [yy, d] of [[K_H1, 0.6], [K_H2, K_EAVE]] as const) {          // painted eave bands
    block(out, -K_HX - d, K_HX + d, -K_HZ - d, K_HZ + d, y + yy - 0.5, y + yy, RED)
    block(out, -K_HX - d, K_HX + d, -K_HZ - d, K_HZ + d, y + yy, y + yy + 0.3, BLUE)
  }
  block(out, -K_HX + 2.5, K_HX - 2.5, -K_HZ + 1, K_HZ - 1, y + K_H2 + 0.3, y + K_TOP - 0.6, RED)   // top storey
  block(out, -K_HX + 2, K_HX - 2, -K_HZ + 0.5, K_HZ - 0.5, y + K_TOP - 0.6, y + K_TOP, GOLD)
  block(out, -3.5, 3.5, -K_HZ - 0.05, -K_HZ, y + K_H1 + 0.8, y + K_H2 - 1, GLASS)          // the upper window band
  block(out, -1.2, 1.2, -K_HZ - 0.05, -K_HZ, y, y + 2.8, RED)                              // the door
  for (const x of [-4.5, -2, 2, 4.5]) prism(out, x, -K_HZ - 1.5, y + 0.6, y + K_H1 - 0.5, 0.3, 8, RED)
  block(out, -5.2, 5.2, -K_HZ - 2.2, -K_HZ, y + K_H1 - 0.5, y + K_H1, RED)                 // porch lintel
  wblock(out, -5.5, 5.5, -K_HZ - 3, -K_HZ, y, y + 0.6)                                // steps
  prism(out, 0, 0, y + K_TOP, y + K_TOP + 1.2, 0.6, 12, GOLD)                              // the dharma wheel
  // the stupa: stepped base, dome, spire, gilt finial
  wblock(out, STUPA_X - 2, STUPA_X + 2, -2, 2, y, y + 1.2)
  wblock(out, STUPA_X - 1.5, STUPA_X + 1.5, -1.5, 1.5, y + 1.2, y + 2.2)
  prism(out, STUPA_X, 0, y + 2.2, y + 3.8, 1.4, 12, WHITE, STUCCO, 1.2)
  prism(out, STUPA_X, 0, y + 3.8, y + STUPA_H - 1, 0.5, 8, WHITE, STUCCO, 0.2)
  prism(out, STUPA_X, 0, y + STUPA_H - 1, y + STUPA_H, 0.25, 8, GOLD, undefined, 0.05)
}
