import { createRequire } from 'node:module'
const require = createRequire(import.meta.url)
const { chromium } = require('playwright')
const q = process.argv[2] || ''
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376${q}`)
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.mouse.click(480, 300).catch(() => {})
for (let i = 0; i < 5; i++) await p.keyboard.press('Shift+ArrowUp')
const r = await p.evaluate(`new Promise((done) => {
  const s = window.__scene, out = []; let t0 = performance.now(), hist = []
  s.onAfterRenderObservable.add(() => {
    const a = s.getActiveMeshes().length, notReady = s.meshes.filter(m => m.isEnabled() && m.isVisible && m.subMeshes && m.subMeshes.length && !m.isReady(true)).length
    const med = hist.length ? hist.slice().sort((x,y)=>x-y)[hist.length>>1] : a
    if (a < med * 0.7) out.push([+((performance.now()-t0)/1000).toFixed(1), a, med, notReady])
    hist.push(a); if (hist.length > 15) hist.shift()
  })
  setTimeout(() => done(out), 30000)
})`)
console.log(q, 'drops:', r.length, JSON.stringify(r.slice(0, 20)))
await b.close()
