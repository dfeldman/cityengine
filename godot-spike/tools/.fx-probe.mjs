import { chromium } from 'playwright'
import { writeFileSync } from 'node:fs'
const ctx = await chromium.launchPersistentContext('/private/tmp/claude-501/fx-probe-profile', { channel: 'chrome', headless: false, viewport: { width: 1200, height: 750 }, args: ['--ignore-gpu-blocklist'] })
const page = ctx.pages()[0] ?? await ctx.newPage()
await page.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8735,2.3290&mode=debug')
await page.waitForFunction('window.gameReady === true', null, { timeout: 300000 })
await page.waitForTimeout(40000)
const r = await page.evaluate(() => {
  const s = window.__scene, fx = new Map(), cls = {}
  for (const m of s.meshes) for (const sm of m.subMeshes ?? []) {
    const e = sm.effect; if (!e) continue
    const v = e._vertexSourceCode ?? e.vertexSourceCode, f = e._fragmentSourceCode ?? e.fragmentSourceCode
    if (!v || !f) continue
    const key = v.length + ':' + f.length + ':' + v.slice(-200) + f.slice(-200)
    const mat = sm.getMaterial?.() ?? m.material, c = mat?.getClassName?.() ?? '?'
    let r = fx.get(key); if (!r) { r = { v, f, cls: c, name: mat?.name, n: 0, tris: 0 }; fx.set(key, r) }
    r.n++; r.tris += (sm.indexCount / 3) * Math.max(1, m.thinInstanceCount || 1)
  }
  const out = [...fx.values()].sort((a, b) => b.tris - a.tris)
  for (const x of out) cls[x.cls] = (cls[x.cls] ?? 0) + 1
  return { n: out.length, cls, list: out.map((x) => ({ cls: x.cls, name: x.name, n: x.n, tris: Math.round(x.tris), vl: x.v.length, fl: x.f.length, ubo: /uniform\s+\w+\s*\{/.test(x.v + x.f), v: x.v, f: x.f })) }
})
writeFileSync('/private/tmp/claude-501/s/252194635435/scratchpad/fx/probe.json', JSON.stringify(r))
console.log(r.n, 'effects', JSON.stringify(r.cls))
for (const x of r.list.slice(0, 40)) console.log(x.cls, x.name, x.n, x.tris, x.vl, x.fl, x.ubo ? 'UBO' : '')
await ctx.close()
