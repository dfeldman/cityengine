/** The city, finished: lays its downloads where the old bake looks for them, bakes the one map, and writes it out in parts. */
import { inputs, params, write } from '../../lib/job.ts'
import { partsOf } from '../../lib/bake/parts.ts'
import { layDownloads } from './downloads.ts'

const { map, without } = params as { map: string; without: string[] }
layDownloads(inputs, map, without)
// (after that: the modules it imports look at tools/cache as soon as they are read)
const { bake } = await import('./bake.ts')
const { city } = await import('../../../tools/cities.ts')
for (const [file, content] of partsOf(await bake(city(map)))) write(file, content)
