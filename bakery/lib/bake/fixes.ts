/** The single places of a city, written by hand: runtime/data/cities/<city>/fixes, one file per kind: {"_": what they are, "list": [...]}, or a table of its own. */
import { existsSync, readFileSync, readdirSync } from 'node:fs'
import { resolve } from 'node:path'

/** Reads them from the input `fixes` of a step: `name` without the ending; undefined where the city has none. */
export const fixesIn = (folder: string | undefined) => <T>(name: string): T | undefined => {
  const cities = folder && resolve(folder, 'cities')
  const file = cities && existsSync(cities) ? readdirSync(cities).map((c) => resolve(cities, c, 'fixes', `${name}.json`)).find((f) => existsSync(f)) : undefined
  if (!file) return undefined
  const all = JSON.parse(readFileSync(file, 'utf8'))
  return all.list ?? all
}

