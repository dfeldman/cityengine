/**
 * The facade grammar. This is the centre of the game's look, so it is worth saying plainly what problem it
 * solves.
 *
 * Render OSM buildings the obvious way — extrude the footprint, wrap it in a tiling brick texture — and a city
 * comes out looking like one building copied two thousand times. The eye reads a street by its RHYTHM: how
 * wide the bays are, where the floor lines fall, how the ground floor differs from the ones above it, where
 * the wall stops and the cornice begins. Get that wrong and no amount of texture resolution rescues it; get it
 * right and even plain art reads as a real street.
 *
 * So nothing here tiles by height. A facade is PLANNED:
 *
 *      style          ──►  storey bands  ──►  bays  ──►  cells        ──►  features
 *      (haussmann)         ground 4.6 m       every       one window       continuous iron
 *                          5 × 3.2 m          2.9 m       per bay, the     balcony at levels
 *                          mansard 3.0 m      along       ground ones      2 and 5; cornice
 *                                             the wall    shopfronts       under the mansard
 *
 * Three rules hold the whole thing together, and the tests pin all three:
 *
 *   1. **Bays are chosen per wall and shared by every storey**, so windows line up vertically. A facade whose
 *      windows wander is the single most obvious tell that a city is generated.
 *   2. **Ground, middle and top are different by construction.** Real buildings meet the pavement with doors
 *      and shops and meet the sky with a cornice. A building whose ground floor is just another row of windows
 *      looks like a model of a building.
 *   3. **Every random choice comes from the building's own seed**, derived from its OSM way id. Re-baking a
 *      city leaves every building exactly as it was, and two buildings side by side are never the same.
 *
 * What comes out is geometry-independent: `planFacade` knows nothing about Babylon. `render/buildings.ts`
 * turns a plan into meshes and `tools/facadegen` paints the atlas the cells point at. That split is what makes
 * the grammar testable, which for the part of the game that decides whether it looks good is the point.
 */
import stylesData from '../../../../runtime/data/buildings/styles.json' with { type: 'json' }

export type StyleId =
  | 'haussmann' | 'brownstone' | 'classical' | 'brick' | 'bauhaus' | 'brutalist' | 'skyscraper' | 'marais'
  | 'tenement' | 'chicago' | 'victorian' | 'vosges' | 'opera' | 'operaGlass'
  // San Francisco's own (SF_PLAN.md §3): the Marina's 1930s stucco, the Edwardian apartment block, Chinatown
  | 'stucco' | 'sfapartment' | 'chinatown' | 'edwardian'
  // shared: the post-war residential tower, which every city has and which is NOT an office block
  | 'towerblock'
  // the Presidio's and the old forts' (owner, 2026-10-02, 2026-10-17): the Army's white clapboard, its brick, and its
  // Mission Revival stucco — all under red roofs
  | 'presidio' | 'presidioBrick' | 'presidioStucco'
  // Sausalito's (owner, 2026-10-06): Cape Cod cedar shingle
  | 'capecod'
  // Fisherman's Wharf (owner, 2026-10-16): painted timber restaurants and gift shops under striped canvas
  | 'wharf'
  // San Francisco's commercial streets (owner, 2026-10-21): the shop-and-flats of Mission Street and the one-storey shop
  // building, drawn with other styles' paintings (`Style.art`)
  | 'shopflats' | 'storefront'
  // …and its apartment blocks (owner, 2026-10-21: the Edwardian bay-window flats were every apartment building in the city):
  // the Beaux-Arts apartment hotel, the brick one, the Mediterranean, the cheap modern box and the better modern block
  | 'aptclassical' | 'aptbrick' | 'aptmed' | 'aptmodern' | 'aptluxe'
  // …and the same proportions in stucco, for a label that saw render where the style paints wood (appearance research)
  | 'flatsstucco' | 'shopflatsstucco'
  // Paris after 1945 (owner, 2026-11-04: the generic modern box had no doors and nothing on it): PostwarDress
  | 'parismodern'

