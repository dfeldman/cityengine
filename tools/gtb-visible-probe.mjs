// GTB in-game probe, one page load (:5210): a steal chance (pill, no heat), a vendor, the Brigade alongside, a companion.
//   node tools/gtb-visible-probe.mjs <outprefix>     → <outprefix>-cops.jpg, <outprefix>-mate.jpg; RESULT ok|FAIL
import { chromium } from 'playwright'
const out = process.argv[2] ?? 'probe'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
const errs = []
p.on('pageerror', (e) => errs.push('PAGEERR ' + e.message.slice(0, 200)))
const log = (...a) => console.log(new Date().toISOString().slice(11, 19), ...a)
const fails = []
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2')
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 400000 })
log('ready'); await p.waitForTimeout(3000)
const ev = (f, a) => p.evaluate(f, a)
// 1. steal chance
{
  const r = await ev(() => { const ok = window.__gtb.ambient.start('chance'); return { ok, cur: window.__gtb.ambient.current(), bikes: (window.__gtb.bikes() ?? []).length } })
  log('chance', JSON.stringify(r)); if (r.cur !== 'chance') fails.push('chance-start')
  const t = await ev(() => { const bs = window.__gtb.bikes() ?? []; const me = window.__gtbWorld.pos(); let best = null, bd = 1e9; for (const x of bs) { const d = Math.hypot(x.at.x - me.x, x.at.z - me.z); if (x.target && d < bd) { bd = d; best = x } } return best })
  if (t) { await ev((q) => window.__gtb.tpXZ(q.at.x + 1, q.at.z + 1), t); await p.waitForTimeout(1500) }
  const pill = await ev(() => window.__gtb.action())
  log('pill', pill); if (!/nobody watching/.test(pill ?? '')) fails.push('chance-pill')
  await p.keyboard.press('KeyL')
  for (let i = 0; i < 20; i++) { await p.waitForTimeout(1000); const b = await ev(() => window.__gtb.state.bike); if (b !== 'jm-peugeot') break; if (i === 3) log('still', JSON.stringify(await ev(() => ({ act: window.__gtb.action(), loco: window.__loco?.kind, sw: window.__loco?.switching, v: window.__gtbWorld.speed() })))) }
  const s = await ev(() => ({ stars: window.__gtb.state.stars, bike: window.__gtb.state.bike, cur: window.__gtb.ambient.current(), respect: window.__gtb.state.respect }))
  log('after steal', JSON.stringify(s)); if (s.stars !== 0) fails.push('chance-heat'); if (s.bike === 'jm-peugeot') fails.push('chance-steal')
}
// 2. vendor
{
  const r = await ev(() => { window.__gtb.ambient.cancel(); return window.__gtb.ambient.start('vendor') })
  log('vendor', r, await ev(() => window.__gtb.ui().slice(-160)))
}
// 3. cops alongside
{
  await ev(() => { window.__gtb.ambient.cancel(); window.__gtb.setWanted(2); window.__gtbWorld.cruise(4) })
  let near = 999
  for (let i = 0; i < 12 && near > 6; i++) {
    await p.waitForTimeout(5000)
    const c = await ev(() => { const me = window.__gtbWorld.pos(); return (window.__gtb.cops() ?? []).map((x) => Math.round(Math.hypot(x.at.x - me.x, x.at.z - me.z))) })
    near = Math.min(999, ...c); log('cops', JSON.stringify(c))
  }
  await p.screenshot({ path: `${out}-cops.jpg`, type: 'jpeg', quality: 45 })
  await ev(() => window.__gtb.setWanted(0))
}
// 4. companion (JM, as a cast rider)
{
  await ev(() => window.__gtb.start('story3'))
  for (let i = 0; i < 14; i++) { await p.keyboard.press('Enter'); await p.waitForTimeout(600) }
  await ev(() => { window.__gtb.mate('jm'); window.__gtbWorld.cruise(5) })
  await p.waitForTimeout(12000)
  await p.screenshot({ path: `${out}-mate.jpg`, type: 'jpeg', quality: 45 })
}
console.log('RESULT', fails.length ? 'FAIL ' + fails.join(',') : 'ok')
console.log('ERRORS', [...new Set(errs)].slice(0, 6).join('\n') || 'none')
await b.close()
