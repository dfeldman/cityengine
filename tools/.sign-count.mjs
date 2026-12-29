// counts shop signs placed / given up (sign-slots.ts) after the city settles: node tools/.sign-count.mjs <city> [lat,lon]
import { chromium } from 'playwright'
const city = process.argv[2] ?? 'paris-centre'
const at = process.argv[3] ? `&at=${process.argv[3]}` : ''
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
const errs = []
page.on('pageerror', (e) => errs.push(String(e)))
await page.goto(`http://localhost:5200/dash.html?city=${city}${at}&dev=1`)
await page.waitForFunction('window.riderReady === true || (!!window.__heightAt && !!window.__cityIdle && window.__cityIdle())', null, { timeout: 180_000 })
await page.waitForTimeout(8000)
const r = await page.evaluate(() => { const s = window.__signs; return s && { count: s.count, projecting: s.projecting, noRoom: s.noRoom, unrecorded: s.unrecorded, probe: s.probe, unrec: [...new Set(window.__signsUnrecorded)].length, unrecNow: [...new Set(window.__signsUnrecorded)].filter((id) => !window.__drawnWalls.has(id)).length } })
console.log(JSON.stringify(r), errs.slice(0, 3))
console.log(JSON.stringify(await page.evaluate(() => { const sp = window.__signSpots; const low = sp.filter((q) => q.clear < 1.95); const worst = sp.reduce((a, q) => (!a || q.clear < a.clear ? q : a), null); return { spots: sp.length, low: low.length, worst: worst && [worst.x, worst.z, worst.clear].map((v) => Math.round(v * 100) / 100), bladeDrops: window.__bladeDrops.n, noRoom: [...window.__noRoom].sort((a, b) => a - b).join(' ') } })))
const K = process.env.K ?? ''
const sp = await page.evaluate((K) => window.__signSpots.filter((q) => K ? q.kinds.includes(K) : q.kinds.includes('awning') && q.kinds.includes('balcony')).slice(0, 5).map((q) => [q.x, q.z, q.y, q.nx, q.nz, q.kinds.join('/')].map((v) => typeof v === 'number' ? Math.round(v * 100) / 100 : v)), K)
console.log(JSON.stringify(sp))
console.log(JSON.stringify(await page.evaluate(() => { const c = {}; for (const q of window.__signSpots) for (const k of q.kinds) c[k] = (c[k] ?? 0) + 1; return c })))
await browser.close()
