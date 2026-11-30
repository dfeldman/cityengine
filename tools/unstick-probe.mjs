// Stuck behind a car (game.ts blocked): ride Paris traffic slowly until a standing car blocks the rider, then ↓ (one
// press should back up) and hold → (edge round). Needs :5210. node tools/unstick-probe.mjs [--mins=4] [--shot=out.jpg]
import { chromium } from 'playwright'
const a = Object.fromEntries(process.argv.slice(2).map((x) => { const [k, v] = x.replace(/^--/, '').split('='); return [k, v ?? '1'] }))
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
const errs = []; p.on('pageerror', (e) => errs.push(e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1')
await p.waitForFunction('window.gameReady === true && !!window.__unstick && !!window.__gtbWorld && !!window.__gtb', null, { timeout: 400000 })
await p.waitForTimeout(3000); await p.mouse.click(320, 200).catch(() => {})
for (let i = 0; i < 4; i++) await p.keyboard.press('ArrowUp')
const st = () => p.evaluate(() => ({ ...window.__unstick(), at: window.__gtbWorld.pos() }))
const behindCar = async () => {
for (let tries = 0; tries < 30; tries++) {
  const ok = await p.evaluate(() => {
    const me = window.__gtbWorld.pos(), cs = window.__gtbWorld.cars().filter((c) => (c.speed ?? 0) < 0.1 && Math.hypot(c.at.x - me.x, c.at.z - me.z) < 300)
    const c = cs[0]; if (!c) return false
    const h = c.heading ?? 0
    window.__gtb.tpXZ(c.at.x - Math.sin(h) * 5.5, c.at.z - Math.cos(h) * 5.5); return true
  })
  if (ok) break
  await p.waitForTimeout(2000)
}
}
// put the rider 5 m behind a car standing still (at a light), facing the way it faces; again every 10 s till blocked
await behindCar()
const t0 = Date.now(); let found = null
while (Date.now() - t0 < Number(a.mins ?? 4) * 60000) {
  await p.waitForTimeout(1000)
  const s = await st()
  if (s.blocked && s.for > 3.3) { found = s; break }
  if ((Date.now() - t0) % 10000 < 1000) await behindCar()
}
console.log('blocked', JSON.stringify(found))
if (found) {
  await p.keyboard.press('ArrowDown'); await p.waitForTimeout(5000)
  const s1 = await st(); console.log('after ↓', JSON.stringify(s1), 'moved', +Math.hypot(s1.at.x - found.at.x, s1.at.z - found.at.z).toFixed(2), 'm', 'power', await p.evaluate(() => window.__pose?.power ?? null))
  await p.keyboard.press('ArrowUp')
  await p.keyboard.down('ArrowRight'); await p.waitForTimeout(2000); await p.keyboard.up('ArrowRight')
  const s2 = await st(); console.log('after → 2 s', JSON.stringify(s2), 'moved across', +(s2.offset - s1.offset).toFixed(2), 'm')
  await p.waitForTimeout(3000)
  const s3 = await st(); console.log('then', JSON.stringify(s3), 'forward', +(s3.travelled - s2.travelled).toFixed(2), 'm')
  if (a.shot) await p.screenshot({ path: a.shot, type: 'jpeg', quality: 45 })
}
console.log('ERRORS', errs.slice(0, 4).join(' | ') || 'none')
await b.close()
