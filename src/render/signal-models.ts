/**
 * Traffic and pedestrian signals, per region (2026-11-27, owner: "improve the traffic light appearance in sf and
 * Paris … both also often have pedestrian signals").
 *
 * Every model faces +z, at the traffic it stops, and is placed on the near-side kerb so local −x points out over
 * the carriageway (see city.ts 'pads'). A pedestrian head therefore faces −x: across this arm's carriageway, at
 * the people waiting on the far kerb to cross it.
 *
 * All lenses are DARK here; render/lamps.ts lights the one that is on. The lens positions come from `signalLamps`
 * below, worked out from the SAME constants the models use — change a number here and the lit lamp follows.
 *
 * What the photos showed (Commons, Traffic signals in San Francisco / in Paris): SF heads are black, with
 * deep visors, on dark grey steel, either up on a corner post or hung from a mast arm over the road; Paris
 * heads are black too, each lens deep under a long visor, on a slim dark post with the small eye-level
 * repeater. The pedestrian heads follow the two standards: the US countdown box (an orange hand or a white
 * walking figure on one half, the seconds left on the other) and the French R12 (two round lenses, a red
 * standing figure over a green walking one).
 */
import type { MeshBuilder } from './buildings.ts'
import { box, disc, FIXED, prism, type Rgb } from './models.ts'

type V3 = [number, number, number]

// ---- tunables ----
/** the vehicle head: lens pitch, lens radius, how far the lens face stands in front of the head's centre */
export const LENS_DY = 0.29
export const LENS_R = 0.1
export const LENS_Z = 0.121
/** visor (hood) depth over each lens, and how far round it comes down the sides (0..1 of the lens) */
export const VISOR_DEPTH = 0.2
export const VISOR_WRAP = 0.75

/** SF: an arm narrower than this (half-width, m) gets a corner post, wider a mast arm out over the lanes */
export const SF_MAST_MIN_HALF = 5.5
export const SF_POLE: Rgb = [0.3, 0.31, 0.32]
export const SF_HEAD: Rgb = [0.07, 0.075, 0.08]
/** backplate behind a mast-arm head, and its retroreflective border (null: none) */
export const SF_BACKPLATE: Rgb = [0.05, 0.05, 0.055]
export const SF_BORDER: Rgb | null = [0.85, 0.72, 0.18]
export const SF_POST_HEIGHT = 3.7
export const SF_POST_HEAD_Y = 3.15
/** the mast pole's own head, on the pole facing the traffic, under the arm */
export const SF_MAST_POLE_HEAD_Y = 3.3
/** the US pedestrian countdown box, on the pole */
export const US_PED_Y = 2.55
export const US_PED_HALF = 0.2

export const PARIS_POST: Rgb = [0.15, 0.17, 0.16]
export const PARIS_HEAD: Rgb = [0.06, 0.065, 0.07]
export const PARIS_HEAD_Y = 2.6
export const PARIS_HEAD_SCALE = 0.8
export const PARIS_REPEATER: V3 = [0.14, 1.55, 0.05]
export const PARIS_REPEATER_SCALE = 0.35
/** the French R12 pedestrian head: centre height, lens pitch and radius */
export const FR_PED_Y = 2.0
export const FR_PED_DY = 0.13
export const FR_PED_R = 0.085

/** A builder that turns everything given it by `a` radians about y and moves it to (x, z) — for heads not facing +z. */
function turned(out: MeshBuilder, x: number, y: number, z: number, a: number): MeshBuilder {
  const c = Math.cos(a), s = Math.sin(a)
  const T = (p: V3): V3 => [x + p[0] * c + p[2] * s, y + p[1], z - p[0] * s + p[2] * c]
  return {
    quad: (p: V3[], n: V3, uv: [number, number][], tint: Rgb, kind: number) =>
      out.quad(p.map(T), [n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c], uv, tint, kind),
  } as unknown as MeshBuilder
}
/** the same turn for one point, for the lamp positions */
const turn = (x: number, z: number, a: number, p: V3): V3 =>
  [x + p[0] * Math.cos(a) + p[2] * Math.sin(a), p[1], z - p[0] * Math.sin(a) + p[2] * Math.cos(a)]
/** a pedestrian head faces −x in the model's frame */
const ACROSS = -Math.PI / 2

