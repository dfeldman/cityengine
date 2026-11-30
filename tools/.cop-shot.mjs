// GTB: are the Brigade visible? wanted N, ride, print nearest cops, shoot. node tools/.cop-shot.mjs out.jpg [stars] [secs]
import { chromium } from 'playwright'
const [out, stars = '3', secs = '25'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 800, height: 500 } })
p.on('pageerror', (e) => console.log('PAGEERR', e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1')
await p.waitForFunction('window.gameReady === true && window.riderReady === true && !!window.__gtb', null, { timeout: 300000 })
await p.waitForTimeout(4000)
await p.evaluate((n) => { window.__gtb.setWanted(n); window.__gtbWorld.cruise(5) }, Number(stars))
for (let i = 0; i < Number(secs); i += 5) {
  await p.waitForTimeout(5000)
  console.log(i + 5, JSON.stringify(await p.evaluate(() => { const me = window.__gtbWorld.pos(); const c = window.__gtb.cops() ?? []; return { stars: window.__gtb.state.stars, n: c.length, d: c.map((x) => Math.round(Math.hypot((x.at ?? x).x - me.x, (x.at ?? x).z - me.z))) } })))
}
await p.screenshot({ path: out, type: 'jpeg', quality: 50 })
await b.close()
