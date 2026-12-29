/** node tools/.eiffel-night-shot.mjs <out.png> [time=night] [w=480] [h=300] — camera at the rider's start, high, looking at the tower top */
import { chromium } from 'playwright'
const [out, time = 'night', W = '480', H = '300', CX = '', CZ = '', CY = '40'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await (await b.newContext({ viewport: { width: +W, height: +H } })).newPage()
const errs = []
p.on('pageerror', (e) => errs.push('PAGEERR ' + String(e).slice(0, 300)))
p.on('console', (m) => { if (m.type() === 'error') errs.push('ERR ' + m.text().slice(0, 200)) })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&dev=1&time=${time}`)
await p.waitForFunction('window.riderReady === true', null, { timeout: 180000 })
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
console.log(await p.evaluate(`(() => {
  const E = window.__eiffelNight; if (!E) return 'no __eiffelNight'
  E.sparkleNow()
  const sc = window.__scene, cam = sc.activeCamera, V = cam.position.constructor
  const tb = E.base, cx = ${CX || 'null'}, cz = ${CZ || 'null'}
  sc.onBeforeRenderObservable.add(() => {
    if (cx !== null) cam.position.set(cx, ${CY}, cz); else cam.position.y = ${CY}
    cam.setTarget(new V(tb.x, tb.y + 250, tb.z))
  })
  return 'ok ' + Math.round(Math.hypot(tb.x - cam.position.x, tb.z - cam.position.z)) + ' m'
})()`))
await p.waitForTimeout(4000)
await p.screenshot({ path: out })
console.log(errs.slice(-4).join('\n'))
await b.close()
