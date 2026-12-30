/** Reads the trees that a city plants by hand. */
import { existsSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { type Planting, handTrees } from '../city-model/plants/plantings.ts'
import { ROOT } from './root.ts'

/** the trees a city plants by hand (data/trees/<city>.json: a tea garden's lanes), local metres */
export function handTreesOf(id: string, toLocal: (lat: number, lon: number) => { x: number; z: number }): Planting[] {
  const f = resolve(ROOT, 'data', 'trees', `${id}.json`)
  if (!existsSync(f)) return []
  const out = handTrees(JSON.parse(readFileSync(f, 'utf8')) as Parameters<typeof handTrees>[0], toLocal)
  console.log(`  ${out.length} trees planted by hand (${f})`)
  return out
}
