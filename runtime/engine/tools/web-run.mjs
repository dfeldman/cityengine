// Run the web build in a real browser and print its console: node runtime/engine/tools/web-run.mjs 'ride&city=paris-centre&smoke=30' [--s=120] [--headful] [--shot=FILE]
// --do='12:press KeyJ;14:shot /tmp/a.png;15:drag 600,400,700,420;16:type hello;17:click 10,20;18:wheel -300' acts that many seconds after the ride is ready.
// 'reload [query]' loads the page again in the same browser (what is saved stays; the times after it count from the new ride), 'js EXPR' prints a value.
// Ends at ENGINE-EXIT, a crash or the time limit. Start serve.mjs first (--shots=DIR keeps the game's own shots). Exit code: the game's, or 1.
// --view=1710x910 --dpr=2: the window (a full Retina one); --gl: names each WebGL call that held the page for more than 40 ms, and the sums at the end of the start
// --browser=firefox|webkit; --hide=EXT_clip_control,WEBGL_compressed_texture_astc makes those extensions absent (the fallback paths)
import { chromium, firefox, webkit } from 'playwright'
const a = process.argv.slice(2), q = a.find(x => !x.startsWith('--')) ?? '', o = Object.fromEntries(a.filter(x => x.startsWith('--')).map(x => x.slice(2).split('=')))
const other = { firefox, webkit }[o.browser], b = other ? await other.launch({ headless: !('headful' in o) }) : await chromium.launch({ headless: !('headful' in o), channel: o.channel ?? 'chromium', args: [...('uncap' in o ? ['--disable-frame-rate-limit', '--disable-gpu-vsync'] : []), '--use-angle=metal', '--enable-gpu', '--ignore-gpu-blocklist', '--disable-background-timer-throttling'] })
const [vw, vh] = (o.view ?? '1280x800').split('x').map(Number), p = await b.newPage({ viewport: { width: vw, height: vh }, deviceScaleFactor: +(o.dpr ?? 1) })
if ('gl' in o) await p.addInitScript(() => { const P = WebGL2RenderingContext.prototype, sum = {}; globalThis.glSums = () => Object.entries(sum).filter(x => x[1][0] > 30).sort((a, b) => b[1][0] - a[1][0]).slice(0, 14).map(([k, v]) => k + ' ' + Math.round(v[0]) + 'ms/' + v[1]).join(', ')
  for (const k of Object.getOwnPropertyNames(P)) { const d = Object.getOwnPropertyDescriptor(P, k); if (typeof d.value !== 'function') continue; const f = d.value; P[k] = function (...a) { const t = performance.now(), r = f.apply(this, a), m = performance.now() - t, key = k === 'getProgramParameter' || k === 'getParameter' ? k + ':' + (a[1] ?? a[0]) : k, s = sum[key] ??= [0, 0]; s[0] += m; s[1]++; if (m > 40) console.log('GLSLOW ' + key + ' ' + Math.round(m)); return r } } })
 if (o.hide) await p.addInitScript(h => { const P = WebGL2RenderingContext.prototype, g = P.getExtension, l = P.getSupportedExtensions, no = n => h.some(x => n.includes(x)); P.getExtension = function (n) { return no(n) ? null : g.call(this, n) }; P.getSupportedExtensions = function () { return l.call(this).filter(n => !no(n)) } }, o.hide.split(','))
let done; const end = new Promise(r => done = r); const t0 = Date.now()
p.on('console', m => { const t = m.text(); console.log(((Date.now() - t0) / 1000).toFixed(1) + ' ' + t); if (/^RIDE-ON/.test(t)) p.evaluate(() => { globalThis.rideReady = true }); const e = /^ENGINE-EXIT (\d+)/.exec(t); if (e) done(+e[1]) })
p.on('pageerror', e => { console.log('PAGE ERROR ' + (e.stack ?? e).toString().slice(0, 1500)); done(1) }); p.on('crash', () => { console.log('PAGE CRASHED'); done(1) })
await p.goto((o.url ?? 'http://localhost:5230') + '/?' + q); if (o.do) (async () => {
  await p.waitForFunction(() => globalThis.rideReady, null, { timeout: 0 }); let r0 = Date.now()
  for (const step of a.find(x => x.startsWith('--do=')).slice(5).split(';')) {
    const [, t, act, arg = ''] = /^([\d.]+):(\w+) ?(.*)$/.exec(step), n = arg.split(',').map(Number); await p.waitForTimeout(Math.max(0, r0 + t * 1000 - Date.now()))
    if (act === 'press') await p.keyboard.press(arg); else if (act === 'type') await p.keyboard.type(arg, { delay: 60 }); else if (act === 'shot') await p.screenshot({ path: arg }); else if (act === 'click') await p.mouse.click(n[0], n[1])
    else if (act === 'drag') { await p.mouse.move(n[0], n[1]); await p.mouse.down({ button: n[4] ? 'right' : 'left' }); await p.mouse.move(n[2], n[3], { steps: 8 }); await p.mouse.up({ button: n[4] ? 'right' : 'left' }) } else if (act === 'wheel') await p.mouse.wheel(0, n[0]); else if (act === 'end') done(0)
    else if (act === 'reload') { await p.evaluate(() => { globalThis.rideReady = false }); await p.goto((o.url ?? 'http://localhost:5230') + '/?' + (arg || q)); await p.waitForFunction(() => globalThis.rideReady, null, { timeout: 0 }); r0 = Date.now() } else if (act === 'js') console.log('JS ' + JSON.stringify(await p.evaluate(arg)))
  }
})().catch(e => { console.log('DO FAILED ' + e); done(1) })
const code = await Promise.race([end, new Promise(r => setTimeout(() => r(o.shot ? 0 : 1), (o.s ?? 120) * 1000))])
if (o.shot) await p.screenshot({ path: o.shot }); await p.waitForTimeout(500); await b.close(); process.exit(code)
