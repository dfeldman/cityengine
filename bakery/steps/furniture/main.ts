/** Places the street furniture beside the streets as they were laid. */
import { reader, write } from '../../lib/job.ts'
import type { PackedEdge } from '../../lib/city-model/package.ts'
import { region } from '../../lib/city-model/region.ts'
import type { State } from '../../lib/bake/city/state.ts'
import { readList } from '../../lib/bake/exact.ts'
import { cityOf, HANDED, LISTS, partText } from '../../lib/bake/parts.ts'
import { KIT } from '../../lib/bake/furniture/passes.ts'
import { placeIn } from '../../lib/bake/place.ts'
import { run } from '../../lib/bake/run.ts'
import type { OsmWay } from '../../lib/bake/osm-answers.ts'

const read = reader('package'), city = cityOf(read, ['areas'])
const s = await run(KIT, placeIn(read), {
  reg: region(city.region), kept: readList<PackedEdge>(read(HANDED.laidStreets)), roundabouts: city.roundabouts ?? [], areas: city.areas,
  ways: readList<OsmWay>(read(HANDED.landmarkWays)), waterBodies: readList<State['waterBodies'][number]>(read(HANDED.waterRings)),
})
write(LISTS.furniture, partText(s.furniture, 'furniture'))
