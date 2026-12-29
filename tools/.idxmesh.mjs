import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&tier=ultra`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
const report = () => p.evaluate(`(() => {
  const s = window.__scene, by = new Map(), seen = new Set()
  for (const m of s.meshes) { const g = m.geometry; if (!g || seen.has(g)) continue; seen.add(g); const ix = g._indices; const n = ix ? (ix.byteLength ?? ix.length * 8) : 0
    let v = 0; for (const k of g.getVerticesDataKinds()) { const d = g.getVertexBuffer(k)?._buffer?._data; if (d) v += d.byteLength ?? d.length * 8 }
    const key = (m.name || '?').replace(/[-_:@ ]?[-\\d.,]+$/g, '').replace(/\\d+/g, '#').slice(0, 28); const a = by.get(key) ?? [0, 0, 0]; a[0] += n; a[1] += v; a[2]++; by.set(key, a) }
  return [...by].sort((x, y) => (y[1][0] + y[1][1]) - (x[1][0] + x[1][1])).slice(0, 12).map(([k, [i, v, c]]) => 'idx ' + (i / 1048576).toFixed(1) + ' vtx ' + (v / 1048576).toFixed(1) + ' MB x' + c + '  ' + k).join('\\n')
})()`)
await p.waitForTimeout(8000)
console.log('== start\n' + await report())
for (const [la, lo] of [[48.8584, 2.2945], [48.8738, 2.2950], [48.8606, 2.3376], [48.8530, 2.3499]]) { await p.evaluate(`window.__jump(${la}, ${lo})`); await p.waitForTimeout(20000) }
console.log('== after 4 jumps\n' + await report())
await b.close()
