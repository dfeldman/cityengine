/**
 * GOLDEN: map/adapt.ts adaptTile on every v3 tile of a bake (docs/archive/NATIVE-PORT-PLAN.md §3, workstream I).
 *   npx vite-node runtime/golden/tiles.ts -- [city=cite-mini] [out=runtime/golden/out/tiles-<city>.jsonl]
 * One line per tile: { file, tile: TileData }   (JSON.stringify: undefined keys dropped, NaN → null)
 */
import { readFileSync, readdirSync, mkdirSync, openSync, writeSync, closeSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/tiles-${CITY}.jsonl`)
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
mkdirSync(dirname(OUT), { recursive: true })
const fd = openSync(OUT, 'w')
let n = 0
const warn = console.warn
console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  writeSync(fd, JSON.stringify({ file: f, tile: adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index) }) + '\n')
  n++
}
console.warn = warn
closeSync(fd)
console.log(`${n} tiles → ${OUT}`)
