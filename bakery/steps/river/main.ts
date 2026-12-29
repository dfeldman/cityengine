/** The middle line of the river, for the boats: a step of maps that have one. */
import { params, reader, write } from '../../lib/job.ts'
import { cityOf } from '../../lib/bake/parts.ts'
import { riverLine } from '../../lib/bake/river.ts'

const { name, skip } = params as { name: string; skip: string }
const { points, bridges } = riverLine(cityOf(reader('package'), ['areas', 'bridges']), skip ? new RegExp(skip) : undefined)
write('river.json', [JSON.stringify({ name, points })])
console.log(`${name}: ${points.length / 2} points, by ${bridges.length} bridges: ${bridges.join(', ')}`)
