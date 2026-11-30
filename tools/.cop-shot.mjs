// GTB: are the Brigade visible? wanted N, ride, print nearest cops, shoot. node tools/.cop-shot.mjs out.jpg [stars] [secs]
import { chromium } from 'playwright'
const [out, stars = '3', secs = '25'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 800, height: 500 } })
p.on('pageerror', (e) => console.log('PAGEERR', e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1')
await p.waitForFunction('window.gameReady === true && window.riderReady === true && !!window.__gtb', null, { timeout: 300000 })
await p.waitForTimeout(4000)
await p.evaluate((n) => { window.__gtb.setWanted(n); window.__gtbWorld.cruise(3.5) }, Number(stars))
for (let i = 0; i < Number(secs); i += 5) {
  await p.waitForTimeout(5000)
  console.log(i + 5, JSON.stringify(await p.evaluate(() => { const me = window.__gtbWorld.pos(); const c = window.__gtb.cops() ?? []; return { stars: window.__gtb.state.stars, n: c.length, d: c.map((x) => Math.round(Math.hypot((x.at ?? x).x - me.x, (x.at ?? x).z - me.z))) } })))
}
if (process.env.ROADBLOCK) {
  // 3★ roadblocks: stand 14 m short of the nearest and look at it
  const rb = await p.evaluate(() => { const me = window.__gtbWorld.pos(), r = (window.__gtb.roadblocks() ?? []).sort((a, b) => Math.hypot(a.x - me.x, a.z - me.z) - Math.hypot(b.x - me.x, b.z - me.z))[0]; return r ?? null })
  console.log('roadblock', JSON.stringify(rb))
  if (rb) {
    await p.evaluate((r) => { window.__gtbWorld.cruise(null); window.__gtb.tpXZ(r.x + 10, r.z + 10) }, rb)
    await p.waitForTimeout(2500)
    await p.evaluate((r) => { const sc = window.__scene, cam = sc.activeCamera; sc.onBeforeRenderObservable.add(() => { cam.position.set(r.x + 12, (window.__gtbWorld.riderY?.() ?? 0) + 5, r.z + 12); cam.setTarget(new cam.position.constructor(r.x, (window.__gtbWorld.riderY?.() ?? 0) + 0.5, r.z)) }) }, rb)
    await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
    await p.waitForTimeout(1000)
    await p.screenshot({ path: out, type: 'jpeg', quality: 50 }); await b.close(); process.exit(0)
  }
}
// bring the nearest officer close: the rider jumps to 12 m ahead of him, then rides on for the slot to take hold
await p.evaluate(() => { const me = window.__gtbWorld.pos(), c = (window.__gtb.cops() ?? []).sort((a, b) => Math.hypot(a.at.x - me.x, a.at.z - me.z) - Math.hypot(b.at.x - me.x, b.at.z - me.z))[0]
  if (c) { const dx = me.x - c.at.x, dz = me.z - c.at.z, d = Math.hypot(dx, dz) || 1; window.__gtb.tpXZ(c.at.x + dx / d * 12, c.at.z + dz / d * 12) } })
for (let i = 0; i < 4; i++) { await p.waitForTimeout(3000); console.log('near', JSON.stringify(await p.evaluate(() => { const me = window.__gtbWorld.pos(); return (window.__gtb.cops() ?? []).map((x) => Math.round(Math.hypot(x.at.x - me.x, x.at.z - me.z) * 10) / 10) }))) }
if (process.env.BELL) {
  await p.evaluate(() => { if (!window.__gtb.state.items.includes('bell')) window.__gtb.state.items.push('bell') })
  await p.waitForTimeout(500)
  console.log('ring', JSON.stringify(await p.evaluate(() => { window.__gtb.key('KeyK'); return window.__gtb.beats().slice(-1)[0]?.text ?? null })))
  await p.waitForTimeout(600)
}
// a high chase view (the game's own camera may sit inside a wall): behind and above the rider
await p.evaluate(`(() => { const sc = window.__scene, cam = sc.activeCamera, R = sc.getTransformNodeByName('rider')
  sc.onBeforeRenderObservable.add(() => { const q = R.rotationQuaternion, h = 2 * Math.atan2(q.y, q.w), P = R.getAbsolutePosition()
    cam.position.set(P.x - Math.sin(h) * 7, P.y + 5, P.z - Math.cos(h) * 7); cam.setTarget(new cam.position.constructor(P.x, P.y + 0.8, P.z)) }) })()`)
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.waitForTimeout(800)
await p.screenshot({ path: out, type: 'jpeg', quality: 50 })
await b.close()
