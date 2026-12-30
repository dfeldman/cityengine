/**
 * The ride graphs, one for the bike and one for running: which ways can be ridden, how they join, and the lines along them. The game
 * would take minutes to work them out, so they are baked: as columns (lib/city-model/streets/ridebin.ts), which the game reads, and as JSON, which
 * tools and the old browser game read. The graph itself is made by lib/city-model/streets/ridefile.ts, with the hand-made changes of a city
 * (lib/city-model/streets/overrides.ts).
 *
 * Heights come from the coarse ground of the bake, not from the tiles' finer blocks.
 */
import { Terrain, type PackedTerrain } from '../city-model/ground/terrain.ts'
import { mapEdges, packRide, rideFor } from '../city-model/streets/ridefile.ts'
import { encodeRide } from '../city-model/streets/ridebin.ts'
import type { CityPackage } from '../city-model/package.ts'
import type { Edge } from '../city-model/streets/graph.ts'
import type { CityHead } from './parts.ts'
import { gardenPaths } from './garden-paths.ts'
import type { GardenPlan } from './garden-plan.ts'

/** a building whose lowest part is higher than this stands over the way, m */
const OVERHEAD = 2

export interface RideSettings {
  /** lay walks in the traced gardens where none are mapped (garden-paths.ts) */
  gardenWalks: boolean
  /** the gardens drawn by hand */
  gardens?: GardenPlan[]
  log?: (line: string) => void
}

/** The content of every file. */
export function* rideFiles(city: CityHead & Pick<CityPackage, 'edges' | 'buildings'>, coarse: PackedTerrain,
  { gardenWalks, gardens = [], log = () => {} }: RideSettings): Generator<[file: string, content: (string | Uint8Array)[]]> {
  const terrain = new Terrain(coarse), heightAt = (x: number, z: number): number => terrain.heightAt(x, z)
  const footprints = (): number[][] => city.buildings.filter((b) => (b.minHeight ?? 0) < OVERHEAD).map((b) => b.ring)
  const edges: Edge[] = mapEdges(city.edges, terrain)
  if (gardenWalks) {
    const walks = gardenPaths(gardens, city.origin, edges, heightAt, footprints())
    for (const e of walks.edges) edges.push(e)
    log(`garden walks laid in ${walks.gardens.length} gardens: ${walks.gardens.join('; ')}`)
    if (walks.skipped.length) log(`garden walks not laid: ${walks.skipped.join('; ')}`)
  }
  for (const mode of ['bike', 'run'] as const) {
    const packed = packRide(rideFor(city.id, city.origin, edges, mode, heightAt, city.region, footprints(), city.roundabouts), mode)
    const { bin, side } = encodeRide(packed)
    log(`${mode}: ${packed.edges.length} edges`)
    yield [`ride-${mode}.json`, [JSON.stringify(packed)]]
    yield [`ride-${mode}.bin`, [new Uint8Array(bin)]]
    yield [`ride-${mode}.side.json`, [JSON.stringify(side)]]
  }
}
