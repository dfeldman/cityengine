import { chromium } from 'playwright'
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
for (const at of process.argv.slice(2)) {
const p = await b.newPage({ viewport: { width: 700, height: 400 } })
await p.goto(`http://localhost:5200/dash.html?city=paris-centre&at=${at}&freeze=1&without=life&litter=2`)
await p.waitForFunction('window.gameReady === true && window.treesReady === true', null, { timeout: 180000 })
await p.waitForTimeout(4000)
console.log(JSON.stringify(await p.evaluate(async () => {
  const sc = window.BABYLON?.EngineStore?.LastCreatedScene, cam = sc.activeCamera
  const m = sc.materials.find((m) => m._textures?.leafTex), px = await m._textures.leafTex.readPixels(), s = 112 / 128
  const f = cam.getForwardRay().direction, e = cam.position, out = []
  for (let side = -12; side <= 12; side += 3) { let row = ''; for (let d = 2; d <= 34; d += 2) {
    const x = e.x + f.x * d - f.z * side, z = e.z + f.z * d + f.x * side
    const i = ((Math.floor(z / s) % 128 + 128) % 128) * 128 + ((Math.floor(x / s) % 128 + 128) % 128); row += px[i * 4] > 0 ? '#' : '.' } out.push(row) }
  return { score: out.join('').split('#').length - 1, view: out.join('|') }
})).slice(0, 220), at)
await p.close() }
await b.close()
