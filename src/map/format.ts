/**
 * Map format v3, as types. docs/MAP-FORMAT.md is the spec; this file and that one must say the same thing.
 *
 * THE FRAME IS NOT THE CODE'S FRAME. Here x is east, y is NORTH and z is UP, in integer centimetres, x and y
 * from the tile's south-west corner and z above the city's `zFloor`. Everything else in the project (v2 tiles,
 * the renderer, Babylon) is x east, z north, y up, in float metres. Only `convert.ts` and `adapt.ts` cross
 * between the two.
 */
import type { Simple } from './simple.ts'
import type { RingForm } from '../city/ring-forms.ts'
import type { CityPackage, PackedArea, PackedLandmark, PackedWall, RoofShape } from '../city/package.ts'
import type { PackedTerrain } from '../city/terrain.ts'
import type { CityIndex } from '../city/tiles.ts'

export const MAP_VERSION = 3
/** centimetres in a metre: every length in a v3 file is a whole number of these */
export const CM = 100

/** A stable name that survives a re-bake (MAP-FORMAT §9): `b123`, `s111-222`, `t45`, `n67`, `x:slug`. */
export type Ref = string

export interface MapDict {
  names: string[]
  styles: string[]
  kinds: string[]
  items: string[]
  archetypes: string[]
}

/** A zone: style for everything inside a ring the map, not OSM, draws (MAP-FORMAT §7). */
export interface Zone {
  ref: Ref
  /** x,y pairs in CITY centimetres (not tile-local: a zone lives in the index, whole) */
  ring: number[]
  priority?: number
  props: ZoneProps
}

export interface ZoneProps {
  /** the ground here ships at the fine step (MAP-FORMAT §5.7); everywhere else is coarse */
  terrain?: 'fine' | 'coarse'
  /** 'raw': the fine ground here skips the bake's 60 m rooftop-removing opening (a narrow steep island: Alcatraz) */
  relief?: 'raw'
  /** the fine ground here comes from the lidar bare earth (tools/lidar/dtm.py), where the tiles blur a cliff */
  lidar?: boolean
  /** the grass here is dry: scrub and summer-gold grassland, not a lawn (the Marin Headlands) */
  dry?: boolean
  /** what grows here (docs/MAP-FORMAT.md §7, src/city/zone-planting.ts) — the whole planting, winner-takes-all */
  plant?: ZonePlant
  /**
   * A THICKET over a city that plants without zones (Paris): trees scattered at `density` a square metre on top of the
   * register's, off the water, `h` their height range (owner, 2026-11-05: the Buttes-Chaumont "not densely forested enough")
   */
  thicket?: { density: number; h: [number, number] }
  itemColour?: Record<string, number>
  palette?: Record<string, unknown>
  crowd?: number
  traffic?: number
  /**
   * the ground here is a DECK this many metres above sea level, dead flat (tools/bake.ts), blended back to the ground
   * over 3 m outside the zone: a pier built on fill or piles, which the elevation tiles smear down toward the sea bed
   * (Pier 39 sank below the water north of its carousel, 2026-10-17)
   */
  deck?: number
  /** what is BUILT here, where it is not the city's usual (src/city/sf/btype.ts): 'presidio', the Army's and the parks' own */
  buildings?: 'presidio' | 'mediterranean' | 'navy' | 'marin'
  /** 'bike': the trails here (footways, paths, tracks with a riding surface) join the BIKE network (tools/bake.ts) */
  trails?: 'bike'
  /** with `trails`: a trail that runs through a building's footprint, or in a tunnel, stays a footway (tools/trail-clear.ts) */
  trailsClearBuildings?: boolean
  exclude?: string[]
  /** 'waves': surf breaks on the shore here — foam and spray along the coastline (render/surf.ts) */
  water?: 'calm' | 'waves' | 'beach'
  /** true: the steep ground here is bare rock, with boulders (render/cliffs.ts — Lands End, the Sutro Baths) */
  cliffs?: boolean
  /**
   * 'beds': the parks here are planted beds — mulch and low shrubs, the mapped lawns the only grass (Tunnel Tops);
   * 'grass': a lawn laid over the zone's ring where OSM maps none (Francisco Park's dog run, tools/bake.ts);
   * 'scrub': the mapped lawns here are not lawns — they are planted like the park round them (Francisco Park's upper slope)
   * 'garden': both — the mapped lawns are planted ground, and all of it is beds (the Japanese Tea Garden: moss, azaleas
   *  and clipped shrubs, no mown grass)
   */
  ground?: 'beds' | 'grass' | 'scrub' | 'garden'
  park?: Record<string, unknown>
  furniture?: Record<string, unknown>
}

