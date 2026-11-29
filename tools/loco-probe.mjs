// On the bike / on foot, end to end through the keys (src/game/locomotion.ts). Needs a dev server (default :5210).
//   node tools/loco-probe.mjs [--port=5210] [--city=paris-centre] [--gtb] [--shot=out.jpg]
// Rides off (↑↑↑), Q to get off, ↑↑ to walk, ↑↑ to run, Q to get back on; then a bike swap onto an empty bike 3 m ahead (__loco.swap); --gtb loads GTB too.
// Prints each phase's kind / speed / holdWhy and RESULT ok|FAIL, and the page's errors.
import { chromium } from 'playwright'
const a = Object.fromEntries(process.argv.slice(2).map((x) => { const [k, v] = x.replace(/^--/, '').split('='); return [k, v ?? '1'] }))
const port = a.port ?? '5210'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
const errs = []
p.on('console', (m) => { if (m.type() === 'error') errs.push(m.text().slice(0, 200)) })
p.on('pageerror', (e) => errs.push('PAGEERR ' + e.message.slice(0, 300)))
await p.goto(`http://localhost:${port}/?city=${a.city ?? 'paris-centre'}&mode=couch${a.gtb ? '&gtb=1&gtbreset=1' : ''}`)
await p.waitForFunction('window.gameReady === true && window.riderReady === true', null, { timeout: 300_000 })
await p.waitForTimeout(3000)
await p.mouse.click(320, 200).catch(() => {})
const st = () => p.evaluate(() => ({ kind: window.__loco?.kind, sw: window.__loco?.switching, v: +(window.__pose?.speed ?? 0).toFixed(2), parked: window.__rider?.parkedBike?.() ? 1 : 0 }))
const fails = []
const phase = async (name, wait, ok) => { await p.waitForTimeout(wait); const s = await st(); console.log(name, JSON.stringify(s)); if (!ok(s)) fails.push(name) }
for (let i = 0; i < 6; i++) await p.keyboard.press('ArrowUp')
await phase('riding', 5000, (s) => s.kind === 'bike' && s.v > 1)
await p.keyboard.press('KeyQ')
await phase('braking', 300, (s) => s.sw)
await phase('off', 5000, (s) => s.kind === 'foot' && !s.sw && s.v < 0.3)
await p.keyboard.press('ArrowUp')
await phase('walk', 2500, (s) => s.kind === 'foot' && s.v > 1 && s.v < 2)
await p.keyboard.press('ArrowUp'); await p.keyboard.press('ArrowUp')
await phase('run', 2500, (s) => s.v > 3)
await p.keyboard.press('Shift+ArrowDown')
await phase('stand', 2000, (s) => s.v < 0.3)
await p.keyboard.press('KeyQ')
await phase('on', 6000, (s) => s.kind === 'bike' && !s.sw)
{
  const r = await p.evaluate(async () => {
    const n = window.__scene.getTransformNodeByName('rider'); const me = { x: n.position.x, z: n.position.z }
    const h = window.__pose?.heading ?? 0
    const at = { x: me.x + Math.sin(h) * 3 - Math.cos(h) * 2, z: me.z + Math.cos(h) * 3 + Math.sin(h) * 2, heading: h }
    const n0 = window.__standingBikes.count
    const left = await window.__loco.swap(at, { frame: '#2a9d8f', accent: '#e9c46a' })
    return { ok: !!left, n0, n1: window.__standingBikes.count }
  })
  console.log('swap', JSON.stringify(r)); if (!r.ok || r.n1 !== r.n0 + 1) fails.push('swap')
}
if (a.shot) await p.screenshot({ path: a.shot, type: 'jpeg', quality: 45 })
console.log('RESULT', fails.length ? 'FAIL ' + fails.join(',') : 'ok')
console.log('ERRORS', [...new Set(errs)].filter((e) => !/ERR_CONNECTION_REFUSED|#define/.test(e)).slice(0, 12).join('\n') || 'none')
await b.close()
process.exit(fails.length ? 1 : 0)
