/**
 * The finished city in files, one per kind of thing: what `city` and the steps cut out of it hand on. A step reads only the kinds it
 * needs. `partsOf` gives the content of the files of `city`, `cityOf` puts lists together again, whoever made them. Nothing is lost on
 * the way (exact.ts), and a part of the package that is not listed here is an error.
 *
 *   city.json      name, place, box, start, sea and river; the small lists of SMALL
 *   <kind>.json    one list a file, in its order, as LISTS says; `null` where the map has none, which is not the same as empty
 *   HANDED         what the steps after `city` choose from: each thing before any choice is made
 *   zones.json, terrain.json, *.bin    the zones; the ground (ground.ts)
 *
 * No two parts share an object that a later step changes: streets, buildings and all else refer to each other by ID.
 */
import type { CityPackage } from '../../../src/city/package.ts'
import type { LocalZone } from '../../../src/map/zones.ts'
import type { GroundModel } from '../../../src/map/ground.ts'
import type { OsmWay } from '../../../tools/overpass.ts'
import type { State } from './city/state.ts'
import type { NamedNode } from './named-nodes.ts'
import { exactText, listText, readList } from './exact.ts'
import { groundParts } from './ground.ts'

/** what the bake of a city ends with */
export interface Baked {
  /** (what the steps after it make is not in it) */
  pkg: Omit<CityPackage, Leaf>
  /** the ground as the tiles get it */
  ground: GroundModel
  zones: LocalZone[]
  /** how far a river lies below its banks, m */
  riverDrop: number
  /** how high the zero of all heights is above the sea, m */
  datumRaw: number
  handed: Handed
}
/** city.json */
export type CityHead = Pick<CityPackage, (typeof SMALL)[number]> & Pick<Baked, 'riverDrop' | 'datumRaw'>

const SMALL = ['id', 'name', 'origin', 'radius', 'ground', 'region', 'seaLevel', 'box', 'detail', 'start', 'roundabouts', 'islands', 'skyline',
  'attribution', 'baked'] as const
/** the lists, and the file of each */
export const LISTS = {
  edges: 'edges.json', buildings: 'buildings.json', areas: 'areas.json', rails: 'rails.json', trees: 'trees.json', plantings: 'plantings.json',
  pois: 'pois.json', furniture: 'furniture.json', landmarks: 'landmarks.json', courts: 'courts.json', fringe: 'fringe.json',
  boats: 'boats.json', bridges: 'bridges.json', walls: 'walls.json', quayWalls: 'quay-walls.json',
} as const satisfies Partial<Record<keyof CityPackage, string>>
export type ListName = keyof typeof LISTS
/** the lists that steps of their own make, from what `city` hands them */
export type Leaf = 'pois' | 'trees' | 'plantings' | 'garden' | 'walls' | 'quayWalls' | 'furniture' | 'landmarks' | 'courts'
const LEAVES: readonly string[] = ['pois', 'trees', 'plantings', 'garden', 'walls', 'quayWalls', 'furniture', 'landmarks', 'courts'] satisfies Leaf[]

/** what `city` hands to the steps that make those lists */
export interface Handed {
  /** named-places */
  namedNodes: NamedNode[]
  /** name-plates, furniture: the streets before anything was put on them or under them, without heights (pass laid-streets) */
  laidStreets: State['laidStreets']
  /** name-plates */
  namedBuildings: State['named']
  /** sports-grounds */
  sportsWays: OsmWay[]
  /** furniture: the ways that a landmark's model stands for, with their rings */
  landmarkWays: OsmWay[]
  /** furniture: the ring of each body of water */
  waterRings: { ring: { x: number; z: number }[] }[]
  /** plants: x and z in turn */
  mappedTrees: number[]
  /** walls: before those that a road crosses are taken out; undefined where the city has none */
  quayWallsFound: State['quayWalls']
}
export const HANDED = {
  namedNodes: 'named-nodes.json', laidStreets: 'laid-streets.json', namedBuildings: 'named-buildings.json', sportsWays: 'sports-ways.json',
  landmarkWays: 'landmark-ways.json', waterRings: 'water-rings.json', mappedTrees: 'mapped-trees.json', quayWallsFound: 'quay-walls-found.json',
} as const satisfies Record<keyof Handed, string>

const NONE = 'null\n'
/** a list as a file, or that there is none */
export const partText = (list: readonly unknown[] | undefined, name: string): Iterable<string> => (list ? listText(list, name) : [NONE])
export const readPart = <T>(bytes: Uint8Array): T[] | undefined =>
  bytes.length === NONE.length && new TextDecoder().decode(bytes) === NONE ? undefined : readList<T>(bytes)

/** The content of every file, in pieces. */
export function* partsOf(b: Baked): Generator<[file: string, content: Iterable<string | Uint8Array>]> {
  const rest: Record<string, unknown> = { ...b.pkg }
  const head: Record<string, unknown> = {}
  for (const k of SMALL) { head[k] = rest[k]; delete rest[k] }
  yield ['city.json', [exactText({ ...head, riverDrop: b.riverDrop, datumRaw: b.datumRaw }, 'city')]]
  for (const [k, file] of Object.entries(LISTS)) {
    if (LEAVES.includes(k)) continue
    yield [file, partText(rest[k] as unknown[] | undefined, k)]
    delete rest[k]
  }
  for (const [k, file] of Object.entries(HANDED)) yield [file, partText(b.handed[k as keyof Handed], k)]
  yield ['zones.json', listText(b.zones, 'zones')]
  yield* groundParts(b.pkg.terrain!, b.ground)
  delete rest.terrain
  const unknown = Object.keys(rest).filter((k) => rest[k] !== undefined)
  if (unknown.length) throw new Error(`the package has ${unknown.join(', ')}, which parts.ts does not know`)
}

/** city.json and the lists a step asks for, by their names in the package. `read` gives the bytes of a file. */
export function cityOf<K extends ListName>(read: (file: string) => Uint8Array, lists: readonly K[]): CityHead & Pick<CityPackage, K> {
  const json = (file: string): unknown => JSON.parse(new TextDecoder().decode(read(file)))
  const out = json('city.json') as Record<string, unknown>
  for (const k of lists) {
    const list = readPart(read(LISTS[k]))
    if (list) out[k] = list
  }
  return out as unknown as CityHead & Pick<CityPackage, K>
}
