import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376')
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(15000)
await p.mouse.click(480, 300).catch(() => {})
for (let i = 0; i < 5; i++) await p.keyboard.press('Shift+ArrowUp')
const r = await p.evaluate(`new Promise((done) => {
  const t = window.__cityObj.terrain, P = Object.getPrototypeOf(t)
  const n = { calls: 0, miss: 0, rawCalls: 0, rawMiss: 0, gen0: t.gen }
  const ha = P.heightAt, hn = P.heightNow, ra = P.rawHeightAt, rn = P.rawHeightNow
  P.heightAt = function (x, z) { n.calls++; return ha.call(this, x, z) }
  P.heightNow = function (x, z) { n.miss++; return hn.call(this, x, z) }
  P.rawHeightAt = function (x, z) { n.rawCalls++; return ra.call(this, x, z) }
  P.rawHeightNow = function (x, z) { n.rawMiss++; return rn.call(this, x, z) }
  const by = {}; const inv = P.invalidateHeights; P.invalidateHeights = function () { const k = (new Error().stack.split('\\n').slice(2, 5).map((l) => l.trim().replace(/\\?.*?:/, ':').replace(/^at /, '').slice(-60)).join(' < ')); by[k] = (by[k] || 0) + 1; return inv.call(this) }
  setTimeout(() => { n.by = Object.entries(by).sort((a, b) => b[1] - a[1]).slice(0, 6); n.gen1 = t.gen; done(JSON.stringify(n)) }, 20000)
})`)
console.log(r)
await b.close()
