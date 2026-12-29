// Godot spike, route 2 of the tile builders: how long does building one tile take, with the JIT and without it
// (`--jitless`, V8's interpreter, a floor for JSC with no JIT on iOS)? Wraps the city's stepJob and sums each tile job's
// time until the job finishes, while the hands-off ride streams new tiles in.
//   node godot-spike/tools/tile-build-time.mjs [--jitless] [--secs=240] [--at=48.8606,2.3376]
import { chromium } from 'playwright'
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const jitless = process.argv.includes('--jitless')
const profile = '/private/tmp/claude-501/perf-chrome-profile'
const ctx = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: false, viewport: null,
  args: ['--ignore-gpu-blocklist', '--window-size=1440,990', '--window-position=0,0', '--disable-background-timer-throttling',
    '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows', ...(jitless ? ['--js-flags=--jitless'] : [])] })
const page = ctx.pages()[0] ?? await ctx.newPage()
await ctx.addInitScript(() => { if (!sessionStorage.getItem('abCleared')) { sessionStorage.setItem('abCleared', '1'); for (const k of Object.keys(localStorage)) if (k.startsWith('cycledash.')) localStorage.removeItem(k) } })
await page.goto(`http://localhost:5200/dash.html?city=paris-centre&at=${arg('at', '48.8606,2.3376')}&mode=debug`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 900_000 })
await page.evaluate(() => {
  const c = window.__cityObj, P = Object.getPrototypeOf(c), step = P.stepJob, acc = new Map(), done = []
  window.__tb = { acc, done }
  P.stepJob = function (job, ...a) {
    const t = performance.now()
    try { return step.call(this, job, ...a) } finally {
      const r = acc.get(job.k) ?? { ms: 0, steps: 0 }; r.ms += performance.now() - t; r.steps++; acc.set(job.k, r)
      if (!this.jobs.includes(job) && this.tiles.has(job.k)) { done.push({ k: job.k, ...r }); acc.delete(job.k) }
    }
  }
})
await page.waitForTimeout(Number(arg('secs', '240')) * 1000)
const r = await page.evaluate(() => window.__tb.done)
const ms = r.map((x) => x.ms).sort((a, b) => a - b), q = (p) => ms.length ? ms[Math.min(ms.length - 1, (ms.length * p) | 0)].toFixed(0) : '-'
console.log(`${jitless ? 'jitless' : 'jit'}: ${r.length} tiles built, ms each: median ${q(0.5)}, p90 ${q(0.9)}, max ${q(0.999)}; steps median ${r.map((x) => x.steps).sort((a, b) => a - b)[r.length >> 1] ?? '-'}`)
await ctx.close()
