// Bakes signkit's catalogues (assetkit/signkit, painted by the browser's 2D canvas) into runtime/assets/roadsigns/<id>.png + <id>.json:
// the same atlas layout as src/render/road-signs.ts FaceAtlas (CELL 256, cells fronts then backs per face, the pole's cell last, row-major),
// and the catalogue's data (pole, bottom, back, gap, faces with use/weight/plaque/mount/mirror and their front/back UV rects).
//   node runtime/tools/road-signs-atlas.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const CELL = 256
const entry = fileURLToPath(new URL('../../../assetkit/signkit/src/index.ts', import.meta.url))
const js = (await build({ entryPoints: [entry], bundle: true, write: false, format: 'iife', globalName: 'signkit' })).outputFiles[0].text
const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
await page.addScriptTag({ content: js })
const out = await page.evaluate((CELL) => {
  const res = {}
  for (const cat of Object.values(signkit.CATALOGUES)) {
    const n = cat.faces.length * 2 + 1
    const cols = Math.ceil(Math.sqrt(n))
    const size = Math.min(4096, 2 ** Math.ceil(Math.log2(cols * CELL)))
    const per = Math.floor(size / CELL)
    const c = document.createElement('canvas'); c.width = size; c.height = size
    const ctx = c.getContext('2d')
    ctx.clearRect(0, 0, size, size)
    let cell = 0
    const next = () => { const k = cell++; return { x: (k % per) * CELL, y: Math.floor(k / per) * CELL } }
    const hex = (col) => `rgb(${col.map((v) => Math.round(v * 255)).join(',')})`
    const faces = []
    for (const f of cat.faces) {
      const s = (CELL * 0.9) / Math.max(f.w, f.h)
      const w = f.w * s, h = f.h * s
      const o = { id: f.id, w: f.w, h: f.h, use: f.use, weight: f.weight ?? 1, parking: !!f.parking, plaque: f.plaque ?? null, mount: f.mount ?? 'facing', mirror: f.mirror ?? null }
      for (const side of ['front', 'back']) {
        const p = next()
        const x = p.x + (CELL - w) / 2, y = p.y + (CELL - h) / 2
        ctx.save()
        if (side === 'front') f.draw(ctx, x, y, w, h)
        else { signkit.paint.outline(ctx, f.shape, x, y, w, h); ctx.fillStyle = hex(cat.back); ctx.fill() }
        ctx.restore()
        o[side] = [x / size, y / size, (x + w) / size, (y + h) / size]
      }
      faces.push(o)
    }
    const p = next()
    ctx.fillStyle = hex(cat.pole.colour); ctx.fillRect(p.x, p.y, CELL, CELL)
    const m = (p.x + CELL / 2) / size, mv = (p.y + CELL / 2) / size
    res[cat.id] = { png: c.toDataURL('image/png'), size, json: { id: cat.id, size, pole: cat.pole, bottom: cat.bottom, back: cat.back, gap: cat.gap, poleUV: [m, mv], faces } }
  }
  return res
}, CELL)
await browser.close()
mkdirSync('runtime/assets/roadsigns', { recursive: true })
for (const [id, r] of Object.entries(out)) {
  writeFileSync(`runtime/assets/roadsigns/${id}.png`, Buffer.from(r.png.split(',')[1], 'base64'))
  writeFileSync(`runtime/assets/roadsigns/${id}.json`, JSON.stringify(r.json))
  console.log(id, r.size, r.json.faces.length, 'faces')
}
