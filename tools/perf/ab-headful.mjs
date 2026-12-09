// Headful A/B frame-rate experiments in real Chrome (vsync on, the Retina display's own DPR), while RIDING.
// One page load, then phases toggled at runtime and cycled A,B,C,A,B,C… so the machine's drift spreads over all.
//   node tools/perf/ab-headful.mjs --phases=tools/perf/phases/basic.mjs [--city=paris-centre --at=48.8606,2.3376]
//     [--q=without=crowd] [--settle=40] [--secs=6] [--reps=3] [--watts=300] [--novsync] [--headless] [--w=1440 --h=900]
// A phases file exports `phases`: [{ name, on: 'js run in the page to switch it on', off: 'js to undo' }]. The js
// sees `s` (scene), `e` (engine), `W` (window) and a `hide(re)` / `unhide()` helper for meshes by name.
// Reports per phase: fps, frame interval p50/p95/p99, render-loop JS ms (p50), GPU ms (timer query, p50), draws.
import { createRequire } from 'node:module'
import { resolve } from 'node:path'
import { mkdirSync, readFileSync } from 'node:fs'
const require = createRequire(import.meta.url)
const { chromium } = require('playwright')
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const flag = (n) => process.argv.includes(`--${n}`)
const W = Number(arg('w', '1440')), H = Number(arg('h', '900'))
const { phases } = arg('phases') ? await import(resolve(arg('phases'))) : { phases: [{ name: 'base', on: '', off: '' }] }
const profile = resolve(arg('profile', '/private/tmp/claude-501/perf-chrome-profile'))
mkdirSync(profile, { recursive: true })
const args = ['--ignore-gpu-blocklist', '--enable-precise-memory-info', `--window-size=${W},${H + 90}`, '--window-position=0,0',
  '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows']
