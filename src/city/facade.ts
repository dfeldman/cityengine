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
 * What comes out is geometry-independent: `planFacade` knows nothing about Babylon. `src/render/buildings.ts`
 * turns a plan into meshes and `tools/facadegen` paints the atlas the cells point at. That split is what makes
 * the grammar testable, which for the part of the game that decides whether it looks good is the point.
 */
import stylesData from '../../runtime/data/buildings/styles.json' with { type: 'json' }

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

/** Whose paintings a style's windows and walls are (`Style.art`): its own, unless it borrows. */
export const artOf = (id: StyleId): StyleId => BY_ID.get(id)?.art ?? id
/** …and its ground storey's. */
export const groundArtOf = (id: StyleId): StyleId => BY_ID.get(id)?.groundArt ?? artOf(id)

/** The wall page a material binds for a page name — a style, or a style's `-far` page — following a borrowed style to its art. */
export function wallPageOf(page: string): string {
  const far = page.endsWith('-far')
  const id = (far ? page.slice(0, -4) : page) as StyleId
  return BY_ID.has(id) ? `${artOf(id)}${far ? '-far' : ''}` : page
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

const between = (r: () => number, [lo, hi]: [number, number]): number => lo + r() * (hi - lo)
const pick = <T,>(r: () => number, xs: readonly T[]): T => xs[Math.min(xs.length - 1, Math.floor(r() * xs.length))]

/* ------------------------------------------------------------------ the plan */

export type StoreyKind = 'ground' | 'mid' | 'top' | 'attic'

export interface Storey {
  /** metres above the building's base */
  y0: number
  y1: number
  kind: StoreyKind
  /** 0 for the ground floor, counting up */
  index: number
}

export interface Cell {
  /** metres along the wall from its start */
  x0: number
  x1: number
  y0: number
  y1: number
  /** which painted element in the atlas: `<style>/<element>` plus a variant suffix */
  element: string
  /** 0–1 into the style's variant set, so neighbouring cells differ */
  variant: number
  /** this cell's own paint, where it is not the wall's: a modern block's colour panels (Dress.blocks) */
  tint?: string
}

export type FeatureKind = 'cornice' | 'balcony' | 'stringCourse' | 'sill' | 'slabBand' | 'pilaster' | 'parapet'
  | 'fireEscape' | 'bay' | 'gable' | 'bracket' | 'canopy' | 'panel' | 'turret'

/** Something that sticks out of the wall. Depth is metres proud of the facade plane. */
export interface Feature {
  kind: FeatureKind
  y0: number
  y1: number
  depth: number
  /** along-wall extent; absent means the whole wall */
  x0?: number
  x1?: number
  colour: string
  /** a bay's plan: three faces at 45° (the default), a box, or a curve */
  shape?: 'angled' | 'square' | 'rounded'
  /** a bay painted apart from its wall (the wall's colour when absent) */
  body?: string
  /** painted flat, not in the wall's stone: a door's paint, a box of plants */
  flat?: boolean
  /** a balcony's rail is a solid glass panel, not iron openwork */
  glass?: boolean
}

export interface FacadePlan {
  style: StyleId
  palette: Palette
  /** total height of the walled part, excluding any roof the roof builder adds */
  height: number
  levels: number
  storeys: Storey[]
  /** the plan for one wall, filled in by `planWall` */
  bayWidth: number
  window: { kind: WindowKind; widthFrac: number; heightFrac: number; sill: number }
  ground: GroundKind
  /** an institution (a school, a hospital, a church: `noShops`) — no fire escapes or apartment bay stacks either */
  institution?: boolean
  top: TopKind
  hasBalconyAt: (level: number) => boolean
  /** the palette's glass tint (Palette.glass), for the curtain-wall glass shader; a Dress.glassTint wins */
  glassTint?: string
  /** this building's own dressing, for the styles that have one (`DRESSERS`) */
  dress?: Dress
  /** no outside fire escapes whatever the style or dress says (Paris has none: PARIS_BUGS #169) */
  noFireEscape?: boolean
}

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
   *  dark-blue or green glazing (plans/paris-restyle-panoramax.md). Packed into the vertex alpha (buildings.ts glassCode). */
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
/** dimensions (m) */
export const POSTWAR_DIM = { atticStep: [1.4, 2.4], slab: 1.3, rail: 0.14, frameW: 0.45, frameD: 0.3, canopyD: 1.4, coping: 0.4, towerW: 1.0, towerD: 0.7, towerRise: 3.0, glassSlab: 1.6, glass: '#a9c2c8', insetD: 2.2, pierW: 0.8, soffit: 0.6, soffitShade: 0.55 }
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

/** how often a Haussmann front shows each of the photo-survey parts (ParisDress), by scheme; tune here */
export const PARIS_ODDS = {
  pediments: { classic: 0.35, noble: 0.45, late: 0.05, rich: 0.8 },
  keystones: { classic: 0.65, noble: 0.6, late: 0.3, rich: 0.85 },
  bandeaux: { classic: 0.85, noble: 0.8, late: 0.65, rich: 0.95 },
  quoins: { classic: 0.12, noble: 0.12, late: 0.05, rich: 0.35 },
  alleges: { classic: 0.25, noble: 0.3, late: 0.05, rich: 0.6 },
  stoneNoble: { classic: 0.08, noble: 0.15, late: 0, rich: 0.25 },
}
/** dimensions of those parts (m) */
const PARIS_DIM = { pedRise: 0.42, pedOver: 0.2, pedSteps: 4, keyW: 0.22, keyH: 0.34, bandH: 0.16, bandD: 0.06, quoinW: 0.55, quoinH: 0.32, allegeH: 0.55,
  /** depths kept 3 cm+ apart where parts overlap, or they z-fight at a few hundred metres (owner, 2026-12-07): quoins over the bandeaux and
   *  grooves, the French-window rail over the surround pilasters (0.06), the rustic grooves off the wall */
  quoinD: 0.09, railD: 0.1, grooveD: 0.03 }

export interface GroundMix {
  garages: number
  shops: 'none' | 'one' | 'several' | 'all'
  entrance: 'at_grade' | 'stoop' | 'none'
  /** the door is an arched opening (a Mediterranean block's, a Beaux-Arts lobby's) */
  arched?: boolean
}
type GroundBay = 'shop' | 'garage' | 'door' | 'stoop' | 'arch' | 'window'

/**
 * The ground bays of a street front, left to right, from a label's mix: the shops in the middle (all of it, or most, or
 * one or two bays), the garages at the ends, the door beside them. A front too narrow for all of it keeps the shops and
 * garages and loses the door last of all — a stoop or a lobby always finds a bay when there is one left.
 */
export function groundBays(bays: number, g: GroundMix): GroundBay[] {
  const out: GroundBay[] = Array(bays).fill('window')
  if (bays === 0) return out
  const nShop = g.shops === 'all' ? bays : g.shops === 'several' ? Math.max(2, Math.round(bays * 0.6)) : g.shops === 'one' ? (bays >= 5 ? 2 : 1) : 0
  const s0 = Math.floor((bays - Math.min(nShop, bays)) / 2)
  for (let b = s0; b < s0 + Math.min(nShop, bays); b++) out[b] = 'shop'
  // garages from the ends inwards, one end then the other
  // (two or more: most of what the shops and the door leave — a row of garages is the whole ground floor; wave 7)
  // (a special case asks for every free bay: garages ≥ 99)
  let garages = g.garages >= 99 ? bays : g.garages >= 2 ? Math.max(2, Math.round((bays - nShop - (g.entrance === 'none' ? 0 : 1)) * 0.75)) : g.garages
  for (let k = 0; garages > 0 && k < bays; k++) {
    const b = k % 2 === 0 ? k / 2 : bays - 1 - (k - 1) / 2
    if (out[b] === 'window') { out[b] = 'garage'; garages-- }
  }
  if (g.entrance !== 'none') {
    // the door: in the middle when the middle is free, else the free bay nearest it
    const free = out.map((k, b) => (k === 'window' ? b : -1)).filter((b) => b >= 0).sort((a, b) => Math.abs(a - (bays - 1) / 2) - Math.abs(b - (bays - 1) / 2))
    const at = free.length ? free[0] : out.lastIndexOf('garage') >= 0 && out.filter((k) => k === 'garage').length > 1 ? out.lastIndexOf('garage') : -1
    if (at >= 0) out[at] = g.entrance === 'stoop' ? 'stoop' : g.arched ? 'arch' : 'door'
  }
  return out
}

const GLAZED: StyleId[] = ['bauhaus', 'chicago', 'opera', 'operaGlass', 'skyscraper']
const MURAL = ['#d9573b', '#e8b33a', '#3f7fb5', '#5aa05a', '#b0498c']
/** how light a colour is, 0-1 (Rec. 601) */
const luminance = (hex: string): number => {
  const n = parseInt(hex.slice(1), 16)
  return (0.299 * ((n >> 16) & 255) + 0.587 * ((n >> 8) & 255) + 0.114 * (n & 255)) / 255
}
/** Which styles have each ground painting (the atlas: tools/facadegen). A bay borrows one when its own style has none. */
const GROUND_ART: Record<Exclude<GroundBay, 'window'>, { element: string; styles: StyleId[] }> = {
  shop: { element: 'shopfront', styles: ['tenement', 'brick', 'chinatown', 'wharf', 'marais', 'haussmann'] },
  garage: { element: 'garage', styles: ['edwardian', 'stucco'] },
  stoop: { element: 'stoop', styles: ['victorian', 'presidioStucco', 'presidio', 'presidioBrick', 'brownstone', 'capecod'] },
  door: { element: 'recessed', styles: ['sfapartment', 'towerblock', 'brutalist'] },
  arch: { element: 'arcade', styles: ['classical', 'vosges'] },
}

/** The painting for a ground bay: the building's own ground or wall art's when it has one, else the first that does. */
function groundElement(kind: Exclude<GroundBay, 'window'>, art: StyleId, groundArt: StyleId, glass?: Dress['shopGlass']): string {
  // (a shop that is all glass is a modern store's glazed front; one with little glass, the style's own windows)
  if (kind === 'shop' && glass === 'full') return `${GLAZED.includes(art) ? art : 'bauhaus'}/glazed`
  if (kind === 'shop' && glass === 'little') return `${art}/window`
  const g = GROUND_ART[kind]
  // (the Marina's garage is an arch: only a building drawn with the Marina's own windows gets one — wave 9, arched
  //  garages on modern boxes and panel blocks read as invented arches)
  if (kind === 'garage') return `${art === 'stucco' ? 'stucco' : 'edwardian'}/garage`
  const own = g.styles.includes(groundArt) ? groundArt : g.styles.includes(art) ? art : g.styles[0]
  return `${own}/${g.element}`
}

const weighted = <T,>(r: () => number, xs: readonly [T, number][]): T => {
  let x = r() * xs.reduce((t, [, w]) => t + w, 0)
  for (const [v, w] of xs) if ((x -= w) <= 0) return v
  return xs[xs.length - 1][0]
}

const NO_DRESS: Dress = { cap: 'plain', parapet: 0, piers: false, belts: false, base: false, canopy: false, fireEscape: false,
  fins: false, balconies: false, panel: 0.5, shops: 'all', bays: false, blocks: false }

/**
 * The styles that dress, and how. The weights are judgement, checked against the 50 SoMa and Mission lofts and 32 modern
 * blocks labelled from street photographs (data/appearance/training.json): about a third of the "lofts" really are brick
 * warehouses, the rest one- and two-storey shop buildings with a raised sign parapet or a plain coping.
 */
const DRESSERS: Partial<Record<StyleId, (r: () => number, levels: number) => { dress: Dress; groundPaint?: string }>> = {
  /*
   * Haussmann's fronts (ParisDress). Storey 0 is the shops, the étage noble is the second floor above the entresol
   * where the building has one (storey 2 of six or more; 1 of fewer), and the mansard is the top storey; the last
   * full storey under it carries the second balcony. The schemes, by how often a street shows them: the classic pair;
   * the étage noble alone; the plainer late-century front, a balcony only under the mansard; the rich front, with a
   * balcony across the middle on the floor above the noble one too.
   */
  haussmann: (r, levels) => {
    const noble = levels >= 6 ? 2 : 1
    const under = levels - 2
    const scheme = weighted(r, [['classic', 45], ['noble', 20], ['late', 20], ['rich', 15]] as const)
    const pair = under > noble ? [noble, under] : [noble]
    const paris: ParisDress = {
      balconies: scheme === 'noble' ? [noble] : scheme === 'late' ? (under > noble ? [under] : [noble]) : pair,
      centre: scheme === 'rich' && noble + 1 < under ? [noble + 1] : [],
      // (nearly every French window has its iron rail: the street-view frames show them on almost every front)
      railings: weighted(r, scheme === 'late' ? [['all', 70], ['some', 25], ['none', 5]] : [['all', 88], ['some', 10], ['none', 2]]),
      hoods: scheme === 'late' ? [] : scheme === 'rich' ? [noble, noble + 1] : r() < 0.7 ? [noble] : [],
      deep: scheme === 'rich' || r() < 0.3,
      consoles: scheme !== 'late' && r() < 0.65,
      surrounds: scheme === 'late' ? r() < 0.5 : r() < 0.85,
      modillions: scheme === 'rich' || (scheme !== 'late' && r() < 0.5),
      door: weighted(r, [['#1f2a44', 5], ['#24382d', 3], ['#4a1f22', 2], ['#141516', 3], ['#5a4632', 1.5], ['#2e3f52', 1.5]]),
      plants: r() < 0.45 ? 0.08 + r() * 0.2 : 0,
      rustic: weighted(r, scheme === 'late' ? [[1, 55], [0, 45]] : scheme === 'rich' ? [[2, 75], [1, 25]] : [[2, 40], [1, 45], [0, 15]]),
      oriel: scheme === 'rich' && r() < 0.55,
      single: scheme === 'rich' && noble + 2 < under ? [noble + 2] : scheme === 'classic' && noble + 1 < under && r() < 0.3 ? [noble + 1] : [],
      pediments: r() < PARIS_ODDS.pediments[scheme] ? weighted(r, [['triangle', 25], ['segment', 50], ['alternate', 25]] as const) : undefined,
      keystones: r() < PARIS_ODDS.keystones[scheme],
      bandeaux: r() < PARIS_ODDS.bandeaux[scheme],
      quoins: r() < PARIS_ODDS.quoins[scheme],
      alleges: r() < PARIS_ODDS.alleges[scheme],
      stoneNoble: r() < PARIS_ODDS.stoneNoble[scheme],
    }
    return { dress: { ...NO_DRESS, paris } }
  },
  brick: (r, levels) => {
    const low = levels <= 2
    const cap = weighted<Dress['cap']>(r, low
      ? [['plain', 30], ['corbel', 20], ['bracket', 10], ['panel', 40]]
      : [['plain', 30], ['corbel', 35], ['bracket', 20], ['panel', 15]])
    const dress: Dress = {
      ...NO_DRESS,
      cap,
      parapet: r() < 0.5 ? 0 : 0.2 + r() * (low ? 1.1 : 0.7),
      piers: levels >= 2 && r() < 0.35,
      belts: levels >= 3 && r() < 0.25,
      base: r() < 0.55,
      fireEscape: levels >= 3 && r() < 0.35,
      panel: 0.35 + r() * 0.3,
      shops: weighted<Dress['shops']>(r, low ? [['all', 45], ['one', 35], ['none', 20]] : [['all', 30], ['one', 35], ['none', 35]]),
    }
    const paint = r() < 0.3 ? weighted(r, [['#2b2b2d', 3], ['#3b4a3f', 1.5], ['#5a2a26', 1.5], ['#d8d2c4', 1.5], ['#6e6e6a', 2]]) : undefined
    return { dress, groundPaint: paint }
  },
  shopflats: (r, levels) => {
    const dress: Dress = {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['bracket', 50], ['plain', 30], ['panel', 20]]),
      parapet: r() < 0.4 ? 0.3 + r() * 0.8 : 0,
      base: r() < 0.7,
      bays: levels >= 2 && r() < 0.6,
      panel: 0.5 + r() * 0.3,
      shops: weighted<Dress['shops']>(r, [['all', 55], ['one', 35], ['none', 10]]),
    }
    const paint = r() < 0.3 ? weighted(r, [['#2b2b2d', 2], ['#3b4a3f', 1.5], ['#5a2a26', 1.5], ['#2b3f55', 1.5]]) : undefined
    return { dress, groundPaint: paint }
  },
  storefront: (r, levels) => {
    const dress: Dress = {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['panel', 50], ['plain', 40], ['corbel', 10]]),
      parapet: 0.3 + r() * (levels <= 1 ? 1.4 : 0.8),
      base: r() < 0.3,
      canopy: r() < 0.3,
      panel: 0.5 + r() * 0.4,
      shops: weighted<Dress['shops']>(r, [['all', 60], ['one', 30], ['none', 10]]),
    }
    const paint = r() < 0.3 ? weighted(r, [['#3a3b3e', 2], ['#9a2b25', 1], ['#2f4f5f', 1], ['#d8d2c4', 1]]) : undefined
    return { dress, groundPaint: paint }
  },
  /*
   * The apartment blocks. Most have one entrance in the middle of the front, so `shops: 'one'` is their front door
   * (the style's ground element on one bay or two, the style's windows either side); a garage block's is its row of
   * garages.
   */
  sfapartment: (r) => ({
    dress: {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['bracket', 55], ['plain', 25], ['corbel', 20]]),
      parapet: r() < 0.3 ? 0.2 + r() * 0.5 : 0,
      fireEscape: r() < 0.5,
      base: r() < 0.5,
      belts: r() < 0.2,
      shops: weighted<Dress['shops']>(r, [['one', 80], ['none', 20]]),
    },
    groundPaint: r() < 0.25 ? weighted(r, [['#d8d2c4', 2], ['#9a9a92', 1], ['#3b4a3f', 1], ['#2b3f55', 1]]) : undefined,
  }),
  aptclassical: (r) => ({
    dress: {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['bracket', 70], ['plain', 30]]),
      parapet: r() < 0.5 ? 0.3 + r() * 0.7 : 0,
      base: r() < 0.9,
      belts: r() < 0.4,
      fireEscape: r() < 0.55,
      balconies: r() < 0.25,
      shops: weighted<Dress['shops']>(r, [['one', 85], ['all', 15]]),
    },
  }),
  aptbrick: (r) => ({
    dress: {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['bracket', 60], ['corbel', 30], ['plain', 10]]),
      parapet: r() < 0.3 ? 0.3 + r() * 0.6 : 0,
      base: r() < 0.6,
      belts: r() < 0.3,
      fireEscape: r() < 0.8,
      shops: weighted<Dress['shops']>(r, [['one', 70], ['all', 30]]),
    },
  }),
  aptmed: (r) => ({
    dress: {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['plain', 75], ['panel', 25]]),
      parapet: r() < 0.6 ? 0.3 + r() * 0.6 : 0,
      base: r() < 0.3,
      balconies: r() < 0.4,
      panel: 0.3 + r() * 0.3,
      shops: weighted<Dress['shops']>(r, [['one', 50], ['all', 50]]),
    },
  }),
  aptmodern: (r) => ({
    dress: {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['plain', 60], ['overhang', 40]]),
      belts: r() < 0.25,
      balconies: r() < 0.45,
      fins: r() < 0.1,
      blocks: r() < 0.7,
      shops: weighted<Dress['shops']>(r, [['all', 50], ['one', 30], ['none', 20]]),
    },
  }),
  aptluxe: (r) => ({
    dress: {
      ...NO_DRESS,
      cap: weighted<Dress['cap']>(r, [['overhang', 55], ['plain', 45]]),
      belts: r() < 0.3,
      balconies: r() < 0.45,
      bays: r() < 0.4,
      fins: r() < 0.25,
      canopy: r() < 0.4,
      shops: weighted<Dress['shops']>(r, [['all', 60], ['one', 40]]),
    },
  }),
  parismodern: (r, levels) => {
    const attic = levels >= 5 ? Math.min(Number(weighted(r, POSTWAR_ODDS.attic)), levels - 4) : 0
    const postwar: PostwarDress = {
      attic,
      atticStep: POSTWAR_DIM.atticStep[0] + r() * (POSTWAR_DIM.atticStep[1] - POSTWAR_DIM.atticStep[0]),
      balconies: weighted(r, POSTWAR_ODDS.balconies),
      frame: r() < POSTWAR_ODDS.frame,
      doorCanopy: r() < POSTWAR_ODDS.doorCanopy,
      door: pick(r, POSTWAR_DOORS),
    }
    // (their own stream, so the draws above do not move)
    const r2 = rng(Math.floor(r() * 1e9))
    postwar.tower = levels >= 4 && r2() < POSTWAR_ODDS.tower
    postwar.coping = !postwar.frame && r2() < POSTWAR_ODDS.coping
    postwar.glassRail = r2() < POSTWAR_ODDS.glassRail
    postwar.inset = r2() < POSTWAR_ODDS.inset
    const shops = weighted(r, POSTWAR_ODDS.shops)
    const dress: Dress = {
      ...NO_DRESS,
      cap: 'plain',
      belts: r() < POSTWAR_ODDS.belts,
      fins: postwar.balconies !== 'continuous' && r() < POSTWAR_ODDS.fins,
      canopy: shops !== 'none' && r() < POSTWAR_ODDS.canopy,
      shops: shops === 'none' ? 'none' : 'all',
      ground: { garages: r() < POSTWAR_ODDS.garage ? 1 : 0, shops, entrance: 'at_grade' },
      garageTint: '#4a4c4e',
      postwar,
    }
    return { dress, groundPaint: r() < POSTWAR_ODDS.plinth ? '#b3ac9f' : undefined }
  },
  bauhaus: (r, levels) => {
    const cap = weighted<Dress['cap']>(r, [['plain', 50], ['overhang', 25], ['panel', levels <= 2 ? 25 : 8]])
    const dress: Dress = {
      ...NO_DRESS,
      cap,
      parapet: cap === 'plain' && r() < 0.35 ? 0.4 + r() * 0.6 : 0,
      belts: levels >= 2 && r() < 0.3,
      canopy: r() < 0.5,
      fins: levels >= 2 && r() < 0.2,
      balconies: levels >= 3 && r() < 0.25,
      panel: 0.4 + r() * 0.3,
      shops: weighted<Dress['shops']>(r, [['all', 35], ['one', 30], ['none', 35]]),
    }
    // (no painted base: a modern block's ground storey is a glazed front, and the paint tinted its glass — a charcoal
    // shopfront read as a black hole, owner, 2026-10-21)
    return { dress }
  },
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