export type GroundKind = 'shopfront' | 'stoop' | 'arcade' | 'glazed' | 'recessed' | 'plain' | 'garage'
export type TopKind = 'cornice' | 'parapet' | 'mansard' | 'entablature' | 'flatband' | 'crown' | 'gable'
export type WindowKind = 'french' | 'sash' | 'pedimented' | 'punched' | 'ribbon' | 'recessed' | 'curtain' | 'casement'
  | 'chicago' | 'vosges' | 'opera' | 'operaGlass'

export interface Palette {
  wall: string
  trim: string
  roof: string
  accent: string
  /*
   * The ground floor, where it is painted differently from the rest — which it very often is: a shopfront in
   * a dark colour under pale flats, a stone or tiled base under render, a garage front (user, 2026-09-22:
   * "many buildings have a first floor in a different color from the upper floors"). Absent means the wall's
   * own colour, as before.
   */
  ground?: string
  /** how often this palette is drawn against the others in its list (default 1): San Francisco's lofts are mostly red brick */
  weight?: number
  /** the window glass's tint (#rrggbb) for buildings drawn with this palette — becomes `FacadePlan.glassTint`; pale values also
   *  brighten the pane (facade-material.ts GLASS_PALE_GAIN). Absent: the style's painted dark glass. */
  glass?: string
}

export interface Style {
  id: StyleId
  name: string
  note: string
  levels: [number, number]
  levelHeight: [number, number]
  groundHeight: [number, number]
  bayWidth: [number, number]
  pier: [number, number]
  window: { kind: WindowKind; widthFrac: [number, number]; heightFrac: [number, number]; sill: number }
  ground: GroundKind
  top: TopKind
  cornice: { depth: number; height: number }
  stringCourse: boolean
  balcony?: { levels: number[]; kind: 'iron' | 'slab'; depth: number; continuous: boolean }
  pilasters?: boolean
  slabBands?: boolean
  setbacks?: boolean
  reveal?: number
  /** features beyond the bands every style has: New York's fire escapes, San Francisco's bay windows */
  /** bayWindows: true = a Victorian's one bay on its narrow front; 'stacks' = an apartment block's bays up a wide one */
  features?: { fireEscape?: boolean; bayWindows?: boolean | 'stacks' }
  palettes: Palette[]
  /**
   * A style that paints nothing of its own: its windows, wall cells and wall page are this style's, and its ground storey
   * `groundArt`'s. The atlas is full (159 of 160 cells, 2026-10-21) and a new look is mostly new proportions, palettes
   * and dressing on paintings that already exist.
   */
  art?: StyleId
  groundArt?: StyleId
}

export const STYLES = stylesData.styles as unknown as Style[]
const BY_ID = new Map(STYLES.map((s) => [s.id, s]))

export function style(id: StyleId): Style {
  const s = BY_ID.get(id)
  if (!s) throw new Error(`unknown style ${id}`)
  return s
}

/* ------------------------------------------------------------------ randomness

   A building's look has to survive a re-bake unchanged, so every choice is drawn from a small deterministic
   generator seeded with the building's OSM id. mulberry32: four lines, good enough spread, and the same
   stream every time. */

export function rng(seed: number): () => number {
  let a = (seed ^ 0x9e3779b9) >>> 0
  return () => {
    a = (a + 0x6d2b79f5) >>> 0
    let t = a
    t = Math.imul(t ^ (t >>> 15), t | 1)
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61)
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296
  }
}
const pick = <T,>(r: () => number, xs: readonly T[]): T => xs[Math.min(xs.length - 1, Math.floor(r() * xs.length))]

/**
 * What a commercial building wears on its street front, drawn per building from its own seed. Before this every loft in
 * SoMa had the same flat parapet and every modern block the same white band (owner, 2026-10-21: "make them have a
 * more realistic variety"): neighbours differed only in paint. The street front is where a building spends its money —
 * the cornice, the piers, the name panel are on the street wall and the side and back walls are plain — so all of it
 * except the roof's overhang goes on street-facing walls only, which also keeps it off the phone's triangle budget.
 */
