// Bakes src/render/flags.ts's flag atlas (drawFlagAtlas: the legacy designs and the 196 national flags, painted by the browser's 2D canvas) at scale 1
// into port/assets/flags/atlas.png. geo/flags.hpp cellOf has the same layout (ATLAS_W x ATLAS_H, rows top down; the TS DynamicTexture flips it, flags_port.cpp loads it flipped).
//   node port/tools/flags-atlas.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
// the canvas half of flags.ts only (everything above `let atlas`, minus its Babylon imports): the rest needs Babylon and a scene
const full = readFileSync(resolve('src/render/flags.ts'), 'utf8')
const cut = full.indexOf('let atlas: StandardMaterial')
if (cut < 0) throw new Error('flags.ts changed: `let atlas` not found')
const canvasHalf = full.slice(0, cut).split('\n').filter((l) => !l.startsWith('import ')).join('\n')
const js = (await build({
  stdin: { contents: canvasHalf, resolveDir: process.cwd(), loader: 'ts' },
  bundle: true, write: false, format: 'iife', globalName: 'flagsmod', logLevel: 'error',
})).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const data = await page.evaluate(() => {
  const S = flagsmod.FLAG_ATLAS_SIZE
  const c = document.createElement('canvas'); c.width = S.w; c.height = S.h
  const ctx = c.getContext('2d')
  flagsmod.drawFlagAtlas(ctx, 1)
  return { w: S.w, h: S.h, url: c.toDataURL('image/png') }
})
await browser.close()
mkdirSync('port/assets/flags', { recursive: true })
writeFileSync('port/assets/flags/atlas.png', Buffer.from(data.url.split(',')[1], 'base64'))
console.log(`port/assets/flags/atlas.png ${data.w}x${data.h}`)
