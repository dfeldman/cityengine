import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:5200/dash.html?city=${process.argv[2] ?? 'paris-centre'}&tier=ultra`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
await p.waitForTimeout(8000)
console.log(await p.evaluate(`(() => {
  const s = window.__scene, by = {}
  const add = (k, n) => { by[k] = (by[k] || 0) + n }
  for (const g of s.geometries) {
    for (const k of g.getVerticesDataKinds()) { const vb = g.getVertexBuffer(k); const d = vb && vb._buffer && vb._buffer._data; if (!d) { add('nodata', 0); continue } add((Array.isArray(d) ? 'Array ' : d.constructor.name + ' ') + k, Array.isArray(d) ? d.length * 8 : d.byteLength) }
    const ix = g._indices; if (ix) add(Array.isArray(ix) ? 'Array idx' : ix.constructor.name + ' idx', Array.isArray(ix) ? ix.length * 8 : ix.byteLength)
  }
  return JSON.stringify(Object.fromEntries(Object.entries(by).map(([k, v]) => [k, Math.round(v / 1048576)])))
})()`))
await b.close()
