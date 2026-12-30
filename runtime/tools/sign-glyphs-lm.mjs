// Bakes the LANDMARK sign lettering (bakery/steps/landmark-letters/faces.ts; a sign has a `face`, `weight`, `italic`; the browser game's sign-plates.ts drew each name into
// a canvas with the browser's own font engine) into ONE glyph page for the native port: runtime/assets/signs/glyphs-lm.png (white letters on black, the
// shader reads .r as coverage) + glyphs-lm.json. A sibling of sign-glyphs.mjs (the shop signs' page, unchanged) with the same box format, plus per style:
//   cap   the height of a capital H above the ALPHABETIC baseline (sign-plates.ts capPixels), px at BASE
//   drop  how far the alphabetic baseline lies below the 'middle' line the boxes (ox, oy) are measured from, px at BASE
// and `lm`: { "<face>|<weight>|<italic 0/1>": style index }. geo/landmark_signs.hpp lays the words out with sign-plates.ts layout()'s rules.
//   node runtime/tools/sign-glyphs-lm.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync } from 'node:fs'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const BASE = 48, PAD = 3, W = 2048  // tunables: the glyph size the page is baked at, the pad round each glyph, the page width

const chars = new Set()
for (let c = 32; c < 0x7f; c++) chars.add(String.fromCodePoint(c))
for (let c = 0xa0; c < 0x100; c++) chars.add(String.fromCodePoint(c))
for (const c of '’‘“”–—…œŒ€•·ᵉᵗ°½×→↓−≈≤⁄古岡州廟東華醫院') chars.add(c)
const set = [...chars].sort()

const src = (await build({ entryPoints: ['bakery/steps/landmark-letters/faces.ts'], bundle: true, write: false, format: 'iife', globalName: 'sg' })).outputFiles[0].text
const FACES = new Function(`${src}; return sg.FACES`)()
// every (face, weight, italic) a builder can ask for: both weights of every face, and the italic roman the Wharf uses
const combos = []
for (const f of Object.keys(FACES)) for (const w of ['normal', 'bold']) combos.push([f, w, 0])
for (const w of ['normal', 'bold']) combos.push(['roman', w, 1], ['grotesque', w, 1])
const fontOf = ([f, w, i], px) => `${i ? 'italic ' : ''}${w} ${px}px ${FACES[f]}`  // sign-plates.ts cssFont

const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
const out = await page.evaluate(({ combos, FACES, set, BASE, PAD, W }) => {
  const fontOf = ([f, w, i], px) => `${i ? 'italic ' : ''}${w} ${px}px ${FACES[f]}`
  const mid = document.createElement('canvas').getContext('2d'); mid.textBaseline = 'middle'
  const alp = document.createElement('canvas').getContext('2d'); alp.textBaseline = 'alphabetic'
  const items = []
  const styles = combos.map((cb, si) => {
    mid.font = fontOf(cb, BASE); alp.font = fontOf(cb, BASE)
    const capA = alp.measureText('H').actualBoundingBoxAscent
    const cap = capA > 1 ? capA : BASE * 0.7
    const drop = capA - mid.measureText('H').actualBoundingBoxAscent
    const glyphs = {}
    for (const ch of set) {
      const t = mid.measureText(ch)
      const L = Math.ceil(t.actualBoundingBoxLeft), R = Math.ceil(t.actualBoundingBoxRight), A = Math.ceil(t.actualBoundingBoxAscent), D = Math.ceil(t.actualBoundingBoxDescent)
      const g = { a: t.width }
      if (R + L > 0 && A + D > 0) { g.w = L + R + 2 * PAD; g.h = A + D + 2 * PAD; g.ox = -(L + PAD); g.oy = -(A + PAD); items.push({ si, ch, g, L, A }) }
      glyphs[ch.codePointAt(0)] = g
    }
    return { font: fontOf(cb, BASE), cap, drop, glyphs }
  })
  items.sort((p, q) => q.g.h - p.g.h)
  let x = 80, y = 0, row = 40
  for (const it of items) {
    if (x + it.g.w > W) { x = 0; y += row; row = 0 }
    it.g.x = x; it.g.y = y
    x += it.g.w; row = Math.max(row, it.g.h)
  }
  let H = 64
  while (H < y + row) H *= 2
  const c = document.createElement('canvas'); c.width = W; c.height = H
  const ctx = c.getContext('2d')
  ctx.fillStyle = '#000'; ctx.fillRect(0, 0, W, H)
  ctx.fillStyle = '#fff'; ctx.fillRect(40, 0, 32, 32)   // the solid block (strokes, discs); 0..32 x 0..32 stays black (a panel's plain face)
  ctx.textBaseline = 'middle'; ctx.textAlign = 'left'
  for (const it of items) {
    ctx.font = fontOf(combos[it.si], BASE)
    ctx.fillText(it.ch, it.g.x + PAD + it.L, it.g.y + PAD + it.A)
  }
  return { png: c.toDataURL('image/png'), W, H, styles }
}, { combos, FACES, set, BASE, PAD, W })
await browser.close()
const lm = {}
combos.forEach((cb, i) => { lm[cb.join('|')] = i })
mkdirSync('runtime/assets/signs', { recursive: true })
writeFileSync('runtime/assets/signs/glyphs-lm.png', Buffer.from(out.png.split(',')[1], 'base64'))
writeFileSync('runtime/assets/signs/glyphs-lm.json', JSON.stringify({ base: BASE, w: out.W, h: out.H, blank: [16, 16], solid: [56, 16], styles: out.styles, lm }))
console.log(`glyphs-lm ${out.W}x${out.H}: ${set.length} chars, ${out.styles.length} styles`)