export interface WallPlan {
  cells: Cell[]
  features: Feature[]
  bays: number
}

/** Minimum a bay may be squeezed to before the wall drops one; below this windows collide with piers. */
export const MIN_BAY = 1.3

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

/**
 * The building-wide half of the plan: how tall each storey is and where the bands fall. Done once per
 * building so that every wall of it agrees.
 *
 * `levels` and `height` come from OSM via the vendored streets-gl tag layer when the mapper supplied them.
 * When they disagree — and they often do, because `height` includes the roof and `building:levels` does not —
 * the level count sets the rhythm and the storeys are stretched to fill the height (see below), so a stack of
 * parts meets end to end.
 */
export function planFacade(
  styleId: StyleId,
  seed: number,
  osm: { levels?: number; height?: number; minHeight?: number; stretch?: boolean; noShops?: boolean; attic?: boolean },
  /** a region's own palettes for this style, which replace the style's (Paris is cream) */
  palettes?: Palette[],
  /** what a street-photo label says about this building, over the draws (src/city/appearance.ts, `?labels=1`) */
  look?: { palette?: Partial<Palette>; dress?: Partial<Dress> },
): FacadePlan {
  const st = style(styleId)
  const r = rng(seed)
  let palette = pickPalette(r, palettes && palettes.length > 0 ? palettes : st.palettes)
  // (a Haussmann front's stone, a shade of its own: warmer or whiter, lighter or darker — owner, from street view: "exact
  //  shade of cream varies quite a bit"; its own stream, so nothing else moves)
  if (styleId === 'haussmann') palette = shadeCream(palette, rng(seed ^ 0xc4ea3))
  if (look?.palette) palette = { ...palette, ...look.palette }

  let levels = Math.max(
    1,
    Math.round(osm.levels ?? (osm.height ? osm.height / between(r, st.levelHeight) : between(r, st.levels))),
  )
  const groundH = between(r, st.groundHeight)
  const levelH = between(r, st.levelHeight)
  const base = osm.minHeight ?? 0
  /*
   * A part that starts well above the street has no street-level storey: it is the top of a tower, and a
   * shopfront forty-eight metres up is not one.
   */
  const aloft = base > 2.5

  const lay = (n: number): Storey[] => {
    const out: Storey[] = []
    let y = base
    for (let i = 0; i < n; i++) {
      // A top storey that is shorter than the ones below it is what an attic or a set-back top floor does,
      // and it keeps the roofline from reading as an abrupt cut.
      const isTop = i === n - 1 && n > 2
      const ground = i === 0 && !aloft
      const h = ground ? groundH : isTop && st.top !== 'crown' ? levelH * 0.88 : levelH
      out.push({ y0: y, y1: y + h, kind: ground ? 'ground' : isTop ? 'top' : 'mid', index: i })
      y += h
    }
    return out
  }
  let storeys = lay(levels)
  /*
   * And exactly as tall as OSM says, when it says. The level count still sets the rhythm, but the storeys
   * are stretched to fill the tagged height rather than the height being re-derived from the levels. That
   * re-derivation left every stacked building — a tower whose top floors are mapped as separate parts —
   * with a band of sky between each part, because each piece came out a few metres short of the next one's
   * base. If stretching would distort the storeys badly, the level count gives way to the height instead.
   */
  const target = osm.height !== undefined ? osm.height - base : undefined
  // (a raised part is fitted down to a slab: a canopy's 0.9 m fascia kept a whole 3 m storey and hung like a billboard)
  if (target !== undefined && (target > 1 || (aloft && target > 0.3))) {
    let extent = storeys[storeys.length - 1].y1 - base
    let k = target / extent
    // (a monumental building — a church — keeps its few tall storeys however far they stretch)
    if ((k < 0.75 || k > 1.35) && !osm.stretch) {
      levels = Math.max(1, Math.round((target - (aloft ? 0 : groundH - levelH)) / levelH))
      storeys = lay(levels)
      extent = storeys[storeys.length - 1].y1 - base
      k = target / extent
    }
    storeys = storeys.map((st2) => ({ ...st2, y0: base + (st2.y0 - base) * k, y1: base + (st2.y1 - base) * k }))
  }
  const y = storeys[storeys.length - 1].y1

  // (its own stream, so the draws above — and every building of the styles that do not dress — stay as they were)
  /*
   * THE GOVERNMENT'S HAUSSMANN (owner, 2026-10-30, the Banque de France's Rue Croix-des-Petits-Champs: "haussmann-ish facades, but
   * with no balconies, shutters, or storefronts - just miles of blank walls"): the same stone and the same rhythm, its base heavily
   * rusticated, its windows plain in their frames, not a rail or a plant on it, for the whole length of the street.
   */
  const drawn = osm.noShops
    ? (styleId === 'haussmann' ? { dress: { ...NO_DRESS, paris: { balconies: [], centre: [], railings: 'none', hoods: [], deep: false, consoles: false, surrounds: true,
        modillions: false, door: '#141516', plants: 0, rustic: 2, oriel: false, single: [] } as ParisDress } } : undefined)
    : DRESSERS[styleId]?.(rng(seed ^ 0x0d2e55), levels + (osm.attic ? 1 : 0))
  // (a Haussmann front's balconies are its own: ParisDress)
  const balconyLevels = new Set(drawn?.dress.paris?.balconies ?? st.balcony?.levels ?? [])
  // (a label's answers win over the draws, and dress a style that has no dresser of its own)
  const dressed = look?.dress ? { dress: { ...(drawn?.dress ?? NO_DRESS), ...look.dress }, groundPaint: drawn?.groundPaint } : drawn
  if (dressed?.groundPaint && !aloft && !look?.palette?.ground) palette = { ...palette, ground: dressed.groundPaint }
  return {
    style: styleId,
    palette,
    height: y,
    levels,
    storeys,
    bayWidth: between(r, st.bayWidth),
    window: {
      kind: st.window.kind,
      widthFrac: between(r, st.window.widthFrac),
      heightFrac: between(r, st.window.heightFrac),
      sill: st.window.sill,
    },
    ground: osm.noShops && st.ground === 'shopfront' ? 'plain' : st.ground,
    ...(osm.noShops ? { institution: true } : {}),
    // (the roof holds the mansard storey: the wall's top is its cornice, not a second row of dormers)
    top: osm.attic && st.top === 'mansard' ? 'cornice' : st.top,
    hasBalconyAt: (level) => balconyLevels.has(level),
    ...(palette.glass ? { glassTint: palette.glass } : {}),
    // (a raised part has no street front to dress — except a canopy, whose whole edge is its fascia: Dress.solid)
    ...(dressed && (!aloft || dressed.dress.solid) ? { dress: dressed.dress } : {}),
  }
}

