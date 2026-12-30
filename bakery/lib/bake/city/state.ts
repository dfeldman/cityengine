/**
 * What the passes of a city's bake hand on, in the step `city` and in those cut out of it, each with a few of these fields: each takes what earlier ones left here, changes some of it, and leaves something new.
 * Every pass says on top what it takes and leaves; each step's passes.ts has the same as a table, which is checked before anything runs.
 * A field that a pass has not left yet is not there at all. Lists share their objects: a street in `kept` is the one in `edges`.
 */
import type { Classifier } from '../../city-model/buildings/building-types.ts'
import type { Projection } from '../../city-model/geo.ts'
import type { CityPackage, PackedArea, PackedBuilding, PackedCourt, PackedEdge, PackedFringe, PackedFurniture, PackedLandmark, PackedRail, QuayWall } from '../../city-model/package.ts'
import type { Planting } from '../../city-model/plants/plantings.ts'
import type { Region } from '../../city-model/region.ts'
import type { PackedTerrain } from '../../city-model/ground/terrain.ts'
import type { GroundModel } from '../../city-model/ground/ground.ts'
import type { LocalZone } from '../../city-model/zones.ts'
import type { lambert } from '../cog.ts'
import type { Baked } from '../parts.ts'
import type { bridgeHeights } from '../bridges.ts'
import type { DeckZone } from '../deck-zones.ts'
import type { Register } from '../planning-office.ts'
import type { CitySpec } from '../map-spec.ts'
import type { Bbox, OsmNode, OsmRelation, OsmWay } from '../osm-answers.ts'
import type { ParcelFacts } from '../property-roll.ts'
import type { LidSlab } from '../underpass-lids.ts'

/** the river's band: which ground belongs to it */
export type Band = {
  /** how far outside it a point is, m; 0 inside */
  out: (x: number, z: number) => number
  inside: (x: number, z: number) => boolean
  /** its box in metres [x0, z0, x1, z1], and in degrees [south, west, north, east] */
  box: [number, number, number, number]
  boxLL: [number, number, number, number]
}
/** what the step gives to every pass */
export type Given = {
  /** the map: its box, regions and settings (tools/cities.ts) */
  spec: CitySpec
  /** for every `catch` round a download: goes on with `instead` only where the recipe says that the map has none of this source */
  less: <T>(source: string, e: unknown, instead?: T) => T
  /** the parameters of the step (step.json says what they mean) */
  params: Params
  /** the single places of this city: runtime/data/cities/<city>/fixes/<name>.json, its `list` or whole; undefined where the city has none */
  fixes: <T>(name: string) => T | undefined
}
export type Params = {
  'raised-approaches': boolean
  'bridges-clear-rails': boolean
  'disused-rails': boolean
  'storey-height': number
  'storeys-from-records-in': string[]
  'paving-stones-are-setts': boolean
  'cobbled-service-roads': string
  'streets-of-stairs': string
  'quay-streets': string
  'lower-quay-roads': string
  'trees-per-km2': number
  /** ground-measured's: a survey in GeoTIFFs, one for each square of the grid; {square} in `files` is <column>_<row> */
  cog: { files: string; folder: string; credit: string; lambert: Parameters<typeof lambert>[0]; squares: { metres: number; west: number; south: number } }
  /** ground-measured's: whom the elevation tiles are credited to */
  'elevation-credit': string
  /** the city's own register of footprints with year and height: an ArcGIS layer, and the name of its files in the source */
  'footprint-register': Register
  /** the module with the decks that bridge models declare, and its table: 'path.ts#NAME' */
  'bridge-decks': string
  islands: string
  ponds: string
}
export type Pass = (s: State, given: Given) => void | Promise<void>

