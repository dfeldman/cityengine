/** From a building's tags to its style, its roof, its name plate and its shops. */
import { type StyleId, style as styleOf } from '../../../src/city/facade.ts'
import type { RoofShape } from '../../../src/city/package.ts'
import { ROOF_RGB, roofKind } from '../../../src/city/paris/materials.ts'
import { landmarkKind, score } from '../../../tools/landmark-rank.ts'

/**
 * A church is not a row of shops. Places of worship take the classical style — its ground floor is an arcade,
 * and a shop sign is only ever hung over a shopfront — whatever the neighbourhood's mix would have given them.
 */
const worship = (t: Record<string, string>): boolean =>
  t.amenity === 'place_of_worship' || /^(church|cathedral|chapel|basilica|synagogue|mosque|temple)$/.test(t.building ?? '')
/*
 * And a hospital is not a walk-up. The owner, flying over UCSF Parnassus 2026-09-23: "the buildings are all
 * generic, but someone on OSM did a good job, they are all the right shapes. They are coded as TENEMENTS
 * though - that's wrong... let's just make sure the buildings are refaced to look like hospitals in that
 * campus."
 *
 * The shapes were right because OSM's footprints are good there; the STYLE came from the neighbourhood's
 * weighted mix, which for the Inner Sunset includes `tenement` — a five-storey walk-up, fire escapes and
 * all, hung on a hospital block.
 *
 * So medical and university buildings take a plain modern institutional style whatever the mix would have
 * given them, exactly as places of worship take `classical`. SCHOOLS ARE DELIBERATELY LEFT OUT: they are
 * 182 of the 330 buildings this would otherwise catch, San Francisco's are genuinely various (brick,
 * classical, stucco), and nobody has complained about them.
 */
const institution = (t: Record<string, string>): boolean =>
  /^(hospital|university|college)$/.test(t.building ?? '')
  || /^(hospital|clinic|university|college|doctors)$/.test(t.amenity ?? '')
export const styleFor = (t: Record<string, string>, pick: () => StyleId): StyleId =>
  (worship(t) ? 'classical' : institution(t) ? 'bauhaus' : pick())

/** Ranked high enough, or a church, school, museum or town hall whatever its rank: a rider steers by those. */
export const worthNaming = (t: Record<string, string>): boolean =>
  score(t) >= 2 || ['church', 'school', 'museum', 'civic'].includes(landmarkKind(t))

/**
 * What roof a building gets.
 *
 * OSM wins where a mapper said anything — `roof:shape` is the whole point of having the tag layer. Where it
 * is silent, which is almost always, the answer comes from what the building IS: a Haussmann block gets its
 * zinc mansard, a small detached footprint gets a pitched roof because that is what small buildings have,
 * and everything urban and large stays flat behind its parapet. Guessing from the style and the footprint is
 * how a city gets a skyline without every mapper having to draw one.
 */
