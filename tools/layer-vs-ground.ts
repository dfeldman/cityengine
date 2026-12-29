// Street layers (road / trail / corridor / walks meshes) vs the ground occluder under them, near a spot: city lat lon [R]
// Samples each triangle's inside (not just its vertices) and reports, per mesh, how far the layer sinks under the ground at worst
// (the occluder is 0.6 m under the grass ground, as little as 5 cm at a crest: above the layer, the grass shows through it) and where.
import { chromium } from 'playwright'
import { readFileSync } from 'node:fs'
import { Projection } from '../src/city/geo.ts'
const [city, la, lo, R] = [process.argv[2], +process.argv[3], +process.argv[4], +(process.argv[5] ?? 120)]
const { origin } = JSON.parse(readFileSync(`public/cities/${city}/v3/index.json`, 'utf8'))
const q = new Projection(origin).toLocal({ lat: la, lon: lo })
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: { width: 800, height: 450 } })
// (tsx names the arrow functions inside evaluate with a helper the page lacks)
await page.addInitScript('window.__name = (f) => f')
await page.goto(`http://localhost:5200/dash.html?city=${city}&at=${la},${lo}&freeze=1&dev=1`)
await page.waitForFunction('window.riderReady === true', null, { timeout: 180_000 })
await page.waitForFunction('window.__cityIdle && window.__cityIdle()', null, { timeout: 90_000 }).catch(() => {})
const out = await page.evaluate(([x0, z0, R, USE_RAY, ONLY]) => {
  const tr = (window as any).__city.terrain, sc = (window as any).__scene, res: string[] = []
  // the occluder's own height (render/city.ts groundOccluder `occ`: the grass ground, sunk 0.6 m, less at a crest)
  const g = (x: number, z: number): number => tr.grassHeightAt(x, z)
  const model = (x: number, z: number): number => {
    const h = g(x, z), mean = (g(x + 8, z) + g(x - 8, z) + g(x, z + 8) + g(x, z - 8)) / 4
    return h - Math.max(0.05, 0.6 - Math.max(0, h - mean) * 4)
  }
  // …or the occluder mesh itself, by a ray down onto the copy in the areas' group (OCC=ray; slow on big meshes)
  const ray0 = sc.activeCamera.getForwardRay(), V = sc.activeCamera.position.constructor
  const actual = (x: number, z: number): number => {
    const r = new ray0.constructor(new V(x, 2000, z), new V(0, -1, 0), 4000)
    const hit = sc.pickWithRay(r, (m: any) => m.name.startsWith('ground:occluder:1:'))
    return hit?.hit ? hit.pickedPoint.y : -Infinity
  }
  const occ = USE_RAY ? actual : model
  for (const m of sc.meshes) {
    if (!new RegExp(ONLY).test(m.name) || !m.isEnabled()) continue
    const P = m.getVerticesData('position'), I = m.getIndices()
    if (!P || !I) continue
    const oy = m.position.y
    let worst = 0, wx = 0, wz = 0, over = 0, n = 0, vworst = 0
    for (let t = 0; t < I.length; t += 3) {
      const a = I[t] * 3, b = I[t + 1] * 3, c = I[t + 2] * 3
      const cx = (P[a] + P[b] + P[c]) / 3, cz = (P[a + 2] + P[b + 2] + P[c + 2]) / 3
      if (Math.hypot(cx - x0, cz - z0) > R) continue
      for (const v of [a, b, c]) vworst = Math.max(vworst, occ(P[v], P[v + 2]) - P[v + 1] - oy)
      for (const [u, w] of [[1 / 3, 1 / 3], [0.5, 0.5], [0.5, 0], [0, 0.5], [0.25, 0.25], [0.6, 0.2], [0.2, 0.6]]) {
        const x = P[a] + (P[b] - P[a]) * u + (P[c] - P[a]) * w, z = P[a + 2] + (P[b + 2] - P[a + 2]) * u + (P[c + 2] - P[a + 2]) * w
        const y = P[a + 1] + (P[b + 1] - P[a + 1]) * u + (P[c + 1] - P[a + 1]) * w + oy
        const d = occ(x, z) - y
        n++
        if (d > 0) over++
        if (d > worst) { worst = d; wx = x; wz = z }
      }
    }
    if (n) res.push(`${m.name}@g${m.renderingGroupId} samples ${n} underOcc ${over} worst ${worst.toFixed(2)} at (${wx.toFixed(0)},${wz.toFixed(0)}) vertexWorst ${vworst.toFixed(2)}`)
  }
  return res.join('\n')
}, [q.x, q.z, R, process.env.OCC === 'ray', process.env.ONLY ?? '^(road|trail|corridor|walks|markings)'] as const)
console.log(out)
await browser.close()
