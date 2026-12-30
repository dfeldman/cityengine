/** What a map is to the bake: its box, how much of it is modelled, its settings (lib/bake/place.ts reads them from runtime/data/cities/<city>/maps). */
import type { StyleId } from '../city-model/buildings/facade.ts'
import type { RingFormThresholds } from '../city-model/buildings/ring-forms.ts'

/**
 * A DETAIL REGION beyond the detail box (docs/archive/VERSAILLES.md): modelled like the city inside its rings, or along its
 * line, plus `margin` metres. Nothing between regions is fetched but the ground and the fringe's massing, which is
 * how the old city reaches Versailles without baking the suburbs on the way.
 */
export interface DetailRegion {
  name: string
  /** metres beyond the rings' edges (or either side of the line) that still count as inside */
  margin: number
  /** [lat, lon] rings, each closed implicitly; inside ANY of them is inside the region */
  rings?: [number, number][][]
  /** a [lat, lon] polyline: a corridor `margin` metres either side */
  line?: [number, number][]
}

export interface CitySpec {
  id: string
  name: string
  /** where the ride starts, and the origin of the local metre grid */
  centre: { lat: number; lon: number }
  /** half-width of the box, in metres */
  radius: number
  /**
   * A box that is not a square round the centre: how far it reaches from the centre on each side, metres.
   * Absent sides are `radius`. The centre stays the origin of the metre grid and where the ride starts.
   */
  box?: { west?: number; east?: number; south?: number; north?: number }
  /**
   * The DETAIL box: how far the buildings, their facades and the street furniture are modelled, when that is
   * smaller than the box itself. The box reaches the places worth riding to — the hills's goes out to both
   * bridges — while the detail stays over the city (nobody wants Oakland's buildings baked because the Bay
   * Bridge's far end is in the box). Absent sides fall back to the box's.
   */
  detail?: { west?: number; east?: number; south?: number; north?: number }
  /**
   * More detail beyond the detail box: rings and corridors (detail.ts). The box must hold them; the coarse and
   * fine ground cover the whole box, the city data only the detail box and these.
   */
  regions?: DetailRegion[]
  /**
   * The WIDE fetch (roads, rails, water over the whole box outside the detail): the hills's bridges need it.
   * False where the box is grown only to hold regions, or the wide query would bake every suburban street between.
   */
  wide?: boolean
  /**
   * Whether the city is offered to the player. The work has gone into the hills and Central the old city, and a
   * half-built city in the menu is worse than no city: the others keep their specs (the boxes, the style
   * weights, the skylines are all real work worth keeping) but stay out of the menu until they are finished.
   * the bake still bakes one by name — this gates only what index.json lists.
   */
  live?: boolean
  /** a small test area cut from a real city (sf-mini): skips the landmark-manifest audit, which cannot apply */
  test?: boolean
  /** metres above sea level of local 0, when not the ground at the centre: a test area borrows its parent city's (the whole city's 32.94) */
  datum?: number
  /**
   * The city's own register of its STREET trees, when it has one (owner, 2026-09-28: "for certain cities we will
   * have official tree data for streets only"): 'datasf' is the hills's Street Tree List (tree-register.ts).
   * Where zones say `street: 'register'`, nothing is invented along the streets; elsewhere (Sausalito, in the
   * same box) the zone's invented rows are.
   */
  streetTrees?: 'datasf'
  /**
   * What the ground is where OSM mapped nothing — yards, verges, the inside of a block. Most cities are green
   * there; a dry one is not. Painting it concrete makes every courtyard read as a car park.
   */
  ground: 'grass' | 'sand' | 'dirt'
  styles: { id: StyleId; weight: number }[]
  /** regional character from bakery/lib/city-model/regions.json; omitted means 'default' */
  region?: string
  /**
   * Landmarks beyond the edge of the city box, drawn on the horizon (render/landmarks.ts). The camera's far
   * plane cannot reach them, so they are sky furniture, not scene meshes. `procedural` names a builder in
   * render/landmarks/procedural.ts.
   */
  skyline?: { name: string; lat: number; lon: number; procedural: string; heightM: number; bearing?: number; boost?: number; hx?: number; hz?: number }[]
  /**
   * Overrides for the footprint-form scan that flags buildings the slot kit cannot express
   * (`lib/city-model/buildings/ring-forms.ts`, run by the bake, LADDER §3c treatment 4+). Absent means the defaults, which
   * are the numbers the hills sweep of 621 downtown buildings was run with.
   *
   * These are per-city and not constants for a measured reason: OSM's REPRESENTATION of a curve varies far
   * more than curves do — 101 California is a cylinder somebody drew as a hundred 1 m steps, which is why
   * the `stair` score exists at all — and a new city's mappers will have different habits. Expect to check
   * the tallies on a new city's first bake and to move a number or two here, rather than editing the scorer.
   */
  ringForms?: Partial<RingFormThresholds>
  note: string
}

/** How far the box reaches from the centre on each side, in metres, plus `pad` all round. */
function extentOf(c: Pick<CitySpec, 'radius' | 'box'>, pad = 0): { west: number; east: number; south: number; north: number } {
  return {
    west: (c.box?.west ?? c.radius) + pad, east: (c.box?.east ?? c.radius) + pad,
    south: (c.box?.south ?? c.radius) + pad, north: (c.box?.north ?? c.radius) + pad,
  }
}

/** The DETAIL extents: where buildings and facades are modelled (the box's, where there is no detail box). */
function detailOf(c: Pick<CitySpec, 'radius' | 'box' | 'detail'>, pad = 0): { west: number; east: number; south: number; north: number } {
  const b = extentOf(c, 0)
  const d = c.detail
  return {
    west: (d?.west ?? b.west) + pad, east: (d?.east ?? b.east) + pad,
    south: (d?.south ?? b.south) + pad, north: (d?.north ?? b.north) + pad,
  }
}

/** The detail box as a lat/lon rectangle. */
export function detailBboxOf(c: Pick<CitySpec, 'radius' | 'box' | 'centre' | 'detail'>, pad = 0): { south: number; north: number; west: number; east: number } {
  const e = detailOf(c, pad)
  const mLat = 111_320
  const mLon = 111_320 * Math.cos((c.centre.lat * Math.PI) / 180)
  return {
    south: c.centre.lat - e.south / mLat, north: c.centre.lat + e.north / mLat,
    west: c.centre.lon - e.west / mLon, east: c.centre.lon + e.east / mLon,
  }
}
