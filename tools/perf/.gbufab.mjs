import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const at = process.argv[2] || '48.8606,2.3376', city = process.argv[3] || 'paris-centre'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
for (const q of (process.argv[4] || 'gbufclear=1&gbuffar=0,gbufclear=0').split(',')) {
  const p = await b.newPage({ viewport: { width: 960, height: 600 } })
  await p.goto(`http://localhost:5200/dash.html?city=${city}&at=${at}&${q}`)
  await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
  await p.waitForTimeout(45000)
  const r = await p.evaluate(`new Promise((done) => {
    const s = window.__scene, e = s.getEngine(); let d = 0, f = 0
    const de = e.drawElementsType; e.drawElementsType = function (...a) { d++; return de.apply(this, a) }
    const ob = s.onAfterRenderObservable.add(() => f++)
    setTimeout(() => { s.onAfterRenderObservable.remove(ob); e.drawElementsType = de; done(Math.round(d / f) + ' culled ' + (window.__groundCull ? window.__groundCull.culled : '-')) }, 3000)
  })`)
  console.log(q, 'draws/frame', r)
  await p.screenshot({ path: `/private/tmp/claude-501/-Users-dfeldman-cityengine/29ca4994-f610-437f-82c0-7116a09a1509/scratchpad/${q}.png` })
  await p.close()
}
await b.close()
