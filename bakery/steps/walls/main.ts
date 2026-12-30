/** Finds the walls and railings of the map, and opens the quay walls where a road goes through. */
import { reader, write } from '../../lib/job.ts'
import type { QuayWall } from '../../lib/city-model/package.ts'
import { cityOf, HANDED, LISTS, partText, readPart } from '../../lib/bake/parts.ts'
import { KIT } from '../../lib/bake/walls/passes.ts'
import { placeIn } from '../../lib/bake/place.ts'
import { run } from '../../lib/bake/run.ts'

const read = reader('package'), city = cityOf(read, ['edges', 'areas'])
const s = await run(KIT, placeIn(read), {
  kept: city.edges, areas: city.areas, quayWalls: readPart<QuayWall>(read(HANDED.quayWallsFound)),
})
write(LISTS.walls, partText(s.walls, 'walls'))
write(LISTS.quayWalls, partText(s.quayWalls, 'quayWalls'))
