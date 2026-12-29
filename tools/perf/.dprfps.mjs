// steady-state fps and frame-time spread at several ?dpr values, Retina-sized window
import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
for (const d of (process.argv[2] || '1,1.25,1.5,2').split(',')) {
  const p = await b.newPage({ viewport: { width: 1440, height: 900 }, deviceScaleFactor: 2 })
  await p.goto(`http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376&dpr=${d}`)
  await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
  await p.waitForTimeout(120000)
  const r = await p.evaluate(`new Promise((done) => { const s = window.__scene, t = []; let last = performance.now()
    const ob = s.onAfterRenderObservable.add(() => { const n = performance.now(); t.push(n - last); last = n })
    setTimeout(() => { s.onAfterRenderObservable.remove(ob); t.sort((a, b) => a - b); const c = s.getEngine().getRenderingCanvas()
      done({ fps: +(t.length / 10).toFixed(1), p50: Math.round(t[t.length >> 1]), p95: Math.round(t[Math.floor(t.length * 0.95)]), px: c.width + 'x' + c.height }) }, 10000) })`)
  console.log('dpr', d, JSON.stringify(r))
  await p.close()
}
await b.close()
