/** Fits courts and playgrounds into the pitches. */
import { reader, write } from '../../lib/job.ts'
import { readList } from '../../lib/bake/exact.ts'
import { cityOf, HANDED, LISTS, partText } from '../../lib/bake/parts.ts'
import { KIT } from '../../lib/bake/sports-grounds/passes.ts'
import { placeIn } from '../../lib/bake/place.ts'
import { run } from '../../lib/bake/run.ts'
import type { OsmWay } from '../../lib/bake/osm-answers.ts'

const read = reader('package'), city = cityOf(read, [])
const s = await run(KIT, placeIn(read), {
  areaWays: readList<OsmWay>(read(HANDED.sportsWays)),
})
write(LISTS.courts, partText(s.sportsCourts.length ? s.sportsCourts : undefined, 'courts'))
