/** Runs the passes of a step (passes.ts) in the order of the recipe, on what its files give. */
import { existsSync, readdirSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { inputs, params } from '../job.ts'
import { type Given, type Params, type State, startState } from './city/state.ts'
import { layDownloads, less } from './downloads.ts'
import type { CitySpec } from './place.ts'
import { type Change, changed, checkOrder, type Kit } from './passes.ts'

/** the single places of the city, one file per kind: {"_": what they are, "list": [...]}, or a table of its own */
function fixes<T>(name: string): T | undefined {
  const cities = inputs.fixes && resolve(inputs.fixes, 'cities')
  const file = cities && existsSync(cities) ? readdirSync(cities).map((c) => resolve(cities, c, 'fixes', `${name}.json`)).find((f) => existsSync(f)) : undefined
  if (!file) return undefined
  const all = JSON.parse(readFileSync(file, 'utf8'))
  return all.list ?? all
}

/** `spec`: its place (place.ts); `given`: the fields of the state that the kit says come from files. Returns what the passes left. */
export async function run(kit: Kit, spec: CitySpec, given: Partial<State>): Promise<State> {
  const order = changed(params.passes as string[], (params['pass-changes'] ?? {}) as Record<string, Change[]>)
  checkOrder(kit, order)
  layDownloads(inputs, spec.id, (params.without ?? []) as string[])
  // (after that: the modules the passes import look at tools/cache as soon as they are read)
  const s = { ...startState(), ...given } as State, all: Given = { spec, less, params: params as unknown as Params, fixes }
  for (const name of order) await (await kit.passes[name].load()).pass(s, all)
  return s
}
