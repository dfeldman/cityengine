/** The city, finished: lays its downloads where the old bake looks for them, bakes the one map, and writes it out in parts. */
import { inputs, params, write } from '../../lib/job.ts'
import { partsOf } from '../../lib/bake/parts.ts'
import { existsSync, readdirSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { changed, checkOrder, type Change } from '../../lib/bake/city/passes.ts'
import type { Params } from '../../lib/bake/city/state.ts'
import { layDownloads } from './downloads.ts'

const { map, without, passes } = params as { map: string; without: string[]; passes: string[] }
const order = changed(passes, params['pass-changes'] as Record<string, Change[]>)
checkOrder(order)
/** the single places of the city, one file per kind: {"_": what they are, "list": [...]}, or a table of its own */
const cities = inputs.fixes && resolve(inputs.fixes, 'cities')
const fixes = <T>(name: string): T | undefined => {
  const file = cities && existsSync(cities) ? readdirSync(cities).map((c) => resolve(cities, c, 'fixes', `${name}.json`)).find((f) => existsSync(f)) : undefined
  if (!file) return undefined
  const all = JSON.parse(readFileSync(file, 'utf8'))
  return all.list ?? all
}
layDownloads(inputs, map, without)
// (after that: the modules it imports look at tools/cache as soon as they are read)
const { bake } = await import('./bake.ts')
const { city } = await import('../../../tools/cities.ts')
for (const [file, content] of partsOf(await bake(city(map), order, params as unknown as Params, fixes))) write(file, content)
