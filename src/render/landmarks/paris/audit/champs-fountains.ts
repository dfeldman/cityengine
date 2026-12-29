import type { MeshBuilder } from '../../../buildings.ts'
import { prism, type Rgb } from '../../../models.ts'
import { block, hex, shade } from '../../kit.ts'
import type { Fit } from '../../fit.ts'
import { fitted } from '../palaces/common.ts'
import { FIXED } from '../monuments/common.ts'
import { G, spout } from '../monuments/plaza-common.ts'
import { roundBasin } from '../monuments/minor/monument-kit.ts'

/*
 * THE CHAMPS-ÉLYSÉES SET-PIECES that were not yet modelled (the Hittorff fountains Cirque, Ambassadeurs, Diane and
 * Grille du Coq already are, in monuments/minor/).
 *
 * rondPointFountain: the six round basins of the Rond-Point des Champs-Élysées-Marcel-Dassault (OSM ways 67027580,
 * 581, 582, 584, 586, 587, each ~9.2 m across, wall height tag 0.4 m): a low stone wall with a flat coping, grey water,
 * a tall central jet in a ring of lower ones. Basin size and wall height are from OSM; the jet pattern is by eye (the
 * jets are static here). One builder, six manifest entries.
 *
 * carreMarignyTimbres: the Sunday-and-holiday stamp market (marché aux timbres) of the Carré Marigny: two rows of
 * trestle tables under parasols along a gravel strip. Count, spacing and position are guessed.
 */
export const FOUNTAIN_HX = 4.7
export const FOUNTAIN_HZ = 4.7

// tunables (metres)
const BASIN_R = 4.6, RIM_W = 0.4, WALL_H = 0.45, LIP_H = 0.06
const JET_CENTRE_H = 4.2, JET_CENTRE_R = 0.16
const JET_RING_N = 6, JET_RING_R = 1.5, JET_RING_H = 2.0, JET_RING_SPREAD = 0.6
const JET_OUTER_N = 12, JET_OUTER_R = 3.0, JET_OUTER_H = 0.9
const SPLASH_R = 0.5

const STONE: Rgb = hex('#c9c3b2')
const WATER: Rgb = hex('#7d9aa0')
const JET: Rgb = hex('#e3eef0')

function drawFountain(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  roundBasin(q, 0, 0, y(0), BASIN_R, { rim: RIM_W, depth: WALL_H, lip: LIP_H, stone: STONE, water: WATER, sides: 40 })
  const wy = y(WALL_H - 0.12)
  // central tall jet, a ring of six leaning outward, an outer ring of twelve low arcs
  prism(q, 0, 0, wy, y(JET_CENTRE_H), JET_CENTRE_R * 1.4, 8, JET, FIXED, JET_CENTRE_R * 0.5, true)
  prism(q, 0, 0, wy, wy + 0.04, SPLASH_R, 12, shade(JET, 0.95), FIXED, SPLASH_R, true)
  for (let i = 0; i < JET_RING_N; i++) {
    const a = (i / JET_RING_N) * Math.PI * 2
    const sx = Math.sin(a), sz = Math.cos(a)
    spout(q, [sx * JET_RING_R, wy, sz * JET_RING_R], [sx * (JET_RING_R + JET_RING_SPREAD), wy, sz * (JET_RING_R + JET_RING_SPREAD)], JET_RING_H, 0.07, JET)
  }
  for (let i = 0; i < JET_OUTER_N; i++) {
    const a = ((i + 0.5) / JET_OUTER_N) * Math.PI * 2
    const sx = Math.sin(a), sz = Math.cos(a)
    spout(q, [sx * JET_OUTER_R, wy, sz * JET_OUTER_R], [sx * (JET_OUTER_R + 0.7), wy, sz * (JET_OUTER_R + 0.7)], JET_OUTER_H, 0.05, JET)
  }
}

export function rondPointFountain(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, FOUNTAIN_HX, FOUNTAIN_HZ, drawFountain)
}

// ---- stamp market ----
export const MARKET_HX = 17
export const MARKET_HZ = 7
const ROWS = 2, TABLES_PER_ROW = 9, ROW_GAP = 8, TABLE_PITCH = 3.4, TABLE_L = 2.0, TABLE_W = 0.8, TABLE_H = 0.78
const PARASOL_R = 1.35, PARASOL_Y = 2.3
const PARASOLS: Rgb[] = [hex('#e9e2cf'), hex('#2f5d7a'), hex('#9b3a2e'), hex('#e9e2cf'), hex('#3f6b4a')]
const GRAVEL: Rgb = hex('#b9ad92')
const WOOD: Rgb = hex('#8a6a45')
const CLOTH: Rgb = hex('#d8d4c8')

function drawMarket(q: MeshBuilder): void {
  const y0 = G
  block(q, -MARKET_HX, MARKET_HX, -MARKET_HZ, MARKET_HZ, y0, y0 + 0.02, GRAVEL)
  let k = 0
  for (let r = 0; r < ROWS; r++) {
    const z = (r - (ROWS - 1) / 2) * ROW_GAP
    for (let i = 0; i < TABLES_PER_ROW; i++) {
      const x = (i - (TABLES_PER_ROW - 1) / 2) * TABLE_PITCH
      block(q, x - TABLE_L / 2, x + TABLE_L / 2, z - TABLE_W / 2, z + TABLE_W / 2, y0 + TABLE_H - 0.04, y0 + TABLE_H, CLOTH)
      for (const sx of [-1, 1]) for (const sz of [-1, 1]) {
        block(q, x + sx * (TABLE_L / 2 - 0.1) - 0.03, x + sx * (TABLE_L / 2 - 0.1) + 0.03, z + sz * (TABLE_W / 2 - 0.1) - 0.03, z + sz * (TABLE_W / 2 - 0.1) + 0.03, y0 + 0.02, y0 + TABLE_H - 0.04, WOOD)
      }
      // parasol: pole and a shallow cone, every other table
      if (i % 2 === 0) {
        const c = PARASOLS[k++ % PARASOLS.length]
        prism(q, x, z + 0.5, y0 + 0.02, y0 + PARASOL_Y, 0.025, 6, WOOD, FIXED, 0.025, true)
        prism(q, x, z + 0.5, y0 + PARASOL_Y - 0.1, y0 + PARASOL_Y + 0.25, PARASOL_R, 10, c, FIXED, 0.06, true)
      }
    }
  }
}

export function carreMarignyTimbres(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, MARKET_HX, MARKET_HZ, drawMarket)
}
