// Contact sheet of the world-flag atlas (src/render/flags.ts), labelled by code, via the :5200 dev server.
//   node tools/.flag-sheet.mjs <out.png> [from=0] [to=999] [cols=12] [cellW=160]
import { chromium } from 'playwright'
const [out, from = '0', to = '999', cols = '12', cw = '160'] = process.argv.slice(2)
const b = await chromium.launch()
const p = await b.newPage()
p.on('pageerror', (e) => console.log('PAGEERR', String(e).slice(0, 300)))
p.on('console', (m) => { if (m.type() === 'error') console.log('ERR', m.text().slice(0, 200)) })
await p.goto('http://localhost:5200/robots.txt')
const data = await p.evaluate(async ({ from, to, cols, cw }) => {
  const m = await import('/src/render/flags.ts')
  const S = m.FLAG_ATLAS_SIZE
  const at = document.createElement('canvas'); at.width = S.w; at.height = S.h
  m.drawFlagAtlas(at.getContext('2d'), 1)
  const codes = m.WORLD_FLAGS.slice(from, to)
  const CW = +cw, CH = Math.round(CW * S.ch / S.cw), LH = 16, C = +cols, rows = Math.ceil(codes.length / C)
  const sh = document.createElement('canvas'); sh.width = C * (CW + 6) + 6; sh.height = rows * (CH + LH + 6) + 6
  const g = sh.getContext('2d'); g.fillStyle = '#556'; g.fillRect(0, 0, sh.width, sh.height)
  g.font = 'bold 13px sans-serif'; g.textBaseline = 'top'
  codes.forEach((code, k) => {
    const i = m.WORLD_FLAGS.indexOf(code)
    const sx = (i % S.cols) * S.cw, sy = S.top + Math.floor(i / S.cols) * S.ch
    const dx = 6 + (k % C) * (CW + 6), dy = 6 + Math.floor(k / C) * (CH + LH + 6)
    g.drawImage(at, sx, sy, S.cw, S.ch, dx, dy + LH, CW, CH)
    g.fillStyle = '#fff'; g.fillText(code + ' ' + i, dx, dy)
  })
  return { n: m.WORLD_FLAGS.length, size: [S.w, S.h], png: sh.toDataURL('image/png') }
}, { from: +from, to: +to, cols, cw })
console.log(data.n, 'flags, atlas', data.size.join('x'))
import { writeFileSync } from 'node:fs'
writeFileSync(out, Buffer.from(data.png.split(',')[1], 'base64'))
await b.close()
