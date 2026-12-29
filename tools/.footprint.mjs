// Physical footprint (what iOS jetsam counts) of the page's web/renderer process, in WebKit or Chromium, at first frame and after settling
// usage: node tools/.footprint.mjs webkit|chromium [city] [query]
import { webkit, chromium } from 'playwright'
import { execSync } from 'node:child_process'
const [engine = 'webkit', city = 'paris-centre', q = ''] = process.argv.slice(2)
const pat = engine === 'webkit' ? 'WebContent|WebKitWebProcess' : 'Chromium Helper \\(Renderer\\)|chrome.*--type=renderer'
const before = new Set(execSync(`pgrep -f "${pat}" || true`).toString().split('\n').filter(Boolean))
const b = await (engine === 'webkit' ? webkit : chromium).launch(engine === 'chromium' ? { args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] } : {})
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
const errs = []; p.on('pageerror', (e) => errs.push(String(e).slice(0, 160)))
const t0 = Date.now()
await p.goto(`http://localhost:${process.env.PORT ?? 5200}/dash.html?city=${city}&tier=ultra${q}`)
const fp = (label) => {
  const pids = execSync(`pgrep -f "${pat}" || true`).toString().split('\n').filter((x) => x && !before.has(x))
  for (const pid of pids) {
    try {
      const out = execSync(`footprint -p ${pid} 2>/dev/null | grep -E "phys_footprint:|phys_footprint_peak" | head -2`).toString().replace(/\s+/g, ' ').trim()
      if (out) console.log(`${label.padEnd(12)} pid ${pid}: ${out}`)
    } catch {}
  }
}
let ok = true
try { await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 600000 }) } catch { ok = false }
console.log(`${engine}: first frame ${ok ? Math.round((Date.now() - t0) / 1000) + ' s' : 'NEVER'}; page errors ${errs.length}${errs[0] ? ' — ' + errs[0] : ''}`)
fp('first frame')
for (const t of (process.env.WAITS ?? '15').split(',').map(Number)) { await p.waitForTimeout(t * 1000); fp(`+${t} s`) }
if (process.env.PRESSURE) { execSync('notifyutil -p org.WebKit.lowMemory'); await p.waitForTimeout(8000); fp('pressure+8s'); execSync('notifyutil -p org.WebKit.lowMemory'); await p.waitForTimeout(8000); fp('pressure2+8s') }
if (engine === 'webkit') {
  const g = execSync(`pgrep -f "com.apple.WebKit.GPU|WebKit.GPU" || true`).toString().split('\n').filter(Boolean)
  for (const pid of g) { const o = execSync(`footprint -p ${pid} 2>/dev/null | grep -E "Footprint:" | head -1`).toString().trim(); if (o) console.log('GPU process: ' + o) }
}
if (process.env.DETAIL) {
  const pids = execSync(`pgrep -f "${pat}" || true`).toString().split('\n').filter((x) => x && !before.has(x))
  for (const pid of pids) console.log(execSync(`footprint -p ${pid} 2>/dev/null | head -40`).toString())
}
await b.close()