if (flag('novsync')) args.push('--disable-gpu-vsync', '--disable-frame-rate-limit')
const ctx = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: flag('headless'), viewport: null, args })
const page = ctx.pages()[0] ?? await ctx.newPage()
// keep the test window frontmost (macOS throttles background/occluded apps): by the browser's own pid, so the owner's
// everyday Chrome (same app bundle) is never the one raised
const { execFileSync } = await import('node:child_process')
const front = async () => {
  await page.bringToFront().catch(() => {})
  try {
    const pid = execFileSync('pgrep', ['-f', `user-data-dir=${profile}`]).toString().split('\n').filter(Boolean)
      .find((p) => !execFileSync('ps', ['-o', 'command=', '-p', p]).toString().includes('--type='))
    if (pid) execFileSync('osascript', ['-e', `tell application "System Events" to set frontmost of (first process whose unix id is ${pid}) to true`], { timeout: 5000 })
    // tally windows measured while something else was in front or the screen was locked
    const fr = execFileSync('osascript', ['-e', 'tell application "System Events" to get unix id of (first process whose frontmost is true)'], { timeout: 5000 }).toString().trim()
    const locked = execFileSync('sh', ['-c', 'ioreg -n Root -d1 -a | grep -c CGSSessionScreenIsLocked || true']).toString().trim() !== '0'
    front.n = (front.n ?? 0) + 1
    if (fr !== pid || locked) { front.bad = (front.bad ?? 0) + 1; front.what = locked ? 'screen locked' : `pid ${fr} in front` }
  } catch (e) { if (!front.warned) { front.warned = true; console.log('could not raise the window:', String(e).slice(0, 120)) } }
}
const errs = []
page.on('pageerror', (e) => errs.push(String(e).slice(0, 160)))
const url = `${arg('url', 'http://localhost:5200')}/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8606,2.3376')}${flag('keys') ? '' : '&mode=debug'}${arg('q') ? '&' + arg('q') : ''}`
const t0 = Date.now()
await front()
// a clean slate: the crash guard (ui/crashguard.ts) reads a killed test browser as a crash and steps quality down to
// Medium for the next load, and saved settings would override the tier; `--keepsettings` keeps them
if (!flag('keepsettings')) await ctx.addInitScript(() => { if (!sessionStorage.getItem('abCleared')) { sessionStorage.setItem('abCleared', '1'); for (const k of Object.keys(localStorage)) if (k.startsWith('cycledash.')) localStorage.removeItem(k) } })
await page.goto(url)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300_000 })
const loadS = ((Date.now() - t0) / 1000).toFixed(0)
// mode=debug is the trainer's hands-off ride at a steady 180 W (tools/trainer-soak.ts); --keys pedals by keyboard instead
if (flag('keys')) {
  await page.mouse.click(W / 2, H / 2).catch(() => {})
  for (let i = 0; i < Math.round(Number(arg('watts', '300')) / 60); i++) await page.keyboard.press('Shift+ArrowUp')
} else if (!url.includes('freeze=1')) await page.waitForFunction('window.riderReady === true', null, { timeout: 120_000 }).catch(() => console.log('riderReady never came'))
await page.waitForTimeout(Number(arg('settle', '40')) * 1000)
const info = await page.evaluate(() => {
  const st = JSON.parse(localStorage.getItem('cycledash.settings') ?? '{}')
  const s = window.__scene, e = s.getEngine()
  const c = window.__cityObj
  return { quality: st.quality ?? 'auto', reducedBy: localStorage.getItem('cycledash.reducedBy'), px: e.getRenderWidth() + 'x' + e.getRenderHeight(), dpr: devicePixelRatio, hw: e.getHardwareScalingLevel(), meshes: s.meshes.length,
    tiles: c ? c.tiles.size + '/' + (c.tiles.size + (c.jobs?.length ?? 0)) : '?', renderer: (() => { const g = e._gl, d = g.getExtension('WEBGL_debug_renderer_info'); return d ? g.getParameter(d.UNMASKED_RENDERER_WEBGL) : '?' })() }
})
console.log(`load ${loadS}s | ${JSON.stringify(info)} | ${url}`)
const evalArg = (n) => arg(n + 'file') ? readFileSync(arg(n + 'file'), 'utf8') : arg(n)
if (evalArg('eval')) console.log('eval:', JSON.stringify(await page.evaluate(`(() => { const s = window.__scene, e = s.getEngine(); return (${evalArg('eval')}
) })()`)))
// helpers + GPU timer installed once
await page.evaluate(async () => {
  const s = window.__scene, e = s.getEngine()
  const hidden = []
  window.__ab = {
    hide: (re) => { for (const m of s.meshes) if (re.test(m.name) && m.isEnabled(false)) { m.setEnabled(false); hidden.push(m) } },
    unhide: () => { for (const m of hidden.splice(0)) m.setEnabled(true) },
  }
  // GPU time: one EXT_disjoint_timer_query_webgl2 query around each frame
  const gl = e._gl, ext = gl.getExtension('EXT_disjoint_timer_query_webgl2')
  const pend = [], gpu = []
  window.__abGpu = gpu
  if (ext) {
    let q = null
    s.onBeforeAnimationsObservable.add(() => { if (!q) { q = gl.createQuery(); gl.beginQuery(ext.TIME_ELAPSED_EXT, q) } })
    s.onAfterRenderObservable.add(() => { if (q) { gl.endQuery(ext.TIME_ELAPSED_EXT); pend.push(q); q = null }
      while (pend.length && gl.getQueryParameter(pend[0], gl.QUERY_RESULT_AVAILABLE)) { const p = pend.shift(); if (!gl.getParameter(ext.GPU_DISJOINT_EXT)) gpu.push(gl.getQueryParameter(p, gl.QUERY_RESULT) / 1e6); gl.deleteQuery(p) } })
  }
  // render-loop JS time
  const loops = e._activeRenderLoops, loopMs = []
  window.__abLoop = loopMs
  for (let i = 0; i < loops.length; i++) { const fn = loops[i]; loops[i] = () => { const t = performance.now(); fn(); loopMs.push(performance.now() - t) } }
})
// `--cpuprof=8`: a CPU profile of that many seconds before the phases, top self-time functions and files
if (Number(arg('cpuprof', '0')) > 0) {
  const cdp = await ctx.newCDPSession(page)
  await cdp.send('Profiler.enable'); await cdp.send('Profiler.setSamplingInterval', { interval: 200 })
  await front()
  await cdp.send('Profiler.start')
  await page.waitForTimeout(Number(arg('cpuprof')) * 1000)
  const { profile: pr } = await cdp.send('Profiler.stop')
  const byId = new Map(pr.nodes.map((n) => [n.id, n])), self = new Map()
  const dt = pr.timeDeltas; let tot = 0
  pr.samples.forEach((id, i) => { const n = byId.get(id); const d = (dt[i + 1] ?? 0) / 1000; tot += d; const cf = n.callFrame
    const k = `${cf.functionName || '(anon)'} ${(cf.url.split('/').pop() || '').replace(/\?.*/, '')}:${cf.lineNumber + 1}`; self.set(k, (self.get(k) ?? 0) + d) })
  const file = new Map(); for (const [k, v] of self) { const f = k.split(' ').pop().replace(/:\d+$/, ''); file.set(f, (file.get(f) ?? 0) + v) }
  // inclusive by function (each function counted once per sample)
  const parent = new Map(); for (const n of pr.nodes) for (const c of n.children ?? []) parent.set(c, n.id)
  const incl = new Map()
  pr.samples.forEach((id, i) => { const d = (dt[i + 1] ?? 0) / 1000; const seen = new Set(); for (let x = id; x !== undefined; x = parent.get(x)) { const cf = byId.get(x).callFrame
    const k = `${cf.functionName || '(anon)'} ${(cf.url.split('/').pop() || '').replace(/\?.*/, '')}:${cf.lineNumber + 1}`; if (!seen.has(k)) { seen.add(k); incl.set(k, (incl.get(k) ?? 0) + d) } } })
  const top = (m, n) => [...m].sort((a, b) => b[1] - a[1]).slice(0, n).map(([k, v]) => `  ${(v / tot * 100).toFixed(1).padStart(5)}% ${k}`).join('\n')
  console.log(`CPU profile ${(tot / 1000).toFixed(1)} s\nself by file:\n${top(file, 15)}\nself by function:\n${top(self, 30)}\ninclusive:\n${top(incl, Number(arg('incl', '45')))}`)
  // `--lines=drive,mayEnter`: per source line inside those functions (self samples, from V8's positionTicks), % of all samples
  if (arg('lines')) {
    const want = arg('lines').split(','), nsamp = pr.samples.length, lines = new Map()
    for (const n of pr.nodes) {
      const cf = n.callFrame
      if (!want.includes(cf.functionName) || !n.positionTicks) continue
      for (const t of n.positionTicks) { const k = `${cf.functionName} ${(cf.url.split('/').pop() || '').replace(/\?.*/, '')}:${t.line}`; lines.set(k, (lines.get(k) ?? 0) + t.ticks) }
    }
    console.log(`lines of ${want.join(',')}:\n` + [...lines].sort((a, b) => b[1] - a[1]).slice(0, Number(arg('nlines', '25'))).map(([k, v]) => `  ${(v / nsamp * 100).toFixed(2).padStart(6)}% ${k}`).join('\n'))
  }
  // `--callers=_markAllSubMeshesAsDirty`: the call chains (4 frames above the first match) of the samples under that function
  if (arg('callers')) {
    const want = arg('callers'), chains = new Map()
    const nm = (x) => { const cf = byId.get(x).callFrame; return `${cf.functionName || '(anon)'} ${(cf.url.split('/').pop() || '').replace(/\?.*/, '')}:${cf.lineNumber + 1}` }
    pr.samples.forEach((id, i) => { const d = (dt[i + 1] ?? 0) / 1000; let x = id
      while (x !== undefined && !nm(x).includes(want)) x = parent.get(x)
      if (x === undefined) return
      const up = []; for (let y = parent.get(x); y !== undefined && up.length < Number(arg('depth', '6')); y = parent.get(y)) up.push(nm(y))
      const k = up.join(' < '); chains.set(k, (chains.get(k) ?? 0) + d) })
    console.log(`callers of ${want}:\n${top(chains, 12)}`)
  }
}
// `--heapprof=20`: allocation sampling for that many seconds: MB allocated per function and per file (what the GC has to clear)
if (Number(arg('heapprof', '0')) > 0) {
  const cdp = await ctx.newCDPSession(page)
  await front()
  await cdp.send('HeapProfiler.enable')
  await cdp.send('HeapProfiler.startSampling', { samplingInterval: 16384, includeObjectsCollectedByMajorGC: true, includeObjectsCollectedByMinorGC: true })
  await page.waitForTimeout(Number(arg('heapprof')) * 1000)
  const { profile: hp } = await cdp.send('HeapProfiler.stopSampling')
  const self = new Map(), file = new Map(), incl = new Map(); let tot = 0
  const walk = (n, stack) => { const cf = n.callFrame, k = `${cf.functionName || '(anon)'} ${(cf.url.split('/').pop() || '').replace(/\?.*/, '')}:${cf.lineNumber + 1}`
    tot += n.selfSize; self.set(k, (self.get(k) ?? 0) + n.selfSize); const f = k.split(' ').pop().replace(/:\d+$/, ''); file.set(f, (file.get(f) ?? 0) + n.selfSize)
    const st = new Set(stack); st.add(k); for (const x of st) incl.set(x, (incl.get(x) ?? 0) + n.selfSize)
    for (const c of n.children) walk(c, st) }
  walk(hp.head, new Set())
  // inclusive double counts parents: recompute properly (total self size under each frame)
  incl.clear(); const sub = (n) => { let t = n.selfSize; for (const c of n.children) t += sub(c); const cf = n.callFrame; const k = `${cf.functionName || '(anon)'} ${(cf.url.split('/').pop() || '').replace(/\?.*/, '')}:${cf.lineNumber + 1}`; incl.set(k, Math.max(incl.get(k) ?? 0, t)); return t }; sub(hp.head)
  const S = Number(arg('heapprof'))
  const top = (m, n) => [...m].sort((a, b) => b[1] - a[1]).slice(0, n).map(([k, v]) => `  ${(v / 1e6 / S).toFixed(1).padStart(6)} MB/s ${k}`).join('\n')
  console.log(`allocated ${(tot / 1e6 / S).toFixed(1)} MB/s sampled\nby file:\n${top(file, 15)}\nby function (self):\n${top(self, 25)}\nby function (inclusive, largest subtree):\n${top(incl, 40)}`)
}
const measure = async (secs) => { await front(); return measureIn(secs) }
const measureIn = (secs) => page.evaluate(async (secs) => {
  const s = window.__scene, e = s.getEngine()
  window.__abGpu.length = 0; window.__abLoop.length = 0
  const iv = [], dc = [], am = [], W0 = {}
  let last = performance.now(); const t0 = last
  await new Promise((done) => { const f = () => { const now = performance.now(); iv.push(now - last); last = now; { const c = e._drawCalls ? e._drawCalls.current : 0; dc.push(c - (W0.pc ?? c)); W0.pc = c }; am.push(s.getActiveMeshes().length); now - t0 < secs * 1000 ? requestAnimationFrame(f) : done() }; requestAnimationFrame(f) })
  return { iv: iv.slice(2), gpu: window.__abGpu.slice(), loop: window.__abLoop.slice(), dc, am, heap: performance.memory ? performance.memory.usedJSHeapSize / 1e6 : 0 }
}, secs)
const run = (js) => js ? page.evaluate(`(() => { const s = window.__scene, e = s.getEngine(), W = window, hide = window.__ab.hide, unhide = window.__ab.unhide; ${js} })()`) : null
const f1 = (v) => (Number.isFinite(v) ? v.toFixed(1) : '-').padStart(6)
const q = (a, p) => { if (!a.length) return NaN; const b = a.slice().sort((x, y) => x - y); return b[Math.min(b.length - 1, Math.floor(b.length * p))] }
// `--timeline=240`: windows of `--win` seconds over a long ride: where, fps, worst frame, JS, GPU, draws, tiles
if (Number(arg('timeline', '0')) > 0) {
  const WIN = Number(arg('win', '3')), rows = []
  const tEnd = Date.now() + Number(arg('timeline')) * 1000
  console.log('   t      x      z   fps   p50   max  loopJS   gpu  draws tiles  heap  >100')
  while (Date.now() < tEnd) {
    const m = await measure(WIN)
    const pos = await page.evaluate(() => { const c = window.__scene.activeCamera.globalPosition, o = window.__cityObj; return [Math.round(c.x), Math.round(c.z), o ? o.tiles.size + '+' + (o.jobs?.length ?? 0) : '?'] })
    const fps = m.iv.length / (m.iv.reduce((a, b) => a + b, 0) / 1000)
    rows.push({ fps, loop: q(m.loop, 0.5), gpu: q(m.gpu, 0.5), max: Math.max(...m.iv), h100: m.iv.filter((v) => v > 100).length, lost: m.iv.filter((v) => v > 50).reduce((a, v) => a + v - 33, 0), secs: m.iv.reduce((a, b) => a + b, 0) / 1000, frames: m.iv.length })
    console.log(`${String(Math.round((Date.now() - t0) / 1000)).padStart(4)} ${String(pos[0]).padStart(6)} ${String(pos[1]).padStart(6)} ${f1(fps)} ${f1(q(m.iv, 0.5))} ${f1(Math.max(...m.iv))} ${f1(q(m.loop, 0.5))} ${f1(q(m.gpu, 0.5))} ${String(Math.round(q(m.dc, 0.5))).padStart(6)} ${String(pos[2]).padStart(5)} ${m.heap.toFixed(0).padStart(5)} ${String(m.iv.filter((v) => v > 100).length).padStart(5)}`)
  }
  const all = (k) => rows.map((r) => r[k])
  console.log(`timeline median: fps ${q(all('fps'), 0.5).toFixed(1)} (p10 ${q(all('fps'), 0.1).toFixed(1)}) loopJS ${q(all('loop'), 0.5).toFixed(1)} gpu ${q(all('gpu'), 0.5).toFixed(1)} | windows with a frame >250 ms: ${rows.filter((r) => r.max > 250).length}/${rows.length} | frames >100 ms per minute ${(all('h100').reduce((a, b) => a + b, 0) / (all('secs').reduce((a, b) => a + b, 0) / 60)).toFixed(1)} | overall fps ${(all('frames').reduce((a, b) => a + b, 0) / all('secs').reduce((a, b) => a + b, 0)).toFixed(1)}`)
}
const acc = new Map(phases.map((p) => [p.name, []]))
const SECS = Number(arg('secs', '6')), REPS = Number(arg('timeline', '0')) > 0 ? 0 : Number(arg('reps', '3'))
for (let r = 0; r < REPS; r++) {
  for (const p of phases) {
    await run(p.on)
    await page.waitForTimeout(Number(arg('warm', '1500')))
    const m = await measure(SECS)
    await run(p.off)
    acc.get(p.name).push(m)
    const fps = m.iv.length / (m.iv.reduce((a, b) => a + b, 0) / 1000)
    process.stderr.write(`  r${r} ${p.name.padEnd(22)} ${fps.toFixed(1)} fps loop ${q(m.loop, 0.5).toFixed(1)} gpu ${q(m.gpu, 0.5).toFixed(1)}\n`)
  }
}
console.log(`${'phase'.padEnd(24)}   fps    p50    p95    p99  loopJS   gpu  draws active  (median over ${REPS} reps of ${SECS}s)`)
for (const p of phases) {
  const ms = acc.get(p.name)
  const per = (fn) => q(ms.map(fn), 0.5)
  const fps = per((m) => m.iv.length / (m.iv.reduce((a, b) => a + b, 0) / 1000))
  console.log(`${p.name.padEnd(24)} ${f1(fps)} ${f1(per((m) => q(m.iv, 0.5)))} ${f1(per((m) => q(m.iv, 0.95)))} ${f1(per((m) => q(m.iv, 0.99)))} ${f1(per((m) => q(m.loop, 0.5)))} ${f1(per((m) => q(m.gpu, 0.5)))} ${String(Math.round(per((m) => q(m.dc, 0.5)))).padStart(6)} ${String(Math.round(per((m) => q(m.am, 0.5)))).padStart(6)}`)
}
console.log(`foreground: ${front.n - (front.bad ?? 0)}/${front.n} measurements with the test window in front${front.bad ? ` (last problem: ${front.what})` : ''}`)
// `--shot=out.png`: a screenshot of the page at the end (2026-12-09)
if (arg('shot')) await page.screenshot({ path: arg('shot') })
if (evalArg('evalend')) console.log('evalend:', JSON.stringify(await page.evaluate(`(() => { const s = window.__scene, e = s.getEngine(); return (${evalArg('evalend')}
) })()`)))
if (errs.length) console.log('page errors:', [...new Set(errs)].slice(0, 5).join(' | '))
await ctx.close()
