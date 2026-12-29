/**
 * Loaded before a step by downloads.py. When the step looks for a file of its tools/cache that is not there, the file is copied in from
 * the first of the given caches that has it, with its date. So afterwards the step's tools/cache holds exactly what it asked for,
 * and the caches are only read.
 *
 * $OVERLAY: {to: the step's tools/cache, from: [caches], fetch: may the network be asked, missing: file for the paths of the
 * checkout that were asked for and are not there}
 */
import fs from 'node:fs'
import { syncBuiltinESMExports } from 'node:module'
import { dirname, relative, resolve } from 'node:path'

const { to, from, fetch, missing } = JSON.parse(process.env.OVERLAY)
const root = resolve(to, '..', '..')
const real = { existsSync: fs.existsSync, readFileSync: fs.readFileSync }
const seen = new Set()

function bring(p) {
  if (typeof p !== 'string' && !(p instanceof URL)) return
  const full = resolve(p instanceof URL ? p.pathname : p)
  if (seen.has(full) || !full.startsWith(root + '/')) return
  seen.add(full)
  if (real.existsSync(full)) return
  const name = relative(to, full)
  if (name.startsWith('..')) return void fs.appendFileSync(missing, relative(root, full) + '\n')
  // (the extracts and what is cut from them are no download of a map; a bake's own work is not one either)
  if (/^(osm|bake)(\/|$)|^bake\.lock$/.test(name)) return
  for (const cache of from) {
    const there = resolve(cache, name)
    if (!real.existsSync(there) || !fs.statSync(there).isFile()) continue
    fs.mkdirSync(dirname(full), { recursive: true })
    fs.copyFileSync(there, full, fs.constants.COPYFILE_FICLONE)
    const s = fs.statSync(there)
    fs.utimesSync(full, s.atime, s.mtime)
    return
  }
}

for (const name of ['existsSync', 'readFileSync']) fs[name] = (p, ...rest) => { bring(p); return real[name](p, ...rest) }
syncBuiltinESMExports()
if (fetch) {
  globalThis.mayFetch = true
  // (servers want to know the tool, not who runs it)
  const ask = globalThis.fetch
  globalThis.fetch = (url, how = {}) => ask(url, { ...how, headers: { ...how.headers, 'User-Agent': 'map-bake/1.0' } })
}
