import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
const t0 = Date.now(); const log = []
p.on('console', (m) => { const t = m.text(); if (/mark|ms\b/.test(t) && log.length < 0) log.push(t) })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&tier=ultra${process.argv[2] ?? ''}`)
for (let i = 0; i < 80; i++) { await p.waitForTimeout(1000); const s = await p.evaluate('JSON.stringify([window.__rideBin, window.__marks && Object.keys(window.__marks).length, window.__marks?.firstFrame])'); if (i % 3 === 0) console.log(((Date.now() - t0) / 1000).toFixed(0) + 's', s); if (s.includes('firstFrame') || JSON.parse(s)[2] !== undefined && JSON.parse(s)[2] !== null) break }
console.log(await p.evaluate('JSON.stringify(window.__marks)'))
await b.close()
