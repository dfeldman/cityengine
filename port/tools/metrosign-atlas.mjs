// Bakes src/render/metrosigns.ts's lettering texture (drawSign: the amber pill with "METROPOLITAIN" drawn by paris/guimard-lettering.ts, painted by the
// browser's 2D canvas) at the TS size (1024x200) into port/assets/metrosign.png. A texture rather than geometry: ~25 KB once for the city, where the
// glyph outlines as triangles would be hundreds per panel per tile. ground_port.h "metroSign" loads it flipped (the TS DynamicTexture's invertY).
//   node port/tools/metrosign-atlas.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const full = readFileSync(resolve('src/render/metrosigns.ts'), 'utf8')
const a = full.indexOf('function drawSign'), b = full.indexOf('function signMaterial')
if (a < 0 || b < 0) throw new Error('metrosigns.ts changed: drawSign / signMaterial not found')
const W = Number(/const W = (\d+)/.exec(full)[1]), H = Number(/const H = (\d+)/.exec(full)[1])
const src = `import { drawGuimardWord } from './src/render/paris/guimard-lettering.ts'\n${full.slice(a, b)}\nexport { drawSign }`
const js = (await build({ stdin: { contents: src, resolveDir: process.cwd(), loader: 'ts' }, bundle: true, write: false, format: 'iife', globalName: 'ms', logLevel: 'error' })).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const url = await page.evaluate(([W, H]) => {
  const c = document.createElement('canvas'); c.width = W; c.height = H
  ms.drawSign(c.getContext('2d'), W, H)
  return c.toDataURL('image/png')
}, [W, H])
await browser.close()
mkdirSync('port/assets', { recursive: true })
writeFileSync('port/assets/metrosign.png', Buffer.from(url.split(',')[1], 'base64'))
console.log('metrosign.png', W, H)
