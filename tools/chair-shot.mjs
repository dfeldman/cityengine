/**
 * A still of a stranger in a wheelchair (render/crowd-baked.ts + render/wheelchair.ts), side-on, via the :5200 dev server.
 *   node tools/chair-shot.mjs <out.png> [city=paris-centre] [side m=2.6] [up m=0.9] [w=480] [h=300] [wait s=4] [nth=0]
 * Loads with ?chairs=1 (every group of one or two in a chair). KIND=pram / KIND=skate frames a pram pusher or a skater instead.
 */
import { chromium } from 'playwright'
const [out, city = 'paris-centre', side = '2.6', up = '0.9', W = '480', H = '300', wait = '4', nth = '0'] = process.argv.slice(2)
const KIND = ['pram', 'skate'].includes(process.env.KIND) ? process.env.KIND : 'chair'
const Q = { chair: 'chairs', pram: 'prams', skate: 'skaters' }[KIND]
const MESH = { chair: 'crowdChair', pram: 'crowdPram', skate: 'crowdSkater' }[KIND]
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await (await b.newContext({ viewport: { width: +W, height: +H } })).newPage()
const errs = []
p.on('console', (m) => { if (m.type() === 'error' || /chair/i.test(m.text())) errs.push(m.text().slice(0, 200)) })
p.on('pageerror', (e) => errs.push('PAGEERR ' + String(e).slice(0, 300)))
await p.goto(`http://localhost:5200/dash.html?city=${city}&dev=1&${Q}=1`)
try {
  await p.waitForFunction('window.crowdReady === true', null, { timeout: 400000 })
  await p.waitForFunction(`(window.__scene?.meshes ?? []).some((m) => m.name.startsWith("${MESH}"))`, null, { timeout: 120000 })
} catch (e) { console.log('TIMEOUT', String(e).slice(0, 120), errs.filter((x) => !x.includes('#define')).slice(-6).join('\n')); await b.close(); process.exit(1) }
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.evaluate(`(() => {
  const sc = window.__scene, cam = sc.activeCamera, C = window.__crowd
  sc.onBeforeRenderObservable.add(() => {
    const rid = window.__pkg ? null : null
    const ws = C.walkers.filter((w) => w.${KIND})
    const cp = cam.position
    ws.sort((a, b) => Math.hypot(a.at.x - cp.x, a.at.z - cp.z) - Math.hypot(b.at.x - cp.x, b.at.z - cp.z))
    window.__chairsSeen = ws.length
    const k = window.__chairPick ??= ws[Math.min(ws.length - 1, ${nth})]; if (!k) return
    const h = k.heading, rx = Math.cos(h), rz = -Math.sin(h), y = (k.y ?? 0)
    const fx = Math.sin(h), fz = Math.cos(h)
    const gy = k.y ?? window.__terrainAt(k.at.x, k.at.z).drawn
    cam.position.set(k.at.x + rx * ${side} + fx * 0.8, (gy ?? window.__chairY ?? 0) + ${up}, k.at.z + rz * ${side} + fz * 0.8)
    cam.setTarget(new cam.position.constructor(k.at.x, (gy ?? window.__chairY ?? 0) + 0.6, k.at.z))
  })
})()`)
await p.waitForTimeout(+wait * 1000)
console.log('chairs', await p.evaluate('window.__chairsSeen'))
if (process.env.DBG) console.log(await p.evaluate(process.env.DBG))
await p.screenshot({ path: out })
console.log(errs.slice(-5).join('\n'))
await b.close()