/**
 * The per-wall half: fit whole bays into this wall's length and cut the cells.
 *
 * Fitting matters more than it sounds. A wall 11.4 m long with a 2.9 m ideal bay wants 3.93 bays; taking 3 and
 * stretching or 4 and squeezing both look wrong at the corners, so the bays are fitted to a whole number and
 * the REMAINDER goes into the corner margins rather than into the bays. That is also what real buildings do —
 * the wall returns at the corner in solid masonry, not in half a window.
 */
/**
 * THE CORNER SHOP (owner, 2026-10-30, Rue de la Roquette at Rue Popincourt: "we dont have any special handling of corner
 * stores, but this is a very common thing"): one shop wrapping the corner of a Paris block, its ground floor all
 * shopfront within `CORNER_SHOP` metres of the corner and one painted fascia running across the bays and round the cut.
 * Handed down from render/buildings.ts `cornerShops`, which finds the corner: which ends of this wall it reaches.
 */
export interface CornerShop { atStart: boolean; atEnd: boolean; paint: string; variant: number }
export const CORNER_SHOP = 9

export function planWall(plan: FacadePlan, wallLength: number, seed: number,
  /** this wall faces a street (and how far it is to the kerb): where a dressed building puts its ornament */
  street: { pavement?: number | null; main?: boolean; alley?: boolean; corner?: CornerShop } | null = null,
  /**
   * Which of the building's features this wall carries (render/buildings.ts `fronts`). `front`: the narrow street front
   * a Victorian's one bay window and gable go on; `face`: a wall the street sees, where an apartment block hangs its fire
   * escape and its bay stacks. Every wall did both, so a Victorian wore 4.8 gables and 3.2 bays where a real one has one
   * of each, and the gables over its back and side walls stood as roofs in mid-air (KIT-HARVEST §5.1). Both default to
   * true for a wall planned alone.
   */
  role: { front: boolean; face: boolean } = { front: true, face: true }): WallPlan {
  const st = style(plan.style)
  const r = rng(seed)
  const cells: Cell[] = []
  const features: Feature[] = []
  // the paintings this style draws with (`Style.art`)
  const art = artOf(plan.style)
  const groundArt = groundArtOf(plan.style)

  const minMargin = between(r, st.pier) * 0.9
  const usable = wallLength - 2 * minMargin
  let bays = Math.max(0, Math.round(usable / plan.bayWidth))
  while (bays > 0 && usable / bays < MIN_BAY) bays--

  if (bays === 0) {
    // Too narrow for a window: a blank return wall, which is a real thing on the side of a row house.
    for (const s of plan.storeys) {
      cells.push({ x0: 0, x1: wallLength, y0: s.y0, y1: s.y1, element: `${art}/wall`, variant: 0 })
    }
    return { cells, features, bays: 0 }
  }

  const bayW = usable / bays
  const margin = (wallLength - bays * bayW) / 2
  /*
   * A porte cochère: the carriage door into the courtyard, on one wall in three of a Paris block. The centre
   * bay of the ground floor, full storey height, where a shop would otherwise be. It is the single most
   * Parisian thing at eye level, and it breaks up a row of shops the way the real street is broken up.
   */
  const corner = street?.corner
  const inCorner = (b: number): boolean => !!corner && ((corner.atStart && margin + b * bayW < CORNER_SHOP) || (corner.atEnd && wallLength - (margin + (b + 1) * bayW) < CORNER_SHOP))
  const carriage0 = (plan.style === 'haussmann' || plan.style === 'marais') && bays >= 3
    && rng(seed ^ 0x0c0c4e)() < 1 / 3 ? Math.floor(bays / 2) : -1
  const carriageBay = carriage0 >= 0 && inCorner(carriage0) ? -1 : carriage0
  // a dressed building's shops (Dress.shops): on the street front only, and there all of it, or one shop of a bay or two
  // in the middle, or none
  const d = plan.dress
  const oneN = bays >= 4 ? 2 : 1
  const one0 = Math.floor((bays - oneN) / 2)
  // (a shopping street's front always has its shop: Mission, 24th, Valencia — the warehouse ground floor is for the side streets)
  const shops = d?.shops === 'none' && street?.main ? 'one' : d?.shops
  // a cheap modern block's colour panels: a run of one or two bays in every three or four, on the street front
  const br = rng(seed ^ 0xb10c)
  const period = 3 + Math.floor(br() * 2), width = 1 + Math.floor(br() * 2), off = Math.floor(br() * period)
  const blockBay = (b: number): boolean => !!d?.blocks && street !== null && (b + off) % period < width
  // (never on an alley — a way a few metres between the walls is a passage, not a shopping street: owner, 2026-10-30, "when a
  //  way is extremely narrow between buildings, we should assume its more of an alley than a street and not display shops")
  const shopBay = (b: number): boolean => !street?.alley && (inCorner(b) || !d || (street !== null && (shops === 'all' || (shops === 'one' && b >= one0 && b < one0 + oneN))))
  // a label's ground floor (Dress.ground): every bay of the street front named, from any style's painting
  // (on the walls the building shows the street, whether or not the street index found a street there: a label read them
  // off a photograph of one — wave 5, a corner block's box bays went missing on a side the index had no street for)
  const labelled = d?.ground !== undefined || d?.bayStacks !== undefined
  const shown = street ?? (labelled && role.face ? {} : null)
  const mix = d?.ground && shown !== null ? groundBays(bays, d.ground) : null

  for (const s of plan.storeys) {
    // The solid wall either side of the bays, at every storey, so the corners read as masonry.
    cells.push({ x0: 0, x1: margin, y0: s.y0, y1: s.y1, element: `${art}/wall`, variant: 0 })
    cells.push({ x0: wallLength - margin, x1: wallLength, y0: s.y0, y1: s.y1, element: `${art}/wall`, variant: 0 })

    for (let b = 0; b < bays; b++) {
      const x0 = margin + b * bayW
      const x1 = x0 + bayW
      // The variant stream is seeded from the bay and storey, so the same bay is the same on every re-bake but
      // its neighbour is not: this is what stops a wall of identical windows.
      const vr = rng(seed ^ (b * 73856093) ^ (s.index * 19349663))
      /*
       * …but not on a shop floor (2026-10-17: three identical OYSTER BAR fascias side by side read as a glitch, and five
       * paintings dealt out bay by bay set the same one beside itself one bay in five): there the paintings step through
       * the set bay by bay from a seeded start, so no two neighbouring shops are the same. (They went in pairs for a few
       * hours, a shop two bays wide — but each bay paints its own fascia, so the pair read CLAM BAR | CLAM BAR.)
       */
      const shopGround = s.kind === 'ground' && (mix ? mix[b] === 'shop' : plan.ground !== 'plain' && b !== carriageBay && shopBay(b))
      // (a label's garage is always the garage door: the edwardian garage painting's second variant is an arched entry up
      //  steps, and one garage bay in two came out as a church door — the arches judges blamed on the labels, waves 6-11)
      const variant = shopGround && inCorner(b) ? corner!.variant : shopGround ? ((rng(seed ^ 0x5e11)() + b * 0.381966) % 1) : s.kind === 'ground' && mix?.[b] === 'garage' ? 0 : vr()

      let element: string
      if (s.kind === 'ground' && mix) element = mix[b] === 'window' ? `${art}/${d?.blank ? 'wall' : 'window'}` : groundElement(mix[b] as Exclude<GroundBay, 'window'>, art, groundArt, d?.shopGlass)
      else if ((s.kind !== 'ground' || d?.solid) && ((d?.blank || d?.decks) && shown !== null || d?.solid)) element = `${art}/wall`
      else if (s.kind === 'ground' && b === carriageBay) element = `${art}/carriage`
      // ('plain': a ground floor of the style's own windows — a school's, where the style would have shops)
      else if (s.kind === 'ground') element = plan.ground === 'plain' || !shopBay(b) ? `${art}/window` : `${groundArt}/${plan.ground}`
      else if (s.kind === 'top' && plan.top === 'mansard') element = `${art}/dormer`
      else element = `${art}/window`

      const garageTint = s.kind === 'ground' && mix?.[b] === 'garage' ? d?.garageTint
        // (a mural: the ground floor's bays in bright bands, a cartoon of a painted wall)
        : s.kind === 'ground' && d?.mural && shown !== null ? MURAL[b % MURAL.length]
        // (an open deck: the dark of the car park behind)
        : s.kind !== 'ground' && d?.decks && shown !== null ? '#2b2b2d' : undefined
      cells.push({ x0, x1, y0: s.y0, y1: s.y1, element, variant, ...(blockBay(b) && s.kind !== 'ground' ? { tint: plan.palette.accent } : garageTint ? { tint: garageTint } : {}) })

      // A window sill is a small ledge, and a row of them is what catches the light on a street.
      if (s.kind !== 'ground' && st.window.sill > 0.1 && plan.style !== 'skyscraper' && !((d?.blank || d?.decks) && shown !== null) && !d?.solid) {
        const winW = bayW * plan.window.widthFrac
        const wx = x0 + (bayW - winW) / 2
        features.push({
          kind: 'sill', y0: s.y0 + (s.y1 - s.y0) * 0.02, y1: s.y0 + (s.y1 - s.y0) * 0.06,
          depth: 0.12, x0: wx - 0.08, x1: wx + winW + 0.08, colour: plan.palette.trim,
        })
      }
    }

    // Balconies: the continuous ones run the whole wall (Haussmann's defining feature); the others sit on
    // their own bay.
    // (a dressed Haussmann front's on its street walls only: the courtyard and the party walls are plain)
    if (plan.hasBalconyAt(s.index) && st.balcony && !(plan.dress?.paris && shown === null)) {
      if (st.balcony.continuous) {
        features.push({
          kind: 'balcony', y0: s.y0, y1: s.y0 + 1.0, depth: st.balcony.depth,
          // (a stone balustrade on the étage noble of some Haussmann fronts)
          colour: plan.dress?.paris?.stoneNoble && s.index === Math.min(...plan.dress.paris.balconies) ? plan.palette.trim : plan.palette.accent,
        })
      } else {
        for (let b = 0; b < bays; b += 2) {
          features.push({
            kind: 'balcony', y0: s.y0, y1: s.y0 + 1.0, depth: st.balcony.depth,
            x0: margin + b * bayW, x1: margin + (b + 1) * bayW, colour: plan.palette.accent,
          })
        }
      }
    }

    // Brutalism leaves the floor slab showing; it is the whole look.
    if (st.slabBands && s.kind !== 'ground') {
      features.push({ kind: 'slabBand', y0: s.y0 - 0.25, y1: s.y0 + 0.25, depth: 0.35, colour: plan.palette.trim })
    }
  }

  /*
   * …and its SHOPS framed in paint (owner, 2026-10-29: "often a first floor shop will be painted blue, red or green around
   * the edges … Italian restaurants sometimes have the Italian stripes but that's about it for multicolor"): each run of
   * shop bays on the street front a painted pier at each end and a band across the top, in one colour of its own — one run
   * in four ("Sorry.. I meant that exists but is uncommon"); of those, one in twenty-five Italian, its band in three stripes.
   */
  if (plan.dress?.paris && shown !== null && plan.storeys[0].kind === 'ground') {
    const g = plan.storeys[0]
    const sr = rng(seed ^ 0x5409f)
    const SHOP = ['#1f2a44', '#1f2a44', '#5a1f22', '#24382d', '#24382d', '#141516', '#2e3f52', '#6b2232']
    const shopsAll = cells.filter((c) => c.y0 <= g.y0 + 0.01 && c.element.endsWith('/shopfront')).map((c) => [c.x0, c.x1] as [number, number]).sort((a, b) => a[0] - b[0])
    // the corner shop's bays have the one fascia, painted right across them and on round the corner; a pier where it ends
    const cornerEnds: ['start' | 'end', boolean][] = corner ? [['start', corner.atStart], ['end', corner.atEnd]] : []
    const isCorner = (r: [number, number]): boolean => !!corner && ((corner.atStart && r[0] < CORNER_SHOP) || (corner.atEnd && wallLength - r[1] < CORNER_SHOP))
    for (const [end, on] of cornerEnds) {
      if (!on) continue
      const run = shopsAll.filter((r) => (end === 'start' ? r[0] < CORNER_SHOP : wallLength - r[1] < CORNER_SHOP))
      if (!run.length) continue
      // (from the wall's very end, so the band meets its neighbour's at the corner)
      const x0 = end === 'start' ? 0 : run[0][0]
      const x1 = end === 'start' ? run[run.length - 1][1] : wallLength
      const top = g.y1 - 0.1
      features.push({ kind: 'panel', y0: top - 0.85, y1: top - 0.02, depth: 0.12, x0, x1, colour: corner!.paint, flat: true })
      features.push({ kind: 'panel', y0: top - 0.1, y1: top, depth: 0.16, x0, x1, colour: shadeHex(corner!.paint, 1.35), flat: true })
      const pier = end === 'start' ? x1 - 0.22 : x0
      features.push({ kind: 'pilaster', y0: 0.05, y1: top - 0.04, depth: 0.08, x0: pier, x1: pier + 0.22, colour: corner!.paint, flat: true })
    }
    const shopsAt = shopsAll.filter((r) => !isCorner(r))
    for (let i = 0; i < shopsAt.length;) {
      let j = i
      while (j + 1 < shopsAt.length && Math.abs(shopsAt[j + 1][0] - shopsAt[j][1]) < 0.05 && j - i < 2) j++
      const x0 = shopsAt[i][0], x1 = shopsAt[j][1]
      i = j + 1
      // (uncommon, not the rule: "that exists but is uncommon" — one run in four; the rest keep the stone)
      if (sr() >= 0.25) continue
      const paint = SHOP[Math.floor(sr() * SHOP.length)]
      const top = g.y1 - 0.15
      for (const x of [x0, x1 - 0.22]) features.push({ kind: 'pilaster', y0: 0.05, y1: top - 0.02, depth: 0.07, x0: x, x1: x + 0.22, colour: paint, flat: true })
      if (sr() < 0.04) {
        const w = (x1 - x0) / 3
        ;['#1d7a3a', '#f2f0ea', '#b8262c'].forEach((c, k) => features.push({ kind: 'panel', y0: top - 0.3, y1: top, depth: 0.11, x0: x0 + k * w, x1: x0 + (k + 1) * w, colour: c, flat: true }))
      } else features.push({ kind: 'panel', y0: top - 0.3, y1: top, depth: 0.11, x0, x1, colour: paint, flat: true })
    }
  }
  // a Haussmann front's carriage door in its own paint (ParisDress.door): navy, green, oxblood, black — the street's colour
  if (plan.dress?.paris && carriageBay >= 0 && shown !== null && plan.storeys[0].kind === 'ground') {
    const g = plan.storeys[0], x0 = margin + carriageBay * bayW
    const dx0 = x0 + 0.35, dx1 = x0 + bayW - 0.35, dy1 = Math.min(g.y1 - 0.9, 3.9), mid = (dx0 + dx1) / 2
    const door = plan.dress.paris.door, line = shadeHex(door, 0.55)
    // two leaves, a rail across them at a third, the meeting stile down the middle, in a stone frame
    features.push({ kind: 'panel', y0: 0.05, y1: dy1, depth: 0.04, x0: dx0, x1: dx1, colour: door, flat: true })
    features.push({ kind: 'panel', y0: 0.05, y1: dy1 - 0.02, depth: 0.075, x0: mid - 0.03, x1: mid + 0.03, colour: line, flat: true })
    features.push({ kind: 'panel', y0: dy1 * 0.36, y1: dy1 * 0.36 + 0.06, depth: 0.105, x0: dx0 + 0.08, x1: dx1 - 0.08, colour: line, flat: true })
    for (const x of [dx0 - 0.16, dx1]) features.push({ kind: 'pilaster', y0: 0, y1: dy1 + 0.1, depth: 0.08, x0: x, x1: x + 0.16, colour: plan.palette.trim })
  }
  // a parking garage's spandrels: a solid band at every floor line, the open deck between
  if (d?.decks && shown !== null) {
    for (const s of plan.storeys) {
      if (s.kind === 'ground') continue
      features.push({ kind: 'slabBand', y0: s.y0 - 0.1, y1: s.y0 + 1.05, depth: 0.18, colour: plan.palette.wall })
    }
  }
  // a label's fascia over each run of shops, and its loading docks along the garage bays
  if (mix && plan.storeys[0].kind === 'ground') {
    const gy = plan.storeys[0].y1
    // a light garage door is drawn as a door, not tinted: the paintings' doors are dark and a tint only darkens them
    // (wave 10-11: white roll-up and glass doors drawn dark were the commonest renderer miss on stucco fronts)
    const light = d?.garageTint !== undefined && luminance(d.garageTint) > 0.5
    for (let b = 0; b < bays && light; b++) {
      if (mix[b] !== 'garage') continue
      const x0 = margin + b * bayW + 0.22, x1 = margin + (b + 1) * bayW - 0.22, top = Math.min(2.5, gy * 0.78)
      features.push({ kind: 'cornice', y0: 0.02, y1: top, depth: 0.05, x0, x1, colour: d!.garageTint! })
      for (let k = 1; k < 4; k++) {
        const y = (top * k) / 4
        features.push({ kind: 'cornice', y0: y - 0.03, y1: y + 0.03, depth: 0.09, x0, x1, colour: '#8d8b86' })
      }
    }
    for (let b = 0; b < bays; b++) {
      if (d?.fascia && mix[b] === 'shop' && mix[b - 1] !== 'shop') {
        let e = b
        while (mix[e + 1] === 'shop') e++
        features.push({ kind: 'panel', y0: gy - 0.75, y1: gy - 0.05, depth: 0.12, x0: margin + b * bayW, x1: margin + (e + 1) * bayW, colour: plan.palette.accent })
      }
      if (d?.docks && mix[b] === 'garage') {
        features.push({ kind: 'cornice', y0: 0, y1: 1.15, depth: 1.6, x0: margin + b * bayW, x1: margin + (b + 1) * bayW, colour: '#8a8782' })
      }
    }
  }
  // a label's stoop: a flight of steps up to the door, out over the pavement (wave 7: the painted stoop read as a door)
  if (mix && plan.storeys[0].kind === 'ground') {
    mix.forEach((k, b) => {
      if (k !== 'stoop') return
      const top = Math.min(1.8, plan.storeys[0].y1 * 0.45)
      for (let i = 0; i < 5; i++) {
        features.push({ kind: 'cornice', y0: 0, y1: top * (i + 1) / 5, depth: 1.9 * (1 - i / 5), x0: margin + b * bayW + 0.08,
          x1: margin + (b + 1) * bayW - 0.08, colour: plan.palette.trim })
      }
    })
  }

  /*
   * A New York tenement's fire escape: an iron balcony on every storey from the second up, across the
   * centre two bays of a wall broad enough to have them, a stair between each. The thing a New York street
   * is remembered by, and nowhere else has it.
   */
  // (not on a hospital, a school, a church: St Mary's and CPMC wore the tenement's ladders, 2026-10-04)
  if (st.features?.fireEscape && (plan.dress?.fireEscape ?? true) && !plan.noFireEscape && role.face && !plan.institution && bays >= 3 && plan.storeys.length >= 3) {
    const b0 = Math.floor((bays - 2) / 2)
    const fx0 = margin + b0 * bayW
    const fx1 = fx0 + 2 * bayW
    for (const s of plan.storeys) {
      if (s.index < 1) continue
      features.push({ kind: 'fireEscape', y0: s.y0, y1: s.y1, depth: 0.9, x0: fx0, x1: fx1, colour: '#1d1d1f' })
    }
  }

  /*
   * San Francisco's bay windows: a three-sided bay through every storey of the STREET wall — the narrow one;
   * a Victorian's lot is seven or eight metres wide and its long walls are party walls. Over the first two
   * bays, leaving the rest of the front for the door.
   */
  /*
   * …and the apartment block's: bays in stacks up a wide front, two window bays each with a flat bay between
   * (the fire escape's, when there is one), from the first floor up — the ground storey is the entrance.
   */
  // (a label's count of stacks replaces the style's bays: Dress.bayStacks, drawn in dressWall)
  const ownBays = plan.dress?.bayStacks === undefined
  if (ownBays && st.features?.bayWindows === 'stacks' && role.face && !plan.institution && bays >= 4 && plan.storeys.length >= 3) {
    const esc = st.features.fireEscape && !plan.noFireEscape && bays >= 3 ? Math.floor((bays - 2) / 2) : -99
    for (let b = 0; b + 2 <= bays; b += 3) {
      if (b <= esc + 1 && b + 2 > esc) continue          // not across the fire escape
      for (const s of plan.storeys) {
        if (s.kind === 'ground') continue
        features.push({ kind: 'bay', y0: s.y0, y1: s.y1, depth: 0.8, x0: margin + b * bayW, x1: margin + (b + 2) * bayW, colour: plan.palette.trim })
      }
    }
  }
  if (ownBays && st.features?.bayWindows === true && role.front && wallLength <= 9.5 && bays >= 2) {
    const n = bays >= 3 ? 2 : 1
    for (const s of plan.storeys) {
      features.push({ kind: 'bay', y0: s.y0 + (s.kind === 'ground' ? 0.4 : 0), y1: s.y1, depth: 0.9,
        x0: margin, x1: margin + n * bayW, colour: plan.palette.trim })
    }
  }

  // A string course is the horizontal band that separates the ground floor from the rest; classical and
  // Haussmann facades both have one, and it is what makes the base read as a base.
  if (st.stringCourse && plan.storeys.length > 1) {
    const y = plan.storeys[0].y1
    features.push({ kind: 'stringCourse', y0: y - 0.22, y1: y + 0.1, depth: 0.2, colour: plan.palette.trim })
  }

  if (st.pilasters) {
    for (let b = 0; b <= bays; b++) {
      const x = margin + b * bayW
      features.push({
        kind: 'pilaster', y0: plan.storeys[0].y1, y1: plan.height, depth: 0.22,
        x0: x - 0.18, x1: x + 0.18, colour: plan.palette.trim,
      })
    }
  }

  // Everything is closed off at the top, but by what depends on the style: a deep bracketed cornice on a
  // brownstone, a thin coping on a brick parapet, almost nothing on a tower.
  // (a dressed building's parapet may stand higher, and then it is a wall with a back to it: `parapet` draws one)
  const rise = plan.dress?.parapet ?? 0
  if (plan.dress?.cap !== 'overhang') {
    features.push({
      kind: plan.top === 'parapet' || rise > 0 ? 'parapet' : 'cornice',
      y0: plan.height - st.cornice.height, y1: plan.height + st.cornice.height * 0.35 + rise,
      depth: st.cornice.depth, colour: rise > 0 ? plan.palette.wall : plan.palette.trim,
    })
    // a raised parapet is more wall, in the wall's colour, with the coping along its top (a storefront's charcoal trim
    // drawn a metre and a half deep read as a black slab on the roof)
    if (rise > 0) {
      const top = plan.height + st.cornice.height * 0.35 + rise
      features.push({ kind: 'cornice', y0: top - 0.14, y1: top + 0.04, depth: st.cornice.depth + 0.06, colour: plan.palette.trim })
    }
  }
  if (plan.dress) dressWall(plan, plan.dress, features, wallLength, margin, bayW, bays, shown)
  // a Victorian's gable, or its false front, rising above the cornice on the street wall (or a label's, on a front of a
  // house's width; or none, where the label saw none)
  const gable = plan.dress?.gable
  if ((gable ?? plan.top === 'gable') && role.front && wallLength <= (gable ? 12 : 9.5)) {
    features.push({ kind: 'gable', y0: plan.height + st.cornice.height * 0.35, y1: plan.height + 1.9,
      depth: 0.05, colour: plan.palette.wall })
  }

  return { cells, features, bays }
}

