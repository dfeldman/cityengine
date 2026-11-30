// every ambient kind starts in the real game without errors (:5210). node tools/.ambient-kinds.mjs [kind,kind…]
import { chromium } from 'playwright'
const kinds = (process.argv[2] ?? 'tourist,velib,pigeon,van,race,busker,vendor,chance,dog,highfive,baguette,manif,flashmob,wedding,shortcut').split(',')
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
const errs = []; p.on('pageerror', (e) => errs.push(e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2')
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 400000 })
await p.waitForTimeout(3000)
await p.evaluate(() => window.__gtbWorld.cruise(5))
for (const k of kinds) {
  const r = await p.evaluate((k) => { window.__gtb.ambient.cancel(); return window.__gtb.ambient.start(k) }, k)
  await p.waitForTimeout(4000)
  const s = await p.evaluate(() => ({ cur: window.__gtb.ambient.current(), last: window.__gtb.beats().slice(-1)[0]?.text ?? '' }))
  console.log(k.padEnd(9), r ? 'started' : 'NOT STARTED', '→', s.cur ?? 'over', '·', s.last.slice(0, 70))
}
console.log('ERRORS', [...new Set(errs)].slice(0, 5).join(' | ') || 'none')
await b.close()
