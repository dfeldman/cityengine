/**
 * How wide the pavement is beside a street, and how big a surface tile is.
 *
 * In its own file because the baker and the renderer both need it and must agree exactly: the baker unions
 * the pavement polygons with these widths, and the renderer streams the result by these tiles.
 *
 * A fixed two metres a side is wrong at both ends. OSM's `width` is the carriageway, and on the Marais's
 * service alleys that is three metres — a single lane between two walls, with a kerb if it has one at all.
 * Giving it four metres of pavement produced a street with half a lane of road down the middle of a plaza.
 *
 *   under 4 m   a lane between buildings; no pavement, no kerb
 *   4 – 6 m     one lane and a step at the side
 *   6 – 9 m     two narrow lanes and a proper pavement
 *   over 9 m    a street with room for everything
 *
 * Markings agree with this by construction: the road shader only paints a centre line above a half-width of
 * 2.6 m, so exactly the streets that get two lanes here are the ones that get a line down the middle.
 */
export function pavementFor(width: number): number {
  if (width < 4.0) return 0
  if (width < 6.0) return 1.1
  if (width < 9.0) return 1.8
  return 2.4
}

/** The tile the baked surfaces are cut to. The renderer streams them at this size. */
export const SURFACE_TILE = 200

/*
 * MAIN ROADS' TAGGED WIDTHS (owner, 2026-12-04, the D910 to Versailles at A892-3GGZ: "the road is actually wide, but we
 * mark it as a narrow road … so you can't go around"). `lanes=2` gave a 6.4 m CORRIDOR, less two 1.8 m pavements: a
 * 2.8 m carriageway, one lane, and the rider held behind every car. ~3 400 primary and ~2 300 secondary edges in
 * paris-centre were at that 2.8 m floor. OSM's lane count describes the carriageway, so on a main road it is
 * kept whole, with the painted cycle lanes and parking strips the way's tags add, capped per class. Lesser streets
 * keep the old rule: a lane-tagged Marais street widened 3 m would push its pavements into the façades.
 * NEEDS A REBAKE of every Paris city to take effect (docs/ROAD-WIDTHS-PENDING.md).
 */
/** the classes whose tagged lanes/width are kept as the carriageway, and the widest each may come out, m */
const MAIN_MAX: Record<string, number> = { primary: 18, primary_link: 9, secondary: 15, secondary_link: 8, tertiary: 12, tertiary_link: 7 }
/** a painted cycle lane (`cycleway*=lane`), each side, m */
const CYCLE_LANE_W = 1.5
/** a parking strip in the road, each side, m (half of it where the cars stand half on the kerb) */
const PARKING_W = 2.0
/** never narrower than this, m (a tagged lane count's carriageway can still be one lane) */
const MAIN_MIN = 3.2

/** a main road's carriageway from its tags, or null where it is not a main road */
export function mainCarriageway(t: Record<string, string>, tagged: number): number | null {
  const max = MAIN_MAX[t.highway]
  if (max === undefined) return null
  const oneway = t.oneway === 'yes' || t.oneway === '-1'
  const side = (k: 'left' | 'right', pre: string, ok: RegExp): string | undefined =>
    [t[`${pre}:${k}`], t[`${pre}:both`], t[pre]].find((v) => v !== undefined && ok.test(v))
  // a tagged WIDTH is left to the old rule (less its pavements): French mappers give the whole street — Versailles's Rue
  // de l'Orangerie (width=14) and Rue Robert de Cotte (width=8) kept as carriageways put their pavements half in the façades
  if (t.width !== undefined) return null
  let extra = 0
  for (const k of ['left', 'right'] as const) {
    // (an undirected `cycleway=lane` on a one-way street is one lane, on its right)
    const cyc = t[`cycleway:${k}`] ?? t['cycleway:both'] ?? (oneway && k === 'left' ? undefined : t.cycleway)
    if (cyc === 'lane') extra += CYCLE_LANE_W
    const park = side(k, 'parking', /./) ?? side(k, 'parking:lane', /./)
    if (park && /^(lane|street_side|on_street|parallel|diagonal|perpendicular)$/.test(park)) extra += PARKING_W
    else if (park && /^(half_on_kerb)$/.test(park)) extra += PARKING_W / 2
  }
  // (the cap bounds what the tags ADD: a tagged width over it — the Place Charles de Gaulle's 19.2 m — stands)
  return Math.max(MAIN_MIN, Math.min(Math.max(max, tagged), tagged + extra))
}