export interface Dress {
  /**
   * the top: the style's own band (`plain`); a corbelled brick cornice stepping out in three courses; a pressed-metal
   * cornice on brackets; a raised name panel at the middle of the street front (strip retail's sign board, a loft's
   * date stone); a flat roof slab overhanging every wall
   */
  cap: 'plain' | 'corbel' | 'bracket' | 'panel' | 'overhang'
  /** metres the parapet rises above the style's usual coping */
  parapet: number
  /** brick piers between the bays, from the shop cornice up: the daylight factory's front */
  piers: boolean
  /** a band at every floor line above the first: a brick belt course, a modern block's slab edges */
  belts: boolean
  /** a cornice over the shop storey */
  base: boolean
  /** a flat metal canopy over the glazed ground storey */
  canopy: boolean
  fireEscape: boolean
  /** thin vertical fins between the bays */
  fins: boolean
  /** balconies on alternate bays above the ground storey */
  balconies: boolean
  /** the name panel's share of the wall */
  panel: number
  /**
   * How much of the street front is shop. Paris is shops all along under cream flats, and the grammar was written there;
   * San Francisco's commercial buildings very often have no shop at all — an office's or a warehouse's ground floor of
   * windows — or one, with its door in the middle of the front (owner, 2026-10-21). Walls off the street never have one.
   */
  shops: 'all' | 'one' | 'none'
  /** bay windows up the street front from the first floor, two bays wide: the shop-and-flats', a modern block's box bays */
  bays: boolean
  /** groups of bays painted in the accent colour from the first floor up: the cheap modern block's colour panels */
  blocks: boolean
  /**
   * A label's street front at eye level (appearance research v5): how many garage doors, how much of it is shop, and
   * whether the door is at the pavement or up a stoop. San Francisco's fronts mix them — a garage, a stoop, a garage
   * (owner, 2026-10-22: built-in garages are everywhere, houses above all) — so when this is set it decides every ground
   * bay of the street wall itself, each from whichever style has the painting, and the shopping-street rule does not
   * apply: a front a photograph shows without a shop gets none.
   */
  ground?: GroundMix
  /** a label's count of bay-window stacks up the street front (2: two or more); replaces the style's own bays */
  bayStacks?: number
  /** a label's gable or false front over the street front, or none (false) where the style would draw one */
  gable?: boolean
  /** a label's bay plan (Feature.shape) */
  bayShape?: 'angled' | 'square' | 'rounded'
  /**
   * A painted lady (owner, 2026-10-22: the Victorians are rarer than the stucco blocks, but they are what San Francisco
   * is famous for and what draws the eye — a library of their own, never flattened to a box). The three kinds a
   * passer-by tells apart: the Italianate's flat top on big brackets over slanted bays; the Stick house's square bays,
   * false-front gable and vertical trim; the Queen Anne's corner turret, gable and curves. Each is drawn with hoods over
   * its windows and its trim in its own colour.
   */
  victorian?: 'italianate' | 'stick' | 'queen_anne'
  /** a label's balconies: iron railings at the windows, or platforms to stand on */
  balconyKind?: 'balconettes' | 'projecting'
  /** a front with no windows above the ground floor, or almost none: a warehouse's, a big store's (wave 6: window rows
   *  drawn on blank walls) */
  blank?: boolean
  /** a label's garage door colour: the paintings' doors are dark, and a white roll-up door is half of a stucco front */
  garageTint?: string
  /** the window glass's colour (#rrggbb), multiplying the room behind it and a little of the reflection: a pale building's
   *  dark-blue or green glazing (docs/archive/plans/paris-restyle-panoramax.md). Packed into the vertex alpha (buildings.ts glassCode). */
  glassTint?: string
  /** how ornamented the front is (a label's): `rich` puts hoods over the windows of any style */
  ornament?: 'plain' | 'some' | 'rich'
  /** how much of a label's shop bays is glass: `full` is a modern store's glazed front, `little` a few windows */
  shopGlass?: 'full' | 'partial' | 'little'
  /** a fascia band over the shops, in the accent colour, where the shop names go */
  fascia?: boolean
  /** raised loading docks along the garage bays */
  docks?: boolean
  /** the colour a label's bays are painted, where it is not the wall's */
  bayTint?: string
  /** a mural over the ground floor: painted in bright bands, a cartoon of one */
  mural?: boolean
  /**
   * An open parking garage (a special case, appearance research 2026-10-22): every storey above the ground an open deck —
   * a dark opening over a solid spandrel at the floor line — and no windows at all.
   */
  decks?: boolean
  /** blank on every wall, not only the street's: a pump canopy's edge is a fascia all round */
  solid?: boolean
  /** a Haussmann front's own variations (`ParisDress`) */
  paris?: ParisDress
  /** a Paris post-war front's (`PostwarDress`) */
  postwar?: PostwarDress
}

