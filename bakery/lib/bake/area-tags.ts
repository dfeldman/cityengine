/** From tags to a kind of area. */
import type { PackedArea } from '../../../src/city/package.ts'
import type { OsmWay } from '../../../tools/overpass.ts'

/** OSM's river, as opposed to a lake, a pond or a canal's basin: what a region's `riverLevel` is the surface of */
export const isRiver = (t: Record<string, string>): boolean => t.water === 'river' || t.waterway === 'riverbank'

/**
 * A kept GARDEN (`leisure=garden`, not a backyard, allotment or community plot): its lawns are flawless (render/grass-glsl.ts
 * GR.upkeep, manicured; owner 2026-11-26: "in gardens it is perfectly maintained and nearly flawless")
 */
export function isGarden(t: Record<string, string>): boolean {
  return t.leisure === 'garden' && !/^(residential|community|allotment|vegetable)$/.test(t['garden:type'] ?? '')
}

export function areaKind(w: OsmWay): PackedArea['kind'] | null {
  const t = w.tags
  /*
   * Nothing underground: the Canal Saint-Martin runs in a tunnel under the Boulevard Richard-Lenoir and the
   * Place de la Bastille ("Voûte Richard Lenoir", tunnel=yes, location=underground, layer=-2), and drawn as a
   * surface it showed through every gap between the boulevard's road polygons as a strip of river.
   */
  if ((t.tunnel && t.tunnel !== 'no') || t.location === 'underground' || t.covered === 'yes'
    || Number(t.layer ?? 0) < 0) return null
  if (t.natural === 'water' || t.waterway === 'riverbank') return 'water'
  /*
   * THE BARE GROUND FIRST, before the greens (BUGS.md #200). Ocean Beach is mapped as `natural=beach`
   * INSIDE the Golden Gate Park and Ocean Beach `leisure=park`/`nature_reserve` polygons, and Baker Beach
   * the same inside the Presidio's — so whichever test runs first decides, and for years the park test ran
   * first and the beach was a lawn. Sand is the more specific statement about the ground and wins.
   */
  if (/^(beach|sand|shingle|dune)$/.test(t.natural ?? '') || t.surface === 'sand') return 'sand'
  if (/^(scree|bare_rock|mud|earth)$/.test(t.natural ?? '') || t.landuse === 'quarry') return 'dirt'
  if (t.natural === 'wood' || t.landuse === 'forest') return 'wood'
  // nature_reserve: most of the Presidio's wild edge and Lands End are tagged this way and nothing else
  if (t.leisure === 'park' || t.leisure === 'garden' || t.leisure === 'nature_reserve') return 'park'
  if (t.leisure === 'pitch') return 'pitch'
  // scrub is the dune and coastal-bluff planting of the Presidio and Lands End: grass to look at, and the
  // park rule plants it thinly rather than as forest
  if (t.landuse === 'grass' || t.landuse === 'meadow' || t.natural === 'scrub') return 'grass'
  if ((t.highway === 'pedestrian' && (t.area === 'yes' || t.type === 'multipolygon')) || t['area:highway'] || t.place === 'square') return 'paved'
  /*
   * A pier's deck and a surface car park are concrete and asphalt (appearance audit, 2026-10-02): unclaimed, they
   * were the city's default ground, so Pier 30-32 — a 13-acre parking deck in the bay — was a lawn with its
   * aisles drawn across it. Not a multi-storey or underground car park: that is a building, or nothing to see.
   */
  // (a pier's deck stands on piles over the water, and an area drawn at the ground lies on the flattened sea bed, under
  //  the bay — the ferry gates came out as grey shapes under the water behind the Ferry Building, owner 2026-10-02.
  //  Only a pier on FILL, at grade, is ground: Pier 30-32's deck is mapped `man_made=pier` with a `surface`.)
  if (t.man_made === 'pier' && t.floating !== 'yes' && t.surface !== undefined) return 'lot'
  if (t.amenity === 'parking' && !/^(multi-storey|underground|rooftop)$/.test(t.parking ?? '')) return 'lot'
  // (a station's throat and yards: unclaimed they were the default lawn, the Gare du Nord's fan laid on grass, owner 2026-10-30)
  if (t.landuse === 'railway') return 'lot'
  return null
}
