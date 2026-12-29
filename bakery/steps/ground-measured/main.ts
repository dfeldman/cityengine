/** Measures the ground: elevation tiles, and lidar over them where a recipe adds it. */
import { readdirSync } from 'node:fs'
import { basename } from 'node:path'
import { inputs, reader, write } from '../../lib/job.ts'
import { measuredParts } from '../../lib/bake/ground-measured/files.ts'
import { KIT } from '../../lib/bake/ground-measured/passes.ts'
import { placeOf } from '../../lib/bake/place.ts'
import { run } from '../../lib/bake/run.ts'

const maps = readdirSync(inputs.place, { recursive: true, encoding: 'utf8' }).filter((f) => f.endsWith('.json'))
if (maps.length !== 1) throw new Error(`${maps.length} files of a place: ${maps.join(', ')}`)
const place = placeOf(new TextDecoder().decode(reader('place')(maps[0])), basename(maps[0]))
for (const [file, content] of measuredParts(place, await run(KIT, place, {}))) write(file, content)
