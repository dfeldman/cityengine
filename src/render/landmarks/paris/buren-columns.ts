import type { MeshBuilder } from '../../buildings.ts'
import type { Rgb } from '../../models.ts'
import { box } from '../../models.ts'
import { surfaceTag } from '../../cartoon-material.ts'

const FIXED = 0
const UVQ: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

/**
 * Les Deux Plateaux (Daniel Buren with Patrick Bouchain, 1986), cour d'honneur of the Palais-Royal. Sources: fr Wikipedia
 * "Les Deux Plateaux": 13 x 20 = 260 truncated columns (octagonal in section) of white marble with black and white
 * stripes 8.7 cm wide, on a 3.19 m grid (the Galerie d'Orléans' column pitch), three heights 8.7 to 62 cm, over
 * ~3000 m2 of asphalt; three trenches (steel grille over water, blue lit) hold columns of equal height sunk
 * progressively with the slope. GUESSED: column width (0.6 m), which grid lines are trenches, the height pattern.
 * The ground mesh can't be cut, so the trench floors are drawn at ground level (dark, under grille bars) with the
 * sunken columns showing only their tops. Stripes: a 16-gon, facets alternately black and white (11 cm stripes).
 * Local frame: centred on the court, grid along x (20 columns) and z (13 columns), y up from the ground.
 */
// tunables (metres)
const NX = 20, NZ = 13, PITCH = 3.19
const R = 0.45                                   // column circumradius (0.9 m across, off a Commons photo: about twice as wide as the tallest stump is high)
const SIDES = 16
const HEIGHTS = [0.087, 0.35, 0.62]              // the three heights
const TRENCH_I = [3, 8, 13]                      // grid columns (along x) that are trenches
const SLAB_H = 0.03, TRENCH_FLOOR = 0.04         // asphalt top, trench floor: just above the ground; the entry is draped so the court follows the baked ground
const BAR_W = 0.09, BAR_PITCH = 0.42, BAR_H = 0.012 // grille bars across a trench

const WHITE: Rgb = [0.93, 0.93, 0.91]
const BLACK: Rgb = [0.07, 0.07, 0.08]
const ASPHALT: Rgb = [0.2, 0.2, 0.21]
const WATER: Rgb = [0.1, 0.16, 0.24]
const STEEL: Rgb = [0.34, 0.35, 0.37]

export function burenColumns(out: MeshBuilder): void {
  const MARBLE = surfaceTag('stucco'), METAL = surfaceTag('metal')
  const tb = (x0: number, x1: number, z0: number, z1: number, y0: number, y1: number, c: Rgb, tag: number): void =>
    box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag)
  const cx = (i: number): number => (i - (NX - 1) / 2) * PITCH
  const cz = (j: number): number => (j - (NZ - 1) / 2) * PITCH
  const hx = NX * PITCH / 2, hz = NZ * PITCH / 2
  const trench = new Set(TRENCH_I)
  // asphalt between the trenches
  let x0 = -hx
  const strips: [number, number][] = []
  for (let i = 0; i <= NX; i++) {
    const edge = -hx + i * PITCH
    const isT = i < NX && trench.has(i)
    if (isT || i === NX) { if (edge > x0 + 1e-6) strips.push([x0, edge]); x0 = edge + PITCH }
  }
  for (const [a, b] of strips) tb(a, b, -hz, hz, 0, SLAB_H, ASPHALT, METAL)
  for (const i of TRENCH_I) {
    const a = cx(i) - PITCH / 2, b = cx(i) + PITCH / 2
    tb(a, b, -hz, hz, 0, TRENCH_FLOOR, WATER, METAL)
    for (let z = -hz + BAR_PITCH / 2; z < hz; z += BAR_PITCH) tb(a, b, z - BAR_W / 2, z + BAR_W / 2, TRENCH_FLOOR, TRENCH_FLOOR + BAR_H, STEEL, METAL)
  }
  const ring = (x: number, z: number, h: number, y0: number): void => {
    const pt = (k: number, y: number): [number, number, number] => {
      const a = (k / SIDES) * Math.PI * 2 + Math.PI / SIDES
      return [x + Math.sin(a) * R, y, z + Math.cos(a) * R]
    }
    for (let k = 0; k < SIDES; k++) {
      const p0 = pt(k, y0), p1 = pt(k + 1, y0), q1 = pt(k + 1, h), q0 = pt(k, h)
      const am = ((k + 0.5) / SIDES) * Math.PI * 2 + Math.PI / SIDES
      out.quad([p0, p1, q1, q0], [Math.sin(am), 0, Math.cos(am)], UVQ, k % 2 ? BLACK : WHITE, FIXED | MARBLE)
    }
    // the top: a white fan, tagged marble so it stays smooth
    for (let k = 0; k < SIDES; k += 2) out.quad([pt(k, h), pt(k + 1, h), pt(k + 2, h), [x, h, z]], [0, 1, 0], UVQ, WHITE, FIXED | MARBLE)
  }
  for (let i = 0; i < NX; i++) {
    for (let j = 0; j < NZ; j++) {
      const sunk = trench.has(i)
      // heights run in diagonal bands, a different one in each row; trench columns all one low height
      const h = sunk ? TRENCH_FLOOR + 0.05 : SLAB_H + HEIGHTS[Math.floor(((i * 5 + j * 3 + (i * j) % 4) % 9) / 3)]
      ring(cx(i), cz(j), h, sunk ? TRENCH_FLOOR : 0)
    }
  }
}