/**
 * A patch of planting: how thick, how clumped, and what grows — the shape city/park-planting.ts has always taken
 * (`ParkSpot`), as data. `species` is by FORM (city/tree-forms.ts), never by model: "30% palms, 70% deciduous" is
 * `[{ form: 'canary', weight: 3 }, { form: 'deciduous', weight: 7 }]`, and each region's flora says which models
 * draw a form.
 */
export interface PlantSpot {
  /** trees a square metre before clumping: 0.0075 a closed wood, 0.0007 an open lawn with specimens */
  density: number
  /** 0 an even orchard, 1 all thicket and glade */
  clump: number
  species: { form: string; weight: number; h: [number, number] }[]
  /** a wood that grows right up to its trails: only the path's own 2.5 m kept clear, no thinning towards it (Strawberry
   *  Hill, laced with trails, came out bare between them — 2026-10-04) */
  trailside?: boolean
}

/**
 * Street trees in a zone. `'register'`: the city's own survey covers the streets here (San Francisco's DataSF list),
 * so nothing is invented along them. An object: no register, so tree-lined streets are invented — along any street
 * with a pavement at least `minWalk` wide and a carriageway at least `minWidth`, a tree each side every `spacing`
 * metres (± `jitter`). `false`: no street trees at all.
 */
export type StreetPlant = 'register' | false | {
  spacing: number
  jitter?: number
  minWalk: number
  minWidth: number
  species: { form: string; weight: number; h: [number, number] }[]
}

/** Everything a zone says about planting. Absent keys fall to the next zone down (by priority) that has `plant`. */
export interface ZonePlant {
  /** `natural=wood` and forest */
  wood?: PlantSpot
  /** `leisure=park` — absent: a park here is planted like `wood` (Golden Gate Park and the Presidio are forest) */
  park?: PlantSpot
  /** mown grass drawn inside a park: specimens, far apart */
  lawn?: PlantSpot
  street?: StreetPlant
  /** the runtime shrub and flower layer (render/plants.ts): model names from the plant library, and how thick */
  shrubs?: { density?: number; shrubs?: string[]; flowers?: string[] }
  /** true: a tree OSM maps here with no species takes this zone's park species, not the region's street pool, whose
   *  palms stood in the Japanese Tea Garden (2026-10-25) */
  mapped?: boolean
}

/** A facade cluster (MAP-FORMAT §6.1): one look, shared by many buildings and jittered by seed. */
export interface Cluster {
  id: string
  name: string
  style: string
  colours: number[]
  accents: number[]
  levels?: [number, number]
  params?: Record<string, unknown>
}

export interface MapIndex {
  v: 3
  id: string
  name: string
  origin: { lat: number; lon: number }
  tile: number
  unit: 'cm'
  /** centimetres, in the v2 datum frame: a v3 z of 1 is `zFloor + 1` cm there */
  zFloor: number
  /** true elevation of the v2 datum, metres, when the bake knew it */
  datumMsl?: number
  radius: number
  box?: CityIndex['box']
  /** where the city is modelled, local metres (CityPackage `detail`) */
  detail?: CityIndex['detail']
  ground: CityIndex['ground']
  region?: string
  start: CityIndex['start']
  skyline?: CityIndex['skyline']
  attribution: string[]
  baked: string
  /**
   * The bake number (tools/bake-files.ts): new whenever any of the city's shipped files is rewritten. The game fetches
   * every other file of the city as `?b=<bake>` (src/map/store.ts), so nothing from one bake is read with another's
   * index — whose dictionaries number the kinds, styles and names differently.
   */
  bake?: string
  dict: MapDict
  /** the coarse grid, unchanged from v2 (metres, v2 frame; its numbers are in `terrain.bin`) */
  terrain?: PackedTerrain
  zones: Zone[]
  clusters?: Cluster[]
  /**
   * v2 index records not yet moved into tiles (MAP-FORMAT §11), carried verbatim IN THE V2 FRAME: whole water
   * bodies, retaining walls, the landmark list the menu and minimap read.
   */
  legacy: { water: PackedArea[]; walls?: PackedWall[]; landmarks: PackedLandmark[]; roundabouts?: CityPackage['roundabouts']; quayWalls?: CityPackage['quayWalls']; islands?: CityPackage['islands']; garden?: CityPackage['garden'] }
  /**
   * `buildings` and `edges` are counts, and not decoration: game.ts bounds the ground occluder by the tiles that
   * hold anything (BUGS.md #225), so a zero here changes what hides what.
   */
  tiles: { key: string; tx: number; ty: number; bytes: number; buildings: number; edges: number }[]
}

