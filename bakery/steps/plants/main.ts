/** Plants the city: gardens by hand, then every tree. */
import { reader, write } from '../../lib/job.ts'
import type { LocalZone } from '../../lib/city-model/zones.ts'
import { exactText, readList } from '../../lib/bake/exact.ts'
import { cityOf, HANDED, LISTS, partText } from '../../lib/bake/parts.ts'
import { KIT } from '../../lib/bake/plants/passes.ts'
import { placeIn } from '../../lib/bake/place.ts'
import { run } from '../../lib/bake/run.ts'

const read = reader('package'), city = cityOf(read, ['edges', 'buildings', 'areas'])
const s = await run(KIT, placeIn(read), {
  kept: city.edges, buildings: city.buildings, areas: city.areas, zones: readList<LocalZone>(read('zones.json')), trees: readList<number>(read(HANDED.mappedTrees)),
})
write(LISTS.trees, partText(s.trees, 'trees'))
write(LISTS.plantings, partText(s.plantings, 'plantings'))
write('garden.json', [exactText(s.garden ?? null, 'garden')])
