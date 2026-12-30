/** Names the buildings that matter most, beside the streets as they were laid. */
import { reader, write } from '../../lib/job.ts'
import type { PackedEdge } from '../../lib/city-model/package.ts'
import type { State } from '../../lib/bake/city/state.ts'
import { readList } from '../../lib/bake/exact.ts'
import { cityOf, HANDED, LISTS, partText } from '../../lib/bake/parts.ts'
import { KIT } from '../../lib/bake/name-plates/passes.ts'
import { placeIn } from '../../lib/bake/place.ts'
import { run } from '../../lib/bake/run.ts'

const read = reader('package'), city = cityOf(read, [])
const s = await run(KIT, placeIn(read), {
  kept: readList<PackedEdge>(read(HANDED.laidStreets)), named: readList<State['named'][number]>(read(HANDED.namedBuildings)),
})
write(LISTS.landmarks, partText(s.landmarks, 'landmarks'))
