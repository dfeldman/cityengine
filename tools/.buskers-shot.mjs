// one load, every near act shot from 7 m (tinyres 200x120 unless W/H given): node tools/.busk-shots.mjs city outdir [w h]
import { chromium } from 'playwright'
const [city, out, w = 200, h = 120] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: +w, height: +h } })
await p.goto(`http://localhost:5200/dash.html?city=${city}&dev=1`)
await p.waitForFunction('window.riderReady === true', null, { timeout: 150000 }).catch(() => {})
for (let i = 0; i < 40; i++) { await p.waitForTimeout(8000); const v = await p.evaluate(() => window.__buskers?.()?.variants.length ?? 0); if (v >= 7) break }
await p.waitForTimeout(3000)
const s = await p.evaluate(() => window.__buskers())
console.log(JSON.stringify(s.placed), 'drawn', s.drawn, JSON.stringify(s.nearest.map(n=>[n.what,n.d,n.blocked])))
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.keyboard.press('KeyF')
const seen = new Set()
for (const a0 of s.nearest) {
  if (seen.has(a0.what)) continue
  await p.evaluate(({ a }) => window.__buskerPin(a.x, a.z), { a: a0 })
  await p.waitForTimeout(1200)
  const st = await p.evaluate(() => window.__buskers())
  const a = st.nearest.find((n) => Math.abs(n.x - a0.x) < 0.01 && Math.abs(n.z - a0.z) < 0.01)
  if (!a || a.blocked !== false) { console.log('skip', a0.what, a ? a.blocked : 'gone', a ? a.d : ''); continue }
  seen.add(a.what)
  const d = 2.2
  await p.evaluate(({ a, d, ang }) => {
    const sc = window.__scene, cam = sc.activeCamera
    const yaw = a.yaw + ang
    if (window.__hold) sc.onBeforeRenderObservable.remove(window.__hold)
    window.__hold = sc.onBeforeRenderObservable.add(() => { cam.position.set(a.x + Math.sin(yaw) * d, a.y + 1.4, a.z + Math.cos(yaw) * d); cam.setTarget(new cam.position.constructor(a.x, a.y + 1.2, a.z)) })
  }, { a, d, ang: +process.env.ANG || 0.25 })
  await p.waitForTimeout(1500)
  await p.screenshot({ path: `${out}/${a.what}.png` })
  console.log(a.what, a.x, a.z)
}
await b.close()
