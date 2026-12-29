/**
 * Adds the retaining walls and the railings of parks to the package.
 *
 * Takes: proj, pkg.
 */
import { type CityPackage, packPoints } from '../../../../src/city/package.ts'
import { wallsQuery } from '../../../../tools/overpass.ts'
import { overpassDetail } from '../osm-fetch.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  /*
   * The seawall (docs/PARKS.md "Beaches are BANDS", BUGS.md #200). The rip-rap band at the top of Ocean
   * Beach is mapped as `barrier=retaining_wall` and as nothing else - there is no `natural=shingle` and no
   * `natural=bare_rock` along that shore - so the revetment is PLACED from this while the sand's wet and
   * dry bands are GENERATED from distance to the coastline. Its own query, so the street query's cache is
   * untouched; `barrier` is a kept key in the local extract, so it costs no network.
   */
  {
    const got = await overpassDetail(wallsQuery, spec).catch((e) => {
      less('osm', e); console.warn(`  walls: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
      return null
    })
    const walls: NonNullable<CityPackage['walls']> = []
    for (const w of got?.ways ?? []) {
      if (!w.geometry || w.geometry.length < 2) continue
      const pts = w.geometry.map((g) => s.proj.toLocal(g))
      walls.push({ id: w.id, points: packPoints(pts), ...(w.tags?.barrier === 'seawall' ? { sea: true as const } : {}) })
    }
    s.pkg.walls = walls
    console.log(`  ${walls.length} retaining/sea walls`)
  }
}
