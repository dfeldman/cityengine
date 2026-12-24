// wprof.mjs 'query' OUT SECONDS [headless chromium, all threads sampled]: self and inclusive time by function per worker
import { spawn } from 'node:child_process'; import { chromium } from 'playwright'; import { mkdtempSync, writeFileSync } from 'node:fs'
const [q, out, S = '20'] = process.argv.slice(2), dir = mkdtempSync('/private/tmp/claude-501/s/604771890556/scratchpad/cp-')
const c = spawn(chromium.executablePath(), ['--headless=new', '--remote-debugging-port=9377', '--user-data-dir=' + dir, '--use-angle=metal', '--enable-gpu', '--ignore-gpu-blocklist', '--window-size=1280,800', 'about:blank'], { stdio: 'ignore' })
let v; for (let i = 0; i < 60 && !v; i++) { await new Promise(r => setTimeout(r, 250)); try { v = await (await fetch('http://127.0.0.1:9377/json/list')).json() } catch { } }
const ws = new WebSocket(v.find(t => t.type === 'page').webSocketDebuggerUrl); await new Promise(r => ws.onopen = r)
let id = 0; const wait = new Map(), ses = []; const send = (m, p = {}, s) => new Promise(r => { const i = ++id; wait.set(i, r); ws.send(JSON.stringify({ id: i, method: m, params: p, ...(s ? { sessionId: s } : {}) })) })
const t0 = Date.now(); ws.onmessage = async e => { const m = JSON.parse(e.data); if (m.id) { wait.get(m.id)?.(m.result ?? m.error); return }
  if (m.method === 'Runtime.consoleAPICalled') { const t = m.params.args.map(a => a.value ?? '').join(' '); if (/GP_TILE|RIDE-ON|READY|surfaces/.test(t)) console.log(((Date.now() - t0) / 1000).toFixed(1), t.slice(0, 140)) }
  if (m.method === 'Target.attachedToTarget') { const s = m.params.sessionId; ses.push(s); await send('Profiler.enable', {}, s); await send('Profiler.setSamplingInterval', { interval: 2000 }, s); await send('Profiler.start', {}, s); await send('Runtime.enable', {}, s) } }
await send('Runtime.enable'); await send('Page.enable'); await send('Target.setAutoAttach', { autoAttach: true, waitForDebuggerOnStart: false, flatten: true })
await send('Profiler.enable'); await send('Profiler.setSamplingInterval', { interval: 2000 }); await send('Profiler.start'); await send('Page.navigate', { url: 'http://localhost:5247/?ride&' + q })
await new Promise(r => setTimeout(r, +S * 1000)); const all = []; for (const s of [undefined, ...ses]) { const r = await Promise.race([send('Profiler.stop', {}, s), new Promise(r => setTimeout(() => r(null), 20000))]); if (r?.profile) all.push(r.profile) }
writeFileSync(out, JSON.stringify(all)); console.log('threads', all.length); c.kill(); process.exit(0)
