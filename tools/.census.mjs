// scene census over a ride: does anything pile up? node tools/.census.mjs <gtb 0|1> [secs=600]   (:5210, couch, ↑ ×5)
import { chromium } from 'playwright'
const [gtb = '0', secs = '600'] = process.argv.slice(2)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
await p.goto(`http://localhost:5210/?city=paris-centre&mode=couch${gtb === '1' ? '&gtb=1&gtbreset=1&gtbdone=story1,story2,story3' : ''}`)
await p.waitForFunction('window.gameReady === true', null, { timeout: 400000 })
await p.waitForTimeout(5000); await p.mouse.click(320, 200).catch(() => {})
for (let i = 0; i < 5; i++) await p.keyboard.press('ArrowUp')
const census = () => p.evaluate(() => ({ t: Math.round(performance.now() / 1000), meshes: window.__scene.meshes.length, materials: window.__scene.materials.length, nodes: window.__scene.transformNodes.length, textures: window.__scene.textures.length, geoms: window.__scene.geometries.length }))
console.log('start', JSON.stringify(await census()))
for (let i = 0; i < 4; i++) { await p.waitForTimeout(Number(secs) * 250); console.log('q' + (i + 1), JSON.stringify(await census())) }
await b.close()