export type State = {
  // ---- the raw map
  /** the box of the map, with its wide layer */
  wholeBox: Bbox
  /** OSM's ways and our own; `ways` changes their tags, nodes and points */
  ways: OsmWay[]
  /** OSM's nodes */
  nodes: OsmNode[]
  /** OSM's relations */
  relations: OsmRelation[]
  /** OSM's credit line */
  copyright: string
  /** the date of the OSM data */
  timestamp: string
  /** the grounds of schools and hospitals */
  campusWays: OsmWay[]
  /** the ways we drew, and the heights of their nodes */
  authored: { ways: OsmWay[]; y: Map<number, number> }
  /** the ways that are streets or paths */
  streets: OsmWay[]
  /** the ways trains run on */
  railways: OsmWay[]
  // ---- where things are
  /** latitude and longitude to metres, and back */
  proj: Projection
  /** the river's band of authored levels and the region with its zones, or null */
  river: { region: Region; band: Band } | null
  /** is this point in the band? */
  bandAt: (x: number, z: number) => boolean
  /** is any point of this street in the band? */
  bandAny: (e: { points: ArrayLike<number> }) => boolean
  /** the region's settings, with the band's deck zones */
  streetRegion: Region
  /** the region's settings as they are written */
  reg: Region
  /** how far the map reaches to each side, m */
  ext: { west: number; east: number; south: number; north: number }
  // ---- streets
  /** every piece of street, also those outside the net */
  edges: PackedEdge[]
  /** the streets of the city: the same objects as in edges */
  kept: PackedEdge[]
  /** centre and radius */
  roundabouts: NonNullable<CityPackage['roundabouts']>
  /** where the ride starts */
  start: { e: PackedEdge; d: number }
  /** does this street run under the ground? */
  underground: (e: PackedEdge) => boolean
  // ---- buildings, before they are made
  /** ways that a ship's model stands for */
  shipModels: Set<number>
  /** boats */
  boatWays: OsmWay[]
  /** is this a building part? */
  isPart: (t: Record<string, string>) => boolean
  /** outlines of buildings */
  outlines: OsmWay[]
  /** parts of buildings */
  parts: OsmWay[]
  /** outlines that their parts replace */
  superseded: Set<number>
  /** part to the outline it belongs to */
  ownerOf: Map<number, OsmWay>
  /** part to the relation it belongs to */
  relOwnerOf: Map<number, number>
  /** outline to the height it must reach, up to its parts that float above it */
  raiseTo: Map<number, number>
  /** outline to the height it is held to, under the buildings that stand on it */
  capTo: Map<number, number>
  /** the outlines and parts that become buildings */
  buildingWays: OsmWay[]
  /** the region's rule from records to a style */
  classify: Classifier | null
  /** what the city's records say of the building in this ring */
  recordOf: ((ring: { lat: number; lon: number }[]) => ParcelFacts | null) | null
  /** a way's ring in metres */
  ringOfWay: (w: OsmWay) => { x: number; z: number }[] | null
  /** tags with the storeys filled in, from records or neighbours */
  withLevels: (tags0: Record<string, string>, ring: { x: number; z: number }[] | null, id?: number | undefined) => { tags: Record<string, string>; inferred: boolean }
  /** outline to the storeys of its tallest part */
  tallest: Map<number, number>
  // ---- buildings
  /** the buildings */
  buildings: PackedBuilding[]
  /** how many got their storeys from the neighbours */
  inferredCount: number
  /** a row for each building: which rule gave its style (the columns: bakery/steps/archetypes) */
  audit: (string | number)[][]
  /** the outlines that were raised to their floating parts */
  raisedOutlines: Set<number>
  /** the buildings with a name worth showing */
  named: { id: number; tags: Record<string, string>; ring: { x: number; z: number }[] }[]
  // ---- areas and water
  /** green, water, squares, sand; in the order they are painted */
  areas: PackedArea[]
  /** the ways among them */
  areaWays: OsmWay[]
  /** the relations among them */
  areaRels: OsmRelation[]
  /** traffic islands */
  islands: number[][]
  /** water that runs under the ground: never drawn, but a bridge over it is at grade */
  buried: { x: number; z: number }[][]
  /** the courts on sports pitches */
  sportsCourts: PackedCourt[]
  /** the water areas that have a level */
  wetAreas: PackedArea[]
  /** rivers, lakes and basins with their level */
  waterBodies: { ring: { x: number; z: number }[]; level: number }[]
  // ---- railways
  /** the railways */
  rails: PackedRail[]
  /** those of them in a cutting */
  sunkRails: PackedRail[]
  /** tracks under the ground */
  buriedRails: { points: number[] }[]
  // ---- the two grids of the ground
  /** the height of the ground under each far landmark of the skyline, above the sea */
  skylineGround: number[]
  /** whom the elevation tiles are to be credited to */
  terrainCredit: string
  /** the box of the fine grid */
  fineBox: Bbox
  /** the coarse grid's first post, x */
  tx0: number
  /** and z */
  tz0: number
  /** its columns */
  cols: number
  /** its rows */
  rows: number
  /** the fine grid's first post, x */
  fx0: number
  /** and z */
  fz0: number
  /** its columns */
  fcols: number
  /** its rows */
  frows: number
  /** does the fine grid reach here? */
  inFineGrid: (x: number, z: number) => boolean
  /** is the point in the ring? (points as one list of numbers) */
  inRing: (r: number[], x: number, z: number) => boolean
  // ---- the survey
  /** the survey on the coarse grid, above the sea */
  heights: number[]
  /** the survey on the fine grid, above the sea */
  fine: Float64Array<ArrayBuffer>
  /** the posts of the fine grid that the lidar measured */
  lidarPosts: Uint8Array | null
  /** the posts of the fine grid on bridges and at their heads */
  structMask: Uint8Array | null
  /** the posts of the coarse grid in water */
  wetMask: boolean[]
  /** the water area at a point */
  wetIndex: (x: number, z: number) => number | null
  /** the posts of the fine grid in water */
  fineWet: Uint8Array<ArrayBuffer>
  // ---- the ground
  /** the ground on the coarse grid */
  ground: number[]
  /** the ground on the fine grid */
  fineGround: Float64Array<ArrayBufferLike>
  /** the height above the sea that is 0 */
  datumRaw: number
  /** the level of the shore, above the sea */
  shoreRaw: number | null
  /** the level of the sea */
  seaLevel: number | null
  /** the posts of the lower quays' shelf, x and z in turn */
  shelfPosts: number[]
  /** the coarse grid as the package has it; its heights are `ground` */
  terrain: PackedTerrain
  /** the same for the fine grid; without its heights */
  terrainFine: PackedTerrain
  /** the zones of the map */
  zones: LocalZone[]
  /** the tiles that have ground */
  blockTiles: [number, number][]
  /** the tiles that ship the fine ground */
  fineTiles: Set<string>
  /** the finer ground over the fine grid: a chain of functions, each pass laying its own over the last */
  quayDetail: { tiles: Set<string>; step: number; at: (x: number, z: number) => number | null; stepOf?: (tx: number, tz: number) => number | undefined } | undefined
  /** the ground as the game sees it; made anew after each change of the grids */
  shipped: GroundModel
  /** the height of the ground in `shipped` */
  groundFine: (x: number, z: number) => number
  /** the height of the ground in the coarse grid */
  groundAt: (x: number, z: number) => number
  // ---- quays
  /** the nodes of the lower quays */
  lowKeys: Set<string>
  /** the key of a node in it */
  quayNodeKey: (q: { x: number; z: number }) => string
  /** finds the quay walls on a finished ground */
  quayWallsOf: ((G: (x: number, z: number) => number) => QuayWall[]) | null
  // ---- bridges, tunnels, levels
  /** the height above the sea that is 0, as the heights of the foot decks gave it */
  walkDatum: number | undefined
  /** the places where all foot bridges take one layer */
  layerCaps: { radius: number; layer: number; x: number; z: number }[]
  /** the streets of the plates at bridge ends */
  plateWays: Set<PackedEdge>
  /** the bridge ends on them */
  plateEnds: { x: number; z: number }[]
  /** street id to its heights before bridges were raised */
  preBridge: Map<number, number[] | undefined>
  /** what the bridges did: counts, and the streets they raised */
  decks: ReturnType<typeof bridgeHeights>
  /** the lids over underpasses */
  lidSlabsOut: LidSlab[]
  /** the streets that dip under a lid, by id, and the pieces of street that run over one */
  lidRoadIds: Set<number>
  lidDeckIds: Set<number>
  /** the zones with authored levels */
  deckZones: DeckZone[]
  /** were the bike ramps laid before the levels were solved? */
  earlyRamps: boolean
  // ---- what goes into the package as it is
  /** the name plates */
  landmarks: PackedLandmark[]
  /** the plain buildings beyond the edge */
  fringe: PackedFringe[]
  /** street furniture */
  furniture: PackedFurniture[]
  /** the streets as they were laid, before what stands on them and under them moved them; without heights */
  laidStreets: PackedEdge[]
  /** the quay walls; undefined where the city has none */
  quayWalls: QuayWall[] | undefined
  /** retaining walls, sea walls and the railings of parks */
  walls: NonNullable<CityPackage['walls']>
  /** hedges, beds and clipped yews */
  garden: CityPackage['garden']
  /** every tree, five numbers each (packPlantings) */
  plantings: number[]
  /** the mapped trees, x and z in turn */
  trees: number[]
  /** the street trees of the city's register */
  streetTrees: Planting[] | undefined
  /** the garden trees planted by hand */
  gardenRows: Planting[]
  /** the rings where no other tree grows */
  gardenClears: { x: number; z: number }[][]
  /** the city, put together */
  pkg: Baked['pkg']
}

/** What is there from the start, empty: what only some cities have a pass for. Such a pass fills it, all others work without. */
export const startState = () => ({
  river: null,
  bandAt: () => false,
  bandAny: () => false,
  recordOf: null,
  lidarPosts: null,
  structMask: null,
  shelfPosts: [],
  quayDetail: undefined,
  lowKeys: new Set(),
  quayNodeKey: (q) => `${Math.round(q.x * 2)},${Math.round(q.z * 2)}`,
  quayWallsOf: null,
  plateWays: new Set(),
  plateEnds: [],
  walkDatum: undefined,
  lidRoadIds: new Set(),
  lidDeckIds: new Set(),
  earlyRamps: false,
  streetTrees: undefined,
  garden: undefined,
  gardenRows: [],
  gardenClears: [],
} satisfies Partial<State>)
