import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376' + (process.argv[3] ? '&' + process.argv[3] : ''))
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(Number(process.argv[2] || 60000))
const r = await p.evaluate(`new Promise((done) => {
  const s = window.__scene, cam = s.activeCamera
  const rt = cam.customRenderTargets.find((t) => t.name === 'gBuffer')
  const by = {}, main = {}; let n = 0, fr = 0; s.onAfterRenderObservable.add(() => fr++)
  const nm = (sm) => (sm.getMesh().name || '?').replace(/[0-9]+/g, 'N').replace(/:N.*$/, '').slice(0, 32)
  const f = rt.customRenderFunction
  rt.customRenderFunction = (o, a, t, d) => { n++; for (const [L, tag] of [[o, 'o'], [a, 'a'], [t, 't']]) for (let i = 0; i < L.length; i++) { const k = tag + ' ' + nm(L.data[i]); by[k] = (by[k] || 0) + 1 } ; f(o, a, t, d) }
  setTimeout(() => { rt.customRenderFunction = f; const tot = Object.values(by).reduce((a, b) => a + b, 0); done(JSON.stringify({ calls: n, frames: fr, perFrame: Math.round(tot / fr), top: Object.entries(by).map(([k, v]) => [k, Math.round(v / fr)]).sort((a, b) => b[1] - a[1]).slice(0, 25) })) }, 3000)
})`)
console.log(r)
await b.close()
