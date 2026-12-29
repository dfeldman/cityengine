import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376')
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(60000)
const r = await p.evaluate(`(() => {
  const s = window.__scene
  const bench = () => { s._evaluateActiveMeshes(); const t = performance.now(); for (let i = 0; i < 200; i++) s._evaluateActiveMeshes(); return +((performance.now() - t) / 200).toFixed(3) }
  const out = { base: bench() }
  const g = s.meshes.filter((x) => /^ground:(occluder|distant)/.test(x.name))
  g.forEach((m) => m.freezeWorldMatrix()); out.groundFrozen = bench()
  g.forEach((m) => m.setEnabled(false)); out.groundDisabled = bench()
  g.forEach((m) => m.setEnabled(true))
  const all = s.meshes.filter((x) => !x.isWorldMatrixFrozen); all.forEach((m) => m.freezeWorldMatrix()); out.allFrozen = bench()
  all.forEach((m) => m.unfreezeWorldMatrix())
  out.n = s.meshes.length
  return JSON.stringify(out)
})()`)
console.log(r)
await b.close()