/** A three-lens vehicle head facing +z: housing, optional backplate (and border), each lens under a deep visor. */
function vehicleHead(out: MeshBuilder, x: number, y: number, z: number, housing: Rgb, s = 1,
                     backplate: Rgb | null = null, border: Rgb | null = null): void {
  box(out, x, y, z, 0.15 * s, 0.46 * s, 0.12 * s, housing, FIXED)
  if (backplate) {
    box(out, x, y, z - 0.13 * s, 0.27 * s, 0.57 * s, 0.008, backplate, FIXED)
    if (border) {
      for (const sy of [-1, 1]) box(out, x, y + sy * 0.55 * s, z - 0.12 * s, 0.27 * s, 0.022 * s, 0.004, border, FIXED)
      for (const sx of [-1, 1]) box(out, x + sx * 0.25 * s, y, z - 0.12 * s, 0.022 * s, 0.57 * s, 0.004, border, FIXED)
    }
  }
  const dark: Rgb[] = [[0.2, 0.04, 0.035], [0.22, 0.15, 0.035], [0.035, 0.17, 0.07]]
  ;[LENS_DY, 0, -LENS_DY].forEach((dy, i) => {
    const ly = y + dy * s
    disc(out, x, ly, z + LENS_Z * s, LENS_R * s, dark[i], FIXED, 12)
    visor(out, x, ly, z + LENS_Z * s, LENS_R * 1.15 * s, VISOR_DEPTH * s, housing)
  })
}

/** A visor over a round lens facing +z: a roof and two cheeks that come part way down, standing out `depth`. */
function visor(out: MeshBuilder, x: number, y: number, z: number, r: number, depth: number, c: Rgb): void {
  const t = 0.008
  box(out, x, y + r, z + depth / 2, r, t, depth / 2, c, FIXED)
  const h = r * VISOR_WRAP
  for (const sx of [-1, 1]) box(out, x + sx * r, y + r - h / 2, z + depth / 2 * 0.8, t, h / 2, depth / 2 * 0.8, c, FIXED)
}

/** The lens centres of a vehicle head built by `vehicleHead(x, y, z, …, s)`, red first, just in front of the lens. */
function vehicleLamps(x: number, y: number, z: number, s: number): Lamp {
  return { kind: 'traffic', scale: s, facing: 0, at: [LENS_DY, 0, -LENS_DY].map((dy) => [x, y + dy * s, z + LENS_Z * s + 0.006]) as V3[] }
}

/**
 * The US pedestrian signal: a 16-inch box, facing +z in its own frame, its left half the symbol (hand / walking
 * figure, lit live), its right the countdown, under a shallow visor. Returns where the two cells are.
 */
function usPedHead(out: MeshBuilder, housing: Rgb): void {
  const h = US_PED_HALF
  box(out, 0, 0, 0, h * 1.05, h, 0.09, housing, FIXED)
  // the two dark cells
  const cell: Rgb = [0.03, 0.03, 0.03]
  for (const sx of [-1, 1]) box(out, sx * h * 0.5, 0, 0.091, h * 0.45, h * 0.8, 0.002, cell, FIXED)
  // the visor: roof and cheeks
  box(out, 0, h + 0.005, 0.15, h * 1.05, 0.006, 0.06, housing, FIXED)
  for (const sx of [-1, 1]) box(out, sx * h * 1.05, h * 0.4, 0.15, 0.006, h * 0.6, 0.06, housing, FIXED)
}
const usPedLamps = (x: number, y: number, z: number): Lamp => {
  const h = US_PED_HALF
  // stop and walk share the symbol cell; the third is the countdown
  const cells: V3[] = [[-h * 0.5, 0, 0.098], [-h * 0.5, 0, 0.098], [h * 0.5, 0, 0.098]]
  return { kind: 'ped', look: 'us', scale: 1, facing: ACROSS, at: cells.map((c) => { const [px, , pz] = turn(x, z, ACROSS, c); return [px, y, pz] as V3 }) }
}

/** The French R12: a slim black head, two round lenses (red standing figure over green walking one), small visors. */
function frPedHead(out: MeshBuilder, housing: Rgb): void {
  box(out, 0, 0, 0, 0.12, 0.27, 0.07, housing, FIXED)
  for (const dy of [FR_PED_DY, -FR_PED_DY]) {
    disc(out, 0, dy, 0.071, FR_PED_R, [0.03, 0.03, 0.03], FIXED, 12)
    visor(out, 0, dy, 0.071, FR_PED_R * 1.15, 0.1, housing)
  }
}
const frPedLamps = (x: number, z: number): Lamp => ({
  kind: 'ped', look: 'fr', scale: 1, facing: ACROSS,
  at: [FR_PED_DY, -FR_PED_DY].map((dy) => { const [px, , pz] = turn(x, z, ACROSS, [0, 0, 0.077]); return [px, FR_PED_Y + dy, pz] }) as V3[],
})

/** A lamp set, in the model's frame: traffic `at` is red/amber/green; ped `at` is stop/walk(/countdown, US). */
export interface Lamp {
  kind: 'traffic' | 'ped'
  look?: 'us' | 'fr'
  scale: number
  /** added to the model's facing */
  facing: number
  at: V3[]
}

