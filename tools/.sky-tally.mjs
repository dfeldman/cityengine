/**
 * Rarity check for render/aircraft.ts: steps the sky for HOURS simulated hours with the rider standing still and
 * tallies the events started and the share of time each kind is up.  node tools/.sky-tally.mjs [city=sf] [hours=2] [pad=0]
 * pad=1 stands the rider on the first heliport.
 */
import { chromium } from 'playwright'
const [city = 'sf', hours = '2', pad = '0'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await (await b.newContext({ viewport: { width: 320, height: 200 } })).newPage()
await p.goto(`http://localhost:5200/dash.html?city=${city}&dev=1`)
await p.waitForFunction('window.riderReady === true && !!window.__aircraft', null, { timeout: 180000 })
console.log(JSON.stringify(await p.evaluate(`(() => {
  const A = window.__aircraft, n = {}, up = {}
  const sp = A.spawn.bind(A); A.spawn = (k, at) => { n[k] = (n[k] || 0) + 1; return sp(k, at) }
  let at = { ...A.lastAt }
  if (${pad} && A.pads.length) at = { x: A.pads[0].x + 600, z: A.pads[0].z + 300 }
  const steps = ${hours} * 3600 * 4
  let maxLen = 0
  for (let i = 0; i < steps; i++) {
    A.update(0.25, at)
    const s = A.samples(), seen = new Set(s.map((q) => q.kind))
    for (const k of seen) up[k] = (up[k] || 0) + 1
    maxLen = Math.max(maxLen, s.length)
  }
  for (const k in up) up[k] = Math.round(100 * up[k] / steps) + '%'
  return { perHours: ${hours}, started: n, shareUp: up, maxCraft: maxLen, at }
})()`)))
await b.close()
