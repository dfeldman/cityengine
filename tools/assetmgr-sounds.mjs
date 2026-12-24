/**
 * Record the sound clips of data/sound/sources.json in their own index, indexes/asset-index-cityengine-sounds.json.
 * Re-runnable: clips already listed are skipped. The clips are isSource: raw recordings, not what the game loads, so
 * `npm run assets` (restore) does not fetch them; extra.cityengine.path says where each one stands in the checkout.
 *
 *   node tools/assetmgr-sounds.mjs
 *   ASSETMGR_ENV_FILE=~/assetmgr/.env node ~/assetmgr/dist/cli.js upload --only cityengine-sounds
 */
import { existsSync } from 'node:fs'
import { readFile, writeFile } from 'node:fs/promises'
import { homedir } from 'node:os'
import { basename, join } from 'node:path'
import { pathToFileURL } from 'node:url'
const ROOT = join(import.meta.dirname, '..'), MGR = process.env.ASSETMGR_DIR || join(homedir(), 'assetmgr'), INDEX = 'cityengine-sounds'
const { addFile, emptyIndex, indexFileName, loadRepo, saveIndex, serializeIndex, sha256Bytes, slugify } = await import(pathToFileURL(join(MGR, 'dist/node/index.js')).href)
const path = join(ROOT, 'indexes', indexFileName(INDEX))
if (!existsSync(path)) await writeFile(path, serializeIndex({ ...emptyIndex(INDEX, { project: 'cityengine', projectName: 'CityEngine', repo: 'https://github.com/dfeldman/cityengine' }), description: 'Sound effects for CityEngine: original recordings (Freesound, Wikimedia Commons) and simple calculated sounds' }))
const repo = await loadRepo(ROOT), have = new Set(repo.indexes.find((l) => l.name === INDEX).index.assets.flatMap((a) => a.assetFiles.map((f) => f.hash)))
let added = 0
// how a made sound was made: from sources.json (how, params), refreshed on every run
const SCRIPT = 'data/sound/made/made.py', SEED = 7, scriptHash = sha256Bytes(await readFile(join(ROOT, SCRIPT)))
const how = (e) => ({ generator: { script: SCRIPT, hash: scriptHash, params: e.params }, seed: SEED, notes: e.how })
for (const e of JSON.parse(await readFile(join(ROOT, 'data/sound/sources.json'), 'utf8'))) {
  const src = join(ROOT, 'data/sound', e.file)
  if (!existsSync(src)) continue // audio is not in git: a fresh clone has only the lists
  if (have.has(sha256Bytes(await readFile(src)))) continue
  const made = e.group === 'Made', by = e.licence.startsWith('CC BY'), id = slugify(basename(e.file).replace(/\.[^.]+$/, '').replace(/__/g, '-'))
  await addFile(repo, {
    index: INDEX, indexDir: 'indexes', src,
    asset: {
      id, name: made ? e.use : `${e.use} (${e.title})`, type: 'audio', subtype: e.tune ? 'soundtrack' : 'soundeffect', folder: 'sounds', assetKeywords: [e.group.toLowerCase(), e.use],
      license: made ? 'LicenseRef-CityEngine' : e.licence.replace('CC0 ', 'CC0-').replace('CC BY ', 'CC-BY-'), artist: e.maker,
      ...(made ? { ...how(e) } : { sourceUrl: e.page }),
      ...(e.credit_required ? { attribution: `"${e.title}" by ${e.maker}, ${e.licence} (${e.licence_url}), ${e.page}` } : {}),
      ...(e.tune || e.status_why ? { notes: [e.tune && `Tune: ${e.tune}`, e.status_why && `${e.status}: ${e.status_why}`].filter(Boolean).join(' ') } : {}),
      extra: { cityengine: { path: `data/sound/${e.file}`, seconds: e.seconds } },
    },
    file: made ? { isProd: true } : { isSource: true },
  }); added++
}
const mine = repo.indexes.find((l) => l.name === INDEX), rows = JSON.parse(await readFile(join(ROOT, 'data/sound/sources.json'), 'utf8'))
for (const e of rows) { const a = mine.index.assets.find((a) => a.extra?.cityengine?.path === `data/sound/${e.file}`); if (a) a.assetKeywords = [e.group.toLowerCase(), e.use] }
for (const e of rows) if (e.how) Object.assign(mine.index.assets.find((a) => a.extra?.cityengine?.path === `data/sound/${e.file}`) ?? {}, how(e))
await saveIndex(mine)
console.log(`added ${added}`)
