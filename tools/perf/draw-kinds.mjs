// main-view draws per frame grouped by mesh kind (name with numbers stripped) and material, with mean indices per draw
import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 1440, height: 900 } })
await p.goto(`http://localhost:5200/dash.html?city=${process.argv[4] || 'paris-centre'}&at=${process.argv[3] || '48.8606,2.3376'}`)
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(Number(process.argv[2] || 150000))
const r = await p.evaluate(`new Promise((done) => {
  const s = window.__scene, e = s.getEngine()
  const proto = Object.getPrototypeOf(s.meshes.find((m) => m.getClassName() === 'Mesh'))
  let curMesh = null, inRT = 0, frames = 0
  const rts = [...s.customRenderTargets, ...(s.activeCamera?.customRenderTargets || [])]
  for (const l of s.lights) { const g = l.getShadowGenerator && l.getShadowGenerator(); if (g) rts.push(g.getShadowMap()) }
  for (const rt of rts) if (rt) { rt.onBeforeRenderObservable.add(() => inRT++); rt.onAfterRenderObservable.add(() => inRT--) }
  const orig = proto.render; proto.render = function (sm, ...a) { curMesh = this; const r = orig.call(this, sm, ...a); curMesh = null; return r }
  const kinds = {}
  const de = e.drawElementsType; e.drawElementsType = function (fill, start, count, inst) {
    if (!inRT) { const m = curMesh; const k = m ? (m.name || '?').replace(/[-0-9.,]+/g, '#').slice(0, 34) + ' | ' + (m.material?.name || '-').replace(/[-0-9.,]+/g, '#').slice(0, 20) : '(no mesh)'
      const o = kinds[k] || (kinds[k] = { d: 0, i: 0, inst: 0 }); o.d++; o.i += count; o.inst += inst || 1 }
    return de.apply(this, arguments) }
  const ob = s.onAfterRenderObservable.add(() => frames++)
  setTimeout(() => {
    s.onAfterRenderObservable.remove(ob)
    const rows = Object.entries(kinds).map(([k, o]) => [k, +(o.d / frames).toFixed(1), Math.round(o.i / o.d), +(o.inst / o.d).toFixed(1)]).sort((a, b) => b[1] - a[1])
    const tot = rows.reduce((a, r) => a + r[1], 0)
    const small = rows.reduce((a, r) => a + (r[2] < 600 ? r[1] : 0), 0)
    const fam = {}; for (const r of rows) { const f = r[0].split(/[:#_ ]/)[0]; fam[f] = (fam[f] || 0) + r[1] }
    done({ frames, main: Math.round(tot), under600idx: Math.round(small), rows: (globalThis.FILTER = '${process.env.FILTER || ''}', rows.filter((r) => r[0].includes(FILTER)).slice(0, 40)), fam: Object.entries(fam).sort((a, b) => b[1] - a[1]).slice(0, 25).map(([k, v]) => k + ' ' + Math.round(v)).join(', ') })
  }, 4000)
})`)
console.log(`frames ${r.frames} main draws ${r.main} (draws <600 indices: ${r.under600idx})\ndraws/frame  idx/draw  inst/draw  kind | material`)
console.log(r.fam)
if (process.env.ROWS) for (const [k, d, i, n] of r.rows) console.log(String(d).padStart(6), String(i).padStart(8), String(n).padStart(6), ' ', k)
await b.close()
