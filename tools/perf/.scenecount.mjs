import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 960, height: 600 } })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376')
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(Number(process.argv[2] || 60000))
const r = await p.evaluate(`new Promise((done) => {
  const s = window.__scene, e = s.getEngine()
  let draws = 0; const de = e.drawElementsType, da = e.drawArraysType
  e.drawElementsType = function (...a) { draws++; return de.apply(this, a) }
  e.drawArraysType = function (...a) { draws++; return da.apply(this, a) }
  let frames = 0
  const rtDraws = {}; let cur = null
  const rts = [...s.customRenderTargets, ...(s.activeCamera?.customRenderTargets || [])]
  for (const l of s.lights) { const g = l.getShadowGenerator && l.getShadowGenerator(); if (g) rts.push(g.getShadowMap()) }
  for (const rt of rts) if (rt) { rt.onBeforeRenderObservable.add(() => { cur = rt.name }); rt.onAfterRenderObservable.add(() => { cur = null }) }
  const de2 = e.drawElementsType; e.drawElementsType = function (...a) { const k = cur || 'main'; rtDraws[k] = (rtDraws[k] || 0) + 1; return de2.apply(this, a) }
  const ob = s.onAfterRenderObservable.add(() => { frames++ })
  setTimeout(() => {
    s.onAfterRenderObservable.remove(ob)
    const m = s.meshes
    const en = m.filter((x) => x.isEnabled() && x.isVisible)
    const byName = {}
    for (const x of en) { const k = (x.name || "?").replace(/[0-9]+/g, "N").slice(0, 40); byName[k] = (byName[k] || 0) + 1 }
    const act = s.getActiveMeshes().length
    const actByName = {}
    s.getActiveMeshes().forEach((x) => { const k = (x.name || '?').replace(/[-_ :#0-9.,]+.*$/, '').slice(0, 24); actByName[k] = (actByName[k] || 0) + 1 })
    done(JSON.stringify({ meshes: m.length, enabledVisible: en.length, frozenWM: m.filter((x) => x.isWorldMatrixFrozen).length, alwaysActive: m.filter((x) => x.alwaysSelectAsActiveMesh).length,
      instancesTotal: m.filter((x) => x.getClassName && x.getClassName() === 'InstancedMesh').length, active: act, drawsPerFrame: Math.round(draws / Math.max(1, frames)), frames,
      topEnabled: Object.entries(byName).sort((a, b) => b[1] - a[1]).slice(0, 14), topActive: Object.entries(actByName).sort((a, b) => b[1] - a[1]).slice(0, 14),
      rtDraws: Object.fromEntries(Object.entries(rtDraws).map(([k, v]) => [k, Math.round(v / Math.max(1, frames))])), rtInfo: rts.filter(Boolean).map((rt) => [rt.name, rt.renderList ? rt.renderList.length : -1, rt.refreshRate, rt.getSize ? JSON.stringify(rt.getSize()) : '']), ground: (() => { const g = m.filter((x) => /^ground:(occluder|distant)/.test(x.name)); return { n: g.length, frozen: g.filter((x) => x.isWorldMatrixFrozen).length, enabled: g.filter((x) => x.isEnabled()).length, pickable: g.filter((x) => x.isPickable).length, noSync: g.filter((x) => x.doNotSyncBoundingInfo).length, active: s.getActiveMeshes().data.slice(0, s.getActiveMeshes().length).filter((x) => /^ground:(occluder|distant)/.test(x.name)).length } })(), renderTargets: s.customRenderTargets.length + (s.activeCamera?.customRenderTargets?.length || 0), cameras: s.activeCameras?.length }))
  }, 5000)
})`)
console.log(r)
await b.close()