/**
 * A Paris block of 1950–2000, front by front (owner, 2026-11-04: "a generic box with evenly spaced windows and no doors or
 * decoration at all"). What the real ones share is a few parts combined differently: set-back top storeys behind a terrace
 * rail (the gabarit's), balconies of one kind or another, a stone plinth, a lobby door under a canopy among the shops.
 */
export interface PostwarDress {
  /** storeys set back at the top, each `atticStep` m further in (buildings.ts draws them on an inset ring) */
  attic: number
  atticStep: number
  /** continuous slab balconies on every upper storey; on every other one; in pairs of bays; a rail at each French window; none */
  balconies: 'continuous' | 'alternate' | 'pairs' | 'rails' | 'none'
  /** the end bays framed by a pier proud of the wall, full height: the 1960s front's frame */
  frame: boolean
  /** a canopy over the lobby door */
  doorCanopy: boolean
  /** the lobby door's own paint and its glass surround's */
  door: string
  /** a mock tower up the middle bay: piers either side in the trim, rising past the roof (owner, 2026-11-05, Espace Lumière) */
  tower?: boolean
  /** a coping band in the trim along the roofline */
  coping?: boolean
  /** glass balcony rails instead of iron, on deeper slabs (owner, 2026-11-05 photos) */
  glassRail?: boolean
  /** ground storey set back behind piers, inviting the pedestrian in */
  inset?: boolean
}

/** how often a Paris post-war front shows each part (PostwarDress); tune here */
export const POSTWAR_ODDS = {
  attic: [['0', 25], ['1', 45], ['2', 30]] as [string, number][],
  // (owner, 2026-11-05: "ones that are apartments should have balconies in most cases - either wraparound or per apartment")
  balconies: [['rails', 25], ['continuous', 28], ['alternate', 12], ['pairs', 27], ['none', 8]] as [PostwarDress['balconies'], number][],
  tower: 0.3, coping: 0.8, glassRail: 0.5, inset: 0.35,
  frame: 0.3, doorCanopy: 0.55, belts: 0.4, fins: 0.12, canopy: 0.35, plinth: 0.7,
  shops: [['several', 45], ['all', 15], ['one', 20], ['none', 20]] as [GroundMix['shops'], number][],
  garage: 0.25,
}
const POSTWAR_DOORS = ['#2a2c2e', '#3b3f42', '#5b4a3a', '#1f2a36', '#6b6e70']

/**
 * A Haussmann front, building by building (owner, 2026-10-29: "The most important improvement is to improve the facade
 * generator since it's used everywhere. Buildings are very similar but not all the same with different balconies and
 * decorations and awnings at street level"). Every one had the same two continuous balconies on every wall and nothing
 * else; the street is made of the same parts, combined differently front to front:
 */
