/**
 * HUNTINGTON PARK, Nob Hill (SF_MINOR_MONUMENTS.md A6, A7; 2026-12-12): its two bronze fountains.
 *  - The FONTANA DELLE TARTARUGHE (a copy of Rome's Tortoise Fountain, Taddeo Landini/Giacomo della Porta, given by the
 *    Crocker family, 1955), the park's centrepiece: a round basin, four pale shell basins on its rim, a central drum and
 *    core, four bronze youths each with a foot on a dolphin pushing a turtle up into the pinkish marble bowl on top.
 *  - DANCING SPRITES (Henri-Léon Gréber): a bronze ring of children dancing on an inscribed drum in a small round pool,
 *    south-east of it.
 * PROCEDURAL: basins, drums, the bowl, water. The bronzes are Modly GLBs attached in
 * public/landmarks/san-francisco-statues.json: sf-tartarughe-youth four times (TARTARUGHE.youthR, at the diagonals,
 * facing out) and sf-dancing-sprites on SPRITES.top. Read from the Commons photographs (Fontana delle Tartarughe -
 * Huntington Park - DSC02382/02385; Dancing Sprites … Nob Hill-2/-3), scaled against the ~1.4 m youths, so to ~20%;
 * OSM gives points only (Q118533723, Q118533702).
 * Frame: +x east, +z north, y over the ground at the middle (the park is level).
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { prism, type Rgb } from '../../../models.ts'
import { drumPedestal, fountainBowl, roundBasin } from '../../paris/monuments/minor/monument-kit.ts'
import { rotated } from '../../kit.ts'

const STONE: Rgb = [0.84, 0.82, 0.77]
const MARBLE: Rgb = [0.8, 0.68, 0.62]   // the upper bowl's pinkish marble
const GRANITE: Rgb = [0.62, 0.6, 0.57]
const WATER: Rgb = [0.24, 0.38, 0.42]

/** tunables, metres */
export const TARTARUGHE = {
  /** the outer basin: radius, wall height, rim width */
  r: 4.2, depth: 0.55, rim: 0.4,
  /** the four shell basins on the rim at the cardinal points: radius out, bowl radius, foot height */
  shellAt: 3.6, shellR: 0.75, shellY: 0.15,
  /** the central drum the dolphins rest on: radius, top */
  drumR: 1.7, drumTop: 0.6,
  /** the core column up to the bowl: radius, top */
  coreR: 0.55, coreTop: 2.15,
  /** the marble bowl on top: radius, depth */
  bowlR: 1.55, bowlD: 0.6,
  /** the youths: their foot ring radius (on the drum's top, y drumTop) */
  youthR: 1.2,
}

export const SPRITES = {
  /** the pool: radius, wall height, rim */
  r: 1.9, depth: 0.45, rim: 0.3,
  /** the inscribed drum: radius, top (where sf-dancing-sprites stands) */
  drumR: 0.6, top: 0.65,
}

export function tartarugheFountain(out: MeshBuilder, fit: Fit): void {
  const T = TARTARUGHE
  const y0 = fit.groundAt?.(0, 0) ?? 0
  const p = new MeshBuilder()
  roundBasin(p, 0, 0, -0.3, T.r, { rim: T.rim, depth: T.depth + 0.3, lip: 0.08, stone: STONE, water: WATER, sides: 40 })
  for (let k = 0; k < 4; k++) {
    const a = (k * Math.PI) / 2
    fountainBowl(p, Math.sin(a) * T.shellAt, Math.cos(a) * T.shellAt, T.shellY, T.shellR, { depth: 0.5, stem: 0.25, body: STONE, water: WATER, sides: 18 })
  }
  prism(p, 0, 0, -0.1, T.drumTop, T.drumR, 32, STONE)
  const top = drumPedestal(p, 0, 0, T.drumTop, { r: T.coreR, h: T.coreTop - T.drumTop - 0.2, drum: STONE, trim: STONE })
  fountainBowl(p, 0, 0, top, T.bowlR, { depth: T.bowlD, stem: T.coreR * 0.9, body: MARBLE, water: WATER, sides: 36 })
  rotated(out, p, 0)
  for (let i = out.positions.length - p.positions.length + 1; i < out.positions.length; i += 3) out.positions[i] += y0
}

export function dancingSpritesFountain(out: MeshBuilder, fit: Fit): void {
  const S = SPRITES
  const y0 = fit.groundAt?.(0, 0) ?? 0
  const p = new MeshBuilder()
  roundBasin(p, 0, 0, -0.3, S.r, { rim: S.rim, depth: S.depth + 0.3, lip: 0.06, stone: GRANITE, water: WATER, sides: 28 })
  prism(p, 0, 0, -0.1, S.top, S.drumR, 24, GRANITE)
  rotated(out, p, 0)
  for (let i = out.positions.length - p.positions.length + 1; i < out.positions.length; i += 3) out.positions[i] += y0
}
