/**
 * Stills of the player's body getting off and on its bike (render/rider.ts switchTo / swapBike), on the :5210 dev server.
 *   node tools/loco-shot.mjs <outprefix> [seconds…]            dismount (bike parked), shots at those seconds, then mount, same times
 *   MODE=swap node tools/loco-shot.mjs <outprefix> [seconds…]  swap to a bike 3 m ahead-left; shots at those seconds from the start
 * Env: SIDE=3.5 UP=1.2 W=480 H=300 CITY=paris-centre URL=<full url> AIM=<0..1 camera aims ahead of the rider, default 0>
 */
import { chromium } from 'playwright'
const [prefix, ...ts] = process.argv.slice(2)
const times = (ts.length ? ts : ['0.3', '0.7', '1.1', '1.6']).map(Number)
const { SIDE = '3.5', UP = '1.2', W = '480', H = '300', CITY = 'paris-centre', MODE = 'off' } = process.env
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await (await b.newContext({ viewport: { width: +W, height: +H } })).newPage()
const errs = []
p.on('console', (m) => { if (m.type() === 'error' && !m.text().includes('#define')) errs.push(m.text().slice(0, 200)) })
p.on('pageerror', (e) => errs.push('PAGEERR ' + String(e).slice(0, 300)))
await p.goto(process.env.URL ?? `http://localhost:5210/?city=${CITY}&mode=couch`)
try {
  await p.waitForFunction('window.gameReady === true && window.riderReady === true && !!window.__rider', null, { timeout: 420000 })
  await p.waitForTimeout(3000)
} catch (e) { console.log('TIMEOUT', String(e).slice(0, 100), errs.slice(-4).join('\n')); await b.close(); process.exit(1) }
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.evaluate(`(() => {
  const sc = window.__scene, cam = sc.activeCamera, R = sc.getTransformNodeByName('rider')
  const q = R.rotationQuaternion, h = 2 * Math.atan2(q.y, q.w)
  const rx = Math.cos(h), rz = -Math.sin(h)           // the rider's right, fixed at the start
  const c0 = R.getAbsolutePosition().clone()
  window.__shotYaw = h
  sc.onBeforeRenderObservable.add(() => {
    const P = R.getAbsolutePosition()
    const cx = (${MODE === 'swap' ? 'c0.x * 0.5 + P.x * 0.5' : 'P.x'}), cz = (${MODE === 'swap' ? 'c0.z * 0.5 + P.z * 0.5' : 'P.z'})
    const k = ${MODE === 'swap' ? 1.6 : 1}
    cam.position.set(cx + rx * ${SIDE} * k, P.y + ${UP}, cz + rz * ${SIDE} * k)
    cam.setTarget(new cam.position.constructor(cx, P.y + 0.6, cz))
  })
})()`)
// the rider's clock is driven from here, so a shot lands at a given second however slow the frames are
await p.evaluate(`(() => { const R = window.__rider, u = R.update.bind(R); window.__simT = 0; window.__fdt = null; window.__stopAt = null
  R.update = (dt, ...a) => { let d = window.__fdt === null ? dt : window.__fdt; if (window.__stopAt != null) d = Math.max(0, Math.min(d, window.__stopAt - window.__simT)); window.__simT += d; return u(d, ...a) } })()`)
const shoot = async (name) => { await p.screenshot({ path: `${prefix}-${name}.jpg`, type: 'jpeg', quality: 50 }); console.log('shot', `${prefix}-${name}.jpg`) }
const run = async (label, startJs) => {
  await p.evaluate(`window.__fdt = 1 / 30; window.__simT = 0; window.__stopAt = ${times[0]}; window.__sw = ${startJs}; window.__sw.then(r => { window.__swDone = JSON.stringify(r) }); 0`)
  for (const t of times) {
    await p.evaluate(`window.__stopAt = ${t}`)
    await p.waitForFunction(`window.__simT >= ${t} - 1e-6`, null, { timeout: 20000, polling: 16 }).catch(async (e) => { console.log('STUCK', await p.evaluate('JSON.stringify([window.__simT, window.__stopAt, window.__fdt, window.__scene.getEngine().getFps()])')); throw e })
    await p.waitForTimeout(250)
    console.log('t', t, await p.evaluate('JSON.stringify([window.__simT, window.__rider.loco, window.__rider.sw?.phase, window.__rider.sw?.p, window.__rider.sw?.t])'))
    await shoot(`${label}${t}`)
  }
  await p.evaluate(`window.__stopAt = null`)
}
await p.evaluate('window.__swDone = null')
if (MODE === 'swap') {
  const bikeAt = `(() => { const R = window.__scene.getTransformNodeByName('rider'), h = window.__shotYaw, f = [Math.sin(h), Math.cos(h)], l = [-Math.cos(h), Math.sin(h)]
    return { x: R.position.x + f[0] * 3 + l[0] * 3, z: R.position.z + f[1] * 3 + l[1] * 3, heading: h } })()`
  await run('swap', `window.__rider.swapBike(${bikeAt}, { frame: '#2a6fd0' })`)
} else {
  await run('off', `window.__rider.switchTo('foot', { bike: 'park' })`)
  await p.waitForTimeout(1500)
  console.log('parked', await p.evaluate('JSON.stringify(window.__rider.parkedBike())'))
  await shoot('standing')
  await p.evaluate('window.__swDone = null')
  await run('on', `window.__rider.switchTo('bike')`)
}
await p.waitForTimeout(3000)
console.log('done', await p.evaluate('window.__swDone'), 'loco', await p.evaluate('window.__rider.locomotion'))
console.log(errs.slice(-5).join('\n'))
await b.close()
