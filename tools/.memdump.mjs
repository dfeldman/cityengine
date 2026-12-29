// Chrome memory-infra dump of the renderer: native memory by allocator (partition_alloc, blink_gc, v8, malloc, skia, canvas, gpu, …)
import { chromium } from 'playwright'
const [city = 'paris-centre', q = ''] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--js-flags=--expose-gc', '--enable-memory-infra'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:${process.env.PORT ?? 5200}/dash.html?city=${city}&tier=ultra${q}`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 600000 })
await p.waitForTimeout(15000)
await p.evaluate('gc(); gc()')
const cdp = await b.newBrowserCDPSession()
const events = []
cdp.on('Tracing.dataCollected', (e) => events.push(...e.value))
const done = new Promise((r) => cdp.once('Tracing.tracingComplete', r))
await cdp.send('Tracing.start', { traceConfig: { includedCategories: ['disabled-by-default-memory-infra'], memoryDumpConfig: { triggers: [] } }, transferMode: 'ReportEvents' })
await cdp.send('Tracing.requestMemoryDump', { deterministic: true, levelOfDetail: 'detailed' })
await cdp.send('Tracing.end'); await done
const names = new Map(events.filter((e) => e.ph === 'M' && e.name === 'process_name').map((e) => [e.pid, e.args.name]))
for (const e of events.filter((e) => e.ph === 'v' && e.args?.dumps?.allocators)) {
  const who = names.get(e.pid) ?? e.pid
  if (!(process.env.PROC ? new RegExp(process.env.PROC) : /Renderer|GPU/i).test(String(who))) continue
  const a = e.args.dumps.allocators, top = []
  for (const [k, v] of Object.entries(a)) {
    const depth = k.split('/').length
    if (depth > (process.env.DEPTH ? Number(process.env.DEPTH) : 2) && !(process.env.ONLY && k.startsWith(process.env.ONLY))) continue
    const sz = parseInt(v.attrs?.effective_size?.value ?? v.attrs?.size?.value ?? '0', 16)
    if (sz > 4 * 1048576) top.push([k, sz])
  }
  top.sort((x, y) => y[1] - x[1])
  console.log(`== ${who}`)
  for (const [k, s] of top.slice(0, 22)) console.log(`${(s / 1048576).toFixed(0).padStart(6)} MB  ${k}`)
}
await b.close()
