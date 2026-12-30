/**
 * Record the painted sides of the delivery trucks (runtime/assets/cars/sides-*.webp, not in git) in
 * indexes/asset-index-cityengine-trucks.json. Re-runnable: a sheet already listed is skipped.
 *
 *   node tools/assetmgr-trucks.mjs
 *   ASSETMGR_ENV_FILE=~/assetmgr/.env node ~/assetmgr/dist/cli.js upload --only cityengine-trucks
 */
import { existsSync } from 'node:fs'
import { readFile, writeFile } from 'node:fs/promises'
import { homedir } from 'node:os'
import { join } from 'node:path'
import { pathToFileURL } from 'node:url'
const ROOT = join(import.meta.dirname, '..'), MGR = process.env.ASSETMGR_DIR || join(homedir(), 'assetmgr'), INDEX = 'cityengine-trucks', SCRIPT = 'runtime/tools/truck-sides.py'
const { addFile, emptyIndex, indexFileName, loadRepo, saveIndex, serializeIndex, sha256Bytes } = await import(pathToFileURL(join(MGR, 'dist/node/index.js')).href)
const path = join(ROOT, 'indexes', indexFileName(INDEX))
if (!existsSync(path)) await writeFile(path, serializeIndex({ ...emptyIndex(INDEX, { project: 'cityengine', projectName: 'CityEngine', repo: 'https://github.com/dfeldman/cityengine' }), description: 'Painted sides of the delivery trucks, 32 invented firms a city on a 4 x 8 sheet' }))
const repo = await loadRepo(ROOT), have = new Set(repo.indexes.find((l) => l.name === INDEX).index.assets.flatMap((a) => a.assetFiles.map((f) => f.hash)))
const hash = sha256Bytes(await readFile(join(ROOT, SCRIPT)))
let added = 0
for (const [city, name] of [['sf', 'San Francisco'], ['fr', 'Paris']]) {
  const file = `runtime/assets/cars/sides-${city}.webp`, src = join(ROOT, file)
  if (!existsSync(src) || have.has(sha256Bytes(await readFile(src)))) continue
  await addFile(repo, {
    index: INDEX, indexDir: 'indexes', src,
    asset: {
      id: `truck-sides-${city}`, name: `Delivery truck sides, ${name}`, type: '2d', subtype: 'texture', folder: 'cars', assetKeywords: ['truck', 'livery', name], license: 'LicenseRef-CityEngine',
      generator: { script: SCRIPT, hash, params: { list: 'runtime/tools/truck-sides.txt', wishes: 'runtime/tools/flux-wishes.txt' } }, notes: 'Pictures drawn by FLUX (runtime/tools/flux.py), lettered and packed by the script.',
      extra: { cityengine: { path: file } },
    },
    file: { isProd: true },
  }); added++
}
await saveIndex(repo.indexes.find((l) => l.name === INDEX))
console.log(`added ${added}`)