export function roofFor(
  tags: Record<string, string>,
  p: { buildingRoofType?: string; buildingRoofHeight?: number; buildingRoofDirection?: number },
  styleId: StyleId,
  ringPts: { x: number; z: number }[],
  seed: number,
): { roof: RoofShape; roofHeight: number; roofDirection?: number; roofColour: [number, number, number] } {
  const st = styleOf(styleId)
  const pal = st.palettes[Math.abs(seed) % st.palettes.length]
  const colour = hexRgb(pal.roof)

  // the footprint's smaller dimension, which is what decides whether a pitched roof is plausible
  let minx = Infinity; let maxx = -Infinity; let minz = Infinity; let maxz = -Infinity
  for (const q of ringPts) {
    minx = Math.min(minx, q.x); maxx = Math.max(maxx, q.x)
    minz = Math.min(minz, q.z); maxz = Math.max(maxz, q.z)
  }
  const span = Math.min(maxx - minx, maxz - minz)

  // Only a roof shape the MAPPER actually wrote counts. The vendored helper falls back to 'flat' when there
  // is no tag, so trusting its answer made every building in Paris flat-roofed and threw away the whole
  // point of guessing from the style.
  const tagged = (tags['roof:shape'] ?? tags['building:roof:shape']) ? p.buildingRoofType : undefined
  const map: Record<string, RoofShape> = {
    flat: 'flat', gabled: 'gabled', hipped: 'hipped', pyramidal: 'pyramidal', skillion: 'skillion',
    mansard: 'mansard', gambrel: 'gabled', saltbox: 'gabled', quadrupleSaltbox: 'hipped',
    dome: 'dome', onion: 'pyramidal', round: 'hipped',
  }
  let shape: RoofShape | undefined = tagged ? map[tagged] : undefined

  if (!shape) {
    // A HOUSE has a pitched roof. A narrow urban building does not necessarily: a Brooklyn brownstone is six
    // metres wide and flat on top behind its cornice, so guessing from width alone put gables on a whole
    // neighbourhood that has none. Only an explicit house-ish tag counts; everything else takes the style's
    // own roofline, which is what the style was chosen for.
    const houses = new Set(['house', 'detached', 'semidetached_house', 'bungalow', 'cabin', 'hut',
      'farm', 'chalet', 'static_caravan'])
    if (houses.has(tags.building ?? '')) shape = span < 11 ? 'gabled' : 'hipped'
    else if (st.top === 'mansard') shape = 'mansard'
    // the pre-Haussmann Marais: a steep slate roof, pitched, with dormers — never flat
    else if (styleId === 'marais') shape = 'hipped'
    // the Presidio's and the old forts' Army buildings — clapboard, brick and Mission stucco alike — under red roofs,
    // gabled, hipped where the block is too wide for a gable to stay low (owner, 2026-10-02: "white with gabled red
    // tile roofs"; 2026-10-17: "bright white clapboard with red roofs, OR brick with red roofs")
    else if (styleId === 'presidio' || styleId === 'presidioBrick' || styleId === 'presidioStucco') shape = span < 16 ? 'gabled' : 'hipped'
    else if (styleId === 'capecod') shape = 'gabled'
    else if (span < 7 && tags.building === 'garage') shape = 'skillion'
    else shape = 'flat'
  }

  // a roof height OSM gave us, else one that suits the shape and the building's size
  let height = p.buildingRoofHeight ?? 0
  if (!height || height <= 0) {
    height = shape === 'mansard' ? Math.min(4.2, span * 0.5)
      : shape === 'flat' ? 0
      : Math.min(span * 0.42, shape === 'pyramidal' ? 7 : 5.5)
  }
  if (shape === 'flat') height = 0
  /*
   * The pitches (Presidio research, 2026-10-17, Mapillary): the Mission Revival stucco's tile roof is low, about 17°
   * (Fort Scott); the East Housing's and the Main Post's brick roofs a little steeper, about 24°; the frame quarters'
   * gables steeper again, about 30° (Funston Avenue, Fort Baker) — never a Victorian's.
   */
  if (!p.buildingRoofHeight && shape !== 'flat') {
    if (styleId === 'presidioStucco') height = Math.min(span * 0.16, 3.2)
    else if (styleId === 'presidioBrick') height = Math.min(span * 0.22, 3.8)
    else if (styleId === 'presidio') height = Math.min(span * 0.29, 4.6)
  }

  return {
    roof: shape,
    roofHeight: Math.round(height * 100) / 100,
    roofDirection: p.buildingRoofDirection !== undefined && Number.isFinite(p.buildingRoofDirection)
      ? (p.buildingRoofDirection * Math.PI) / 180
      : undefined,
    // (a FLAT stucco roof is tar and gravel, not the palette's tile: the Sunset and the Marina were acres of orange slabs
    //  seen from any hill — Golden Gate Heights, 2026-10-06; render/buildings.ts does the same where no colour is baked)
    roofColour: shape === 'flat' && styleId === 'stucco' ? [0.5, 0.49, 0.47] : colour,
  }
}

/** a pitched roof in the colour BD TOPO's roof material says (tiles red, slate dark, zinc grey); a flat one keeps its own */
export function withRoofMaterial<R extends { roof: RoofShape; roofColour: [number, number, number] }>(r: R, rec: { roofMat?: string } | null | undefined): R {
  const k = roofKind(rec?.roofMat)
  return k && k !== 'concrete' && r.roof !== 'flat' ? { ...r, roofColour: ROOF_RGB[k] } : r
}
const hexRgb = (hex: string): [number, number, number] => {
  const h = hex.replace('#', '')
  return [parseInt(h.slice(0, 2), 16) / 255, parseInt(h.slice(2, 4), 16) / 255, parseInt(h.slice(4, 6), 16) / 255]
}

/**
 * A building whose OSM tags say it is a school, a library, a hospital, a fire station, a church, a museum or a
 * government office has no shops on its ground floor, whatever style the classifier gives it — `brick`'s ground
 * floor is shopfronts with PHARMACY and BOOKS painted on them (BUGFIX #320; render/prepare.ts does the same for
 * the restyles). PackedBuilding.noShops.
 */
const NO_SHOP_AMENITY = new Set(['school', 'college', 'university', 'kindergarten', 'library', 'hospital', 'clinic',
  'fire_station', 'police', 'townhall', 'courthouse', 'place_of_worship', 'community_centre', 'arts_centre', 'theatre',
  'social_facility', 'prison', 'post_office'])
const NO_SHOP_BUILDING = new Set(['school', 'college', 'university', 'kindergarten', 'hospital', 'church', 'cathedral',
  'chapel', 'temple', 'synagogue', 'mosque', 'civic', 'government', 'public', 'fire_station', 'museum', 'library',
  // and the works: a factory, a shed, a warehouse has loading doors, not PHARMACY (Pier 70's shipyard, 2026-10-04)
  'industrial', 'warehouse', 'factory', 'manufacture', 'hangar', 'shed', 'storage_tank', 'service', 'transportation', 'train_station'])

export function noShopsFor(tags: Record<string, string>): boolean {
  return NO_SHOP_AMENITY.has(tags.amenity ?? '') || NO_SHOP_BUILDING.has(tags.building ?? '') || tags.tourism === 'museum'
    || tags.office === 'government' || tags.power === 'substation' || tags.power === 'plant'
}
