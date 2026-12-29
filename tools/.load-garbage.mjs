// Who allocates the most during load, garbage included (the load PEAK, not what is retained): sampling heap profile with collected objects kept
import { chromium } from 'playwright'
const city = process.argv[2] ?? 'paris-centre'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] }), p = await b.newPage({ viewport: { width: 390, height: 844 } })
const cdp = await p.context().newCDPSession(p)
await cdp.send('HeapProfiler.enable')
await cdp.send('HeapProfiler.startSampling', { samplingInterval: 65536, includeObjectsCollectedByMajorGC: true, includeObjectsCollectedByMinorGC: true })
await p.goto(`http://localhost:${process.env.PORT ?? 5200}/dash.html?city=${city}&tier=ultra`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 400000 })
const { profile } = await cdp.send('HeapProfiler.stopSampling')
const by = new Map()
const walk = (n) => { const self = n.selfSize ?? 0; if (self) { const f = n.callFrame, k = `${f.functionName || '(anon)'} ${f.url.replace(/.*\/(src|node_modules)\//, '$1/').replace(/\?.*/, '')}:${f.lineNumber + 1}`; by.set(k, (by.get(k) ?? 0) + self) } for (const c of n.children) walk(c) }
walk(profile.head)
let tot = 0; for (const v of by.values()) tot += v
console.log(`allocated during load (incl. garbage) ~${Math.round(tot / 1048576)} MB`)
for (const [k, v] of [...by].sort((a, b) => b[1] - a[1]).slice(0, 18)) console.log(`${(v / 1048576).toFixed(0).padStart(5)} MB  ${k}`)
await b.close()