/**
 * A dressed building's ornament on one wall. Only the overhanging roof slab goes round every wall; everything else is
 * for the street front, which is what a passer-by sees and what the builder paid to decorate.
 */
function dressWall(plan: FacadePlan, d: Dress, features: Feature[], len: number, margin: number, bayW: number, bays: number,
  street: { pavement?: number | null; main?: boolean } | null): void {
  const h = plan.height
  const g = plan.storeys[0]
  const shop = g.kind === 'ground' && plan.storeys.length > 1
  const trim = plan.palette.trim
  const wall = plan.palette.wall
  if (d.cap === 'overhang') {
    features.push({ kind: 'cornice', y0: h - 0.05, y1: h + 0.22, depth: 0.9, colour: trim })
  }
  if (!street) return
  if (d.paris) dressParis(plan, d.paris, features, margin, bayW, bays)
  if (d.postwar) dressPostwar(plan, d.postwar, d, features, len, margin, bayW, bays, street)
  const top = h + style(plan.style).cornice.height * 0.35 + d.parapet

  if (d.cap === 'corbel') {
    // three courses, each a brick further out than the one below, under the coping
    features.push({ kind: 'cornice', y0: h - 1.0, y1: h - 0.78, depth: 0.08, colour: wall })
    features.push({ kind: 'cornice', y0: h - 0.78, y1: h - 0.56, depth: 0.16, colour: wall })
    features.push({ kind: 'cornice', y0: h - 0.56, y1: h - 0.34, depth: 0.24, colour: wall })
  } else if (d.cap === 'bracket' && bays > 0) {
    features.push({ kind: 'cornice', y0: h - 0.8, y1: h - 0.32, depth: 0.55, colour: trim })
    for (let b = 0; b <= bays; b++) {
      const x = margin + b * bayW
      features.push({ kind: 'bracket', y0: h - 1.25, y1: h - 0.8, depth: 0.42, x0: x - 0.12, x1: x + 0.12, colour: trim })
    }
  } else if (d.cap === 'panel' && len >= 6) {
    const w = len * d.panel
    const x0 = (len - w) / 2
    const y1 = top + 0.7 + d.panel * 1.2
    features.push({ kind: 'panel', y0: h - 0.3, y1, depth: 0.06, x0, x1: x0 + w, colour: wall })
    features.push({ kind: 'cornice', y0: y1 - 0.12, y1: y1 + 0.06, depth: 0.16, x0: x0 - 0.1, x1: x0 + w + 0.1, colour: trim })
  }

  if (shop && d.base) features.push({ kind: 'stringCourse', y0: g.y1 - 0.12, y1: g.y1 + 0.22, depth: 0.22, colour: trim })
  const shops = d.shops === 'none' && street.main ? 'one' : d.shops
  if (shop && d.canopy && bays > 0 && d.ground) {
    // over each run of a label's shop bays
    const reach = Math.max(0.6, Math.min(1.3, (street.pavement ?? 9) - 0.3))
    const y0 = Math.max(3.4, g.y1 - 0.3)
    const mix = groundBays(bays, d.ground)
    for (let b = 0; b < bays; b++) {
      if (mix[b] !== 'shop' || mix[b - 1] === 'shop') continue
      let e = b
      while (mix[e + 1] === 'shop') e++
      features.push({ kind: 'canopy', y0, y1: y0 + 0.16, depth: reach, x0: margin + b * bayW, x1: margin + (e + 1) * bayW, colour: plan.palette.accent })
    }
  } else if (shop && d.canopy && bays > 0 && shops !== 'none') {
    const reach = Math.max(0.6, Math.min(1.3, (street.pavement ?? 9) - 0.3))
    const y0 = Math.max(3.4, g.y1 - 0.3)
    // over the one shop's bays (planWall's `one0`), or the whole front
    const n = bays >= 4 ? 2 : 1
    const b0 = shops === 'one' ? Math.floor((bays - n) / 2) : 0
    const x0 = shops === 'one' ? margin + b0 * bayW : margin
    const x1 = shops === 'one' ? margin + (b0 + n) * bayW : len - margin
    features.push({ kind: 'canopy', y0, y1: y0 + 0.16, depth: reach, x0, x1, colour: plan.palette.accent })
  }
  if (d.belts) {
    for (const s of plan.storeys) {
      if (s.index < 2) continue
      features.push({ kind: 'slabBand', y0: s.y0 - 0.12, y1: s.y0 + 0.1, depth: 0.1, colour: trim })
    }
  }
  if (bays >= 2 && (d.piers || d.fins)) {
    for (let b = d.fins ? 1 : 0; b <= (d.fins ? bays - 1 : bays); b++) {
      const x = margin + b * bayW
      const half = d.fins ? 0.07 : 0.28
      features.push({ kind: 'pilaster', y0: shop ? g.y1 : 0, y1: h - (d.cap === 'corbel' ? 1.0 : 0.3), depth: d.fins ? 0.38 : 0.14,
        x0: x - half, x1: x + half, colour: d.fins ? trim : wall })
    }
  }
  if (d.fireEscape && !plan.noFireEscape && !style(plan.style).features?.fireEscape && bays >= 3 && plan.storeys.length >= 3) {
    const b0 = Math.floor((bays - 2) / 2)
    for (const s of plan.storeys) {
      if (s.index < 1) continue
      features.push({ kind: 'fireEscape', y0: s.y0, y1: s.y1, depth: 0.9, x0: margin + b0 * bayW, x1: margin + (b0 + 2) * bayW, colour: '#1d1d1f' })
    }
  }
  if (d.bayStacks !== undefined) {
    // a label's count: one stack at the end of the front, as on a 25-foot lot; two or more spread across it, a bay wide
    // on a narrow front and two on a wide one
    const w = bays >= 5 ? 2 : 1
    const n = Math.min(d.bayStacks <= 1 ? d.bayStacks : Math.max(2, Math.floor((bays + 1) / 3)), Math.floor((bays + 1) / (w + 1)))
    for (let k = 0; k < n && plan.storeys.length >= 2; k++) {
      const b0 = n === 1 ? 0 : Math.round((k * (bays - w)) / (n - 1))
      for (const s of plan.storeys) {
        if (s.kind === 'ground') continue
        features.push({ kind: 'bay', y0: s.y0, y1: s.y1, depth: 0.8, x0: margin + b0 * bayW, x1: margin + (b0 + w) * bayW, colour: trim,
          shape: d.bayShape ?? (d.victorian === 'stick' ? 'square' : undefined), ...(d.bayTint ? { body: d.bayTint } : {}) })
      }
      // …outlined at its edges in the trim colour, so a bay reads from straight in front, where its cheeks vanish
      // (wave 11: bays the labels gave were judged missing on front-on shots)
      const top = plan.storeys[plan.storeys.length - 1].y1, base = plan.storeys.find((st) => st.kind !== 'ground')?.y0 ?? 0
      for (const x of [margin + b0 * bayW, margin + (b0 + w) * bayW]) {
        features.push({ kind: 'pilaster', y0: base, y1: top, depth: 0.86, x0: x - 0.07, x1: x + 0.07, colour: trim })
      }
    }
  } else if (d.bays && bays >= 3 && plan.storeys.length >= 2) {
    // over the two bays nearest one end, as on a 25-foot lot, the stair to the flats at the other; on a wide front, in
    // stacks of two bays with one between
    const starts = bays >= 6 ? Array.from({ length: Math.floor((bays + 1) / 3) }, (_, k) => k * 3) : [0]
    for (const b0 of starts) {
      for (const s of plan.storeys) {
        if (s.kind === 'ground') continue
        features.push({ kind: 'bay', y0: s.y0, y1: s.y1, depth: 0.8, x0: margin + b0 * bayW, x1: margin + (b0 + 2) * bayW, colour: trim })
      }
    }
  }
  if (d.balconies && bays >= 2) {
    for (const s of plan.storeys) {
      if (s.kind === 'ground') continue
      for (let b = 0; b < bays; b += 2) {
        // (a Mediterranean block's are wrought-iron balconettes, a step deep; so are a label's, in iron — wave 5: the
        //  accent-coloured platforms read as orange shelves on fronts that have a railing at a window or two)
        const iron = d.balconyKind === 'balconettes' || (!d.balconyKind && plan.style === 'aptmed')
        features.push({ kind: 'balcony', y0: s.y0, y1: s.y0 + 1.0, depth: iron ? 0.4 : 1.0, x0: margin + b * bayW + 0.1,
          x1: margin + (b + 1) * bayW - 0.1, colour: iron ? '#232325' : d.balconyKind ? plan.palette.trim : plan.palette.accent })
      }
    }
  }
  if (d.victorian) dressVictorian(plan, d.victorian, features, len, margin, bayW, bays)
  // a richly ornamented front that is not a painted lady — an Edwardian's, a Beaux-Arts block's — wears the hoods too
  else if (d.ornament === 'rich') windowHoods(plan, features, margin, bayW, bays, false)
}

