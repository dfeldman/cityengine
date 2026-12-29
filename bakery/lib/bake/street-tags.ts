/** From a way's tags to a street: surface, width, pavement, kind. */
import type { PackedEdge } from '../../../src/city/package.ts'
import { closedFootBridge } from '../../../tools/bridges.ts'

/** covered= values that put a way under a building at grade: a passage, drawn as an arch (covered=yes, arcade, colonnade…) */
const COVERED_PASSAGE = /^(yes|building_passage|arcade|building_arcade|colonnade|archway)$/
const SURFACES: Record<string, PackedEdge['surface']> = {
  asphalt: 'asphalt', paved: 'asphalt', concrete: 'concrete', paving_stones: 'concrete',
  sett: 'cobblestone', cobblestone: 'cobblestone', unhewn_cobblestone: 'cobblestone',
  // Lombard Street's crooked block (owner's appearance pass, 2026-10-02): red brick, not the asphalt it fell back to
  bricks: 'brick', brick: 'brick', clay: 'brick',
  gravel: 'gravel', fine_gravel: 'gravel', compacted: 'gravel',
  ground: 'dirt', dirt: 'dirt', earth: 'dirt', grass: 'dirt', sand: 'dirt', wood: 'wood',
}
export const PAVE_STREETS = new Set(['pedestrian', 'living_street', 'residential', 'unclassified', 'tertiary', 'secondary', 'primary', 'service',
  'tertiary_link', 'secondary_link', 'primary_link'])

/** What a street is made of, when the mapper did not say: a guess from what kind of street it is. */
export function surfaceOf(tags: Record<string, string>): PackedEdge['surface'] {
  const tagged = SURFACES[tags.surface ?? '']
  if (tagged) return tagged
  const h = tags.highway
  if (h === 'path' || h === 'track') return 'dirt'
  if (h === 'footway' || h === 'pedestrian') return 'concrete'
  return 'asphalt'
}
const STREET_STAIR_W = 6.5

/** `stairStreet`: says of a street's name that its steps are a street, not a park's stair (parameter streets-of-stairs) */
export function widthOf(tags: Record<string, string>, stairStreet: (name: string) => boolean): number {
  const w = parseFloat(tags.width ?? '')
  if (Number.isFinite(w) && w > 0.5 && w < 40) return w
  // a flight of steps IN a sidewalk (OSM steps=sidewalk: Lombard's crooked block, Kearny, Filbert) is a sidewalk's width,
  // not the 3 m of a free-standing stairway (owner, 2026-10-16: Lombard's stairs "much narrower than in our model")
  if (tags.highway === 'steps' && tags.steps === 'sidewalk') return 1.5
  // a the river city STREET that is a flight of steps (Montmartre: Rue Foyatier, Maurice Utrillo, Chevalier de la Barre) runs wall to
  // wall, not the 3 m of a park stair: a narrow flight sat in a grass trough (2026-12-07)
  if (tags.highway === 'steps' && stairStreet(tags.name ?? '')) return STREET_STAIR_W
  // an ALLEY is one lane between walls, whatever class OSM gives it (Montclair Terrace, above Lombard's crooked block: a
  // residential street's 9 m and pavements made an 8 m corridor that levelled the Lombard beds and stairs 4 m up, 2026-10-16)
  if (tags.service === 'alley') return 4
  const lanes = parseInt(tags.lanes ?? '', 10)
  if (Number.isFinite(lanes) && lanes > 0) return Math.min(24, lanes * 3.2)
  switch (tags.highway) {
    case 'primary': return 12
    case 'secondary': return 10
    case 'tertiary': return 8.5
    case 'residential': case 'unclassified': return 7
    case 'living_street': return 6
    case 'pedestrian': return 6
    case 'service': return 4.5
    case 'cycleway': return 2.5
    default: return 3
  }
}

/** What the ride graph and the bridge builder need to know about a way, beyond its shape. */
/**
 * Which curbs carry a bus lane (PackedEdge `busSide`), from the tags the bay city and the river city use: `lanes:bus`/`lanes:psv`
 * (with :forward/:backward), `bus:lanes`/`psv:lanes` (with :forward/:backward; any `designated`), `busway`, `busway:right`,
 * `busway:left`, `busway:both`. Forward lanes are on the right of the way's direction, backward ones on its left; on a
 * one-way street an undirected lane is on the right unless `busway:left` says otherwise.
 */
