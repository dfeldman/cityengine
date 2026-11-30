// GTB: a companion rider in the chase camera. node tools/.mate-shot.mjs out.jpg [who=zoe] [mission=story3]
import { chromium } from 'playwright'
const [out, who = 'zoe', mission = 'story3'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
p.on('pageerror', (e) => console.log('PAGEERR', e.message.slice(0, 200)))
await p.goto(`http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2`)
await p.waitForFunction('window.gameReady === true && window.riderReady === true && !!window.__gtb', null, { timeout: 300000 })
await p.waitForTimeout(3000)
await p.evaluate((m) => { void window.__gtb.start(m) }, mission)
for (let i = 0; i < 60; i++) { const ui = await p.evaluate(() => window.__gtb.ui()); if (i > 6 && !/Space|▸|\[1\]/.test(ui)) break; await p.keyboard.press(/\b1\b.*\b2\b/.test(ui) ? 'Digit1' : 'Enter'); await p.waitForTimeout(700) }
await p.evaluate((w) => { window.__gtb.mate(w); window.__gtbWorld.cruise(5) }, who)
await p.waitForTimeout(15000)
await p.evaluate(`(() => { const sc = window.__scene, cam = sc.activeCamera, R = sc.getTransformNodeByName('rider')
  sc.onBeforeRenderObservable.add(() => { const q = R.rotationQuaternion, h = 2 * Math.atan2(q.y, q.w), P = R.getAbsolutePosition()
    cam.position.set(P.x - Math.sin(h) * 7, P.y + 4, P.z - Math.cos(h) * 7); cam.setTarget(new cam.position.constructor(P.x, P.y + 0.8, P.z)) }) })()`)
await p.waitForTimeout(1000)
await p.screenshot({ path: out, type: 'jpeg', quality: 50 })
await b.close()
