/**
 * The downloads of the old bake. Its fetchers look for a file in tools/cache and ask the network when it is not there. Here the
 * pinned sources are laid where they look, and asking the network is the error: it names the file and the query, and ends the step,
 * so that no `catch` can turn it into "less data".
 *
 * downloads.json says which source holds which files of tools/cache; a source's files stand in a folder per map.
 * A map that has none of a source says so in its recipe: `"params": {"old-bake": {"without": ["usgs-lidar"]}}`.
 *
 * bakery/tools/downloads.py runs this same code to find what a map needs. It sets `mayFetch`: only then is the network asked.
 */
import fs, { existsSync, mkdirSync, readdirSync, symlinkSync, writeSync } from 'node:fs'
import { syncBuiltinESMExports } from 'node:module'
import { relative, resolve } from 'node:path'
import SOURCES from './downloads.json' with { type: 'json' }

const CACHE = resolve(import.meta.dirname, '..', '..', '..', 'tools', 'cache')
let without: string[] = []
/** the file of tools/cache the old code asked for last: it asks, and then fetches */
let asked = ''

const sourceOf = (file: string): string =>
  Object.entries(SOURCES).find(([, starts]) => starts.some((s) => file.startsWith(s)))?.[0] ?? 'no source'

function stop(message: string): never {
  writeSync(2, `\n${message}\n`)
  process.exit(1)
}

/** For every `catch` round a download: goes on only where the recipe says that this map has none; then returns `instead`. */
export function less<T>(source: string, e: unknown, instead?: T): T {
  if (!without.includes(source)) stop(`${source}: ${(e as Error).message ?? e}`)
  return instead as T
}

function noNetwork(input: unknown, init?: { body?: unknown }): Promise<never> {
  const source = sourceOf(asked)
  const query = init?.body instanceof URLSearchParams ? init.body.get('data') : init?.body
  const what = `no download ${asked} (${source})\n  asked for: ${input instanceof Request ? input.url : String(input)}${query ? `\n  query: ${query}` : ''}`
  if (without.includes(source)) return Promise.reject(new Error(what))
  stop(`${what}\n  bakery/tools/downloads.py fetch MAP gets it; or say in the recipe that the map has none ("without")`)
}

/** Lays the files of the sources in tools/cache and closes the network. `inputs`: the step's input folders by name. */
export function layDownloads(inputs: Record<string, string>, map: string, none: string[]): void {
  for (const s of none) {
    if (!(s in SOURCES)) stop(`"without" names ${s}, which is none of ${Object.keys(SOURCES).join(', ')}`)
    if (inputs[s] && existsSync(resolve(inputs[s], map))) stop(`"without" names ${s}, but there are files of it for this map`)
  }
  without = none
  mkdirSync(CACHE, { recursive: true })
  for (const source of Object.keys(SOURCES)) {
    const from = inputs[source] && resolve(inputs[source], map)
    if (from && existsSync(from)) for (const f of readdirSync(from)) symlinkSync(resolve(from, f), resolve(CACHE, f))
  }
  const exists = fs.existsSync
  fs.existsSync = (p) => {
    const file = relative(CACHE, String(p))
    if (sourceOf(file) !== 'no source') asked = file
    return exists(p)
  }
  syncBuiltinESMExports()
  if (!(globalThis as { mayFetch?: boolean }).mayFetch) globalThis.fetch = noNetwork as typeof fetch
}
