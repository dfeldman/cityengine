// Bakes the shop-sign lettering (the browser game's signs.ts drew each name into a canvas cell at runtime) into ONE glyph page for the native port:
// runtime/assets/signs/glyphs.png (white letters on black, opaque; the shader reads .r as the ink's coverage) + glyphs.json (per style the advance and the
// padded bitmap box of every glyph, measured with textBaseline 'middle' at BASE px, the same browser canvas and font stacks signs.ts uses), plus Paris's
// wayfinding destinations (bakery/steps/sign-letters/stations.ts, lat/lon). geo/sign_letters.hpp lays the glyphs out with signs.ts's own rules (fit, two lines, tracking).
// Why a glyph page and not per-name cells: no main-thread page uploads or cell releases, no page exhaustion, any number of tiles, one static texture.
// Styles: 0-7 signs.ts LETTERING, 8 the 600-weight sans (street blades, a plaque's small line), 9 the landmark plates' Georgia 600.
// The charset: every name in every bake's index dict (upper-cased too), ASCII, Latin-1, the invented names (shopnames.ts);
// CJK and other non-Latin scripts only in style 7 (the plain sans every other style falls back to).
//   node runtime/tools/sign-glyphs.mjs        (from the repo root; needs playwright + esbuild as the game checkout has)
import { createRequire } from 'node:module'
import { writeFileSync, mkdirSync, readFileSync, readdirSync, existsSync } from 'node:fs'
const req = createRequire(process.cwd() + '/')
const { build } = req('esbuild')
const { chromium } = req('playwright')
const BASE = 48, PAD = 3, W = 2048

const chars = new Set()
const add = (s) => { for (const c of s) { chars.add(c); for (const u of c.toUpperCase()) chars.add(u) } }
for (let c = 32; c < 0x100; c++) if (c < 0x7f || c >= 0xa0) add(String.fromCodePoint(c))
add('’‘“”–—…œŒ€')
for (const city of readdirSync('public/cities')) {
  const f = `public/cities/${city}/v3/index.json`
  if (!existsSync(f)) continue
  const d = JSON.parse(readFileSync(f, 'utf8')).dict ?? {}
  for (const v of Object.values(d)) if (Array.isArray(v)) for (const s of v) if (typeof s === 'string') add(s)
}
add(readFileSync('bakery/steps/sign-letters/shopnames.ts', 'utf8'))
const latin = [...chars].filter((c) => c.codePointAt(0) < 0x2000 && !/\p{Cc}/u.test(c)).sort()
const other = [...chars].filter((c) => c.codePointAt(0) >= 0x2000 && !/\p{Cc}|\p{Zl}|\p{Zp}/u.test(c)).sort()

const stationsJs = (await build({ entryPoints: ['bakery/steps/sign-letters/stations.ts'], bundle: true, write: false, format: 'iife', globalName: 'st' })).outputFiles[0].text
const stations = new Function(`${stationsJs}; return st.PARIS_STATIONS`)().map((s) => ({ name: s.name, lat: s.lat, lon: s.lon }))

const SANS7 = (px) => `700 ${px}px ui-sans-serif, Helvetica, Arial, sans-serif`
const STYLES = [
  `(px) => \`\${px * 1.15}px "Snell Roundhand", "Savoye LET", "Segoe Script", "Brush Script MT", cursive\``,
  `(px) => \`700 \${px}px Didot, "Bodoni 72", "Bodoni MT", "Times New Roman", serif\``,
  `(px) => \`700 \${px}px "Courier New", Courier, monospace\``,
  `(px) => \`\${px}px Copperplate, "Copperplate Gothic Light", Georgia, serif\``,
  `(px) => \`600 \${px}px Futura, "Gill Sans", "Century Gothic", "Trebuchet MS", sans-serif\``,
  `(px) => \`italic 700 \${px}px Georgia, "Times New Roman", serif\``,
  `(px) => \`700 \${px}px Rockwell, "American Typewriter", Georgia, serif\``,
  `(px) => \`700 \${px}px ui-sans-serif, Helvetica, Arial, sans-serif\``,
  `(px) => \`600 \${px}px ui-sans-serif, Helvetica, Arial, sans-serif\``,
  `(px) => \`600 \${px}px Georgia, 'Times New Roman', serif\``,
]
void SANS7

const browser = await chromium.launch()
const page = await browser.newPage({ deviceScaleFactor: 1 })
await page.setContent('<body></body>')
const out = await page.evaluate(({ STYLES, latin, other, BASE, PAD, W }) => {
  const fonts = STYLES.map((s) => eval(s))
  const m = document.createElement('canvas').getContext('2d')
  m.textBaseline = 'middle'
  // measure everything, then shelf-pack
  const items = []
  const styles = fonts.map((font, si) => {
    m.font = font(BASE)
    const set = si === 7 ? latin.concat(other) : latin
    const glyphs = {}
    for (const ch of set) {
      const t = m.measureText(ch)
      const L = Math.ceil(t.actualBoundingBoxLeft), R = Math.ceil(t.actualBoundingBoxRight), A = Math.ceil(t.actualBoundingBoxAscent), D = Math.ceil(t.actualBoundingBoxDescent)
      const g = { a: t.width }
      if (R + L > 0 && A + D > 0) { g.w = L + R + 2 * PAD; g.h = A + D + 2 * PAD; g.ox = -(L + PAD); g.oy = -(A + PAD); items.push({ si, ch, g, L, A }) }
      glyphs[ch.codePointAt(0)] = g
    }
    return { font: font(BASE), glyphs }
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
  ctx.fillStyle = '#fff'; ctx.fillRect(40, 0, 32, 32)   // the solid block (strokes, frames); 0..32 x 0..32 stays black (a board's plain face)
  ctx.textBaseline = 'middle'; ctx.textAlign = 'left'
  for (const it of items) {
    ctx.font = fonts[it.si](BASE)
    ctx.fillText(it.ch, it.g.x + PAD + it.L, it.g.y + PAD + it.A)
  }
  return { png: c.toDataURL('image/png'), W, H, styles }
}, { STYLES, latin, other, BASE, PAD, W })
await browser.close()
mkdirSync('runtime/assets/signs', { recursive: true })
writeFileSync('runtime/assets/signs/glyphs.png', Buffer.from(out.png.split(',')[1], 'base64'))
writeFileSync('runtime/assets/signs/glyphs.json', JSON.stringify({ base: BASE, w: out.W, h: out.H, blank: [16, 16], solid: [56, 16], styles: out.styles, stations }))
console.log(`glyphs ${out.W}x${out.H}: ${latin.length} latin + ${other.length} other chars, ${out.styles.length} styles, ${stations.length} stations`)