/** A moulded hood over every upper window — a lip, and a second deeper one above it on a grand front. */
/** a hex colour scaled toward black */
function shadeHex(hex: string, k: number): string {
  return '#' + [1, 3, 5].map((i) => Math.round(parseInt(hex.slice(i, i + 2), 16) * k).toString(16).padStart(2, '0')).join('')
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

/** A Haussmann street front's own parts (ParisDress): the railings, the hoods, the consoles, the central balconies. */
function dressParis(plan: FacadePlan, p: ParisDress, features: Feature[], margin: number, bayW: number, bays: number): void {
  const st = style(plan.style)
  const winW = bayW * plan.window.widthFrac
  const iron = plan.palette.accent
  const top = plan.storeys.length - 1
  for (const s of plan.storeys) {
    if (s.kind === 'ground' || (s.index === top && plan.top === 'mansard')) continue
    const h = s.y1 - s.y0
    // the iron rail across each French window of a storey without its own balcony, flush with the wall
    if (!plan.hasBalconyAt(s.index) && !p.centre.includes(s.index) && p.railings !== 'none') {
      for (let b = 0; b < bays; b++) {
        if (p.railings === 'some' && (b + s.index) % 2 === 1) continue
        const x0 = margin + b * bayW + (bayW - winW) / 2
        features.push({ kind: 'balcony', y0: s.y0 + 0.04, y1: s.y0 + 1.0, depth: PARIS_DIM.railD, x0: x0 - 0.04, x1: x0 + winW + 0.04, colour: iron })
      }
    }
    // a balcony across the middle bays (a third of the front, at least one bay)
    if (p.centre.includes(s.index) && bays >= 3) {
      const n = Math.max(1, Math.round(bays / 3)), b0 = Math.floor((bays - n) / 2)
      features.push({ kind: 'balcony', y0: s.y0, y1: s.y0 + 1.0, depth: 0.5, x0: margin + b0 * bayW + 0.1, x1: margin + (b0 + n) * bayW - 0.1, colour: iron })
    }
    // the hoods over the windows: a moulded cornice, two-tiered on the richer fronts
    if (p.hoods.includes(s.index)) {
      // (just over the window's head; bold enough to read from the street — at 14 cm of cream on cream they did not)
      const y = s.y1 - h * 0.13
      for (let b = 0; b < bays; b++) {
        const x0 = margin + b * bayW + (bayW - winW) / 2
        features.push({ kind: 'cornice', y0: y, y1: y + 0.2, depth: 0.2, x0: x0 - 0.14, x1: x0 + winW + 0.14, colour: plan.palette.trim })
        if (p.deep) features.push({ kind: 'cornice', y0: y + 0.2, y1: y + 0.34, depth: 0.3, x0: x0 - 0.24, x1: x0 + winW + 0.24, colour: plan.palette.trim })
      }
    }
  }
  // the moulded stone frame round each upper window, and a box of plants on some of the sills
  const pr = rng(Math.round(margin * 1000 + bayW * 7919) ^ plan.levels)
  for (const s of plan.storeys) {
    if (s.kind === 'ground' || (s.index === top && plan.top === 'mansard')) continue
    const h = s.y1 - s.y0
    const wy0 = s.y0 + h * 0.06, wy1 = s.y1 - h * 0.13
    for (let b = 0; b < bays; b++) {
      const x0 = margin + b * bayW + (bayW - winW) / 2
      if (p.surrounds) {
        for (const x of [x0 - 0.13, x0 + winW]) features.push({ kind: 'pilaster', y0: wy0, y1: wy1, depth: 0.06, x0: x, x1: x + 0.13, colour: plan.palette.trim })
        if (!p.hoods.includes(s.index)) features.push({ kind: 'cornice', y0: wy1, y1: wy1 + 0.12, depth: 0.07, x0: x0 - 0.13, x1: x0 + winW + 0.13, colour: plan.palette.trim })
      }
      if (p.plants > 0 && pr() < p.plants) {
        // a low box on the sill and clumps of green over it, now and then in flower
        features.push({ kind: 'cornice', y0: s.y0 + 0.06, y1: s.y0 + 0.24, depth: 0.24, x0: x0 + 0.06, x1: x0 + winW - 0.06, colour: '#5d4a3a', flat: true })
        const n = 3 + Math.floor(pr() * 2), w = (winW - 0.2) / n
        for (let c = 0; c < n; c++) {
          const cx0 = x0 + 0.1 + c * w, ht = 0.18 + pr() * 0.22
          const leaf = pr() < 0.22 ? (pr() < 0.5 ? '#b2465a' : '#d9a13a') : (pr() < 0.5 ? '#4f7a3a' : '#3d6a34')
          features.push({ kind: 'bracket', y0: s.y0 + 0.24, y1: s.y0 + 0.24 + ht, depth: 0.2 + pr() * 0.08, x0: cx0 + 0.02, x1: cx0 + w - 0.02, colour: leaf, flat: true })
        }
      }
    }
  }
  // the rusticated lower storeys: a groove every 60 cm across the solid stone — the corner piers on the shop floor, the
  // piers between the windows above it
  if (p.rustic > 0) {
    const groove = shadeHex(plan.palette.wall, 0.8)
    for (const s of plan.storeys) {
      if (s.index >= p.rustic) break
      const spans: [number, number][] = []
      if (s.kind === 'ground') spans.push([0, margin], [margin + bays * bayW, margin * 2 + bays * bayW])
      else {
        let x = 0
        for (let b = 0; b < bays; b++) { const x0 = margin + b * bayW + (bayW - winW) / 2 - 0.14; spans.push([x, x0]); x = x0 + winW + 0.28 }
        spans.push([x, margin * 2 + bays * bayW])
      }
      for (let y = s.y0 + 0.6; y < s.y1 - 0.2; y += 0.6) {
        for (const [a, b] of spans) if (b - a > 0.15) features.push({ kind: 'cornice', y0: y, y1: y + 0.035, depth: PARIS_DIM.grooveD, x0: a, x1: b, colour: groove })
      }
    }
  }
  // a glazed bow window up the middle of the front, between the balcony floors
  const lo = Math.min(...p.balconies), hi = Math.max(...p.balconies)
  if (p.oriel && bays >= 3 && hi - lo >= 2) {
    const bc = Math.floor(bays / 2)
    for (const s of plan.storeys) {
      if (s.index <= lo || s.index >= hi) continue
      features.push({ kind: 'bay', y0: s.y0, y1: s.y1, depth: 0.65, x0: margin + bc * bayW + 0.1, x1: margin + (bc + 1) * bayW - 0.1, colour: plan.palette.trim, shape: 'rounded' })
    }
  }
  // a balcony of its own at each window, on a pair of consoles
  for (const si of p.single) {
    const s = plan.storeys[si]
    if (!s || plan.hasBalconyAt(si)) continue
    for (let b = 0; b < bays; b++) {
      if (p.oriel && b === Math.floor(bays / 2)) continue
      const x0 = margin + b * bayW + (bayW - winW) / 2
      features.push({ kind: 'balcony', y0: s.y0, y1: s.y0 + 1.0, depth: 0.45, x0: x0 - 0.2, x1: x0 + winW + 0.2, colour: plan.palette.accent })
      for (const x of [x0 - 0.1, x0 + winW + 0.1]) features.push({ kind: 'bracket', y0: s.y0 - 0.42, y1: s.y0, depth: 0.4, x0: x - 0.09, x1: x + 0.09, colour: plan.palette.trim })
    }
  }
  const trim = plan.palette.trim
  const noble = Math.min(...p.balconies)
  const wallLen = margin * 2 + bays * bayW
  for (const s of plan.storeys) {
    if (s.kind === 'ground' || (s.index === top && plan.top === 'mansard')) continue
    const h = s.y1 - s.y0, head = s.y1 - h * 0.13
    // the bandeau: a flat stone band across the wall at each floor line
    if (p.bandeaux && s.index > 1) features.push({ kind: 'cornice', y0: s.y0 - PARIS_DIM.bandH, y1: s.y0, depth: PARIS_DIM.bandD, colour: trim })
    for (let b = 0; b < bays; b++) {
      const x0 = margin + b * bayW + (bayW - winW) / 2, cx = x0 + winW / 2
      const hooded = p.hoods.includes(s.index)
      // the pediment over the noble windows: stepped courses narrowing to a point (triangle) or a flat curve (segment)
      if (p.pediments && s.index === noble) {
        const tri = p.pediments === 'triangle' || (p.pediments === 'alternate' && b % 2 === 0)
        const base = head + (hooded ? (p.deep ? 0.34 : 0.2) : 0.12), n = PARIS_DIM.pedSteps, half = winW / 2 + PARIS_DIM.pedOver
        for (let k = 0; k < n; k++) {
          const t = (k + 1) / n, w = tri ? half * (1 - t * 0.85) : half * Math.sqrt(1 - t * t * 0.7)
          const dy = PARIS_DIM.pedRise / n
          features.push({ kind: 'cornice', y0: base + k * dy, y1: base + (k + 1) * dy, depth: 0.12, x0: cx - w, x1: cx + w, colour: trim })
        }
      } else if (p.keystones && !hooded) {
        // the keystone (now and then a mascaron) at the window head
        features.push({ kind: 'bracket', y0: head - 0.08, y1: head - 0.08 + PARIS_DIM.keyH, depth: 0.1, x0: cx - PARIS_DIM.keyW / 2, x1: cx + PARIS_DIM.keyW / 2, colour: trim })
      }
      // the allège: a carved panel in the stone under the noble window, below the balcony line
      if (p.alleges && s.index === noble + 1 && !plan.hasBalconyAt(s.index) && !p.single.includes(s.index)) {
        features.push({ kind: 'panel', y0: s.y0 - PARIS_DIM.bandH - 0.02 - PARIS_DIM.allegeH, y1: s.y0 - PARIS_DIM.bandH - 0.02, depth: 0.04, x0: x0 + 0.05, x1: x0 + winW - 0.05, colour: trim })
      }
    }
  }
  // the quoins: alternating long and short blocks up the wall's two ends, above the shops
  if (p.quoins && plan.storeys.length > 2) {
    const y0 = plan.storeys[1].y0, y1 = plan.storeys[top].y0
    let i = 0
    for (let y = y0; y + PARIS_DIM.quoinH <= y1; y += PARIS_DIM.quoinH + 0.04, i++) {
      const w = i % 2 ? PARIS_DIM.quoinW * 0.6 : PARIS_DIM.quoinW
      for (const [a, c] of [[0, w], [wallLen - w, wallLen]]) features.push({ kind: 'pilaster', y0: y, y1: y + PARIS_DIM.quoinH, depth: PARIS_DIM.quoinD, x0: a, x1: c, colour: trim })
    }
  }
  // the small consoles under the main cornice, every metre (every 0.7 m doubled a front's triangles for a detail a rider
  // cannot count)
  if (p.modillions) {
    const y = plan.height - style(plan.style).cornice.height
    const n = Math.floor((bays * bayW) / 1.0)
    for (let i = 0; i <= n; i++) {
      const x = margin + (i * bays * bayW) / Math.max(1, n)
      features.push({ kind: 'bracket', y0: y - 0.28, y1: y, depth: 0.32, x0: x - 0.07, x1: x + 0.07, colour: plan.palette.trim })
    }
  }
  // the consoles under the first balcony: a carved bracket at every pier, carrying the slab
  const first = Math.min(...p.balconies)
  const s = plan.storeys[first]
  if (p.consoles && s && st.balcony) {
    for (let b = 0; b <= bays; b++) {
      const x = margin + b * bayW
      features.push({ kind: 'bracket', y0: s.y0 - 0.5, y1: s.y0, depth: st.balcony.depth * 0.85, x0: x - 0.13, x1: x + 0.13, colour: plan.palette.trim })
    }
  }
}

function windowHoods(plan: FacadePlan, features: Feature[], margin: number, bayW: number, bays: number, deep: boolean): void {
  const winW = bayW * plan.window.widthFrac
  for (const s of plan.storeys) {
    if (s.kind === 'ground') continue
    const y = s.y1 - (s.y1 - s.y0) * 0.14
    for (let b = 0; b < bays; b++) {
      const x0 = margin + b * bayW + (bayW - winW) / 2
      features.push({ kind: 'cornice', y0: y, y1: y + 0.16, depth: 0.16, x0: x0 - 0.12, x1: x0 + winW + 0.12, colour: plan.palette.trim })
      if (deep) features.push({ kind: 'cornice', y0: y + 0.16, y1: y + 0.26, depth: 0.24, x0: x0 - 0.2, x1: x0 + winW + 0.2, colour: plan.palette.trim })
    }
  }
}

/**
 * A painted lady's ornament on its street front (Dress.victorian): a moulded hood over every upper window, big paired
 * brackets under the cornice (the Italianate's, and the Stick house's smaller), thin vertical boards at the corners
 * (Stick), and the Queen Anne's turret on the corner away from the bay. All in the trim colour, which is the point: a
 * painted lady is two or three colours, and the trim is what reads from across the street.
 */
function dressVictorian(plan: FacadePlan, kind: NonNullable<Dress['victorian']>, features: Feature[], len: number,
  margin: number, bayW: number, bays: number): void {
  const trim = plan.palette.trim
  const h = plan.height
  windowHoods(plan, features, margin, bayW, bays, kind === 'italianate')
  if (kind !== 'queen_anne' && bays > 0) {
    // brackets in pairs under the top, deep on an Italianate
    const big = kind === 'italianate'
    features.push({ kind: 'cornice', y0: h - (big ? 0.9 : 0.6), y1: h - 0.25, depth: big ? 0.7 : 0.45, colour: trim })
    for (let b = 0; b <= bays; b++) {
      for (const dx of [-0.22, 0.22]) {
        const x = margin + b * bayW + dx
        if (x < 0.1 || x > len - 0.1) continue
        features.push({ kind: 'bracket', y0: h - (big ? 1.7 : 1.2), y1: h - (big ? 0.9 : 0.6), depth: big ? 0.6 : 0.4, x0: x - 0.08, x1: x + 0.08, colour: trim })
      }
    }
  }
  if (kind === 'stick') {
    for (const x of [0.12, len - 0.12]) features.push({ kind: 'pilaster', y0: 0, y1: h, depth: 0.08, x0: x - 0.12, x1: x + 0.12, colour: trim })
  }
  if (kind === 'queen_anne' && len >= 5 && plan.storeys.length >= 2) {
    // the turret, on the corner away from the bay (the bays go from the left), from the first floor to above the roof
    const r = Math.min(1.6, len * 0.17)
    features.push({ kind: 'turret', y0: plan.storeys[1].y0, y1: h + 0.8, depth: r * 0.8, x0: len - 2 * r - 0.1, x1: len - 0.1, colour: plan.palette.wall })
    features.push({ kind: 'cornice', y0: h - 0.5, y1: h - 0.2, depth: 0.35, colour: trim })
  }
}

/** A Paris post-war street front's parts (PostwarDress); the set-back storeys are buildings.ts's. */
function dressPostwar(plan: FacadePlan, p: PostwarDress, d: Dress, features: Feature[], len: number, margin: number, bayW: number,
  bays: number, street: { pavement?: number | null }): void {
  const trim = plan.palette.trim, wall = plan.palette.wall, iron = '#2b2d2f'
  const g = plan.storeys[0]
  const upper = plan.storeys.filter((s) => s.kind !== 'ground')
  const win = plan.window.widthFrac * bayW
  const rail = p.glassRail ? POSTWAR_DIM.glass : iron
  const slabD = p.glassRail ? POSTWAR_DIM.glassSlab : POSTWAR_DIM.slab
  if (p.inset && g && bays >= 2) {
    // the set-back ground storey: a soffit under the first floor and piers out to the old line, every other bay
    features.push({ kind: 'canopy', y0: g.y1 - POSTWAR_DIM.soffit, y1: g.y1, depth: POSTWAR_DIM.insetD, x0: 0, x1: len, colour: wall })
    for (let b = 0; b <= bays; b += 2) {
      const x = b === 0 ? POSTWAR_DIM.pierW / 2 : b >= bays ? len - POSTWAR_DIM.pierW / 2 : margin + b * bayW
      features.push({ kind: 'pilaster', y0: 0, y1: g.y1, depth: POSTWAR_DIM.insetD, x0: x - POSTWAR_DIM.pierW / 2, x1: x + POSTWAR_DIM.pierW / 2, colour: wall })
    }
  }
  for (const s of upper) {
    const k = s.index
    if (p.balconies === 'continuous' || (p.balconies === 'alternate' && k % 2 === 0)) {
      features.push({ kind: 'balcony', y0: s.y0, y1: s.y0 + 1, depth: slabD, x0: margin * 0.5, x1: len - margin * 0.5, colour: rail, glass: p.glassRail })
    } else if (p.balconies === 'pairs') {
      for (let b = (k % 2); b + 2 <= bays; b += 3) {
        features.push({ kind: 'balcony', y0: s.y0, y1: s.y0 + 1, depth: slabD * 0.9, x0: margin + b * bayW + 0.15, x1: margin + (b + 2) * bayW - 0.15, colour: rail, glass: p.glassRail })
      }
    } else if (p.balconies === 'rails') {
      // the garde-corps across each French window, a hand's breadth proud
      for (let b = 0; b < bays; b++) {
        const c = margin + (b + 0.5) * bayW
        features.push({ kind: 'balcony', y0: s.y0 + 0.05, y1: s.y0 + 1, depth: POSTWAR_DIM.rail, x0: c - win / 2 - 0.05, x1: c + win / 2 + 0.05, colour: rail, glass: p.glassRail })
      }
    }
  }
  if (p.frame && bays >= 3) {
    for (const x of [margin, len - margin]) {
      features.push({ kind: 'pilaster', y0: g.kind === 'ground' ? g.y1 - 0.3 : 0, y1: plan.height, depth: POSTWAR_DIM.frameD,
        x0: x - POSTWAR_DIM.frameW / 2, x1: x + POSTWAR_DIM.frameW / 2, colour: trim })
    }
    features.push({ kind: 'cornice', y0: plan.height - 0.35, y1: plan.height + 0.05, depth: POSTWAR_DIM.frameD, colour: trim })
  }
  // the roofline: a coping band in the trim, a little proud
  if (p.coping && !p.frame) {
    features.push({ kind: 'cornice', y0: plan.height - POSTWAR_DIM.coping, y1: plan.height + 0.05, depth: 0.12, colour: trim })
  }
  // the mock tower: piers in the trim either side of the middle bay, rising past the roof, its windows left showing
  if (p.tower && bays >= 3) {
    const mid = Math.floor(bays / 2), x0 = margin + mid * bayW, x1 = x0 + bayW, w = POSTWAR_DIM.towerW, top = plan.height + POSTWAR_DIM.towerRise
    for (const [a, b] of [[x0 - w, x0 + 0.1], [x1 - 0.1, x1 + w]]) {
      features.push({ kind: 'pilaster', y0: 0, y1: top, depth: POSTWAR_DIM.towerD, x0: a, x1: b, colour: trim })
    }
    features.push({ kind: 'pilaster', y0: plan.height - 0.1, y1: top, depth: POSTWAR_DIM.towerD, x0: x0 - w, x1: x1 + w, colour: trim })
  }
  // the lobby door: a canopy over it, and its surround in the trim
  if (g.kind === 'ground' && d.ground && bays > 0) {
    const at = groundBays(bays, d.ground).indexOf('door')
    if (at >= 0) {
      const x0 = margin + at * bayW, x1 = x0 + bayW
      if (p.doorCanopy) {
        const reach = Math.max(0.6, Math.min(POSTWAR_DIM.canopyD, (street.pavement ?? 9) - 0.3))
        features.push({ kind: 'canopy', y0: g.y1 - 0.75, y1: g.y1 - 0.6, depth: reach, x0: x0 - 0.2, x1: x1 + 0.2, colour: p.door })
      }
      features.push({ kind: 'pilaster', y0: 0, y1: g.y1 - 0.62, depth: 0.08, x0: x0 - 0.12, x1: x0 + 0.08, colour: wall === trim ? p.door : trim })
      features.push({ kind: 'pilaster', y0: 0, y1: g.y1 - 0.62, depth: 0.08, x0: x1 - 0.08, x1: x1 + 0.12, colour: wall === trim ? p.door : trim })
    }
  }
}
