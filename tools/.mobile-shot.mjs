import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle','--use-angle=metal','--ignore-gpu-blocklist'] })
for (const [city, out] of [['paris-centre', process.argv[2]], ['san-francisco', process.argv[3]]]) {
  const p = await b.newPage({ viewport: { width: 390, height: 844 }, deviceScaleFactor: 0.5 })
  await p.goto(`http://localhost:5310/dash.html?city=${city}&tier=ultra&cars=1`)
  await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
  await p.waitForTimeout(8000); await p.keyboard.press('x'); await p.waitForTimeout(10000); await p.screenshot({ path: out }); await p.close() }
await b.close()
