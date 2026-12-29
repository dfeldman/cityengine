import { createRequire } from 'node:module'
const { chromium } = createRequire(import.meta.url)('playwright')
const root = process.argv[3] || '_evaluateActiveMeshes'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 1440, height: 900 }, deviceScaleFactor: 2 })
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8606,2.3376' + (process.argv[4] ? '&' + process.argv[4] : ''))
await p.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
await p.waitForTimeout(Number(process.argv[2] || 90000))
const c = await p.context().newCDPSession(p)
await c.send('Profiler.enable'); await c.send('Profiler.setSamplingInterval', { interval: 100 })
await c.send('Profiler.start'); await p.waitForTimeout(6000)
const { profile } = await c.send('Profiler.stop')
await b.close()
const nodes = new Map(profile.nodes.map((n) => [n.id, n])), parent = new Map()
for (const n of profile.nodes) for (const ch of n.children || []) parent.set(ch, n.id)
const dt = new Map(); const ts = profile.timeDeltas
for (let i = 0; i < profile.samples.length; i++) dt.set(profile.samples[i], (dt.get(profile.samples[i]) || 0) + (ts[i + 1] ?? 0) / 1000)
const name = (n) => `${n.callFrame.functionName || '(anon)'} ${(n.callFrame.url || '').replace(/^.*\//, '').replace(/\?.*/, '')}:${n.callFrame.lineNumber + 1}`
// for each sample under root: attribute to the root's direct child, and to the leaf
const child = new Map(), leaf = new Map(); let total = 0
for (const [id, ms] of dt) {
  let cur = id, path = []
  while (cur !== undefined) { path.push(cur); if (nodes.get(cur).callFrame.functionName === root) break; cur = parent.get(cur) }
  if (cur === undefined) continue
  total += ms
  const kid = path.length >= 2 ? name(nodes.get(path[path.length - 2])) : '(self)'
  child.set(kid, (child.get(kid) || 0) + ms)
  const lf = name(nodes.get(id)); leaf.set(lf, (leaf.get(lf) || 0) + ms)
}
const top = (m) => [...m].sort((a, b) => b[1] - a[1]).slice(0, 14).map(([k, v]) => `${v.toFixed(0)}ms ${k}`).join('\n  ')
console.log(`${root} total ${total.toFixed(0)}ms in 6s\nchildren:\n  ${top(child)}\nleaves:\n  ${top(leaf)}`)
