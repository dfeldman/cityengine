// Bakes bakery/steps/metro-sign/sign.ts's lettering texture (drawSign: the amber pill with "METROPOLITAIN" drawn by guimard-lettering.ts beside it, painted by the
// browser's 2D canvas) at the TS size (1024x200) into runtime/assets/metrosign.png. A texture rather than geometry: ~25 KB once for the city, where the
// glyph outlines as triangles would be hundreds per panel per tile. ground_port.h "metroSign" loads it flipped (the TS DynamicTexture's invertY).
//   node runtime/tools/metrosign-atlas.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync } from 'node:fs'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const js = (await build({ entryPoints: ['bakery/steps/metro-sign/sign.ts'], bundle: true, write: false, format: 'iife', globalName: 'ms', logLevel: 'error' })).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const { url, W, H } = await page.evaluate(() => {
  const { W, H } = ms
  const c = document.createElement('canvas'); c.width = W; c.height = H
  ms.drawSign(c.getContext('2d'), W, H)
  return { url: c.toDataURL('image/png'), W, H }
})
await browser.close()
mkdirSync('runtime/assets', { recursive: true })
writeFileSync('runtime/assets/metrosign.png', Buffer.from(url.split(',')[1], 'base64'))
console.log('metrosign.png', W, H)