/** SF corner post: a dark steel pole, one head on top facing the traffic, the pedestrian box on its side. */
export function sfPost(out: MeshBuilder): void {
  prism(out, 0, 0, 0, 0.2, 0.16, 8, SF_POLE)
  prism(out, 0, 0, 0.2, SF_POST_HEIGHT, 0.075, 8, SF_POLE, FIXED, 0.065)
  box(out, 0, SF_POST_HEAD_Y, 0.1, 0.03, 0.05, 0.06, SF_POLE, FIXED)   // the bracket
  vehicleHead(out, 0, SF_POST_HEAD_Y, 0.2, SF_HEAD, 1)
  usPedHead(turned(out, -0.18, US_PED_Y, 0, ACROSS), SF_HEAD)
}

/** SF mast arm: a tall dark pole at the kerb, an arm out over the lanes with backplated heads, one more head and the ped box on the pole. */
export function sfMast(reach: number): (out: MeshBuilder) => void {
  return (out) => {
    prism(out, 0, 0, 0, 0.25, 0.22, 8, SF_POLE)
    prism(out, 0, 0, 0.25, 6.2, 0.13, 8, SF_POLE, FIXED, 0.1)
    const arm = Math.max(2, reach)
    box(out, -arm / 2, 5.9, 0, arm / 2, 0.07, 0.07, SF_POLE, FIXED)
    box(out, -0.7, 5.5, 0, 0.7, 0.03, 0.03, SF_POLE, FIXED)
    for (const hx of mastHeads(arm)) {
      box(out, -hx, 5.72, 0, 0.02, 0.12, 0.02, SF_POLE, FIXED)
      vehicleHead(out, -hx, 5.12, 0.02, SF_HEAD, 1, SF_BACKPLATE, SF_BORDER)
    }
    box(out, 0, SF_MAST_POLE_HEAD_Y, 0.12, 0.03, 0.05, 0.06, SF_POLE, FIXED)
    vehicleHead(out, 0, SF_MAST_POLE_HEAD_Y, 0.25, SF_HEAD, 1)
    usPedHead(turned(out, -0.24, US_PED_Y, 0, ACROSS), SF_HEAD)
  }
}
const mastHeads = (arm: number): number[] => arm > 5 ? [arm * 0.55, arm * 0.95] : [arm * 0.9]

/** Paris: a slim dark post, the black head with deep visors, the eye-level repeater, the R12 pedestrian head on its side. */
export function parisSignal(out: MeshBuilder): void {
  prism(out, 0, 0, 0, 0.12, 0.13, 8, PARIS_POST)
  prism(out, 0, 0, 0.12, 3.1, 0.055, 8, PARIS_POST, FIXED, 0.05)
  box(out, 0, 3.12, 0, 0.07, 0.02, 0.07, PARIS_POST, FIXED)
  vehicleHead(out, 0, PARIS_HEAD_Y, 0.1, PARIS_HEAD, PARIS_HEAD_SCALE)
  const [rx, ry, rz] = PARIS_REPEATER
  vehicleHead(out, rx, ry, rz, PARIS_HEAD, PARIS_REPEATER_SCALE)
  box(out, -0.07, FR_PED_Y, 0, 0.02, 0.04, 0.03, PARIS_POST, FIXED)   // the clamp
  frPedHead(turned(out, -0.16, FR_PED_Y, 0, ACROSS), PARIS_HEAD)
}

/**
 * The signal model for a region's style on an arm, and where its lamps are (model frame). `half` is the arm's
 * half-width, `reach` how far a mast arm would run out. Null for styles this file does not draw.
 */
export function signalFor(style: string | undefined, half: number, reach: number):
    { model: (out: MeshBuilder) => void; lamps: Lamp[] } | null {
  if (style === 'mastArm') {
    if (half < SF_MAST_MIN_HALF) {
      return { model: sfPost, lamps: [vehicleLamps(0, SF_POST_HEAD_Y, 0.2, 1), usPedLamps(-0.18, US_PED_Y, 0)] }
    }
    const arm = Math.max(2, reach)
    return {
      model: sfMast(reach),
      lamps: [...mastHeads(arm).map((hx) => vehicleLamps(-hx, 5.12, 0.02, 1)), vehicleLamps(0, SF_MAST_POLE_HEAD_Y, 0.25, 1),
        usPedLamps(-0.24, US_PED_Y, 0)],
    }
  }
  if (style === 'paris') {
    const [rx, ry, rz] = PARIS_REPEATER
    return {
      model: parisSignal,
      lamps: [vehicleLamps(0, PARIS_HEAD_Y, 0.1, PARIS_HEAD_SCALE), vehicleLamps(rx, ry, rz, PARIS_REPEATER_SCALE), frPedLamps(-0.16, 0)],
    }
  }
  return null
}
