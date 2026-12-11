/**
 * The ride graph as columns (src/city/ridebin.ts): `ride-<mode>.bin` + `ride-<mode>.side.json` beside each shipped
 * `ride-<mode>.json`. The bake writes them (tools/bake.ts writeRides); this converts the bakes already shipped.
 *
 *   npx vite-node tools/ride-bin.ts [city ...]     (no city: every city in public/cities that has a ride JSON)
 *
 * The columns are the JSON re-encoded, nothing recomputed, so they belong to the same bake number as the JSON.
 */
import { existsSync, readdirSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import type { RideFile } from '../src/city/ridefile.ts'
import { SHIPPED, shippedDir, writeRideBin } from './bake-files.ts'


{
  const cities = process.argv.slice(2).length ? process.argv.slice(2) : readdirSync(SHIPPED).filter((c) => existsSync(resolve(shippedDir(c), 'ride-bike.json')))
  for (const c of cities) for (const mode of ['bike', 'run']) {
    const f = resolve(shippedDir(c), `ride-${mode}.json`)
    if (!existsSync(f)) continue
    await writeRideBin(shippedDir(c), mode, JSON.parse(readFileSync(f, 'utf8')) as RideFile)
  }
}
