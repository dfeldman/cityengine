/**
 * The finished city in files, one per kind of thing: what `city` hands to the steps after it, which read only the kinds they need.
 * `partsOf` gives the content of each file, `cityOf` puts some of them together again. Nothing is lost on the way (exact.ts), and a
 * part of the package that is not listed here is an error.
 *
 *   city.json      name, place, box, start, sea and river; the small lists of SMALL
 *   <kind>.json    one list a file, in its order, as LISTS says; an empty one where the map has none
 *   absent.json    which parts are absent, which is not the same as empty
 *   named-nodes.json                   what named-places makes pois.json of
 *   zones.json, terrain.json, *.bin    the zones; the ground (ground.ts)
 *
 * No two parts share an object that a later step changes: streets, buildings and all else refer to each other by ID.
 */
import type { CityPackage } from '../../../src/city/package.ts'
import type { LocalZone } from '../../../src/map/zones.ts'
import type { GroundModel } from '../../../src/map/ground.ts'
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
  /** for named-places */
  namedNodes: NamedNode[]
}
/** city.json */
export type CityHead = Pick<CityPackage, (typeof SMALL)[number]> & Pick<Baked, 'riverDrop' | 'datumRaw'>

const SMALL = ['id', 'name', 'origin', 'radius', 'ground', 'region', 'seaLevel', 'box', 'detail', 'start', 'roundabouts', 'islands', 'skyline',
  'garden', 'attribution', 'baked'] as const
/** the lists, and the file of each */
export const LISTS = {
  edges: 'edges.json', buildings: 'buildings.json', areas: 'areas.json', rails: 'rails.json', trees: 'trees.json', plantings: 'plantings.json',
  pois: 'pois.json', furniture: 'furniture.json', landmarks: 'landmarks.json', courts: 'courts.json', fringe: 'fringe.json',
  boats: 'boats.json', bridges: 'bridges.json', walls: 'walls.json', quayWalls: 'quay-walls.json',
} as const satisfies Partial<Record<keyof CityPackage, string>>
export type ListName = keyof typeof LISTS
/** the lists that steps of their own make, from what `city` hands them */
export type Leaf = 'pois'
const LEAVES: readonly string[] = ['pois'] satisfies Leaf[]

/** The content of every file, in pieces. */
export function* partsOf(b: Baked): Generator<[file: string, content: Iterable<string | Uint8Array>]> {
  const rest: Record<string, unknown> = { ...b.pkg }
  const head: Record<string, unknown> = {}
  for (const k of SMALL) { head[k] = rest[k]; delete rest[k] }
  yield ['city.json', [exactText({ ...head, riverDrop: b.riverDrop, datumRaw: b.datumRaw }, 'city')]]
  const absent: string[] = []
  for (const [k, file] of Object.entries(LISTS)) {
    if (LEAVES.includes(k)) continue
    if (rest[k] === undefined) absent.push(k)
    yield [file, listText((rest[k] ?? []) as unknown[], k)]
    delete rest[k]
  }
  yield ['absent.json', [JSON.stringify(absent)]]
  yield ['named-nodes.json', listText(b.namedNodes, 'namedNodes')]
  yield ['zones.json', listText(b.zones, 'zones')]
  yield* groundParts(b.pkg.terrain!, b.ground)
  delete rest.terrain
  const unknown = Object.keys(rest).filter((k) => rest[k] !== undefined)
  if (unknown.length) throw new Error(`the package has ${unknown.join(', ')}, which parts.ts does not know`)
}

/** city.json and the lists a step asks for, by their names in the package. `read` gives the bytes of a file. */
export function cityOf<K extends ListName>(read: (file: string) => Uint8Array, lists: readonly K[]): CityHead & Pick<CityPackage, K> {
  const json = (file: string): unknown => JSON.parse(new TextDecoder().decode(read(file)))
  const absent = new Set(json('absent.json') as string[])
  const out = json('city.json') as Record<string, unknown>
  for (const k of lists) if (!absent.has(k)) out[k] = readList(read(LISTS[k]))
  return out as unknown as CityHead & Pick<CityPackage, K>
}