export type WayRole = 'street' | 'rail' | 'footprint' | 'hole' | 'area' | 'coast' | 'wall' | 'bridge' | 'zone' | 'deck'

export interface Way {
  ref?: Ref
  role: WayRole
  /** indices into the tile's node table */
  nodes: number[]
  /** one z per node, overriding the nodes' own (MAP-FORMAT §5.1): only where this way disagrees with them */
  z?: number[]
  /** the v2 numeric id (an edge's, a rail's, a bridge's): the ride files and `start` still name edges by it */
  id?: number
  /** dict.kinds */
  kind?: number
  /** dict.names */
  name?: number
  flags?: number
  // street
  surface?: 'asphalt' | 'concrete' | 'cobblestone' | 'gravel' | 'dirt' | 'wood' | 'brick'
  width?: number
  walk?: number
  layer?: number
  /** a `trench` way's walls end this many dm from end a (negative: from end b); absent, it is walled all along */
  trenchTo?: number
  service?: string
  /** steps: cm per step, the way's length over its OSM step_count (city/package.ts PackedEdge `stepPitch`) */
  stepPitch?: number
  /** steps: a cobbled ramp each side (PackedEdge `sideRamp`) */
  sideRamp?: 1
  /** steps laid in stone (PackedEdge `stoneSteps`) */
  stoneSteps?: 1
  /** v2 junction node ids at the two ends, while refs are derived from them */
  a?: number
  b?: number
  /** a bridge outline that is a LID's slab (PackedBridge.lid: its direction and street level): [dx, dz, y]. Without it a lid drew as a
   *  plain girder bridge as wide as its outline — the Place de Varsovie's, 120 m across, pale over the plaza (owner, 2026-11-16) */
  lid?: [number, number, number]
}

/** Street flag bits (MAP-FORMAT §5.5). */
// `trench`: an open lid's road, walled in concrete (tools/tunnels.ts, render/city.ts TRENCH_*); its way's `trenchTo` limits the walls to that many dm from end a (or, negative, from end b)
// `bore`: a street tunnel under a hill, ridden and drawn as a tunnel (tools/tunnels.ts, render/tunnels.ts)
export const SF = { foot: 1, oneway: 2, bridge: 4, tunnel: 8, passage: 16, ramp: 32, crossing: 64, park: 128, bore: 256, cut: 512, authored: 1024, busRight: 2048, busLeft: 4096, paintTransit: 8192, paintBike: 16384, trench: 32768 } as const
/** Rail flag bits. */
export const RF = { bridge: 1, cable: 2, light: 4, funicular: 8, disused: 16 } as const

export interface Roof {
  shape: RoofShape
  /** cm above the eaves */
  h: number
  /** centidegrees; the v2 ridge bearing in radians × 18000/π */
  dir?: number
  /** 0xRRGGBB */
  colour: number
}

export type BuildingKind = 'generic' | 'restyled' | 'simple' | 'kit' | 'procedural' | 'mesh'

export interface Part {
  ref: Ref
  way: number
  holes?: number[]
  z: number
  h?: number
  minH?: number
  levels?: number
  roof: Roof
  style: number
  seed: number
  levelsInferred?: true
  archetype?: number
  form?: RingForm
  stretch?: boolean
  /** no shopfronts on the ground floor (PackedBuilding.noShops) */
  noShops?: true
  palette?: { wall: string; trim: string; roof: string; accent: string; ground?: string }
}

