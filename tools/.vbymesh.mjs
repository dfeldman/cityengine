import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:${process.env.PORT ?? 5200}/dash.html?city=${process.argv[2] ?? 'paris-centre'}&tier=ultra`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
await p.waitForTimeout(10000)
console.log(await p.evaluate(`(() => {
  const s = window.__scene, by = new Map(), seen = new Set()
  for (const m of s.meshes) {
    const g = m.geometry; if (!g || seen.has(g)) continue; seen.add(g)
    let cpu = 0
    for (const k of g.getVerticesDataKinds()) { const d = g.getVertexBuffer(k)?._buffer?._data; if (d && !seen.has(d)) { seen.add(d); cpu += d.byteLength ?? d.length * 8 } }
    const ix = g._indices; if (ix) cpu += ix.byteLength ?? ix.length * 8
    const key = (m.name || '?').replace(/[-_:@ ]?[-\\d.,]+$/g, '').replace(/\\d+/g, '#').slice(0, 28)
    const a = by.get(key) ?? [0, 0]; a[0] += cpu; a[1]++; by.set(key, a)
  }
  return [...by].sort((x, y) => y[1][0] - x[1][0]).slice(0, 25).map(([k, [c, n]]) => (c / 1048576).toFixed(1).padStart(6) + ' MB x' + n + '  ' + k).join('\\n')
})()`))
await b.close()
