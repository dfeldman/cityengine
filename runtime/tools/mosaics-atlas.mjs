// Bakes bakery/steps/street-mosaics/designs.ts (small pixel-tile panels, painted by the browser's 2D canvas) into runtime/assets/mosaics/atlas.png + atlas.json:
// the same atlas layout as the StreetMosaics constructor (street-mosaics.ts:114: COLS 8, ROWS 4, CELL 128, inset 2, designs in object order, row-major) and each design's UV rect
// ({u0, v0, u1, v1, aspect}: v measured from the canvas top, as the TS does; the runtime loads the PNG as painted: tested by pixel counts, a flipped load shows nothing).
//   node runtime/tools/mosaics-atlas.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const COLS = 8, ROWS = 4, CELL = 128
const entry = fileURLToPath(new URL('../../bakery/steps/street-mosaics/designs.ts', import.meta.url))
const js = (await build({ entryPoints: [entry], bundle: true, write: false, format: 'iife', globalName: 'mosaicDesigns' })).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const out = await page.evaluate(({ COLS, ROWS, CELL }) => {
  const designs = mosaicDesigns.MOSAIC_DESIGNS
  const names = Object.keys(designs)
  const W = COLS * CELL, H = ROWS * CELL, inset = 2
  const c = document.createElement('canvas'); c.width = W; c.height = H
  const ctx = c.getContext('2d')
  ctx.clearRect(0, 0, W, H)
  const uv = {}
  names.forEach((n, k) => {
    const d = designs[n]
    const w = Math.round((CELL - 2 * inset) * Math.min(1, d.aspect)), h = Math.round((CELL - 2 * inset) * Math.min(1, 1 / d.aspect))
    const x = (k % COLS) * CELL + Math.floor((CELL - w) / 2), y = Math.floor(k / COLS) * CELL + Math.floor((CELL - h) / 2)
    ctx.save(); d.draw(ctx, x, y, w, h); ctx.restore()
    uv[n] = { u0: x / W, v0: y / H, u1: (x + w) / W, v1: (y + h) / H, aspect: d.aspect }
  })
  return { png: c.toDataURL('image/png'), names, uv, size: [W, H] }
}, { COLS, ROWS, CELL })
await browser.close()
mkdirSync('runtime/assets/mosaics', { recursive: true })
writeFileSync('runtime/assets/mosaics/atlas.png', Buffer.from(out.png.split(',')[1], 'base64'))
writeFileSync('runtime/assets/mosaics/atlas.json', JSON.stringify({ size: out.size, names: out.names, uv: out.uv }))
console.log('mosaics atlas', out.size.join('x'), out.names.length, 'designs')
