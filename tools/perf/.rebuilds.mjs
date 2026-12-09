import { createRequire } from 'node:module'
const require = createRequire(import.meta.url)
const { chromium } = require('playwright')
const off = process.argv[2] === 'off'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376`)
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
if (off) await p.evaluate('window.__cityObj.holdTile = null')
await p.evaluate(`{ const c = window.__cityObj, o = c.rebuild.bind(c); window.__rb = { job: 0, tile: 0, none: 0, q: 0 }
  c.rebuild = (k) => { const j = c.jobs.some((x) => x.k === k), t = c.tiles.has(k); window.__rb[j ? 'job' : t ? 'tile' : 'none']++; if (j) { const st = new Error().stack.split('\\n').slice(2,5).map(l=>l.trim().replace(/\\?[^:]*/,'').replace(/^at /,'').replace(/http:\\/\\/localhost:5200\\/src\\//,'')).join(' < '); window.__st = window.__st || {}; window.__st[st] = (window.__st[st]||0)+1 } return o(k) }
  setInterval(() => { window.__rb.q = Math.max(window.__rb.q, window.__landmarksQ?.() ?? 0) }, 200) }`)
const r0 = 0
await p.mouse.click(480, 300).catch(() => {})
for (let i = 0; i < 5; i++) await p.keyboard.press('Shift+ArrowUp')
await p.waitForTimeout(40000)
console.log(off ? "OFF" : "ON", JSON.stringify(await p.evaluate(`({ rb: window.__rb, st: window.__st, tiles: window.__cityObj.tiles.size, jobs: window.__cityObj.jobs.map(j=>j.k) })`)))
await b.close()
