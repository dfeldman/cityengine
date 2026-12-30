/** The named shops, cafés, sights and services of a map, for the signs over their doors. */
import { reader, write } from '../../lib/job.ts'
import { listText, readList } from '../../lib/bake/exact.ts'
import type { NamedNode } from '../../lib/bake/named-nodes.ts'
import { namedPlaces } from '../../lib/bake/named-places.ts'
import { cityOf, LISTS } from '../../lib/bake/parts.ts'
import { region } from '../../lib/city-model/region.ts'

const read = reader('package'), city = cityOf(read, [])
const chinese = (region(city.region).shopDistricts ?? []).filter((d) => d.lang === 'zh').map((d) => d.ring)
const pois = namedPlaces(readList<NamedNode>(read('named-nodes.json')), city.origin, chinese)
write(LISTS.pois, listText(pois, 'pois'))
console.log(`${pois.length} named places`)
