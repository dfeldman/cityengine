/** Forces a helicopter flyby or a bird flock (render/aircraft.ts) and screenshots it nearest while on screen.
 *   node tools/flyby-shot.mjs <outdir> heli|flock <city> <lat,lon>   → <outdir>/pass-<what>.png; logs distance/height/NDC */
import { chromium } from 'playwright'
const [dir, what, city, at] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] })
const p = await (await b.newContext({ viewport: { width: 960, height: 600 } })).newPage()
const errs = []; p.on('pageerror', (e) => errs.push(String(e).slice(0, 200)))
await p.goto(`http://localhost:5200/dash.html?city=${city}&tier=phone&dev=1&at=${at}`)
await p.waitForFunction('window.riderReady === true && !!window.__aircraft', null, { timeout: 240000 })
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.waitForTimeout(3000)
const pos = `(() => { const c = window.__scene.activeCamera.globalPosition; return { x: c.x, z: c.z } })()`
await p.evaluate(`(() => { const A = window.__aircraft; A.flybyClock = A.flockClock = 999; A.flocks.length = 0; A.helis.forEach(h => h.flyby = false)
  ${what === 'heli' ? `A.startFlyby(A.helis[0], ${pos})` : `A.startFlock(${pos})`} })()`)
let best = null
for (let i = 0; i < 240; i++) {
  await p.waitForTimeout(200)
  const f = await p.evaluate(`(() => { const A = window.__aircraft, c = window.__scene.activeCamera, P = c.globalPosition
    const o = ${what === 'heli' ? 'A.helis[0]' : 'A.flocks[0]'}; if (!o) return null
    const V = P.constructor, n = V.TransformCoordinates(new V(o.x, o.y, o.z), window.__scene.getTransformMatrix())
    const F = c.getDirection(V.Forward()); const front = (o.x - P.x) * F.x + (o.y - P.y) * F.y + (o.z - P.z) * F.z > 0
    return { front, d: Math.round(Math.hypot(o.x - P.x, o.y - P.y, o.z - P.z)), up: Math.round(o.y - P.y), sx: +n.x.toFixed(2), sy: +n.y.toFixed(2), kind: o.kind?.name, n: o.birds?.length } })()`)
  if (!f) break
  if (i % 10 === 0) console.log(JSON.stringify(f))
  const vis = f.front && Math.abs(f.sx) < 0.85 && f.sy < 0.85 && f.sy > -0.85
  if (vis && (!best || f.d < best.d)) { best = f; await p.screenshot({ path: `${dir}/pass-${what}.png` }) }
  if (best && f.d > best.d + 150) break
}
console.log('best', JSON.stringify(best), errs.slice(0, 3).join(' | '))
await b.close()
