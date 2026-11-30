// GTB in-game probe, one page load (:5210): a steal chance (pill, no heat), a vendor, the Brigade alongside, a companion.
//   node tools/gtb-visible-probe.mjs <outprefix>     → <outprefix>-cops.jpg, <outprefix>-mate.jpg; RESULT ok|FAIL
import { chromium } from 'playwright'
const out = process.argv[2] ?? 'probe'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
const errs = []
p.on('pageerror', (e) => errs.push('PAGEERR ' + e.message.slice(0, 200)))
p.on('console', (m) => { if (m.type() === 'warning' && /gtb/.test(m.text())) errs.push('WARN ' + m.text().slice(0, 300)) })
const log = (...a) => console.log(new Date().toISOString().slice(11, 19), ...a)
const fails = []
const highCam = () => p.evaluate(`(() => { if (window.__hc) return; window.__hc = 1; const sc = window.__scene, cam = sc.activeCamera, R = sc.getTransformNodeByName('rider')
  sc.onBeforeRenderObservable.add(() => { const q = R.rotationQuaternion, h = 2 * Math.atan2(q.y, q.w), P = R.getAbsolutePosition()
    cam.position.set(P.x - Math.sin(h) * 7, P.y + 5, P.z - Math.cos(h) * 7); cam.setTarget(new cam.position.constructor(P.x, P.y + 0.8, P.z)) }) })()`)
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2')
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 400000 })
log('ready'); await p.waitForTimeout(3000)
const ev = (f, a) => p.evaluate(f, a)
// 1. steal chance
if (!process.env.GIGONLY && !process.env.VENDORONLY) {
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
if (!process.env.GIGONLY) {
  const r = await ev(() => { window.__gtb.ambient.cancel(); return window.__gtb.ambient.start('vendor') })
  log('vendor', r, await ev(() => window.__gtb.ui().slice(-160)))
  // next to the stall, looking at it
  const st = await ev(() => { const n = window.__scene.transformNodes.find((t) => t.name === 'stall'); return n ? { x: n.position.x, z: n.position.z } : null })
  log('stall', JSON.stringify(st)); if (!st) fails.push('vendor-stall')
  if (st) {
    await ev((q) => { window.__gtbWorld.cruise(null); window.__gtb.tpXZ(q.x + 4, q.z + 4) }, st); await p.waitForTimeout(2500)
    await p.evaluate(`(() => { const sc = window.__scene, cam = sc.activeCamera, S = sc.transformNodes.find((t) => t.name === 'stall'),       R = sc.getTransformNodeByName('rider')
      sc.onBeforeRenderObservable.add(() => { const P = S.getAbsolutePosition(), Q = R.getAbsolutePosition(), dx = Q.x - P.x, dz = Q.z - P.z, L = Math.hypot(dx, dz) || 1; cam.position.set(P.x + dx / L * 7, P.y + 2.6, P.z + dz / L * 7); cam.setTarget(new cam.position.constructor(P.x, P.y + 0.9, P.z)) }) })()`)
    await p.waitForTimeout(1200)
    await p.screenshot({ path: `${out}-vendor.jpg`, type: 'jpeg', quality: 45 })
  }
}
// 3. a gig: offered, accepted with L
if (!process.env.VENDORONLY) {
  await ev(() => { window.__gtb.ambient.cancel(); window.__gtb.gigs.cancel() })
  const ok = await ev((k) => window.__gtb.gigs.offer(k), process.env.GIGKIND ?? 'parcel')
  const g = await ev(() => window.__gtb.gigs.at())
  if (g) { await ev((q) => { window.__gtbWorld.cruise(0); window.__gtb.tpXZ(q.x + 1.5, q.z + 1.5) }, g); await p.waitForTimeout(2500) }   // (held still: the steal step's e-bike is quick to pass 4.5 m/s)
  const pill = await ev(() => window.__gtb.action())
  log('gig', ok, pill); if (!ok) fails.push('gig-offer')
  if (pill) {
    log('key L ->', await ev(() => { const r = window.__gtb.key('KeyL'); return { r, act: window.__gtb.action() } })); await p.waitForTimeout(1500)
    log('after L', (await ev(() => window.__gtb.ui())).slice(0, 260))
    log('beats', JSON.stringify((await ev(() => window.__gtb.beats())).slice(-4)))
    // the line types itself out first (a key press finishes it), then the choices take 1/2
    for (let i = 0; i < 4 && !(await ev(() => window.__gtb.gigs.engaged())); i++) { await p.keyboard.press('Digit1'); await p.waitForTimeout(1500) }
    log('after 1', (await ev(() => window.__gtb.ui())).slice(0, 200))
  }
  const cur = await ev(() => ({ gig: window.__gtb.gigs.current(), engaged: window.__gtb.gigs.engaged(), wp: window.__gtb.target()?.label ?? null }))
  log('gig after', JSON.stringify(cur)); if (!cur.engaged) fails.push('gig-accept')
  await ev(() => window.__gtb.gigs.cancel())
}
// 4. companion (JM, as a cast rider)
{
  await ev(() => { void window.__gtb.start('story3') })
  for (let i = 0; i < 14; i++) { await p.keyboard.press('Enter'); await p.waitForTimeout(600) }
  await ev(() => { window.__gtb.mate('jm'); window.__gtbWorld.cruise(5) })
  await p.waitForTimeout(12000)
  await highCam(); await p.waitForTimeout(1500)
  await p.screenshot({ path: `${out}-mate.jpg`, type: 'jpeg', quality: 45 })
}
console.log('RESULT', fails.length ? 'FAIL ' + fails.join(',') : 'ok')
console.log('ERRORS', [...new Set(errs)].slice(0, 6).join('\n') || 'none')
await b.close()
