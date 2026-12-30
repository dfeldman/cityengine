/**
 * The finished city cut into the tiles of map format v3 (docs/MAP-FORMAT.md): what goes into them, and the stamp of the result.
 * The cutting is splitPackage (lib/city-model/tiles/tiles.ts), the format lib/bake/tile-writer.ts; the old browser game shares the first.
 */
import { createHash } from 'node:crypto'
import { Terrain } from '../city-model/ground/terrain.ts'
import { waterLevels, type CityPackage } from '../city-model/package.ts'
import { splitPackage, type CityIndex, type TileData } from '../city-model/tiles/tiles.ts'
import type { Ground } from './ground.ts'
import type { CityHead, ListName } from './parts.ts'

/** the lists that are in the tiles or in the index */
export const TILE_LISTS = ['edges', 'buildings', 'areas', 'rails', 'trees', 'plantings', 'pois', 'furniture', 'landmarks', 'courts', 'fringe',
  'boats', 'bridges', 'walls', 'quayWalls'] as const satisfies ListName[]

/**
 * The index and the tiles as writeV3 takes them. A body of water has one level, however many pieces it is mapped in, worked out from
 * the bake's own coarse ground.
 */
export function cutCity(city: CityHead & Pick<CityPackage, ListName>, ground: Ground): { index: CityIndex; tiles: TileData[] } {
  const terrain = new Terrain(ground.coarse)
  const water = city.areas.filter((a) => a.kind === 'water')
  const levels = waterLevels(water, (x, z) => terrain.heightAt(x, z), city.riverDrop, city.seaLevel ?? null)
  const level = new Map(water.map((a, k) => [a, levels[k]]))
  const { index, tiles } = splitPackage({ ...city, terrain: ground.coarse }, (_ring, area) => level.get(area), ground.blocks)
  return { index: { ...index, tiles: [] }, tiles: [...tiles.values()] }   // (writeV3 lists the tiles itself)
}

/**
 * A name for the content of all files, in place of the old bake's number: the old browser game puts it into the address of each file
 * of the map (lib/city-model/tiles/store.ts), so it changes when one of them does. `files` must have the index without a stamp.
 */
export function stampOf(files: Iterable<[name: string, bytes: Uint8Array]>): string {
  const all = createHash('sha256')
  for (const [name, bytes] of [...files].sort(([a], [b]) => (a < b ? -1 : 1))) all.update(`${name} ${createHash('sha256').update(bytes).digest('hex')}\n`)
  return all.digest('hex').slice(0, 16)
}
