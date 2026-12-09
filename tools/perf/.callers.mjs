// who calls <fn> at steady state: samples under <fn>, keyed by the N frames above it
import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const fn = process.argv[3] || 'heightAt', depth = Number(process.argv[4] || 4)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 1440, height: 900 }, deviceScaleFactor: 2 })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376' + (process.argv[5] ? '&' + process.argv[5] : ''))
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(Number(process.argv[2] || 150000))
const c = await p.context().newCDPSession(p)
await c.send('Profiler.enable'); await c.send('Profiler.setSamplingInterval', { interval: 100 })
await c.send('Profiler.start'); await p.waitForTimeout(10000)
const { profile } = await c.send('Profiler.stop')
const st = await p.evaluate(() => ({ tiles: window.__cityObj.tiles.size, jobs: window.__cityObj.jobs?.length }))
await b.close()
const nodes = new Map(profile.nodes.map((n) => [n.id, n])), parent = new Map()
for (const n of profile.nodes) for (const ch of n.children || []) parent.set(ch, n.id)
const dt = new Map(); const ts = profile.timeDeltas
for (let i = 0; i < profile.samples.length; i++) dt.set(profile.samples[i], (dt.get(profile.samples[i]) || 0) + (ts[i + 1] ?? 0) / 1000)
const name = (n) => `${n.callFrame.functionName || '(anon)'}:${(n.callFrame.url || '').replace(/^.*\//, '').replace(/\?.*/, '')}:${n.callFrame.lineNumber + 1}`
const by = new Map(); let total = 0
for (const [id, ms] of dt) {
  let cur = id, top = null
  while (cur !== undefined) { if (nodes.get(cur).callFrame.functionName === fn) top = cur; cur = parent.get(cur) }
  if (top === null) continue
  total += ms
  const chain = []; cur = parent.get(top)
  while (cur !== undefined && chain.length < depth) { chain.push(name(nodes.get(cur))); cur = parent.get(cur) }
  const k = chain.join(' < '); by.set(k, (by.get(k) || 0) + ms)
}
console.log(JSON.stringify(st), `${fn} total ${total.toFixed(0)}ms in 10s`)
for (const [k, v] of [...by].sort((a, b) => b[1] - a[1]).slice(0, 12)) console.log(`${v.toFixed(0)}ms ${k}`)
