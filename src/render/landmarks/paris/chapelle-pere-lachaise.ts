/**
 * ───────────── Chapelle du Père-Lachaise, "Chapelle de l'Est" (way/70148655, Q2957470) ─────────────
 * Étienne-Hippolyte Godde, 1823, at the top of the cemetery's main axis, above Bartholomé's Monument aux morts.
 * References (docs/landmarks/refs/worship/chapelle-pl-*.jpg): Commons 'Chapelle Est Cimetière Père Lachaise - Paris XX
 * (FR75) - 2024-08-18 - 1.jpg', 'Père-Lachaise - Chapelle 02.jpg', 'Pere Lachaise Chapels.jpg', and Godde's own sheet
 * 'Godde - Chapelle du Père-Lachaise - plan.jpg' (elevation, section, plan).
 *
 * A plain limestone box, twice as long as it is wide (OSM 11 × 20.5 m), on a low plinth: a pilaster at each corner
 * carrying a full entablature round all four sides (architrave, a frieze of sunk panels, a dentilled cornice), a low
 * pediment on the front with a cross on its apex, one tall bronze-green door under a corniced head, three steps, and
 * a grey gabled roof behind. No windows: the section shows it lit from above.
 * Heights from IGN's LiDAR HD surface model (tools/ign-mns.ts): the roof reads 12–14 m over the ground, ridge ~14 m.
 * The front faces WSW (bearing 242), down the main axis to the Porte principale: the manifest's `front` turns local −z there.
 */
import type { MeshBuilder } from '../../buildings.ts'
import { hex } from '../kit.ts'
import { prism } from '../../models.ts'
import { surfaceTag } from '../../cartoon-material.ts'
import type { Fit } from '../fit.ts'

/** one temple-fronted stone box: the chapel, and (smaller, other tops) the cemetery's mapped mausoleums */
interface TempleP {
  FRONT: [number, number]; PLINTH: number; PLINTH_OUT: number; WALL: number; PIL_W: number; PIL_OUT: number
  ARCH: number; FRIEZE: number; PANELS: number; CORNICE: number; CORN_OUT: number; DENTIL: number
  PED_RISE: number; RAKE: number; ROOF_OUT: number; DOOR_W: number; DOOR_H: number; DOOR_FRAME: number
  HEAD_H: number; HEAD_OUT: number; STEPS: number; RISER: number; TREAD: number; STEP_W: number
  CROSS_H: number; CROSS_ARM: number; CROSS_T: number
  /** 'pediment' (a gabled roof behind it) or 'attic' (a flat top behind a plain attic of ATTIC metres, a raised middle) */
  TOP: 'pediment' | 'attic'; ATTIC: number
  /** a round-headed door; COLS free-standing columns of COL_R across the front (in pairs at each side), 0 for pilasters only */
  ARCHED: boolean; COLS: number; COL_R: number
  /** front on a SHORT end (the one best facing FRONT): for footprints placed with no bearing, whose long axis is local x */
  SHORT_FRONT?: boolean
}
const CHAPEL: TempleP = {
  FRONT: [0, -1], // local −z: the manifest's front (242°) turns it WSW
  PLINTH: 0.7, // the plinth's height, and how far it stands proud
  PLINTH_OUT: 0.12,
  WALL: 9.0, // plinth top to the architrave's foot
  PIL_W: 1.0, // corner pilaster width, and its projection
  PIL_OUT: 0.14,
  ARCH: 0.55, // architrave
  FRIEZE: 0.95, // frieze (sunk panels)
  PANELS: 5, // panels across the front frieze (the sides get theirs at the same pitch)
  CORNICE: 0.5, // cornice height, and its projection
  CORN_OUT: 0.45,
  DENTIL: 0.16, // the dentil course under the cornice
  PED_RISE: 2.5, // the pediment's rise over its half-width (Godde's elevation: a low Greek pediment)
  RAKE: 0.42, // the raking cornice's depth (across the slope) and projection
  ROOF_OUT: 0.25, // the roof's overhang past the cornice at the sides and rear
  DOOR_W: 2.5, // the door's opening
  DOOR_H: 5.4,
  DOOR_FRAME: 0.32, // its stone frame
  HEAD_H: 0.45, // the corniced head over the door, and its projection
  HEAD_OUT: 0.35,
  STEPS: 3,
  RISER: 0.17,
  TREAD: 0.42,
  STEP_W: 6.2, // the flight's width
  CROSS_H: 1.9, // the cross on the apex (a stone acroterion block under it)
  CROSS_ARM: 0.95,
  CROSS_T: 0.16,
  TOP: 'pediment', ATTIC: 0, ARCHED: false, COLS: 0, COL_R: 0,
}

