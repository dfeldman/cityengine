import { chromium } from 'playwright'
import { createWriteStream } from 'node:fs'
const dir = '/private/tmp/claude-501/s/017284026248/scratchpad/'
const P = [[48.8584, 2.2945], [48.8738, 2.2950], [48.8606, 2.3376], [48.8530, 2.3499], [48.8462, 2.3371], [48.8867, 2.3431], [48.8417, 2.3218], [48.8656, 2.3212]]
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--js-flags=--expose-gc'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&tier=ultra')
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
await p.waitForTimeout(8000)
const cdp = await p.context().newCDPSession(p)
await cdp.send('HeapProfiler.enable')
const snap = async (name) => {
  const ws = createWriteStream(dir + name)
  const h = (e) => ws.write(e.chunk)
  cdp.on('HeapProfiler.addHeapSnapshotChunk', h)
  await cdp.send('HeapProfiler.collectGarbage')
  await cdp.send('HeapProfiler.takeHeapSnapshot', { reportProgress: false })
  cdp.off('HeapProfiler.addHeapSnapshotChunk', h)
  await new Promise((r) => ws.end(r))
}
await snap('j0.heapsnapshot')
for (const [la, lo] of P) { await p.evaluate(`window.__jump(${la}, ${lo})`); await p.waitForTimeout(20000) }
// and back to the start, so the same tiles are in as at j0
await p.evaluate(`window.__jump(48.8566, 2.3522)`); await p.waitForTimeout(25000)
await snap('j1.heapsnapshot')
await b.close()
