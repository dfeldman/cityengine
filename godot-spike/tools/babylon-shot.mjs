// A browser screenshot from an exact camera pose, for side-by-side checks against the Godot port.
//   node godot-spike/tools/babylon-shot.mjs --view=fx,fz,h,tx,tz [--fov=1.02] | --pose=x,y,z,fx,fy,fz[,fov] [--at=lat,lon] [--settle=40] [--w=1440 --h=846] --out=shot.png
// The pose is Babylon world space (as dump json cam[i][1..6]); y is absolute. Own Chrome profile, so it runs beside the dumps.
import { chromium } from 'playwright'
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const [x, y, z, fx, fy, fz, fov] = arg('pose', '0,0,0,0,0,1').split(',').map(Number)
// --view=fx,fz,h,tx,tz as city_bench --view: eye h m above the ground at (fx, fz), looking at the ground at (tx, tz)
const VIEW = arg('view') ? arg('view').split(',').map(Number) : null, FOV = Number(arg('fov', '1.02'))
const W = Number(arg('w', '1440')), H = Number(arg('h', '846'))
const ctx = await chromium.launchPersistentContext('/private/tmp/claude-501/fx-probe-profile', { channel: 'chrome', headless: false, viewport: { width: W, height: H }, args: ['--ignore-gpu-blocklist'] })
const page = ctx.pages()[0] ?? await ctx.newPage()
await page.goto(`http://localhost:5200/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8735,2.3290')}&mode=debug`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300000 })
if (VIEW) console.log('BABVIEW ' + await page.evaluate(({ V, FOV }) => { window.__viewLocal([V[0], V[2], V[1]], [V[3], 0, V[4]]); window.__scene.activeCamera.fov = FOV
  // the absolute heights used (terrain.heightAt, which can sit metres off the road surface): compare-view hands them to city_bench --viewy
  const t = window.__city.terrain; return (t.heightAt(V[0], V[1]) + V[2]).toFixed(2) + ',' + t.heightAt(V[3], V[4]).toFixed(2) }, { V: VIEW, FOV }))
else await page.evaluate(({ x, y, z, fx, fy, fz, fov }) => {
  const t = window.__city.terrain, h0 = t.heightAt(x, z), tx = x + fx * 25, tz = z + fz * 25
  window.__viewLocal([x, y - h0, z], [tx, y + fy * 25 - t.heightAt(tx, tz), tz])
  if (fov) window.__scene.activeCamera.fov = fov
}, { x, y, z, fx, fy, fz, fov })
await page.waitForTimeout(Number(arg('settle', '40')) * 1000)
await page.evaluate(({ fov }) => { if (fov) window.__scene.activeCamera.fov = fov }, { fov: VIEW ? FOV : fov })
await page.waitForTimeout(1000)
await page.screenshot({ path: arg('out', 'babylon.png') })
const cp = await page.evaluate(() => { const c = window.__scene.activeCamera, p = c.globalPosition ?? c.position, d = c.getDirection(new (p.constructor)(0, 0, 1)); return [p.x, p.y, p.z, d.x, d.y, d.z, c.fov].map((v) => +v.toFixed(3)) })
console.log('camera now', cp.join(','))
await ctx.close()
