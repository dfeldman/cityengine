/** The old bake as one step: lays its downloads where it looks for them, bakes the one map, hands over what the game reads. */
import { readFileSync, readdirSync, renameSync } from 'node:fs'
import { resolve } from 'node:path'
import { layDownloads } from './downloads.ts'

const job = JSON.parse(readFileSync(process.env.JOB!, 'utf8')) as { in: Record<string, string>; out: string; params: { map: string; without: string[] } }
const { map, without } = job.params
layDownloads(job.in, map, without)
// (after that: the modules it imports look at tools/cache as soon as they are read)
const { bake } = await import('./bake.ts')
const { city } = await import('../../../tools/cities.ts')
const { shippedDir } = await import('../../../tools/bake-files.ts')
await bake(city(map))
for (const f of readdirSync(shippedDir(map))) renameSync(resolve(shippedDir(map), f), resolve(job.out, f))
