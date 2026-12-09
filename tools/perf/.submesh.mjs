import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 1440, height: 900 }, deviceScaleFactor: 2 })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376')
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(90000)
const r = await p.evaluate(`(() => {
  const s = window.__scene, a = s.getActiveMeshes(), by = {}
  let sub = 0, allSub = 0
  for (const m of s.meshes) if (m.isEnabled()) allSub += (m.subMeshes || []).length
  for (let i = 0; i < a.length; i++) { const m = a.data[i]; const n = (m.subMeshes || []).length; sub += n; const k = m.name.replace(/[0-9]+/g, 'N').replace(/:N.*$/, '').slice(0, 30); by[k] = (by[k] || 0) + n }
  const parents = s.meshes.filter((m) => m.parent).length
  let maxDepth = 0; for (const m of s.meshes) { let d = 0, q = m.parent; while (q) { d++; q = q.parent } maxDepth = Math.max(maxDepth, d) }
  return JSON.stringify({ active: a.length, activeSub: sub, enabledSub: allSub, parents, maxDepth, top: Object.entries(by).sort((x, y) => y[1] - x[1]).slice(0, 10) })
})()`)
console.log(r)
await b.close()