/*
 * The tomb of Adolphe Thiers (way/156649519, Alfred Aldrophe, 1887), beside the chapel and in every photograph of it
 * (chapelle-pl-1/3.jpg): a big limestone mausoleum, paired Corinthian columns at each side of a round-headed bronze
 * door, a full entablature breaking forward over them, a plain attic with a raised middle. LiDAR: 12–15 m.
 */
const THIERS: TempleP = {
  ...CHAPEL, PLINTH: 1.2, PLINTH_OUT: 0.15, WALL: 6.6, PIL_W: 1.1, ARCH: 0.6, FRIEZE: 0.8, PANELS: 0, CORNICE: 0.6, CORN_OUT: 0.5,
  DENTIL: 0.18, DOOR_W: 3.0, DOOR_H: 5.6, DOOR_FRAME: 0.4, HEAD_H: 0, STEPS: 4, RISER: 0.2, TREAD: 0.4, STEP_W: 6,
  CROSS_H: 0, TOP: 'attic', ATTIC: 1.8, ARCHED: true, COLS: 4, COL_R: 0.38,
}
/*
 * The cemetery's other MAPPED mausoleums (historic=tomb buildings, most of them family chapels the 2024 import drew as
 * building=service): a small temple-fronted chapel, as the cemetery's own instanced 'chapel' plots but on its footprint.
 * Fronted on a short end: OSM gives no bearing, and an unnamed way has no baked frontage until a rebake.
 */
const TOMB: TempleP = {
  ...CHAPEL, PLINTH: 0.35, PLINTH_OUT: 0.08, WALL: 2.6, PIL_W: 0.4, PIL_OUT: 0.06, ARCH: 0.22, FRIEZE: 0.3, PANELS: 0,
  CORNICE: 0.22, CORN_OUT: 0.18, DENTIL: 0.06, PED_RISE: 0.9, RAKE: 0.18, ROOF_OUT: 0.08, DOOR_W: 1.0, DOOR_H: 2.1,
  DOOR_FRAME: 0.15, HEAD_H: 0.15, HEAD_OUT: 0.12, STEPS: 1, RISER: 0.15, TREAD: 0.35, STEP_W: 1.6, CROSS_H: 0.8,
  CROSS_ARM: 0.45, CROSS_T: 0.08, SHORT_FRONT: true,
}

export function chapellePereLachaise(out: MeshBuilder, fit: Fit): void { temple(out, fit, CHAPEL) }
export function tombeThiers(out: MeshBuilder, fit: Fit): void { temple(out, fit, THIERS) }
export function mausoleePereLachaise(out: MeshBuilder, fit: Fit): void { temple(out, fit, TOMB) }

