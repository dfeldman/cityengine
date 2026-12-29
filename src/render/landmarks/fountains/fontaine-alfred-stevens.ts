/**
 * The FONTAINE ALFRED STEVENS, Paris 18e (OSM node 8878311069), at the dead end of the Passage Alfred-Stevens: a WALL
 * fountain. A pale screen wall with a cornice, a dusty-pink panel either side of centre, a raised round-arched
 * aedicule in the middle with a segmental crown and a cartouche, and in front of its niche a stepped stone block with a
 * mask, standing in a low oval basin.
 *
 * Local frame: x along the wall, y = 0 the paving, z through it. The wall is centred on z = 0; its FRONT (the basin
 * side) faces local −z, so a manifest `front` turns −z toward the passage.
 */
import type { MeshBuilder } from '../../buildings.ts'
import type { Fit } from '../fit.ts'
import { box, FIXED, type Rgb } from '../../models.ts'

// ---- tunables (metres)
/** screen wall: full width, thickness, height */
const WALL_W = 10
const WALL_T = 0.6
const WALL_H = 5
/** warmer ochre plinth band under the panels */
const BAND_H = 1.4
const BAND_PROUD = 0.04
/** cornice band: base height, depth, proud of the wall face */
const CORNICE_Y = 4.2
const CORNICE_H = 0.3
const CORNICE_PROUD = 0.22
/** pink panels: centre x (each side), width, bottom, height */
const PANEL_CX = 3.1
const PANEL_W = 2.4
const PANEL_Y0 = 1.4
const PANEL_H = 2.0
/** pilasters beside the panels: width, proud of the wall face, top */
const PIL_W = 0.3
const PIL_PROUD = 0.08
const PIL_TOP = CORNICE_Y
/** aedicule: width, proud of the wall face, pilaster height (entablature top), entablature depth */
const AED_W = 3.2
const AED_PROUD = 0.2
const AED_H = 6.4
const AED_PIL_W = 0.32
const AED_PIL_PROUD = 0.08
const ENTAB_H = 0.4
const ENTAB_PROUD = 0.14
/** crown: segmental rise above AED_H, and cartouche finial height */
const CROWN_RISE = 0.6
const CROWN_STEPS = 12
const CARTOUCHE_W = 0.5
const CARTOUCHE_H = 0.4
/** round-arched niche: half-width, bottom, spring line; archivolt surround width */
const NICHE_R = 1.0
const NICHE_Y0 = 1.5
const NICHE_SPRING = 4.5
const ARCHIVOLT = 0.14
const ARCH_STEPS = 14
/** plaque near the top of the niche: half-width, half-height, centre height */
const PLAQUE_HW = 0.22
const PLAQUE_HH = 0.12
const PLAQUE_Y = 5.1
/** fountain block: base half-width, step heights, depth (half) of base and upper step, total height */
const BLOCK_HW = 0.6
const BLOCK_HZ = 0.32
const BLOCK_Y0 = 0.25
const BLOCK_STEP1 = 0.95
const BLOCK_STEP2 = 1.5
const BLOCK_CAP = 1.66
const BLOCK_TOP = 1.8
const MASK_Y = 1.15
const MASK_HW = 0.16
const MASK_HH = 0.2
/** oval basin: outer semi-axes (x, z), rim width, rim height, water drop below rim, floor height, sides */
const BASIN_A = 1.3
const BASIN_B = 0.7
const RIM_W = 0.16
const RIM_H = 0.5
const WATER_DROP = 0.09
const FLOOR_H = 0.2
const BASIN_SIDES = 32
/** basin centre z (its back kisses the aedicule face) */
const BASIN_BACK_GAP = 0.02

const CREAM: Rgb = [0.86, 0.83, 0.74]
const CREAM_LIGHT: Rgb = [0.9, 0.88, 0.8]
const INFILL: Rgb = [0.84, 0.8, 0.68]
const OCHRE: Rgb = [0.74, 0.62, 0.38]
const PINK: Rgb = [0.78, 0.55, 0.52]
const STONE: Rgb = [0.72, 0.69, 0.62]
const STONE_DARK: Rgb = [0.5, 0.48, 0.43]
const WATER_FLOOR: Rgb = [0.38, 0.4, 0.36]

type V3 = [number, number, number]
const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

/** a front-facing (−z) slice between x0 and x1, from yb up to a curved top: y(x) */
function frontStrips(out: MeshBuilder, x0: number, x1: number, n: number, z: number, yb: number,
                     top: (x: number) => number, colour: Rgb): void {
  for (let i = 0; i < n; i++) {
    const a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n
    out.quad([[b, yb, z], [a, yb, z], [a, top(a), z], [b, top(b), z]], [0, 0, -1], UV, colour, FIXED)
  }
}

