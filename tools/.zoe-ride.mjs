// free-roam 'Ride with Zoé': she rides alongside JM (:5210). node tools/.zoe-ride.mjs out.jpg
import { chromium } from 'playwright'
const out = process.argv[2] ?? 'zoeride.jpg'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 800, height: 500 } })
const errs = []; p.on('pageerror', (e) => errs.push(e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2,story3${process.env.LEAD === 'zoe' ? ',story4,story5,story6' : ''}')
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 400000 })
await p.waitForTimeout(3000)
if (process.env.LEAD === 'zoe') { await p.evaluate(() => window.__gtb.switchLead('zoe')); for (let i = 0; i < 8; i++) { await p.keyboard.press('Enter'); await p.waitForTimeout(700) } }
await p.evaluate(() => { window.__gtb.zoeRide(true); window.__gtbWorld.cruise(5) })
await p.waitForTimeout(20000)
const lines = await p.evaluate(() => window.__gtb.beats().filter((x) => /Zoé|JM/.test(x.text)).map((x) => x.text.slice(0, 60)))
console.log('zoe lines', JSON.stringify(lines))
await p.evaluate(`(() => { const sc = window.__scene, cam = sc.activeCamera, R = sc.getTransformNodeByName('rider')
  sc.onBeforeRenderObservable.add(() => { const q = R.rotationQuaternion, h = 2 * Math.atan2(q.y, q.w), P = R.getAbsolutePosition()
    cam.position.set(P.x - Math.sin(h) * 7, P.y + 4, P.z - Math.cos(h) * 7); cam.setTarget(new cam.position.constructor(P.x, P.y + 0.8, P.z)) }) })()`)
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.waitForTimeout(1200)
await p.screenshot({ path: out, type: 'jpeg', quality: 45 })
console.log('ERRORS', errs.slice(0, 3).join(' | ') || 'none')
await b.close()
