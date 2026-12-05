/**
 * Secteur Italie towers between Place d'Italie and Tolbiac (Rue Nationale / Jeanne-d'Arc / Château-des-Rentiers),
 * the 1960s-70s "Opération Italie 13" slabs and point towers, 2026-12-04, claude-opus-5-5. From Commons
 * "Rue du Château-des-Rentiers (Paris) en février 2020.jpg" and "Rue Nationale & Rue de Tolbiac, Paris 24 July
 * 2016.jpg": sand/beige precast panels, a punched window per bay with white floor-line bands, a dark glazed
 * shopfront ground floor, flat roofs behind a thin parapet; one or two towers in a warmer pinkish render.
 * One shared builder; the constants are the knobs.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const GLASS = hex('#3a4046')
const SHOP = hex('#4a4d50')
const BAND = hex('#e4e0d6')      // the pale floor-line bands
const ROOF = hex('#7b7873')
const FLOOR = 2.8                // storey height
const PITCH = 2.7                // bay width (>= 2.5: no shimmer)
const SOLID = 0.34               // wall share of each bay
const BASE_H = 4.0               // shopfront / lobby storey
const BAND_EVERY = 0             // 0 = no extra cornice bands

export const JDA_COLOURS = {
  sand: hex('#c2b39c'),
  pink: hex('#c9a38f'),
  white: hex('#d6d2c8'),
}

const jda = (wall: [number, number, number]) => (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: fit.height, roof: ROOF,
  base: { height: BASE_H, face: { kind: 'bands', wall: SHOP, glass: GLASS, floor: BASE_H, solid: 0.25, material: 'concrete' } },
  tiers: [{ to: 1, face: { kind: 'punched', wall, glass: GLASS, pitch: PITCH, solid: SOLID, floor: FLOOR, depth: 0.35, material: 'concrete' } }],
  cornices: BAND_EVERY ? [] : [{ at: BASE_H, depth: 0.4, height: 0.5, colour: BAND }],
  crown: { kind: 'parapet', height: 1.0, colour: BAND, material: 'concrete' },
  penthouse: 1,
})

export const jdaTowerSand = jda(JDA_COLOURS.sand)
export const jdaTowerPink = jda(JDA_COLOURS.pink)
export const jdaTowerWhite = jda(JDA_COLOURS.white)
