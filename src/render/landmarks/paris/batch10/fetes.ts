/**
 * Place des Fêtes towers (19e, 1970s), 2026-12-04, claude-opus-5-5. From Commons photos
 * "Place des Fêtes (2014) 01.jpg" and "P1200479 Paris XIX place des Fetes parvis central rwk.jpg":
 * pale concrete with white piers standing proud between columns of windows over tan spandrel panels,
 * a glazed/dark ground floor, flat roofs. One shared builder; constants below are the knobs.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const PIER = '#eeece4'      // white piers
const PANEL = '#8f7352'     // tan spandrel/window column seen between piers
const SAND = '#d9c39c'      // the plainer sand-coloured slab (west side)
const BAY = 2.8             // one pane per bay, no finer (shimmer)
const FLOOR = 2.9
const BASE_H = 4.5

const CREAM = '#e4ddcc'     // leftovers (A4, B, D1...): cream punched grids, Commons "Place Fêtes - Paris XIX (FR75) - 2021-07-22"
const GREY = '#9c9a93'      // the darker grey tower east of Tour Occident (2021-07-22 - 3)

interface FetesOpts { height: number; style: 'piers' | 'sand' | 'cream' | 'grey' }

const plainFace = (wall: string) => ({ kind: 'punched' as const, wall: hex(wall), glass: hex('#4c5257'), pitch: BAY, solid: 0.5, floor: FLOOR, depth: 0.25, material: 'stucco' as const })

const fetesTower = (o: FetesOpts) => (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: o.height, roof: hex('#7d7a74'),
  base: { height: BASE_H, face: { kind: 'curtain', wall: hex('#4a4d50'), glass: hex('#55636b'), pitch: 2.4, floor: BASE_H, material: 'metal' } },
  tiers: [{
    to: 1, face: o.style === 'piers'
      ? { kind: 'fins', wall: hex(PIER), glass: hex(PANEL), pitch: BAY, solid: 0.4, floor: FLOOR, depth: 0.35, material: 'stucco' }
      : plainFace(o.style === 'sand' ? SAND : o.style === 'cream' ? CREAM : GREY),
  }],
  crown: { kind: 'parapet', height: 1.0, colour: hex(o.style === 'piers' ? PIER : o.style === 'sand' ? SAND : o.style === 'cream' ? CREAM : GREY), material: 'stucco' },
})

/** Tour Occident (way 227927908, 27 levels): white piers, tan panels. */
export const tourFetes = fetesTower({ height: 80, style: 'piers' })
/** way 63240634 (19 levels), north-east side of the square. */
export const fetesNord = fetesTower({ height: 58, style: 'piers' })
/** way 63242386 (15 levels), west side: plainer sand slab. */
export const fetesOuest = fetesTower({ height: 47, style: 'sand' })
/** Leftovers around the square (OSM A4, B, D1 and unnamed 15–19-level slabs): cream punched grid. */
export const fetesCream19 = fetesTower({ height: 58, style: 'cream' })
export const fetesCream18 = fetesTower({ height: 55, style: 'cream' })
export const fetesCream17 = fetesTower({ height: 52, style: 'cream' })
export const fetesCream16 = fetesTower({ height: 49, style: 'cream' })
export const fetesCream15 = fetesTower({ height: 46, style: 'cream' })
/** way 63225046 (18 levels), the darker tower east of Tour Occident. */
export const fetesGrey = fetesTower({ height: 55, style: 'grey' })
