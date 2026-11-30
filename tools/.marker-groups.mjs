// which rendering groups do GTB markers sit in, and are they visible? (:5210)
import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1')
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 400000 })
await p.waitForTimeout(3000)
await p.evaluate(() => { window.__gtb.setWanted(2); window.__gtb.ambient.start('vendor') })
await p.waitForTimeout(4000)
console.log(JSON.stringify(await p.evaluate(() => {
  const out = {}
  for (const n of window.__scene.transformNodes) {
    if (!/^(police|npc|bike|beacon|rider|croissant)$/.test(n.name)) continue
    const ms = n.getChildMeshes(false)
    const k = n.name; out[k] ??= { n: 0, groups: {} }
    out[k].n++
    for (const m of ms) out[k].groups[m.renderingGroupId] = (out[k].groups[m.renderingGroupId] ?? 0) + 1
  }
  const ground = {}; for (const m of window.__scene.meshes) if (/road|ground|terrain|tile/i.test(m.name)) ground[m.renderingGroupId] = (ground[m.renderingGroupId] ?? 0) + 1
  return { out, ground }
})))
await b.close()