export function busSide(t: Record<string, string>): 1 | 2 | 3 | undefined {
  const oneway = t.oneway === 'yes' || t.oneway === '-1'
  const n = (k: string): boolean => { const v = parseInt(t[k] ?? '', 10); return Number.isFinite(v) && v > 0 }
  const des = (k: string): boolean => /designated/.test(t[k] ?? '')
  const lane = (k: string): boolean => /^(lane|opposite_lane)$/.test(t[k] ?? '')
  let right = n('lanes:bus:forward') || n('lanes:psv:forward') || des('bus:lanes:forward') || des('psv:lanes:forward') || lane('busway:right')
  let left = n('lanes:bus:backward') || n('lanes:psv:backward') || des('bus:lanes:backward') || des('psv:lanes:backward') || lane('busway:left')
  const any = n('lanes:bus') || n('lanes:psv') || des('bus:lanes') || des('psv:lanes') || lane('busway')
  if (lane('busway:both')) { right = true; left = true }
  if (any && !right && !left) { if (oneway) right = true; else { right = true; left = true } }
  return right && left ? 3 : right ? 1 : left ? 2 : undefined
}

export function wayTags(t: Record<string, string>): Pick<PackedEdge, 'noBike' | 'kind' | 'service' | 'oneway' | 'layer' | 'bridge' | 'tunnel' | 'passage' | 'busSide'> {
  const layer = parseInt(t.layer ?? '', 10)
  const yes = (v: string | undefined): true | undefined => (v !== undefined && v !== 'no' ? true : undefined)
  return {
    kind: t.highway,
    ...(t.service ? { service: t.service } : {}),
    ...(t.oneway === 'yes' || t.oneway === '-1' ? { oneway: true } : {}),
    ...(Number.isFinite(layer) && layer !== 0 ? { layer } : {}),
    ...(yes(t.bridge) ? { bridge: true } : {}),
    ...(closedFootBridge(t) ? { noBike: true as const } : {}),
    ...(busSide(t) ? { busSide: busSide(t) } : {}),
    /*
     * A way through a building at street level — the arches through the Place des Vosges's Pavillon du Roi
     * (Rue de Birague) and Pavillon de la Reine (Rue de Béarn), a passage under an apartment block — is a
     * PASSAGE, not a tunnel: at grade, rideable, and drawn as an arch (render/passages.ts). As a tunnel it
     * was dropped from the ride graph and both classic ways into the Place des Vosges were dead ends.
     */
    // (covered=arcade/colonnade too: Galerie de Nemours, Place Colette, `covered=colonnade`, ran into a solid wall; owner, 2026-12-04)
    ...(t.tunnel === 'building_passage' || (COVERED_PASSAGE.test(t.covered ?? '') && !yes(t.tunnel)) ? { passage: true }
      : yes(t.tunnel) ? { tunnel: true } : {}),
  }
}

/** A North American street, kerb to kerb: the tagged width, or what a US street of this class is. */
export function widthOfNA(tags: Record<string, string>): number {
  const w = parseFloat(tags.width ?? '')
  if (Number.isFinite(w) && w > 0.5 && w < 40) return w
  // steps in a sidewalk are a sidewalk's width (see widthOf)
  if (tags.highway === 'steps' && tags.steps === 'sidewalk') return 1.5
  // an ALLEY is one lane between walls, whatever class OSM gives it (Montclair Terrace, above Lombard's crooked block: a
  // residential street's 9 m and pavements made an 8 m corridor that levelled the Lombard beds and stairs 4 m up, 2026-10-16)
  if (tags.service === 'alley') return 4
  const lanes = parseInt(tags.lanes ?? '', 10)
  if (Number.isFinite(lanes) && lanes > 0) return Math.min(24, lanes * 3.4 + 2.4)   // lanes plus parking
  switch (tags.highway) {
    case 'primary': return 14
    case 'secondary': return 12.5
    case 'tertiary': return 11
    case 'residential': case 'unclassified': return 9
    case 'living_street': return 7
    case 'pedestrian': return 8
    case 'service': return 5
    case 'cycleway': return 2.5
    // (a ramp with no lanes tagged is one lane and its shoulders — at the default 3 m no car would use it)
    case 'motorway_link': case 'trunk_link': return 5.8
    case 'motorway': case 'trunk': return 9.2
    default: return 3
  }
}

/** The sidewalk beside a North American street: wide, outside the kerb, and none beside an alley. */
export function pavementForNA(width: number): number {
  if (width < 5.5) return 0
  if (width < 9) return 2.4
  if (width < 13) return 3.2
  return 3.8
}
// track/bridleway added alongside footway/path/pedestrian/steps: a Presidio fire road or a park bridle path
// IS the trail, with no separate pavement to carve out of a phantom carriageway either side of it
export const isFoot = (t: Record<string, string>): boolean =>
  t.highway === 'footway' || t.highway === 'path' || t.highway === 'pedestrian' || t.highway === 'steps'
  || t.highway === 'track' || t.highway === 'bridleway'
