// Jump to A, sample the ground round the rider, jump far away and back, sample again: the grade that forgets must come back the same
import { chromium } from 'playwright'
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: { width: 390, height: 844 } })
await page.goto('http://localhost:5200/dash.html?city=paris-centre&tier=ultra&mode=debug')
await page.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 400_000 })
const A = [48.8606, 2.3376], B = [48.8867, 2.3431]
const sample = () => page.evaluate(`(() => { const c = window.__city, cam = window.__scene.activeCamera.position, o = []; let s = 5; const q = () => (s = (s * 16807) % 2147483647) / 2147483647
  window.__c0 ??= { x: cam.x, z: cam.z }
  for (let i = 0; i < 3000; i++) { const x = window.__c0.x + (q() - 0.5) * 500, z = window.__c0.z + (q() - 0.5) * 500; o.push(c.terrain.heightAt(x, z), c.terrain.grassHeightAt(x, z)) } return o })()`)
await page.evaluate(`window.__jump(${A[0]}, ${A[1]})`); await page.waitForTimeout(25000)
const a = await sample()
const n1 = await page.evaluate('window.__city.grade.segsOf.size')
await page.evaluate(`window.__jump(${B[0]}, ${B[1]})`); await page.waitForTimeout(25000)
const n2 = await page.evaluate('window.__city.grade.segsOf.size') + ' (A tile 0 refs ' + await page.evaluate(`[...window.__city.gradeIn.keys()].length`) + ' tiles)'
await page.evaluate(`window.__jump(${A[0]}, ${A[1]})`); await page.waitForTimeout(25000)
const b = await sample()
console.log('grade streets: A', n1, '→ B', n2, '→ A', await page.evaluate('window.__city.grade.segsOf.size'))
let diff = 0, worst = 0
for (let i = 0; i < a.length; i++) { const d = Math.abs(a[i] - b[i]); if (d > 1e-6) diff++; worst = Math.max(worst, d) }
console.log('samples', a.length, 'differ', diff, 'worst', worst.toFixed(3))
await browser.close()
