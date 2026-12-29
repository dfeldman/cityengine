/** Measures the ground: elevation tiles, and lidar over them where a recipe adds it. */
import { params, write } from '../../lib/job.ts'
import { measuredParts } from '../../lib/bake/ground-measured/files.ts'
import { KIT } from '../../lib/bake/ground-measured/passes.ts'
import { run } from '../../lib/bake/run.ts'

const map = params.map as string
for (const [file, content] of measuredParts(map, await run(KIT, map, {}))) write(file, content)