export interface ParisDress {
  /** the storeys (by index) with the continuous iron balcony: the étage noble's and the one under the mansard, or one */
  balconies: number[]
  /** a balcony across the middle bays only, on these storeys: the richer fronts' */
  centre: number[]
  /** the iron rail in every other upper window (the garde-corps at a French window), in some of them, or none */
  railings: 'all' | 'some' | 'none'
  /** a moulded cornice over the windows of these storeys; `deep`, two-tiered */
  hoods: number[]
  deep: boolean
  /** the carved consoles under the first balcony */
  consoles: boolean
  /**
   * From the owner's street-view frames (2026-10-29, Rue Mayet: "all similar but the window placement, exact height, presence
   * of balconies or false balconies, door color, exact shade of cream varies quite a bit"): a moulded stone frame round
   * every upper window; a row of small consoles under the main cornice; the carriage door's paint; the share of windows
   * with a box of plants on the sill.
   */
  surrounds: boolean
  modillions: boolean
  door: string
  plants: number
  /**
   * And from the richer streets' (Rue Bouchut, 2026-10-29: "the really nice hausmanns in expensive areas … a more polished
   * look" — "also note the lines on the lower section"): how many storeys from the ground are RUSTICATED, the stone cut in
   * horizontal grooves; a glazed bow window up the middle of the front, between the balcony floors; the storeys with a
   * balcony of its own at each window, on consoles.
   */
  rustic: number
  oriel: boolean
  single: number[]
  /**
   * From photo surveys of ordinary fronts (2026-11-04): a stone pediment over the étage noble's windows, triangular or
   * segmental (alternating on some fronts); a keystone at every window head; a stone string course (bandeau) at the floor
   * lines; quoins at the wall's two ends; a carved panel (allège) under the noble windows; the noble balcony in stone
   * balusters instead of iron. All optional: absent is off.
   */
  pediments?: 'triangle' | 'segment' | 'alternate'
  keystones?: boolean
  bandeaux?: boolean
  quoins?: boolean
  alleges?: boolean
  stoneNoble?: boolean
}

export interface GroundMix {
  garages: number
  shops: 'none' | 'one' | 'several' | 'all'
  entrance: 'at_grade' | 'stoop' | 'none'
  /** the door is an arched opening (a Mediterranean block's, a Beaux-Arts lobby's) */
  arched?: boolean
}

const weighted = <T,>(r: () => number, xs: readonly [T, number][]): T => {
  let x = r() * xs.reduce((t, [, w]) => t + w, 0)
  for (const [v, w] of xs) if ((x -= w) <= 0) return v
  return xs[xs.length - 1][0]
}

/**
 * A labelled Paris modern front's (`bauhaus` ribbon windows, `skyscraper` curtain wall) lobby, roofline and balconies: the
 * SF dressers gave them none, so they stood doorless (owner, 2026-11-05). `balconies` is the label's word, if it said one.
 */
export function labelPostwar(seed: number, office: boolean, balconies?: string): Partial<Dress> {
  const r = rng(seed ^ 0x9e3779b)
  const kind: PostwarDress['balconies'] = office ? 'none'
    : balconies && ['continuous', 'alternate', 'rails', 'pairs', 'none'].includes(balconies) ? balconies as PostwarDress['balconies']
    : weighted(r, POSTWAR_ODDS.balconies)
  const postwar: PostwarDress = { attic: 0, atticStep: 0, balconies: kind, frame: false, doorCanopy: true,
    door: pick(r, POSTWAR_DOORS), tower: !office && r() < POSTWAR_ODDS.tower, coping: true,
    glassRail: r() < POSTWAR_ODDS.glassRail, inset: r() < POSTWAR_ODDS.inset }
  return { postwar, canopy: false, shops: 'all', ground: { garages: 0, shops: office ? 'one' : 'several', entrance: 'at_grade' } }
}

/** A palette from a list, by weight where the list gives weights. One draw from `r` either way, so nothing downstream moves. */
export function pickPalette(r: () => number, list: readonly Palette[]): Palette {
  if (!list.some((p) => p.weight !== undefined)) return pick(r, list)
  return weighted(r, list.map((p) => [p, p.weight ?? 1] as [Palette, number]))
}

