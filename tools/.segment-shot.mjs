// GTB segment probe: start the Grands-Augustins segment (rider put 30 m before its gate, GPS to its end, cruise), check it
// starts, and shoot the legend's ghost riding it. node tools/.segment-shot.mjs out.jpg [secs=20] [mps=6]   (:5210)
import { chromium } from 'playwright'
const [out, secs = '20', mps = '6'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 800, height: 500 } })
const errs = []; p.on('pageerror', (e) => errs.push(e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2')
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 400000 })
await p.waitForTimeout(3000)
const r = await p.evaluate(() => {
  const W = window.__gtbWorld, a = W.snap(W.toLocal({ lat: 48.8537, lon: 2.3456 })), e = W.snap(W.toLocal({ lat: 48.8567, lon: 2.3397 }))
  const dx = e.x - a.x, dz = e.z - a.z, L = Math.hypot(dx, dz)
  window.__gtb.tpXZ(a.x - dx / L * 30, a.z - dz / L * 30)
  W.setWaypoint(e, 'test')
  return { a, e }
})
await p.evaluate((v) => window.__gtbWorld.cruise(v), Number(mps))
let started = null
for (let i = 0; i < Number(secs); i++) {
  await p.waitForTimeout(1000)
  const s = await p.evaluate(() => window.__gtb.ui().match(/⏱[^📻]{0,60}/)?.[0] ?? null)
  if (s && !started) { started = s; console.log('started', s) }
}
console.log('hud now', await p.evaluate(() => window.__gtb.ui().match(/⏱[^📻]{0,60}/)?.[0] ?? null))
await p.evaluate(`(() => { const sc = window.__scene, cam = sc.activeCamera, R = sc.getTransformNodeByName('rider')
  sc.onBeforeRenderObservable.add(() => { const q = R.rotationQuaternion, h = 2 * Math.atan2(q.y, q.w), P = R.getAbsolutePosition()
    cam.position.set(P.x - Math.sin(h) * 9, P.y + 6, P.z - Math.cos(h) * 9); cam.setTarget(new cam.position.constructor(P.x + Math.sin(h) * 8, P.y, P.z + Math.cos(h) * 8)) }) })()`)
await p.waitForTimeout(800)
await p.screenshot({ path: out, type: 'jpeg', quality: 45 })
console.log(started ? 'RESULT ok' : 'RESULT FAIL never started', 'ERRORS', errs.slice(0, 3).join(' | ') || 'none')
await b.close()
