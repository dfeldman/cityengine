/**
 * Does the heap come back down after the rider has been somewhere else? Loads a city, then jumps round a list of places, measuring
 * retained heap (forced GC) and the map graph's size after each — a session that only grows is a dead phone on a long ride.
 *   node tools/heap-jumps.mjs [--city=paris-centre] [--port=5200] [--hops=8] [--q=extra]
 */
import { chromium } from 'playwright'
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const city = arg('city', 'paris-centre')
const PLACES = {
  'paris-centre': [[48.8584, 2.2945], [48.8738, 2.2950], [48.8606, 2.3376], [48.8530, 2.3499], [48.8462, 2.3371], [48.8867, 2.3431], [48.8417, 2.3218], [48.8656, 2.3212], [48.8566, 2.3522], [48.8708, 2.3165]],
  'san-francisco': [[37.7955, -122.3937], [37.8024, -122.4058], [37.7694, -122.4862], [37.7599, -122.4148], [37.7793, -122.4193], [37.8087, -122.4098], [37.7544, -122.4477], [37.7880, -122.4075]],
}[city]
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--js-flags=--expose-gc'] })
const page = await browser.newPage({ viewport: { width: 390, height: 844 } })
const cdp = await page.context().newCDPSession(page)
// (errors are counted: a pruned edge something still holds shows as an exception, not as a heap number)
const errors = []
page.on('pageerror', (e) => errors.push(String(e).slice(0, 200)))
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text().slice(0, 200)) })
await page.goto(`http://localhost:${arg('port', '5200')}/dash.html?city=${city}&tier=ultra${arg('q') ? '&' + arg('q') : ''}`)
await page.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 400_000 })
const measure = async (label) => {
  await page.evaluate('gc(); gc()')
  const u = await cdp.send('Runtime.getHeapUsage')
  const g = await page.evaluate('JSON.stringify([window.__mapGraph?.edges.size, window.__mapGraph?.nodes.size, window.__scene?.geometries.length, window.__mapPrune?.()])')
  console.log(`${label.padEnd(22)} heap ${String(Math.round(u.usedSize / 1048576)).padStart(4)} MB  [map edges, nodes, geometries] ${g}`)
}
await page.waitForTimeout(8000)
await measure('start')
const hops = Number(arg('hops', '8'))
for (let h = 0; h < hops; h++) {
  const [lat, lon] = PLACES[h % PLACES.length]
  await page.evaluate(`window.__jump(${lat}, ${lon})`)
  await page.waitForTimeout(20000)
  await measure(`at ${lat},${lon}`)
}
console.log(`errors: ${errors.length}`)
for (const e of [...new Set(errors)].slice(0, 8)) console.log('  ' + e)
await browser.close()
