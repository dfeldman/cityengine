import { createRequire } from 'node:module'
const require = createRequire(import.meta.url)
const { chromium } = require('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376${process.argv[2] || ''}`)
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.mouse.click(480, 300).catch(() => {})
for (let i = 0; i < 5; i++) await p.keyboard.press('Shift+ArrowUp')
const r = await p.evaluate(`new Promise((done) => {
  const s = window.__scene, c = window.__cityObj, ev = []; let t0 = performance.now(), prev = new Map(), pv = -1, pe = -1
  s.onAfterRenderObservable.add(() => {
    const t = +((performance.now()-t0)/1000).toFixed(1)
    const at = c.ringAt, cx = Math.floor(at.x/200), cz = Math.floor(at.z/200)
    let vis = 0, en = 0
    for (const [k, tile] of c.tiles) {
      const n = tile.meshes.length; for (const m of tile.meshes) { if (m.isEnabled()) en++; if (m.isVisible && m.visibility > 0) vis++ }
      if (!prev.has(k)) { const [tx, tz] = k.split(',').map(Number); ev.push(['tile', t, k, Math.max(Math.abs(tx-cx), Math.abs(tz-cz)), n]) }
      prev.set(k, n)
    }
    if (pe >= 0 && (en < pe * 0.8 || vis < pv * 0.8)) ev.push(['drop', t, pe, en, pv, vis])
    pe = en; pv = vis
  })
  setTimeout(() => done({ ev, tiles: c.tiles.size, jobs: c.jobs.length, at: c.ringAt }), 30000)
})`)
console.log(JSON.stringify(r).slice(0, 2500))
await b.close()
