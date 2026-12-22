// Run the web build in a real browser and print its console: node port/engine/tools/web-run.mjs 'ride&city=paris-centre&smoke=30' [--s=120] [--headful] [--shot=FILE]
// Ends at ENGINE-EXIT, a crash or the time limit. Start serve.mjs first (--shots=DIR keeps the game's own shots). Exit code: the game's, or 1.
import { chromium } from 'playwright'
const a = process.argv.slice(2), q = a.find(x => !x.startsWith('--')) ?? '', o = Object.fromEntries(a.filter(x => x.startsWith('--')).map(x => x.slice(2).split('=')))
const b = await chromium.launch({ headless: !('headful' in o), channel: o.channel ?? 'chromium', args: ['--use-angle=metal', '--enable-gpu', '--ignore-gpu-blocklist', '--disable-background-timer-throttling'] })
const p = await b.newPage({ viewport: { width: 1280, height: 800 } }); let done; const end = new Promise(r => done = r); const t0 = Date.now()
p.on('console', m => { const t = m.text(); console.log(((Date.now() - t0) / 1000).toFixed(1) + ' ' + t); const e = /^ENGINE-EXIT (\d+)/.exec(t); if (e) done(+e[1]) })
p.on('pageerror', e => { console.log('PAGE ERROR ' + (e.stack ?? e).toString().slice(0, 1500)); done(1) }); p.on('crash', () => { console.log('PAGE CRASHED'); done(1) })
await p.goto((o.url ?? 'http://localhost:5230') + '/?' + q); const code = await Promise.race([end, new Promise(r => setTimeout(() => r(o.shot ? 0 : 1), (o.s ?? 120) * 1000))])
if (o.shot) await p.screenshot({ path: o.shot }); await p.waitForTimeout(500); await b.close(); process.exit(code)
