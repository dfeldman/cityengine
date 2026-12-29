/** The ride graphs of a map, from its streets, buildings and coarse ground. */
import { inputs, params, reader, write } from '../../lib/job.ts'
import { coarseOf } from '../../lib/bake/ground.ts'
import { cityOf } from '../../lib/bake/parts.ts'
import { fixesIn } from '../../lib/bake/fixes.ts'
import type { GardenPlan } from '../../lib/bake/garden-plan.ts'
import { rideFiles } from '../../lib/bake/ride-graphs.ts'

const read = reader('package')
const city = cityOf(read, ['edges', 'buildings'])
for (const [file, content] of rideFiles(city, coarseOf(read('terrain.json'), read('coarse.bin')), { gardenWalks: params['garden-walks'] as boolean, gardens: fixesIn(inputs.fixes)<GardenPlan[]>('gardens/plans'), log: console.log })) write(file, content)
