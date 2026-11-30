import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 800, height: 500 } })
p.on('pageerror', (e) => console.log('PAGEERR', e.message.slice(0, 200)))
await p.goto('http://localhost:5210/?city=paris-centre&mode=couch&gtb=1&gtbreset=1&gtbdone=story1,story2,story3,story4,story5,story6')
await p.waitForFunction('window.gameReady === true && window.riderReady === true && !!window.__gtb', null, { timeout: 300000 })
await p.waitForTimeout(4000)
console.log('switch', await p.evaluate(() => window.__gtb.switchLead('zoe')))
for (let i = 0; i < 10; i++) { await p.keyboard.press("Enter"); await p.waitForTimeout(1500) }
await p.screenshot({ path: process.argv[2], type: 'jpeg', quality: 50 })
console.log('lead', await p.evaluate(() => window.__gtb.lead?.()))
await b.close()