function temple(out: MeshBuilder, fit: Fit, P: TempleP): void {
  const lime = hex('#ddd3bc'), limeL = hex('#e8dfca'), limeD = hex('#c4baa2'), plinthC = hex('#bdb39d'),
    roofC = hex('#7b8085'), door = hex('#33433c'), doorD = hex('#26312c'), iron = hex('#2e2f31'), step = hex('#c8bfa9')
  const ASH = surfaceTag('ashlar'), STU = surfaceTag('stucco'), MET = surfaceTag('metal'), TIL = surfaceTag('tile')
  type V3 = [number, number, number]
  const r0 = fit.ring ?? [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }]
  let area = 0
  for (let i = 0; i < r0.length; i++) { const p = r0[i]!, q = r0[(i + 1) % r0.length]!; area += p.x * q.z - q.x * p.z }
  const ring = area < 0 ? [...r0].reverse() : r0
  const n = ring.length
  // the front: the edge whose outward normal best matches P.FRONT, weighted by length (as the crematorium's)
  const fl = Math.hypot(P.FRONT[0], P.FRONT[1])
  let fi = 0, fb = -Infinity, longest = 0
  for (let i = 0; i < n; i++) longest = Math.max(longest, Math.hypot(ring[(i + 1) % n]!.x - ring[i]!.x, ring[(i + 1) % n]!.z - ring[i]!.z))
  for (let i = 0; i < n; i++) {
    const p = ring[i]!, q = ring[(i + 1) % n]!, L = Math.hypot(q.x - p.x, q.z - p.z) || 1
    const dot = ((q.z - p.z) * P.FRONT[0] - (q.x - p.x) * P.FRONT[1]) / (L * fl)
    const s = P.SHORT_FRONT ? (L < longest * 0.8 ? 10 + dot : dot - 10) : dot > 0.5 ? L * dot : -1
    if (s > fb) { fb = s; fi = i }
  }
  const pF = ring[fi]!, qF = ring[(fi + 1) % n]!, LF = Math.hypot(qF.x - pF.x, qF.z - pF.z)
  const ex = (qF.x - pF.x) / LF, ez = (qF.z - pF.z) / LF, nx = ez, nz = -ex
  let cx = 0, cz = 0
  for (const p of ring) { cx += p.x / n; cz += p.z / n }
  // the box in the front frame: u along the front about its middle, d outward (front face at d = 0, rear at -D)
  let umin = Infinity, umax = -Infinity, dmin = Infinity
  const mx = (pF.x + qF.x) / 2, mz = (pF.z + qF.z) / 2
  for (const p of ring) {
    const u = (p.x - mx) * ex + (p.z - mz) * ez, d = (p.x - mx) * nx + (p.z - mz) * nz
    umin = Math.min(umin, u); umax = Math.max(umax, u); dmin = Math.min(dmin, d)
  }
  const uc = (umin + umax) / 2, hw = (umax - umin) / 2, D = -dmin
  const W = (u: number, y: number, d: number): V3 => [mx + ex * (u + uc) + nx * d, y, mz + ez * (u + uc) + nz * d]
  const quad = (p: V3[], o: V3, col: V3, tag: number): void => {
    const ux = p[1]![0] - p[0]![0], uy = p[1]![1] - p[0]![1], uz = p[1]![2] - p[0]![2]
    const vx = p[2]![0] - p[0]![0], vy = p[2]![1] - p[0]![1], vz = p[2]![2] - p[0]![2]
    const c: V3 = [uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx]
    const pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? [p[3]!, p[2]!, p[1]!, p[0]!] : p
    out.quad(pts, o, [[0, 0], [1, 0], [1, 1], [0, 1]], col, tag)
  }
  const along: V3 = [ex, 0, ez], outward: V3 = [nx, 0, nz], up: V3 = [0, 1, 0]
  const neg = (v: V3): V3 => [-v[0], -v[1], -v[2]]
  /** an axis-aligned box in the front frame (no bottom) */
  const boxF = (u0: number, u1: number, y0: number, y1: number, d0: number, d1: number, col: V3, tag = STU): void => {
    quad([W(u0, y0, d1), W(u1, y0, d1), W(u1, y1, d1), W(u0, y1, d1)], outward, col, tag)
    quad([W(u0, y0, d0), W(u1, y0, d0), W(u1, y1, d0), W(u0, y1, d0)], neg(outward), col, tag)
    quad([W(u1, y0, d0), W(u1, y0, d1), W(u1, y1, d1), W(u1, y1, d0)], along, col, tag)
    quad([W(u0, y0, d0), W(u0, y0, d1), W(u0, y1, d1), W(u0, y1, d0)], neg(along), col, tag)
    quad([W(u0, y1, d0), W(u1, y1, d0), W(u1, y1, d1), W(u0, y1, d1)], up, col, tag)
  }
  /** a band all round the box, standing `o` proud of the walls */
  const band = (y0: number, y1: number, o: number, col: V3, tag = STU): void => boxF(-hw - o, hw + o, y0, y1, -D - o, o, col, tag)

  const g = Math.max(0, fit.grade ?? 0)             // the front's ground over the base
  const yP = g + P.PLINTH, yW = yP + P.WALL
  const yA = yW + P.ARCH, yF = yA + P.FRIEZE, yE = yF + P.CORNICE   // eaves: the cornice's top
  // plinth and walls
  band(0, yP, P.PLINTH_OUT, plinthC, ASH)
  band(yP, yW, 0, lime, ASH)
  // corner pilasters, on both faces of each corner
  for (const su of [-1, 1]) {
    for (const dd of [0, -D]) {
      const u0 = su < 0 ? -hw - P.PIL_OUT : hw - P.PIL_W, u1 = su < 0 ? -hw + P.PIL_W : hw + P.PIL_OUT
      const d0 = dd === 0 ? -P.PIL_W : -D - P.PIL_OUT, d1 = dd === 0 ? P.PIL_OUT : -D + P.PIL_W
      boxF(u0, u1, yP, yW, d0, d1, limeL, STU)
    }
  }
  // the entablature: architrave, frieze with sunk panels, dentils, cornice
  band(yW, yA, P.PIL_OUT, limeL)
  band(yA, yF, P.PIL_OUT * 0.6, lime)
  const panel = (u0: number, u1: number, d: number, face: V3, side: boolean): void => {
    const y0 = yA + 0.18, y1 = yF - 0.18
    if (side) quad([W(u0, y0, d), W(u0, y1, d), W(u0, y1, d + (u1 - u0)), W(u0, y0, d + (u1 - u0))], face, limeD, STU)
    else quad([W(u0, y0, d), W(u1, y0, d), W(u1, y1, d), W(u0, y1, d)], face, limeD, STU)
  }
  const pitch = (2 * hw) / Math.max(1, P.PANELS), pw = pitch * 0.62
  const fo = P.PIL_OUT * 0.6 + 0.01
  for (let k = 0; k < P.PANELS; k++) {
    const u = -hw + pitch * (k + 0.5)
    panel(u - pw / 2, u + pw / 2, fo, outward, false)
    panel(u - pw / 2, u + pw / 2, -D - fo, neg(outward), false)
  }
  const sideN = P.PANELS > 0 ? Math.max(1, Math.round(D / pitch)) : 0, sp = D / Math.max(1, sideN)
  for (let k = 0; k < sideN; k++) {
    const d = -D + sp * (k + 0.5)
    panel(hw + fo, hw + fo, d - pw / 2, along, true)
    panel(-hw - fo, -hw - fo, d - pw / 2, neg(along), true)
  }
  band(yF, yF + P.DENTIL, P.PIL_OUT + 0.12, limeD)
  band(yF + P.DENTIL, yE, P.CORN_OUT, limeL)
  // free-standing columns across the front, in pairs at each side, the entablature breaking forward over them
  const colD = P.COL_R + 0.3
  if (P.COLS > 0) {
    for (let k = 0; k < P.COLS / 2; k++) {
      for (const s of [-1, 1]) {
        const u = s * (hw - P.PIL_W * 0.5 - k * P.COL_R * 2.8)
        const [x, , z] = W(u, 0, colD)
        boxF(u - P.COL_R * 1.2, u + P.COL_R * 1.2, yP, yP + 0.35, colD - P.COL_R * 1.2, colD + P.COL_R * 1.2, limeL)
        prism(out, x, z, yP + 0.35, yW - 0.45, P.COL_R, 12, lime, STU)
        boxF(u - P.COL_R * 1.25, u + P.COL_R * 1.25, yW - 0.45, yW, colD - P.COL_R * 1.25, colD + P.COL_R * 1.25, limeL)
      }
    }
    boxF(-hw - P.PIL_OUT, hw + P.PIL_OUT, yW, yF, 0, colD + P.COL_R * 1.3, limeL)
    boxF(-hw - P.CORN_OUT, hw + P.CORN_OUT, yF, yE, 0, colD + P.COL_R * 1.3 + P.CORN_OUT - P.PIL_OUT, limeL)
  }
  const ro = P.CORN_OUT + P.ROOF_OUT
  let yR = yE + P.PED_RISE   // the top's highest point: the ridge, or the attic's raised middle
  if (P.TOP === 'attic') {
    // a plain attic over the cornice, a raised block in its middle over the door, flat behind
    const front = P.COLS > 0 ? colD + P.COL_R * 1.3 : 0
    boxF(-hw, hw, yE, yE + P.ATTIC, -D, front * 0.6, lime)
    boxF(-hw, hw, yE + P.ATTIC, yE + P.ATTIC + 0.25, -D - 0.15, front * 0.6 + 0.15, limeL)
    yR = yE + P.ATTIC + 0.25 + P.ATTIC * 0.5
    boxF(-hw * 0.42, hw * 0.42, yE + P.ATTIC + 0.25, yR, -D * 0.6, front * 0.6, lime)
    boxF(-hw * 0.42 - 0.1, hw * 0.42 + 0.1, yR, yR + 0.2, -D * 0.6 - 0.1, front * 0.6 + 0.1, limeL)
    yR += 0.2
  } else {
    // the roof: two slopes along the depth, the ridge on the axis, PED_RISE over the eaves
    const slopeN = (s: number): V3 => { const l = Math.hypot(P.PED_RISE, hw + ro); return [ex * s * P.PED_RISE / l, (hw + ro) / l, ez * s * P.PED_RISE / l] }
    for (const s of [-1, 1]) {
      quad([W(s * (hw + ro), yE, -D - ro), W(s * (hw + ro), yE, 0), W(0, yR, 0), W(0, yR, -D - ro)], slopeN(s), roofC, TIL)
    }
    // the pediment (front) and the rear gable: a triangle in the cornice's plane, the raking cornice along both slopes
    for (const [dPlane, face] of [[P.CORN_OUT * 0.5, outward], [-D - P.CORN_OUT * 0.5, neg(outward)]] as [number, V3][]) {
      const w0 = hw + P.CORN_OUT * 0.5
      quad([W(-w0, yE, dPlane), W(w0, yE, dPlane), W(0, yR, dPlane), W(0, yR, dPlane)], face, lime, STU)
      // the raking cornice: a lit board standing proud of the tympanum along each slope
      const sgn = dPlane > 0 ? 1 : -1, dr = dPlane + sgn * P.RAKE * 0.6
      const t = P.RAKE, k = P.PED_RISE / (hw + ro)
      for (const s of [-1, 1]) {
        const a0 = W(s * (hw + ro), yE, dr), a1 = W(0, yR, dr), b1 = W(0, yR - t, dr), b0 = W(s * (hw + ro - t / k), yE, dr)
        quad([a0, a1, b1, b0], face, limeL, STU)
        // its top, sloping back to the tympanum (the roof meets it)
        quad([a0, a1, W(0, yR, dPlane), W(s * (hw + ro), yE, dPlane)], slopeN(s), limeL, STU)
        // its soffit
        quad([b0, b1, W(0, yR - t, dPlane), W(s * (hw + ro - t / k), yE, dPlane)], neg(slopeN(s)), limeD, STU)
      }
    }
  }
  // the door: a dark bronze leaf pair in a stone frame (round-headed when ARCHED), a corniced head over it
  const dF = 0.02, dw = P.DOOR_W / 2, yS = yP + P.DOOR_H - (P.ARCHED ? dw : 0), dd = 0.1 + dF
  boxF(-dw - P.DOOR_FRAME, dw + P.DOOR_FRAME, yP - 0.02, yP + P.DOOR_H + P.DOOR_FRAME, 0, 0.1, limeL)
  quad([W(-dw, yP, dd), W(dw, yP, dd), W(dw, yS, dd), W(-dw, yS, dd)], outward, door, MET)
  if (P.ARCHED) {
    const N = 8
    for (let i = 0; i < N; i++) {
      const a0 = (Math.PI * i) / N, a1 = (Math.PI * (i + 1)) / N
      quad([W(0, yS, dd), W(dw * Math.cos(a0), yS + dw * Math.sin(a0), dd), W(dw * Math.cos(a1), yS + dw * Math.sin(a1), dd), W(0, yS, dd)], outward, door, MET)
    }
  }
  // the leaves' panels and their meeting stile
  const ph = (yS - yP) / 5.4
  for (const s of [-1, 1]) {
    for (const [y0, y1] of [[0.5, 2.3], [2.7, 5.0]]) {
      const u0 = s < 0 ? -dw + 0.2 * Math.min(1, dw) : 0.12, u1 = s < 0 ? -0.12 : dw - 0.2 * Math.min(1, dw)
      quad([W(u0, yP + y0 * ph, dd + dF), W(u1, yP + y0 * ph, dd + dF), W(u1, yP + y1 * ph, dd + dF), W(u0, yP + y1 * ph, dd + dF)], outward, doorD, MET)
    }
  }
  if (P.HEAD_H > 0) {
    const yH = yP + P.DOOR_H + P.DOOR_FRAME
    boxF(-dw - P.DOOR_FRAME - 0.15, dw + P.DOOR_FRAME + 0.15, yH + 0.15, yH + 0.15 + P.HEAD_H, 0, P.HEAD_OUT, limeL)
    boxF(-dw - P.DOOR_FRAME, dw + P.DOOR_FRAME, yH, yH + 0.15, 0, 0.16, limeD)
  }
  // the steps, down to the front's ground
  for (let k = 0; k < P.STEPS; k++) {
    const y1 = yP - k * P.RISER
    boxF(-P.STEP_W / 2, P.STEP_W / 2, Math.min(g, y1 - P.RISER) - 0.3, y1, 0, P.PLINTH_OUT + P.TREAD * (k + 1) + (P.COLS > 0 ? colD + P.COL_R : 0), step, ASH)
  }
  // the cross on the apex, on a small stone block
  if (P.CROSS_H > 0) {
    const dC = P.TOP === 'attic' ? -D * 0.2 : P.CORN_OUT * 0.5, bs = Math.min(0.35, P.CROSS_ARM * 0.4)
    boxF(-bs, bs, yR - 0.2, yR + bs, dC - bs, dC + bs * 0.7, limeL)
    boxF(-P.CROSS_T / 2, P.CROSS_T / 2, yR + bs, yR + bs + P.CROSS_H, dC - P.CROSS_T / 2, dC + P.CROSS_T / 2, iron, MET)
    const yX = yR + bs + P.CROSS_H * 0.68
    boxF(-P.CROSS_ARM / 2, P.CROSS_ARM / 2, yX, yX + P.CROSS_T, dC - P.CROSS_T / 2, dC + P.CROSS_T / 2, iron, MET)
  }
}
