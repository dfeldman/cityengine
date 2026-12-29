/** Photographs the n-th hand-traced moored boat (render/boats.ts, render/paris/hand-boats.json): node --experimental-strip-types tools/moored-shot.ts [n=0] [--lowres|--medres]. DIST/HEIGHT env, */
import { chromium } from 'playwright'
import { readFileSync } from 'node:fs'
import { VIEWPORT } from './shot-size.ts'
const out = new URL('../docs/shots/', import.meta.url).pathname
const DIST = Number(process.env.DIST ?? 22), HEIGHT = Number(process.env.HEIGHT ?? 5)
const n = Number(process.argv.slice(2).find((a) => /^\d+$/.test(a)) ?? 0)
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: VIEWPORT })
await page.goto(`http://localhost:5200/dash.html?city=paris-centre&freeze=1`)
await page.waitForFunction('window.gameReady === true && window.riderReady === true', null, { timeout: 180_000 })
await page.addStyleTag({ content: 'body > *:not(canvas):not(#app) , #minimap { visibility: hidden !important }' })
await page.waitForTimeout(3000)
// the n-th traced boat (render/paris/hand-boats.json), looked at from DIST m off its beam
const hand = JSON.parse(readFileSync(new URL('../src/render/paris/hand-boats.json', import.meta.url), 'utf8')) as { boats: { a: [number, number]; b: [number, number]; kind: string }[] }[]
const hb = hand.flatMap((f) => f.boats)[n]
const c = [(hb.a[0] + hb.b[0]) / 2, (hb.a[1] + hb.b[1]) / 2]
const m = DIST / 111_320
const d = [hb.b[0] - hb.a[0], (hb.b[1] - hb.a[1]) * Math.cos((c[0] * Math.PI) / 180)]
const L = Math.hypot(d[0], d[1])
const side = [-d[1] / L, d[0] / L]
for (let k = 0; k < 4; k++) {
  await page.evaluate(`window.__view([${c[0] + side[0] * m}, ${c[1] + side[1] * m / Math.cos((c[0] * Math.PI) / 180)}, ${HEIGHT}], [${c[0]}, ${c[1]}, 0])`)
  await page.waitForTimeout(k === 0 ? 6000 : 1000)
}
console.log('boat', n, hb.kind)
await page.screenshot({ path: `${out}LP-moored-${n}.png` })
await browser.close()
