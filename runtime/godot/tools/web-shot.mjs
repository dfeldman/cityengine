// The web game's view from the camera pose the Godot shot uses (main.gd: centre + (0,180,220) looking at the centre; Godot z = -TS z).
//   node runtime/godot/tools/web-shot.mjs --centre=cx,cy,cz_godot [--cam=...] --out=runtime/godot/shot-web.png   (recorder server :5291, cite-mini)
import { chromium } from 'playwright'
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const [cx, cy, czg] = arg('centre').split(',').map(Number)
const W = 640, H = 400, FOV = Number(arg('fov', '75')) * Math.PI / 180
const ctx = await chromium.launchPersistentContext('/private/tmp/claude-501/port-web-profile', { channel: 'chrome', headless: false, viewport: { width: W, height: H }, args: ['--ignore-gpu-blocklist'] })
const page = ctx.pages()[0] ?? await ctx.newPage()
await page.goto(`http://localhost:5291/dash.html?city=${arg('city', 'cite-mini')}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300000 })
const zts = -czg                       // centre in the TS frame
const eye = [cx, cy + 180, zts - 220], dir = [0, -180, 220], l = Math.hypot(...dir)
await page.evaluate(({ eye, dir, l, FOV }) => {
  const t = window.__city.terrain, tx = eye[0] + dir[0] / l * 25, tz = eye[2] + dir[2] / l * 25, ty = eye[1] + dir[1] / l * 25
  window.__viewLocal([eye[0], eye[1] - t.heightAt(eye[0], eye[2]), eye[2]], [tx, ty - t.heightAt(tx, tz), tz])
  window.__scene.activeCamera.fov = FOV
}, { eye, dir, l, FOV })
await page.waitForTimeout(Number(arg('settle', '40')) * 1000)
await page.evaluate(({ FOV }) => { window.__scene.activeCamera.fov = FOV }, { FOV })
await page.waitForTimeout(1000)
await page.screenshot({ path: arg('out', 'shot-web.png') })
console.log('camera now', await page.evaluate(() => { const c = window.__scene.activeCamera, p = c.globalPosition ?? c.position, d = c.getDirection(new (p.constructor)(0, 0, 1)); return [p.x, p.y, p.z, d.x, d.y, d.z, c.fov].map((v) => +v.toFixed(3)).join(',') }))
await ctx.close()