/** a curved-topped extrusion between zf (front) and zb (back): front face and the curved top */
function archSlab(out: MeshBuilder, x0: number, x1: number, n: number, zf: number, zb: number, yb: number,
                  top: (x: number) => number, colour: Rgb, topColour: Rgb): void {
  frontStrips(out, x0, x1, n, zf, yb, top, colour)
  for (let i = 0; i < n; i++) {
    const a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n
    const ya = top(a), yb2 = top(b)
    const nx = -(yb2 - ya), ny = b - a
    const l = Math.hypot(nx, ny) || 1
    out.quad([[a, ya, zb], [b, yb2, zb], [b, yb2, zf], [a, ya, zf]], [nx / l, ny / l, 0] as V3, UV, topColour, FIXED)
  }
}

function ellipsePt(cx: number, cz: number, A: number, B: number, a: number): [number, number] {
  return [cx + Math.sin(a) * A, cz + Math.cos(a) * B]
}

export function fontaineAlfredStevens(out: MeshBuilder, _fit?: Fit): void {
  const zf = -WALL_T / 2 // wall front face
  const zb = WALL_T / 2

  // ---- the screen wall, the ochre band, the cornice
  box(out, 0, WALL_H / 2, 0, WALL_W / 2, WALL_H / 2, WALL_T / 2, CREAM, FIXED)
  box(out, 0, BAND_H / 2, zf - BAND_PROUD / 2, WALL_W / 2, BAND_H / 2, BAND_PROUD / 2, OCHRE, FIXED)
  const sideHalf = WALL_W / 2
  const aedHalf = AED_W / 2
  const corniceHalf = (sideHalf - aedHalf) / 2
  for (const s of [-1, 1]) {
    box(out, s * (aedHalf + corniceHalf), CORNICE_Y + CORNICE_H / 2, zf - CORNICE_PROUD / 2 + 0.0,
      corniceHalf, CORNICE_H / 2, CORNICE_PROUD / 2 + WALL_T / 2, CREAM_LIGHT)
    // small shadow line under the cornice
    box(out, s * (aedHalf + corniceHalf), CORNICE_Y - 0.04, zf - CORNICE_PROUD * 0.4, corniceHalf, 0.04,
      CORNICE_PROUD * 0.4, STONE_DARK)
  }

  // ---- each side: recessed pink panel framed by plain pilasters
  for (const s of [-1, 1]) {
    box(out, s * PANEL_CX, PANEL_Y0 + PANEL_H / 2, zf - 0.01, PANEL_W / 2, PANEL_H / 2, 0.01, PINK, FIXED)
    for (const e of [-1, 1]) {
      const px = s * PANEL_CX + e * (PANEL_W / 2 + PIL_W / 2)
      const h = PIL_TOP - BAND_H
      box(out, px, BAND_H + h / 2, zf - PIL_PROUD / 2, PIL_W / 2, h / 2, PIL_PROUD / 2, CREAM_LIGHT, FIXED)
    }
    // sill and head moulding of the panel
    box(out, s * PANEL_CX, PANEL_Y0 - 0.05, zf - 0.04, PANEL_W / 2 + 0.05, 0.05, 0.04, CREAM_LIGHT, FIXED)
    box(out, s * PANEL_CX, PANEL_Y0 + PANEL_H + 0.05, zf - 0.04, PANEL_W / 2 + 0.05, 0.05, 0.04, CREAM_LIGHT, FIXED)
  }

  // ---- the central aedicule
  const azf = zf - AED_PROUD
  box(out, 0, AED_H / 2, (azf + zb) / 2, aedHalf, AED_H / 2, (zb - azf) / 2, CREAM, FIXED)
  for (const s of [-1, 1]) {
    box(out, s * (aedHalf - AED_PIL_W / 2), (AED_H - ENTAB_H) / 2, azf - AED_PIL_PROUD / 2, AED_PIL_W / 2,
      (AED_H - ENTAB_H) / 2, AED_PIL_PROUD / 2, CREAM_LIGHT)
  }
  // entablature
  box(out, 0, AED_H - ENTAB_H / 2, azf - ENTAB_PROUD / 2, aedHalf + 0.06, ENTAB_H / 2, ENTAB_PROUD / 2, CREAM_LIGHT, FIXED)
  // segmental crown, curved top
  const chord = aedHalf + 0.06
  const crownTop = (x: number): number => AED_H + CROWN_RISE * (1 - (x / chord) ** 2)
  archSlab(out, -chord, chord, CROWN_STEPS, azf - 0.06, zb, AED_H, crownTop, CREAM_LIGHT, STONE)
  // cartouche finial: scroll block with a darker boss
  const cy = AED_H + CROWN_RISE
  box(out, 0, cy + CARTOUCHE_H / 2, azf - 0.06, CARTOUCHE_W / 2, CARTOUCHE_H / 2, 0.1, STONE, FIXED)
  box(out, 0, cy + CARTOUCHE_H * 0.55, azf - 0.18, CARTOUCHE_W * 0.22, CARTOUCHE_H * 0.22, 0.04, STONE_DARK, FIXED)
  box(out, 0, cy + CARTOUCHE_H + 0.05, azf - 0.06, CARTOUCHE_W * 0.3, 0.05, 0.08, STONE, FIXED)

  // ---- round-arched blind niche
  const nz = azf - 0.012
  const archTop = (r: number) => (x: number): number => NICHE_SPRING + Math.sqrt(Math.max(0, r * r - x * x))
  const rOut = NICHE_R + ARCHIVOLT
  frontStrips(out, -rOut, rOut, ARCH_STEPS * 2, nz, NICHE_Y0 - ARCHIVOLT, archTop(rOut), CREAM_LIGHT)
  frontStrips(out, -NICHE_R, NICHE_R, ARCH_STEPS * 2, nz - 0.012, NICHE_Y0, archTop(NICHE_R), INFILL)
  // plaque
  box(out, 0, PLAQUE_Y, nz - 0.03, PLAQUE_HW, PLAQUE_HH, 0.015, STONE, FIXED)

  // ---- fountain block, then the oval basin around its foot
  const bcz = azf - BLOCK_HZ - BASIN_BACK_GAP - 0.08
  const bz = azf - BLOCK_HZ
  box(out, 0, (BLOCK_Y0 + BLOCK_STEP1) / 2, bz, BLOCK_HW, (BLOCK_STEP1 - BLOCK_Y0) / 2, BLOCK_HZ, STONE, FIXED)
  box(out, 0, (BLOCK_STEP1 + BLOCK_STEP2) / 2, bz, BLOCK_HW * 0.75, (BLOCK_STEP2 - BLOCK_STEP1) / 2, BLOCK_HZ * 0.8, STONE, FIXED)
  box(out, 0, (BLOCK_STEP2 + BLOCK_CAP) / 2, bz, BLOCK_HW * 0.92, (BLOCK_CAP - BLOCK_STEP2) / 2, BLOCK_HZ * 0.95, CREAM_LIGHT, FIXED)
  box(out, 0, (BLOCK_CAP + BLOCK_TOP) / 2, bz, BLOCK_HW * 0.4, (BLOCK_TOP - BLOCK_CAP) / 2, BLOCK_HZ * 0.5, STONE, FIXED)
  // carved mask face with eyes and mouth
  const mz = bz - BLOCK_HZ * 0.8 - 0.02
  box(out, 0, MASK_Y, mz, MASK_HW, MASK_HH, 0.03, STONE_DARK, FIXED)
  for (const e of [-1, 1]) box(out, e * MASK_HW * 0.45, MASK_Y + MASK_HH * 0.3, mz - 0.03, 0.03, 0.025, 0.012, CREAM_LIGHT, FIXED)
  box(out, 0, MASK_Y - MASK_HH * 0.4, mz - 0.03, MASK_HW * 0.4, 0.03, 0.012, CREAM_LIGHT, FIXED)

  // basin: outer wall, inner wall, rim top, floor
  const cz = azf - BASIN_B - BASIN_BACK_GAP
  void bcz
  const Ai = BASIN_A - RIM_W, Bi = BASIN_B - RIM_W
  for (let i = 0; i < BASIN_SIDES; i++) {
    const a0 = (i / BASIN_SIDES) * Math.PI * 2, a1 = ((i + 1) / BASIN_SIDES) * Math.PI * 2, am = (a0 + a1) / 2
    const o0 = ellipsePt(0, cz, BASIN_A, BASIN_B, a0), o1 = ellipsePt(0, cz, BASIN_A, BASIN_B, a1)
    const i0 = ellipsePt(0, cz, Ai, Bi, a0), i1 = ellipsePt(0, cz, Ai, Bi, a1)
    out.quad([[o0[0], 0, o0[1]], [o1[0], 0, o1[1]], [o1[0], RIM_H, o1[1]], [o0[0], RIM_H, o0[1]]],
      [Math.sin(am) / BASIN_A, 0, Math.cos(am) / BASIN_B] as V3, UV, STONE, FIXED)
    out.quad([[i1[0], FLOOR_H, i1[1]], [i0[0], FLOOR_H, i0[1]], [i0[0], RIM_H, i0[1]], [i1[0], RIM_H, i1[1]]],
      [-Math.sin(am) / BASIN_A, 0, -Math.cos(am) / BASIN_B] as V3, UV, STONE_DARK, FIXED)
    out.quad([[o0[0], RIM_H, o0[1]], [o1[0], RIM_H, o1[1]], [i1[0], RIM_H, i1[1]], [i0[0], RIM_H, i0[1]]],
      [0, 1, 0], UV, CREAM_LIGHT, FIXED)
    // floor wedge towards the centre
    out.quad([[i0[0], FLOOR_H, i0[1]], [i1[0], FLOOR_H, i1[1]], [0, FLOOR_H, cz], [0, FLOOR_H, cz]],
      [0, 1, 0], UV, WATER_FLOOR, FIXED)
  }

  // water just below the rim
  const ring = Array.from({ length: BASIN_SIDES }, (_, i) => {
    const p = ellipsePt(0, cz, Ai, Bi, (i / BASIN_SIDES) * Math.PI * 2)
    return { x: p[0], z: p[1] }
  })
  out.water.push({ kind: 'pool', ring, y: RIM_H - WATER_DROP })
}
