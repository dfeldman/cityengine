// Drives the game on the recorder server (:5291, runtime/golden/recorder/vite.config.ts) headless and writes the call log.
//   node runtime/golden/recorder/record.mjs city=cite-mini [at=lat,lon] [settle=20] [first=40 every=25 cap=400] [out=runtime/golden/out/rec-<city>.jsonl]
// One JSON record a line (rec-runtime.ts). The modules recorded are whatever the server was started with (modules.txt).
import { chromium } from 'playwright'
import { mkdirSync, openSync, writeSync, closeSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), AT = arg('at', ''), SETTLE = +arg('settle', '20')
const OUT = arg('out', `runtime/golden/out/rec-${CITY}.jsonl`)
const CFG = { first: +arg('first', '40'), every: +arg('every', '25'), cap: +arg('cap', '400') }
const url = `http://localhost:5291/dash.html?city=${CITY}${AT ? `&at=${AT}` : ''}&mode=debug&dev=1`

const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript((cfg) => { window.__recCfg = cfg }, CFG)
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
const t0 = Date.now()
await page.goto(url)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
await page.waitForFunction('window.riderReady === true', null, { timeout: 300_000 }).catch(() => console.log('riderReady never came'))
// let the tile jobs drain: wait until the record count stops growing for SETTLE seconds
let last = -1, still = 0
while (still < SETTLE) {
  await page.waitForTimeout(1000)
  const n = await page.evaluate(() => (window.__rec ?? []).length)
  still = n === last ? still + 1 : 0
  last = n
}
const total = await page.evaluate(() => (window.__rec ?? []).length)
mkdirSync(dirname(OUT), { recursive: true })
const fd = openSync(OUT, 'w')
const CHUNK = 50
for (let i = 0; i < total; i += CHUNK) {
  const part = await page.evaluate(([a, b]) => window.__rec.slice(a, b).map((r) => JSON.stringify(r)).join('\n'), [i, i + CHUNK])
  writeSync(fd, part + '\n')
}
closeSync(fd)
const counts = await page.evaluate(() => window.__recCount)
console.log(`${total} records in ${((Date.now() - t0) / 1000).toFixed(0)} s → ${OUT}`)
console.log(Object.entries(counts).sort((a, b) => b[1] - a[1]).map(([k, v]) => `${k} ${v}`).join('\n'))
await browser.close()
