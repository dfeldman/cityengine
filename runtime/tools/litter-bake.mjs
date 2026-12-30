// Bakes what the litter needs from bakery/steps/litter (tags.ts, amounts.ts): runtime/assets/litter/tags-<region>.png (the city's sheet of tags, painted by the browser's
// 2D canvas) and litter.json (the districts' amounts, the season, the leaf map's numbers). litter_port.h reads them.
//   node runtime/tools/litter-bake.mjs        (from the repo root)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync } from 'node:fs'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const src = `export { paint, size, cities } from './tags.ts'
import { DEFAULT_PLACE, FALL, LITTER_PLACES, LM, season } from './amounts.ts'
export const data = { places: LITTER_PLACES, other: DEFAULT_PLACE, season, map: LM, fall: FALL }`
const js = (await build({ stdin: { contents: src, resolveDir: 'bakery/steps/litter', loader: 'ts' }, bundle: true, write: false, format: 'iife', globalName: 'lt', logLevel: 'error' })).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const got = await page.evaluate(() => ({ data: lt.data, png: Object.fromEntries(lt.cities.map((k) => {
  const c = document.createElement('canvas'); [c.width, c.height] = lt.size; lt.paint(c.getContext('2d'), k); return [k, c.toDataURL('image/png')] })) }))
await browser.close()
mkdirSync('runtime/assets/litter', { recursive: true })
for (const [k, url] of Object.entries(got.png)) writeFileSync(`runtime/assets/litter/tags-${{ paris: 'fr', 'san-francisco': 'en' }[k] ?? k}.png`, Buffer.from(url.split(',')[1], 'base64'))
writeFileSync('runtime/assets/litter/litter.json', JSON.stringify(got.data) + '\n')
console.log('litter:', Object.keys(got.png).join(', '))
