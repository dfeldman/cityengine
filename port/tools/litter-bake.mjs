// Bakes what the litter needs from the TS (render/graffiti-tags.ts, litter-glsl.ts, leaf-map.ts): port/assets/litter/tags-<region>.png (the city's sheet of tags, painted by the browser's
// 2D canvas) and litter.json (the districts' amounts, the season, the leaf map's numbers). litter_port.h reads them.
//   node port/tools/litter-bake.mjs        (from the repo root)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const cut = (file, a, b) => { const s = readFileSync(file, 'utf8'), i = s.indexOf(a), j = b ? s.indexOf(b, i) : s.length; if (i < 0 || j < 0) throw new Error(`${file} changed: ${a}`); return s.slice(i, j) }
let tags = readFileSync('src/render/graffiti-tags.ts', 'utf8').replace(/^import .*$/gm, '')
{ const i = tags.indexOf('const atlases = new Map'), j = tags.indexOf('\n}\n', tags.indexOf('export function tagAtlas')) + 3; tags = tags.slice(0, i) + tags.slice(j) }   // all but the Babylon texture
const loop = cut('src/render/graffiti-tags.ts', '  const city = CITIES[key]', '  tex.update')
const src = `${tags}
export function paint(ctx, key) { const { cols, rows, cellW, cellH } = TAG_ATLAS; ctx.clearRect(0, 0, cols * cellW, rows * cellH)
${loop} }
export const size = [TAG_ATLAS.cols * TAG_ATLAS.cellW, TAG_ATLAS.rows * TAG_ATLAS.cellH]
export const cities = Object.keys(CITIES)
${cut('src/render/litter-glsl.ts', 'export const LITTER_PLACES', 'const DEFAULT_PLACE')}
${cut('src/render/litter-glsl.ts', 'const DEFAULT_PLACE', '/** zones')}
export const season = [${/season: \[([^\]]+)\]/.exec(readFileSync('src/render/litter-glsl.ts', 'utf8'))[1]}]
${cut('src/render/leaf-map.ts', 'export const LM', '/** how much')}
${cut('src/render/leaf-map.ts', 'const FALL', 'interface TreeSource')}
export const data = { places: LITTER_PLACES, other: DEFAULT_PLACE, season, map: LM, fall: FALL }`
const js = (await build({ stdin: { contents: src, resolveDir: process.cwd(), loader: 'ts' }, bundle: true, write: false, format: 'iife', globalName: 'lt', logLevel: 'error' })).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const got = await page.evaluate(() => ({ data: lt.data, png: Object.fromEntries(lt.cities.map((k) => {
  const c = document.createElement('canvas'); [c.width, c.height] = lt.size; lt.paint(c.getContext('2d'), k); return [k, c.toDataURL('image/png')] })) }))
await browser.close()
mkdirSync('port/assets/litter', { recursive: true })
for (const [k, url] of Object.entries(got.png)) writeFileSync(`port/assets/litter/tags-${{ paris: 'fr', 'san-francisco': 'en' }[k] ?? k}.png`, Buffer.from(url.split(',')[1], 'base64'))
writeFileSync('port/assets/litter/litter.json', JSON.stringify(got.data) + '\n')
console.log('litter:', Object.keys(got.png).join(', '))
