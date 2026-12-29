import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, classicalColumn, hex, lathe, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { plaque } from './monument-kit.ts'

/*
 * LA COLONNE DAUBENTON (tomb of the naturalist Louis Jean-Marie Daubenton, d. 1800, Jardin des Plantes, Paris 5e, on the
 * slope of the grand labyrinth; OSM n1125740344 memorial=column): a plain limestone column on a square die, with a low
 * inscribed slab ("DAUBENTON") lying in front, set among shrubs. Read off Commons "Daubentombe.jpg"; the top of the shaft
 * is hidden in foliage there, so the Tuscan capital and the small urn on it are guesses, and so is every height (shaft
 * ~3.6 m against the ~1.4 m slab). Procedural only. Frame: −z the front (the slab), x across, y up from G.
 */
export const HX = 1.2
export const HZ = 1.6

const STONE: Rgb = hex('#c8c3b5')

const SOCLE_HW = 0.5, SOCLE_H = 0.14       // thin plinth under the die
const DIE_HW = 0.42, DIE_H = 0.85          // the square die
const SHAFT_R = 0.19, SHAFT_H = 3.6        // column shaft (with its base and capital)
const URN_PROFILE: [number, number][] = [[0.14, 0], [0.1, 0.06], [0.2, 0.22], [0.17, 0.4], [0.08, 0.46], [0.1, 0.52], [0, 0.56]]
const SLAB_W = 1.4, SLAB_D = 0.62, SLAB_H = 0.22, SLAB_Z = -1.0   // inscribed slab in front (centre z)

function draw(q: MeshBuilder): void {
  let y = G
  block(q, -SOCLE_HW, SOCLE_HW, -SOCLE_HW, SOCLE_HW, y, y + SOCLE_H, shade(STONE, 0.9)); y += SOCLE_H
  block(q, -DIE_HW, DIE_HW, -DIE_HW, DIE_HW, y, y + DIE_H, STONE)
  block(q, -DIE_HW - 0.04, DIE_HW + 0.04, -DIE_HW - 0.04, DIE_HW + 0.04, y + DIE_H - 0.08, y + DIE_H, shade(STONE, 1.04))
  y += DIE_H
  classicalColumn(q, 0, 0, y, y + SHAFT_H, SHAFT_R, STONE, { order: 'tuscan' })
  y += SHAFT_H
  lathe(q, 0, 0, URN_PROFILE.map(([r, h]) => [r, y + h]), 14, shade(STONE, 0.95))
  // the slab, lying low in front, with its inscription on the sloped top read as a plaque on the front edge
  block(q, -SLAB_W / 2, SLAB_W / 2, SLAB_Z - SLAB_D / 2, SLAB_Z + SLAB_D / 2, G, G + SLAB_H, shade(STONE, 0.97))
  plaque(q, { x: 0, z: SLAB_Z - SLAB_D / 2 - 0.001, y0: G + 0.03, w: SLAB_W - 0.2, h: SLAB_H - 0.06, panel: shade(STONE, 1.02), letters: shade(STONE, 0.45), lines: [0.6, 0.8] })
}

export function colonneDaubenton(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
