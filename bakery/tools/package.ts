/** package.py's second half: IN has the parts the tiles were cut from (lib/bake/parts.ts), OUT gets them as the old bake wrote them. */
import { closeSync, openSync, readFileSync, writeFileSync, writeSync } from 'node:fs'
import { resolve } from 'node:path'
import { cityOf, LISTS, type ListName } from '../lib/bake/parts.ts'
import { groundOf } from '../lib/bake/ground.ts'
import { cutCity } from '../lib/bake/tiles.ts'

const [from, to] = process.argv.slice(2)
const read = (file: string): Uint8Array => readFileSync(resolve(from, file))
const { riverDrop, datumRaw, ...head } = cityOf(read, Object.keys(LISTS) as ListName[])
const ground = groundOf(read('terrain.json'), read('coarse.bin'), read('blocks.bin'))
const garden: unknown = JSON.parse(readFileSync(resolve(from, 'garden.json'), 'utf8'))
const city = { ...head, terrain: ground.coarse, ...(garden ? { garden } : {}) }

// list by list: the whole of a large city is longer than JavaScript lets a string be
const f = openSync(resolve(to, 'package.json'), 'w')
let first = true
for (const [key, value] of Object.entries(city)) {
  if (value === undefined) continue
  writeSync(f, `${first ? '{' : ','}${JSON.stringify(key)}:`)
  first = false
  if (Array.isArray(value)) {
    writeSync(f, '[')
    for (let i = 0; i < value.length; i += 10000) writeSync(f, (i ? ',' : '') + JSON.stringify(value.slice(i, i + 10000)).slice(1, -1))
    writeSync(f, ']')
  } else writeSync(f, JSON.stringify(value))
}
writeSync(f, '}')
closeSync(f)

const { index, tiles } = cutCity({ ...city, riverDrop, datumRaw } as Parameters<typeof cutCity>[0], ground)
const list = tiles.sort((a, b) => a.key.localeCompare(b.key)).map((t) => {
  const [tx, tz] = t.key.split(',').map(Number), text = JSON.stringify(t)
  writeFileSync(resolve(to, 'tiles', `${tx}_${tz}.json`), text)
  return { key: t.key, tx, tz, bytes: text.length, buildings: t.buildings.length, edges: t.edges.length }
})
const { heights, ...grid } = ground.coarse
writeFileSync(resolve(to, 'terrain.bin'), new Uint8Array(Int16Array.from(heights, (h) => Math.max(-32768, Math.min(32767, Math.round(h * 10)))).buffer))
writeFileSync(resolve(to, 'index.json'), JSON.stringify({ ...index, tiles: list, terrain: { ...grid, heights: [], bin: 'terrain.bin' } }))
console.log(`${list.length} tiles, ${city.edges.length} streets, ${city.buildings.length} buildings`)