/** The palette `planFacade` gives building `seed` from this list: what the far city paints it, so it does not change colour as it nears. */
export function paletteFor(seed: number, list: readonly Palette[]): Palette {
  return pickPalette(rng(seed), list)
}

/**
 * Decide what a building is, from what OSM said about it plus the city's own character.
 *
 * OSM almost never tags architectural style, so this is inference, and it is deliberately conservative: the
 * strong signals (a 30-storey building is not a brownstone; a tagged brick building is brick) win, and
 * everything else falls back to what the city says is typical. `cityStyles` is a weighted list from the baked
 * package — Paris is mostly haussmann, Brooklyn mostly brownstone — which is what stops every city on earth
 * from looking like the same city.
 */
export function chooseStyle(
  tags: { levels?: number; material?: string; building?: string; height?: number },
  cityStyles: readonly { id: StyleId; weight: number }[],
  seed: number,
): StyleId {
  const r = rng(seed ^ 0x5f356495)
  const levels = tags.levels ?? (tags.height ? Math.max(1, Math.round(tags.height / 3.5)) : undefined)

  /*
   * What the building is FOR comes before how tall it is. A thirty-storey block of flats is not an office
   * tower, and inferring one from height alone put a glass curtain wall on every hill crest in San Francisco
   * — Russian Hill, Nob Hill, the Marina (user, 2026-09-22: "the style of The Royal Towers and nearby
   * buildings is very wrong"). OSM does tag this, on `building`, and we were throwing it away.
   */
  const home = tags.building
  if (levels !== undefined && levels >= 9 && home !== undefined &&
      ['apartments', 'residential', 'dormitory', 'hotel'].includes(home)) {
    const tb = cityStyles.find((c) => c.id === 'towerblock')
    if (tb) return 'towerblock'
  }

  // Height decides before anything else: nothing tall is a row house, nothing short is a curtain wall —
  // except that in a city of Chicago School towers (10–20 storeys of terracotta, not glass) tall can be either
  if (levels !== undefined && levels >= 12) {
    const cs = cityStyles.find((c) => c.id === 'chicago')
    const sk = cityStyles.find((c) => c.id === 'skyscraper')
    if (cs && levels <= 20 && tags.material !== 'glass') {
      return r() * (cs.weight + (sk?.weight ?? 0)) < cs.weight ? 'chicago' : 'skyscraper'
    }
    return 'skyscraper'
  }

  // A tagged material is a fact about the building, not a guess about the neighbourhood.
  const m = tags.material
  if (m === 'brick') return 'brick'
  if (m === 'glass' && (levels ?? 0) >= 4) return 'skyscraper'
  if (m === 'concrete' && (levels ?? 0) >= 4) return 'brutalist'

  // Otherwise: the city's own mix, with styles that cannot accommodate this height filtered out.
  const feasible = cityStyles.filter(({ id }) => {
    if (levels === undefined) return id !== 'skyscraper'
    const [lo, hi] = style(id).levels
    return levels >= lo - 1 && levels <= hi + 2
  })
  const pool = feasible.length > 0 ? feasible : cityStyles.filter((c) => c.id !== 'skyscraper')
  if (pool.length === 0) return 'brick'

  const total = pool.reduce((t, c) => t + c.weight, 0)
  let x = r() * total
  for (const c of pool) {
    x -= c.weight
    if (x <= 0) return c.id
  }
  return pool[pool.length - 1].id
}

/** a Haussmann palette's wall and trim, a few per cent lighter or darker and warmer or whiter (planFacade) */
export function shadeCream(p: Palette, r: () => number): Palette {
  const k = 0.95 + r() * 0.08, warm = (r() - 0.5) * 0.06
  const shade = (hex: string): string => {
    const c = [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255)
    const out = [c[0] * k * (1 + warm), c[1] * k, c[2] * k * (1 - warm)]
    return '#' + out.map((v) => Math.round(Math.max(0, Math.min(1, v)) * 255).toString(16).padStart(2, '0')).join('')
  }
  return { ...p, wall: shade(p.wall), trim: shade(p.trim) }
}
