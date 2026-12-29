// one load, every near act shot from 7 m (tinyres 200x120 unless W/H given): node tools/.busk-shots.mjs city outdir [w h]
import { chromium } from 'playwright'
const [city, out, w = 200, h = 120, at = ''] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: +w, height: +h } })
await p.goto(`http://localhost:5200/dash.html?city=${city}&dev=1&freeze=1${at ? `&at=${at}` : ''}`)
await p.waitForFunction('window.riderReady === true', null, { timeout: 150000 }).catch(() => {})
for (let i = 0; i < 40; i++) { await p.waitForTimeout(8000); const v = await p.evaluate(() => window.__entertainers?.()?.variants.length ?? 0); if (v >= 7) break }
await p.waitForTimeout(3000)
const s = await p.evaluate(() => window.__entertainers())
console.log(JSON.stringify(s.placed), 'drawn', s.drawn)
await p.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
await p.keyboard.press('KeyF')
const seen = new Set()
console.log('hot', JSON.stringify(s.hot.map((a) => [a.at, a.act, a.x, a.z, a.tops])), JSON.stringify(s.why), JSON.stringify(s.hotAt).slice(0, 600))
const list = [...s.shown.filter((a) => a.at), ...s.shown]
const only = (process.env.ONLY ?? '').split(',').filter(Boolean)
const dist = Number(process.env.DIST ?? 0)
for (const a of list) {
  if (only.length && !only.includes(a.act)) continue
  if (seen.has(a.act)) continue
  seen.add(a.act)
  const d = dist || (a.act === 'unicycle' || a.act === 'slackline' ? 8 : 3.6)
  await p.evaluate(({ a, d }) => {
    const sc = window.__scene, cam = sc.activeCamera
    const yaw = a.yaw + 0.5
    if (window.__hold) sc.onBeforeRenderObservable.remove(window.__hold)
    window.__hold = sc.onBeforeRenderObservable.add(() => {
      let tx = a.x, tz = a.z
      if (a.act === 'unicycle') { const w = sc.meshes.find((m) => m.name === 'ent.wheel')?._thinInstanceDataStorage?.matrixData; if (w) { tx = w[12]; tz = w[14] } }
      cam.position.set(tx + Math.sin(yaw) * d, a.y + d * 0.55, tz + Math.cos(yaw) * d); cam.setTarget(new cam.position.constructor(tx, a.y + 1.0, tz)) })
  }, { a, d })
  await p.waitForTimeout(1500)
  await p.screenshot({ path: `${out}/${a.act}.png` })
  console.log(a.act, a.x, a.z)
}
await b.close()
