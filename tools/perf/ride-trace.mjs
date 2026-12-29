// Stutter hunt while RIDING (not frozen): holds the pedals, records every frame interval with what changed in the
// scene that frame (meshes, textures, compiled effects, heap), and a Chrome trace of the same seconds; then, for
// each hitch, prints what the main thread was doing (GC, top self-time functions/files) and how much GPU-process work.
//   node tools/perf/ride-trace.mjs --city=paris-centre --at=48.8606,2.3376 [--secs=40] [--watts=300] [--hitch=50] [--q=...]
import { createRequire } from 'node:module'
import { writeFileSync } from 'node:fs'
const require = createRequire(import.meta.url)
const { chromium } = require('playwright')
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const SECS = Number(arg('secs', '40')), HITCH = Number(arg('hitch', '50'))
// --headful: the owner's real Chrome in a window (vsync, the display's DPR) on the trainer's hands-off ride (mode=debug)
const HEADFUL = process.argv.includes('--headful')
const browser = HEADFUL
  ? await chromium.launchPersistentContext('/private/tmp/claude-501/perf-chrome-profile', { channel: 'chrome', headless: false, viewport: null,
    args: ['--ignore-gpu-blocklist', '--enable-precise-memory-info', '--window-size=1440,990', '--window-position=0,0', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows'] })
  : await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--enable-precise-memory-info'] })
const page = HEADFUL ? browser.pages()[0] ?? await browser.newPage() : await browser.newPage({ viewport: { width: 1440, height: 900 }, deviceScaleFactor: 2 })
const errs = []
page.on('pageerror', (e) => errs.push(String(e).slice(0, 160)))
if (HEADFUL) await browser.addInitScript(() => { if (!sessionStorage.getItem('abCleared')) { sessionStorage.setItem('abCleared', '1'); for (const k of Object.keys(localStorage)) if (k.startsWith('cycledash.')) localStorage.removeItem(k) } })
await page.goto(`${arg('url', 'http://localhost:5200')}/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8606,2.3376')}${HEADFUL ? '&mode=debug' : ''}${arg('q') ? '&' + arg('q') : ''}`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 240_000 })
await page.waitForTimeout(Number(arg('settle', '15000')))
if (!HEADFUL) { await page.mouse.click(720, 450).catch(() => {})
for (let i = 0; i < Math.round(Number(arg('watts', '300')) / 60); i++) await page.keyboard.press('Shift+ArrowUp') }
await page.waitForTimeout(3000)
const cdp = await (HEADFUL ? browser : page.context()).newCDPSession(page)
const events = []
cdp.on('Tracing.dataCollected', (d) => { for (const e of d.value) events.push(e) })
const traceDone = new Promise((r) => cdp.once('Tracing.tracingComplete', r))
await cdp.send('Tracing.start', { transferMode: 'ReportEvents', traceConfig: { includedCategories: ['devtools.timeline', 'v8', 'v8.execute', 'disabled-by-default-devtools.timeline', 'disabled-by-default-devtools.timeline.frame', 'disabled-by-default-v8.cpu_profiler', 'gpu', 'disabled-by-default-v8.gc'] } })
const rec = await page.evaluate(`new Promise((done) => {
  const s = window.__scene, e = s.getEngine()
  const out = []
  let last = performance.now(), t0 = last
  const fx = () => e._compiledEffects ? Object.keys(e._compiledEffects).length : -1
  let pm = s.meshes.length, pt = s.textures.length, pe = fx(), ph = performance.memory ? performance.memory.usedJSHeapSize : 0, pmat = s.materials.length
  const f = () => {
    const now = performance.now()
    const m = s.meshes.length, t = s.textures.length, x = fx(), h = performance.memory ? performance.memory.usedJSHeapSize : 0, mat = s.materials.length
    out.push([+(now - t0).toFixed(1), +(now - last).toFixed(1), m - pm, t - pt, x - pe, mat - pmat, +((h - ph) / 1e6).toFixed(1)])
    pm = m; pt = t; pe = x; ph = h; pmat = mat; last = now
    now - t0 < ${SECS * 1000} ? requestAnimationFrame(f) : done({ tiles: window.__cityObj ? window.__cityObj.tiles.size + '/' + (window.__cityObj.tiles.size + window.__cityObj.jobs.length) : '?', out, origin: performance.timeOrigin, meshes: m, textures: t, effects: x, materials: mat, heapMB: Math.round(h / 1e6) })
  }
  requestAnimationFrame(f)
})`)
await cdp.send('Tracing.end')
await traceDone
await browser.close()
if (arg('out')) writeFileSync(arg('out'), JSON.stringify({ traceEvents: events }))

const iv = rec.out.map((r) => r[1]).slice(3)
const sorted = iv.slice().sort((a, b) => a - b)
const q = (p) => sorted[Math.floor(sorted.length * p)]
console.log(`frames ${iv.length} in ${SECS}s = ${(iv.length / SECS).toFixed(1)} fps | median ${q(0.5)} p90 ${q(0.9)} p99 ${q(0.99)} max ${sorted.at(-1)} ms`)
console.log(`hitches >${HITCH}ms: ${iv.filter((v) => v > HITCH).length}, >100ms: ${iv.filter((v) => v > 100).length}, >250ms: ${iv.filter((v) => v > 250).length} | tiles built ${rec.tiles} | end: ${rec.meshes} meshes ${rec.textures} tex ${rec.effects} effects ${rec.materials} mats heap ${rec.heapMB}MB`)

// ---- trace analysis ----
const main = events.find((e) => e.name === 'thread_name' && e.args?.name === 'CrRendererMain')
const pid = main?.pid, tid = main?.tid
const gpuPid = events.find((e) => e.name === 'process_name' && e.args?.name === 'GPU Process')?.pid
const onMain = events.filter((e) => e.pid === pid && e.tid === tid)
// frames on the main thread: the rAF callbacks
const raf = onMain.filter((e) => e.name === 'FireAnimationFrame' && e.ph === 'X').sort((a, b) => a.ts - b.ts)
// profile samples
const nodes = new Map(); const samples = []
// (one profile per thread: the main thread's only; workers are summed separately below)
const prof = events.find((e) => e.name === 'Profile' && e.pid === pid && e.tid === tid)
const chunks = events.filter((e) => e.name === 'ProfileChunk' && e.pid === pid && e.id === prof?.id).sort((a, b) => a.ts - b.ts)
for (const e of chunks) for (const n of (e.args.data.cpuProfile || {}).nodes || []) nodes.set(n.id, n)
let ts = prof?.args?.data?.startTime ?? 0
// worker threads: busy time per thread name
const tname = new Map(events.filter((e) => e.name === 'thread_name' && e.pid === pid).map((e) => [e.tid, e.args.name]))
const busy = new Map()
for (const e of events) if (e.pid === pid && e.tid !== tid && e.ph === 'X' && e.dur && /RunTask|FunctionCall|v8.run|EvaluateScript/.test(e.name)) { const k = tname.get(e.tid) || e.tid; busy.set(k, (busy.get(k) || 0) + e.dur / 1000) }
console.log('other renderer threads busy ms:', [...busy].sort((a, b) => b[1] - a[1]).slice(0, 8).map(([k, v]) => `${k} ${v.toFixed(0)}`).join(' | '), `| worker threads: ${[...tname.values()].filter((n) => /Worker/i.test(n)).length}`)
for (const e of chunks) {
  const c = e.args.data.cpuProfile || {}, d = e.args.data.timeDeltas || []
  for (let i = 0; i < (c.samples || []).length; i++) { ts += d[i]; samples.push([ts, c.samples[i]]) }
}
const nm = (id) => { const n = nodes.get(id); if (!n) return '?'; const cf = n.callFrame; const file = (cf.url || '').replace(/^.*\/(src|node_modules\/\.vite\/deps)\//, '').replace(/\?.*$/, ''); return `${cf.functionName || '(anon)'} ${file}:${cf.lineNumber + 1}` }
const fileOf = (id) => { const n = nodes.get(id); return n ? ((n.callFrame.url || '(native)').replace(/^.*\/(src|node_modules\/\.vite\/deps)\//, '').replace(/\?.*$/, '') || '(native)') : '?' }
const gcNames = /GC|Scavenge|MarkCompact|MinorGC|MajorGC/
const gpuTasks = events.filter((e) => e.pid === gpuPid && e.ph === 'X' && e.dur > 2000)
const sum = (a) => a.reduce((x, y) => x + y, 0)
function window(t0, t1, label) {
  const inMain = onMain.filter((e) => e.ph === 'X' && e.ts >= t0 && e.ts < t1)
  const gc = sum(inMain.filter((e) => gcNames.test(e.name) && e.dur).map((e) => e.dur)) / 1000
  const compile = sum(inMain.filter((e) => /Compile|ParseHTML|v8.compile/.test(e.name) && e.dur).map((e) => e.dur)) / 1000
  const ss = samples.filter(([t]) => t >= t0 && t < t1)
  const byFn = new Map(), byFile = new Map()
  for (let i = 0; i < ss.length; i++) { const dt = ((ss[i + 1]?.[0] ?? ss[i][0] + 200) - ss[i][0]) / 1000; const k = nm(ss[i][1]); byFn.set(k, (byFn.get(k) || 0) + dt); const f = fileOf(ss[i][1]); byFile.set(f, (byFile.get(f) || 0) + dt) }
  const top = (m, n) => [...m].sort((a, b) => b[1] - a[1]).slice(0, n).map(([k, v]) => `${v.toFixed(1)}ms ${k}`)
  const gpu = sum(gpuTasks.filter((e) => e.ts >= t0 && e.ts < t1).map((e) => e.dur)) / 1000
  const gpuLong = gpuTasks.filter((e) => e.ts >= t0 && e.ts < t1 && e.dur > 15000).map((e) => `${e.name} ${(e.dur / 1000).toFixed(0)}ms`).slice(0, 3)
  console.log(`  ${label}: GC ${gc.toFixed(1)}ms, compile ${compile.toFixed(1)}ms, GPU-proc long tasks ${gpu.toFixed(0)}ms ${gpuLong.join(', ')}`)
  console.log(`    fns:   ${top(byFn, Number(arg('n', '6'))).join(' | ')}`)
  console.log(`    files: ${top(byFile, Number(arg('n', '6'))).join(' | ')}`)
}
// main-thread tasks longer than the hitch threshold
const tasks = onMain.filter((e) => e.ph === 'X' && (e.name === 'RunTask' || e.name === 'ThreadControllerImpl::RunTask') && e.dur > HITCH * 1000).sort((a, b) => b.dur - a.dur)
console.log(`main-thread tasks >${HITCH}ms: ${tasks.length}; rAF callbacks ${raf.length}, median rAF ${raf.length ? (raf.map((e) => e.dur).sort((a, b) => a - b)[raf.length >> 1] / 1000).toFixed(1) : '?'}ms`)
const t0 = raf[0]?.ts ?? 0, t1 = raf.at(-1)?.ts ?? 0
{ const top = onMain.filter((e) => e.ph === 'X' && /^(ThreadControllerImpl::)?RunTask$/.test(e.name) && e.ts >= t0 && e.ts < t1); top.sort((a, b) => a.ts - b.ts); let u = 0, end = 0; for (const e of top) { const s0 = Math.max(e.ts, end), s1 = e.ts + e.dur; if (s1 > s0) u += s1 - s0; end = Math.max(end, s1) }; console.log(`main thread busy ${(u / (t1 - t0) * 100).toFixed(0)}% | rAF tasks ${(sum(raf.map((e) => e.dur)) / (t1 - t0) * 100).toFixed(0)}%`) }
window(t0, t1, `WHOLE RUN (${((t1 - t0) / 1e6).toFixed(1)}s)`)
for (const t of tasks.slice(0, Number(arg('top', '8')))) {
  const inner = onMain.filter((e) => e.ph === 'X' && e.ts >= t.ts && e.ts < t.ts + t.dur && e.dur > 5000 && e !== t && !/RunTask/.test(e.name)).sort((a, b) => b.dur - a.dur).slice(0, 4).map((e) => `${e.name}${e.args?.data?.url ? '(' + e.args.data.url.replace(/^.*\//, '') + ')' : ''} ${(e.dur / 1000).toFixed(0)}`)
  window(t.ts, t.ts + t.dur, `task ${(t.dur / 1000).toFixed(0)}ms @${((t.ts - t0) / 1e6).toFixed(1)}s [${inner.join(', ')}]`)
}
// scene changes on hitch frames vs all frames
const hit = rec.out.filter((r) => r[1] > HITCH)
const fmt = (rs) => `meshes+${sum(rs.map((r) => Math.max(0, r[2])))} tex+${sum(rs.map((r) => Math.max(0, r[3])))} effects+${sum(rs.map((r) => Math.max(0, r[4])))} mats+${sum(rs.map((r) => Math.max(0, r[5])))}`
console.log(`hitch frames (${hit.length}): ${fmt(hit)} | all frames: ${fmt(rec.out)}`)
console.log('hitch list (t s, ms, dMesh, dTex, dFx, dMat, dHeapMB):', hit.slice(0, 30).map((r) => `[${(r[0] / 1000).toFixed(1)} ${r[1]} ${r[2]} ${r[3]} ${r[4]} ${r[5]} ${r[6]}]`).join(' '))
if (errs.length) console.log('page errors:', errs.slice(0, 3))
