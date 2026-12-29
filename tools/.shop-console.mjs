import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-angle=metal', '--enable-gpu'] })
const p = await b.newPage({ viewport: { width: 400, height: 300 } })
let done = false
p.on('console', (m) => {
  const t = m.text()
  if (!done && t.includes('float trade')) {
    done = true
    const L = t.split('\n'); const i = L.findIndex((l) => l.includes('float trade'))
    console.log(L.slice(i - 12, i + 3).join('\n'))
  }
})
await p.goto('http://localhost:5200/dash.html?city=paris-centre&at=48.8650,2.3472&freeze=1&dev=1')
await p.waitForTimeout(Number(process.env.WAIT ?? 50000))
await b.close()
