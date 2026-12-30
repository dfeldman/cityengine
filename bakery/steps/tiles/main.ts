/** The tiles of a map, their index and the coarse ground, from the parts of the finished city. */
import { readdirSync, readFileSync, renameSync, rmdirSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { out, reader } from '../../lib/job.ts'
import { readList } from '../../lib/bake/exact.ts'
import { groundOf, heightOver } from '../../lib/bake/ground.ts'
import { cityOf } from '../../lib/bake/parts.ts'
import { cutCity, stampOf, TILE_LISTS } from '../../lib/bake/tiles.ts'
import type { CityPackage } from '../../lib/city-model/package.ts'
import type { LocalZone } from '../../lib/city-model/zones.ts'
import { writeV3 } from '../../lib/bake/tile-writer.ts'

const read = reader('package', 'named-places', 'plants', 'walls', 'furniture', 'name-plates', 'sports-grounds')
const garden = JSON.parse(new TextDecoder().decode(read('garden.json'))) as CityPackage['garden'] | null
const city = { ...cityOf(read, TILE_LISTS), ...(garden ? { garden } : {}) }, ground = groundOf(read('terrain.json'), read('coarse.bin'), read('blocks.bin'))
const { index, tiles } = cutCity(city, ground)
const { index: made, stats } = writeV3(out, index, tiles, { raw: heightOver(ground), zones: readList<LocalZone>(read('zones.json')), datumMsl: city.datumRaw, bake: '' })
if (stats.belowFloor) throw new Error(`${stats.belowFloor} heights at or below zFloor, where they would read as "no height"`)
console.log(`${made.tiles.length} tiles, zFloor ${made.zFloor} cm, datum ${made.datumMsl} m above the sea, ${stats.zOverrides} streets with a junction height of their own`)

const files = readdirSync(resolve(out, 'v3'))
made.bake = stampOf(function* () { for (const f of files) yield [f, readFileSync(resolve(out, 'v3', f))] }())
writeFileSync(resolve(out, 'v3', 'index.json'), JSON.stringify(made))
for (const f of files) renameSync(resolve(out, 'v3', f), resolve(out, f))
rmdirSync(resolve(out, 'v3'))
