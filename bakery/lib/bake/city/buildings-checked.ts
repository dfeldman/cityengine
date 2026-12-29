/**
 * Turns buildings on water and very small ones into plain boxes, adds the buildings that OSM lacks from the city's footprints,
 * lowers lean-to roofs, and reports the storeys.
 *
 * Takes: buildings, inferredCount, areas.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { centroid } from '../../../../tools/heights.ts'
import { reportLevels } from '../building-reports.ts'
import { area, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * A BUILDING ON THE WATER is a boat's deckhouse (owner, 2026-10-30, 48.860148 2.293350: "a classic French building ON
   * TOP of a barge"): a moored péniche's cabin mapped as `building:part`, height 5.5, and nothing to say it floats, was
   * dressed as the city's stone. One whose centre is in the water (not on an island in it) and no taller than a deckhouse
   * wears the plain modern style, flat-roofed.
   */
  {
    const water = s.areas.filter((a) => a.kind === 'water').map((a) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map((h) => unpackPoints(h)) }))
    let afloat = 0
    for (const b of s.buildings) {
      if ((b.height ?? 99) > 10) continue
      const c = centroid(unpackPoints(b.ring))
      if (!water.some((w) => pointInRing(w.ring, c.x, c.z) && !w.holes.some((h) => pointInRing(h, c.x, c.z)))) continue
      b.style = 'bauhaus'
      b.roof = 'flat'
      b.roofHeight = 0
      afloat++
    }
    if (afloat) console.log(`  ${afloat} buildings on the water dressed as boats' deckhouses`)
    /*
     * …and a TINY building is a cube, a kiosk, a vent or a shed, not a town house (owner, 2026-10-30, the Institut du monde
     * arabe's parvis, 48.849176 2.356543: "little default buildings which are in fact plaza elements" — four 14–17 m²
     * `building=yes historic=yes` cubes drawn with mansards, chimneys and shopfronts). Under 30 m² of footprint and no
     * landmark's: the plain style, flat, no shops.
     */
    let tiny = 0
    for (const b of s.buildings) {
      if (b.style === 'bauhaus' && b.roof === 'flat') continue
      const r = unpackPoints(b.ring)
      if (area(r) >= 30 || (b.height ?? 0) > 8) continue
      b.style = 'bauhaus'
      b.roof = 'flat'
      b.roofHeight = 0
      b.noShops = true
      tiny++
    }
    if (tiny) console.log(`  ${tiny} tiny buildings (under 30 m²) drawn as plain boxes: cubes, kiosks, sheds`)
  }
  reportLevels(s.buildings, s.inferredCount)
}
