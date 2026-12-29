/** heap snapshot of a loaded city → retained self size by constructor/type (top 40). node --max-old-space-size=8192 tools/.heapsnap.mjs [city] [query] */
import { chromium } from 'playwright'
import { createWriteStream, readFileSync } from 'node:fs'
const out = '/private/tmp/claude-501/s/017284026248/scratchpad/snap.heapsnapshot'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--js-flags=--expose-gc'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:${process.env.PORT ?? 5200}/dash.html?city=${process.argv[2] ?? 'paris-centre'}&tier=ultra${process.argv[3] ?? ''}`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
await p.waitForTimeout(15000)
const cdp = await p.context().newCDPSession(p)
const ws = createWriteStream(out)
cdp.on('HeapProfiler.addHeapSnapshotChunk', (e) => ws.write(e.chunk))
await cdp.send('HeapProfiler.enable')
await cdp.send('HeapProfiler.collectGarbage')
await cdp.send('HeapProfiler.takeHeapSnapshot', { reportProgress: false })
await new Promise((r) => ws.end(r))
await b.close()
const s = JSON.parse(readFileSync(out, 'utf8'))
const f = s.snapshot.meta.node_fields, NF = f.length, types = s.snapshot.meta.node_types[0]
const iT = f.indexOf('type'), iN = f.indexOf('name'), iS = f.indexOf('self_size')
const by = new Map(); let total = 0
for (let i = 0; i < s.nodes.length; i += NF) {
  const t = types[s.nodes[i + iT]], sz = s.nodes[i + iS]; total += sz
  const k = t === 'object' || t === 'closure' ? `${t}:${s.strings[s.nodes[i + iN]]}` : t === 'native' ? `native:${s.strings[s.nodes[i + iN]].slice(0, 40)}` : t
  by.set(k, (by.get(k) ?? 0) + sz)
}
console.log(`snapshot self total ${Math.round(total / 1048576)} MB`)
for (const [k, v] of [...by].sort((a, b) => b[1] - a[1]).slice(0, 40)) console.log(`${String((v / 1048576).toFixed(1)).padStart(7)} MB  ${k}`)
