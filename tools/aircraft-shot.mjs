/**
 * A still of one aircraft (render/aircraft.ts) via the :5200 dev server, the camera chasing it from the side.
 *   node tools/aircraft-shot.mjs <out.png> [city=sf] [kind=jet|heli|sea|balloon|light|airship|soar] [dist m=40] [w=480] [h=300] [wait s=3] [nth=0]
 * Loads with ?aircraft=3; kinds that come and go (heli, light, balloon, airship, soar) are spawned if none is up. GROUND=1 looks up at it from the street under it instead (dist = how far off to the side).
 */
import { chromium } from 'playwright'
const [out, city = 'sf', kind = 'jet', dist = '40', W = '480', H = '300', wait = '3', nth = '0'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await (await b.newContext({ viewport: { width: +W, height: +H } })).newPage()
const errs = []
p.on('pageerror', (e) => errs.push('PAGEERR ' + String(e).slice(0, 300)))
await p.goto(`http://localhost:5200/dash.html?city=${city}&dev=1&aircraft=3`)
try {
  await p.waitForFunction('window.riderReady === true && !!window.__aircraft', null, { timeout: 180000 })
} catch (e) { console.log('TIMEOUT', errs.slice(-4).join('\n')); await b.close(); process.exit(1) }
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.evaluate(`(() => {
  const sc = window.__scene, cam = sc.activeCamera, A = window.__aircraft, ground = ${process.env.GROUND ? 1 : 0}
  const sp = { heli: 'heli', light: 'light', balloon: 'balloon', airship: 'airship', soar: 'soar' }['${kind}']
  if (sp && !A.samples().some((s) => s.kind === '${kind}')) A.spawn(sp)
  sc.onBeforeRenderObservable.add(() => {
    const ks = A.samples().filter((s) => s.kind === '${kind}'); const k = ks[Math.min(ks.length - 1, ${nth})]; if (!k) return
    const V = cam.position.constructor
    if (ground) cam.position.set(k.x + ${dist}, 3, k.z + ${dist} * 0.3)
    else cam.position.set(k.x + ${dist} * 0.8, k.y + ${dist} * 0.25, k.z + ${dist} * 0.6)
    cam.setTarget(new V(k.x, k.y + (${JSON.stringify(kind)} === 'balloon' ? 12 : 1), k.z))
  })
})()`)
await p.waitForTimeout(+wait * 1000)
console.log(JSON.stringify(await p.evaluate(`window.__aircraft.samples().map(s => s.kind + ' ' + Math.round(s.y))`)))
if (errs.length) console.log(errs.slice(-4).join('\n'))
await p.screenshot({ path: out })
await b.close()