export interface Building {
  ref: Ref
  kind: BuildingKind
  /** the footprint way; absent on an owner whose outline v2 dropped (its parts are the building) */
  way?: number
  holes?: number[]
  cx: number
  cy: number
  /** the foot: where the walls meet the ground (MAP-FORMAT §5.3) */
  z: number
  h?: number
  minH?: number
  levels?: number
  roof?: Roof
  style?: number
  colour?: number
  accent?: number
  palette?: { wall: string; trim: string; roof: string; accent: string; ground?: string }
  parts?: Part[]
  archetype?: number
  cluster?: string
  levelsInferred?: true
  form?: RingForm
  stretch?: boolean
  /** no shopfronts on the ground floor (PackedBuilding.noShops) */
  noShops?: true
  seed: number
  lod?: 'far'
  originalRef?: Ref
  patched?: true
  // per kind
  kit?: Record<string, unknown>
  proc?: { name: string; params?: Record<string, unknown> }
  mesh?: { file: string; rot: number; scale?: number; offset?: [number, number, number] }
  /** lidar-derived roof faces over a shared vertex table; walls implied (MAP-FORMAT §5.3.1, src/map/simple.ts) */
  simple?: Simple
  /** a lidar building added in its own grouping: the OSM buildings it covers, biggest share first (tools/lidar/patch.py) */
  covers?: Ref[]
}

export interface Deck {
  ref: Ref
  way: number
  z: number
  garden?: true
}

export interface Area {
  ref?: Ref
  kind: PackedArea['kind']
  way: number
  holes?: number[]
  top?: true
  sea?: true
  brick?: true
  /** a square laid in its own material (city/package.ts PackedArea `surface`) */
  surface?: 'wood' | 'cobblestone' | 'brick'
  /** a park laid out as planted beds (city/package.ts PackedArea `beds`) */
  beds?: true
  /** …on moss, not mulch (PackedArea `moss`) */
  moss?: true
  /** a surface car park (city/package.ts PackedArea `parking`) */
  parking?: true
  /** water: the whole body's level, cm above zFloor */
  level?: number
  /** which whole area this is a clipped piece of */
  of: number
}

export interface Place {
  ref?: Ref
  x: number
  y: number
  z: number
  /** dict.names */
  name: number
  kind: string
  /** the building it belongs to */
  building?: Ref
  /** a landmark plate: its tier, the wall it hangs on (x, y, nx·10⁴, ny·10⁴, len) and its totem (x, y) */
  tier?: 1 | 2
  plate?: [number, number, number, number, number]
  totem?: [number, number]
}

/** Items: one flat array, stride `ITEM_STRIDE` (MAP-FORMAT §5.4). */
export const ITEM_STRIDE = 8
export const IT = { x: 0, y: 1, z: 2, rot: 3, type: 4, size: 5, colour: 6, colour2: 7 } as const
/** item flag bits */
export const IF = { park: 1 } as const

export interface Items {
  /** x, y, z, rot, type, size, colour, colour2 — per item */
  data: number[]
  /** parallel, one per item, only when any item has a flag */
  flags?: number[]
  /** item index → stable ref, for the few that have one */
  refs?: Record<number, Ref>
}

export interface TileGround {
  step: number
  cols: number
  /** cm above zFloor, row-major from the south-west, cols × cols */
  z: number[]
  src?: string
  resM?: number
}

/** A v2 record the format has not folded in yet, carried in v3 units (MAP-FORMAT §11). */
export interface Boat3 { id: number; ring: number[]; name?: string }
export interface Court3 {
  sport: 'tennis' | 'pickleball' | 'padel' | 'american_football' | 'basketball' | 'four_square' | 'volleyball' | 'playground' | 'soccer' | 'rugby' | 'handball'
  x: number
  y: number
  /** radians, verbatim */
  heading: number
  len: number
  wid: number
  half?: boolean
  /** a red clay (terre battue) surface: dropped here until 2026-12-11, so every clay court in the game drew as a hard court */
  clay?: boolean
}

export interface MapTile {
  v: 3
  key: string
  tx: number
  ty: number
  /** stride 3: x, y, z */
  nodes: number[]
  /** node index → the v2 junction id it carries */
  nodeIds?: Record<number, number>
  ways: Way[]
  buildings: Building[]
  decks?: Deck[]
  areas?: Area[]
  items?: Items
  places?: Place[]
  terrain?: TileGround
  boats?: Boat3[]
  courts?: Court3[]
}
