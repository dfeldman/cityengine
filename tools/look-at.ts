import { VIEWPORT } from './shot-size.ts'
/**
 * Freeze, then point the camera at the first thin instance of a named mesh and screenshot it — for
 * checking a model that is somewhere in the city but not in any spot's view.
 *   npx tsx tools/look-at.ts --city=san-francisco --mesh=trams --out=/path/shot.png
 *   node --experimental-strip-types tools/look-at.ts --city=paris-marais --start=35 --at=-360,-452 --out=…
 *     (--at looks at a world point instead of a mesh; the rider starts on the street nearest it, so its tiles stream)
 */
import { chromium } from 'playwright'
import { shotLock } from './shot-lock.ts'
import { freshStart, freshCheck } from './shot-fresh.ts'
import { readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { Projection } from '../src/city/geo.ts'
const arg = (n: string, f = ''): string => {
  const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`))
  return h ? h.slice(n.length + 3) : f
}
const city = arg('city', 'san-francisco')
// --at=x,z is a WORLD point in metres; --ll=lat,lon is a geographic point, converted through the city's projection (the
// lat/lon given to --at were read as metres, which put every shot near the city origin, 2026-12-06)
let at: number[] | null = arg('at') ? arg('at').split(',').map(Number) : null
if (arg('ll')) {
  const [llat, llon] = arg('ll').split(',').map(Number)
  const { origin } = JSON.parse(readFileSync(resolve(import.meta.dirname, '..', 'public', 'cities', city, 'v3', 'index.json'), 'utf8')) as { origin: { lat: number; lon: number } }
  const p = new Projection(origin).toLocal({ lat: llat, lon: llon })
  at = [p.x, p.z]
}
/*
 * Where the rider starts. `?start=<edge>` only takes when that edge's tile is in the graph at load, so a point
 * away from the city's own start (Civic Center, 2026-10-21) silently fell back to Nob Hill: the tiles round the
 * point never streamed and every shot was an empty field. `?at=lat,lon` searches the whole city, so --at starts
 * there, converted through the baked index's origin.
 */
let place = arg('start') ? `&start=${arg('start')}&freeze=1` : ''
if (at) {
  const { origin } = JSON.parse(readFileSync(resolve(import.meta.dirname, '..', 'public', 'cities', city, 'v3', 'index.json'), 'utf8')) as { origin: { lat: number; lon: number } }
  // the city's own projection (src/city/geo.ts, R = 6378137): a private R of 6371000 put the start 0.11 % of the distance
  // from the origin off — 5 m at the Cité U, more at La Défense or Versailles
  const { lat, lon } = new Projection(origin).toLatLon({ x: at[0], z: at[1] })
  place = `&at=${lat.toFixed(7)},${lon.toFixed(7)}&freeze=1`
}
/*
 * Several views from ONE load (a load is ~55 s, a view ~1 s): repeat --view, each a space-separated list of
 * key=value overriding the flags above for that picture: out, at, bearing, dist, lift, height, pitch, from, aimh, fov,
 * res (tiny|low|med|hi).
 *   --view='out=/s/a.png bearing=30 dist=8' --view='out=/s/b.png bearing=120 dist=8 res=low'
 * With no --view, the flags make the one picture, as before. Diagnostics (--probe, --eval, --ray…) run after the last.
 * After the last picture the code on disk is checked against what the page ran (shot-fresh.ts); if it does not match,
 * the page is reloaded and every view taken again (SHOTS_FRESH_TRIES, default 2 reloads), then STALE and exit 3.
 */
type View = Record<string, string>
const RES: Record<string, { width: number; height: number }> = { tiny: { width: 175, height: 100 }, low: { width: 350, height: 200 }, med: { width: 700, height: 400 }, hi: { width: 1400, height: 800 } }
// (--views='spec|spec|…' is the same list in one flag: shoot-landmark.sh passes VIEWS through it)
const viewArgs = process.argv.slice(2).flatMap((a) => a.startsWith('--view=') ? [a.slice(7)] : a.startsWith('--views=') ? a.slice(8).split('|') : []).filter((s) => s.trim())
const views: View[] = viewArgs.length
  ? viewArgs.map((s) => Object.fromEntries(s.trim().split(/\s+/).map((kv) => { const i = kv.indexOf('='); return [kv.slice(0, i), kv.slice(i + 1)] })))
  : [{}]
for (const v of views) {
  if (!(v.out ?? arg('out'))) { console.log(`a view has no out=: ${JSON.stringify(v)}`); process.exit(2) }
  if (v.res && !RES[v.res]) { console.log(`res=${v.res}: use tiny, low, med or hi`); process.exit(2) }
}
const va = (v: View, n: string, f = ''): string => v[n] ?? arg(n, f)

await shotLock()
const BASE = process.env.SHOTS_BASE ?? 'http://localhost:5200'
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: VIEWPORT })
const TRIES = 1 + Number(process.env.SHOTS_FRESH_TRIES ?? 2)
let fresh = { ok: false, note: '', why: '' }
let found: number[] | null = null
for (let attempt = 1; attempt <= TRIES && !fresh.ok; attempt++) {
  if (attempt > 1) { console.log(`reloading: ${fresh.why}`); await page.waitForTimeout(1500) }
  const start = freshStart(page)
  await page.setViewportSize(VIEWPORT)
  await page.goto(`${BASE}/dash.html?city=${city}${place}&dev=1${arg('without') ? `&without=${arg('without')}` : ''}${arg('extra') ? `&${arg('extra')}` : ''}`)
  // (or the city idle with its ground answering: the rider's own model can hang headless, 2026-11-11, and no shot was written)
  await page.waitForFunction('window.riderReady === true || (!!window.__heightAt && !!window.__cityIdle && window.__cityIdle())', null, { timeout: Number(process.env.SHOTS_LOAD_MS ?? 120_000) })
  // the tiles round the rider, and the landmarks on them, arrive after the rider does
  await page.waitForFunction('window.__cityIdle && window.__cityIdle()', null, { timeout: 90_000 }).catch(() => {})
  await page.waitForTimeout(3000)
  // --waitfor=<js expression> waits (up to 90 s) until it is truthy, for things built after the city idles (e.g. 'window.__diners().drawn')
  if (arg('waitfor')) await page.waitForFunction(arg('waitfor')!, null, { timeout: Number(arg('waitms', '90000')) }).catch(() => console.log('waitfor timed out'))
  // the HUD, the pause banner and the delivery offer: the picture is of the city
  await page.addStyleTag({ content: 'body * { visibility: hidden !important } canvas { visibility: visible !important }' })
  await page.keyboard.press('KeyF')
  await page.waitForTimeout(300)
  // a world point is on the GROUND there, not at y = 0 (Civic Center's ground is −66 m in SF's frame: a camera
  // "3.5 × dist up" from 0 stood under the terrain)
  found = at ? [at[0], await page.evaluate(`window.__heightAt(${at[0]}, ${at[1]})`) as number, at[1]] : await page.evaluate(`(() => {
    const sc = window.__scene
    const m = sc.meshes.find((x) => x.name === '${arg('mesh', 'trams')}')
    if (!m || !m.thinInstanceCount) return null
    const b = m._thinInstanceDataStorage.matrixData
    return [b[12], b[13], b[14]]
  })()`)
  if (!found) { console.log('no instance'); process.exit(0) }
  // --only=Name hides every building and landmark mesh except landmarks whose entry name contains Name (judge one model with nothing in front); --aimh=m raises the aim point m above the target's ground
  if (arg('only')) await page.evaluate(`(() => { const n = ${JSON.stringify(arg('only'))}; for (const m of window.__scene.meshes) if (m.name.startsWith('b:') || (m.name.startsWith('landmark:') && !m.name.includes(n))) m.isVisible = false })()`)
  // --hide=a,b hides every mesh whose name starts with one of them (which mesh draws what)
  if (arg('hide')) await page.evaluate(`(() => { const ps = ${JSON.stringify((arg('hide') ?? '').split(','))}; for (const m of window.__scene.meshes) if (ps.some((p) => m.name.startsWith(p))) m.isVisible = false })()`)
  for (const v of views) await shoot(v, found)
  fresh = await freshCheck(start, BASE)
}

async function shoot(v: View, found: number[]) {
  if (v.res) await page.setViewportSize(RES[v.res])
  let [x, y, z] = found
  // at=x,z looks at another point from the same load (it should lie in the tiles already loaded round --at)
  if (v.at) { [x, z] = v.at.split(',').map(Number); y = await page.evaluate(`window.__heightAt(${x}, ${z})`) as number }
  // --dist=8 stands the camera eight times further off, for something the size of a building
  const k = Number(va(v, 'dist', '1'))
  // --bearing=23 stands the camera out along that compass bearing from the point (to face a facade that faces it)
  const b = va(v, 'bearing') ? (Number(va(v, 'bearing')) * Math.PI) / 180 : null
  const cx = b === null ? x + 9 * k : x + Math.sin(b) * 11.4 * k
  const cz = b === null ? z + 7 * k : z + Math.cos(b) * 11.4 * k
  const lift = Number(va(v, 'lift', '1.5'))
  // --height=60 puts the camera that many metres up (instead of 3.5 × dist), looking down at the point at
  // --pitch degrees below the horizon: the way to see a landmark over the roofs round it
  const height = va(v, 'height') ? Number(va(v, 'height')) : null
  const pitch = va(v, 'pitch') ? (Number(va(v, 'pitch')) * Math.PI) / 180 : null
  let px = cx, py = y + 3.5 * k, pz = cz
  // --from=x,z,h stands the camera exactly there, h metres above the looked-at point's ground
  let ty = y
  if (va(v, 'from')) {
    const [fx, fz, fh] = va(v, 'from').split(',').map(Number)
    px = fx; pz = fz
    // h above the GROUND there, and the looked-at point on its ground too
    py = (await page.evaluate(`window.__heightAt(${fx}, ${fz})`) as number) + fh
    ty = await page.evaluate(`window.__heightAt(${x}, ${z})`) as number
  }
  if (height !== null && pitch !== null && b !== null) {
    const back = height / Math.tan(pitch)
    px = x + Math.sin(b) * back
    pz = z + Math.cos(b) * back
    py = y + height
  }
  await page.evaluate(`(() => {
    const sc = window.__scene
    const cam = sc.activeCamera
    // --fov=70 widens the lens (degrees, vertical): a whole front from across a narrow street
    ${va(v, 'fov') ? `cam.fov = ${(Number(va(v, 'fov')) * Math.PI) / 180}` : ''}
    if (window.__lookHold) sc.onBeforeRenderObservable.removeCallback(window.__lookHold)
    window.__lookHold = () => { cam.position.set(${px}, ${py}, ${pz}); cam.setTarget(new cam.position.constructor(${x}, ${ty} + ${va(v, 'aimh') ? Number(va(v, 'aimh')) : height !== null ? 8 : lift * k}, ${z})) }
    sc.onBeforeRenderObservable.add(window.__lookHold)
  })()`)
  await page.waitForTimeout(Number(process.env.SHOTS_SETTLE ?? 1500)) // SHOTS_SETTLE=40000: statues load only once the camera is placed
  await page.screenshot({ path: va(v, 'out') })
}

// --bridges=Name prints what each bridge structure whose name contains it was built from (needs --extra=probe=1: render/bridge-structures.ts)
if (arg('bridges')) console.log('bridges', JSON.stringify(await page.evaluate(`Object.fromEntries(Object.entries(window.__bridges ?? {}).filter(([k]) => ${JSON.stringify(arg("bridges"))} === "*" || k.includes(${JSON.stringify(arg("bridges"))})))`)))
// --print=<js expression>: log a page value (e.g. window.__ivy.slice(0,20)) after the tiles are in
if (arg('print')) console.log('print', JSON.stringify(await page.evaluate(arg('print'))))
// --names lists the meshes whose names start with one of the given prefixes, with their rendering group
if (arg('names')) console.log('names', JSON.stringify(await page.evaluate(`window.__scene.meshes.filter((m) => ${JSON.stringify((arg('names') ?? '').split(','))}.some((p) => m.name.startsWith(p))).map((m) => m.name + '@' + m.renderingGroupId + (m.isEnabled() ? '' : '(off)')).slice(0, 60)`)))
// --probe=x,y reports which building is drawn at that screen point (needs --extra=pick=1)
if (arg('probe')) {
  const [px2, py2] = arg('probe')!.split(',').map(Number)
  console.log('probe', JSON.stringify(await page.evaluate(`window.__pickBuilding(${px2}, ${py2})`)))
  // and whatever mesh at all is drawn there
  console.log('any', JSON.stringify(await page.evaluate(`(() => { const s = window.__scene; for (const m of s.meshes) m.isPickable = true; const h = s.pick(${px2}, ${py2}); return h && h.hit ? { mesh: h.pickedMesh.name, at: h.pickedPoint.asArray().map((v) => Math.round(v * 10) / 10) } : null })()`)))
}
// --eval=<js expression> prints its JSON value once the shot is taken (window.__scene etc.)
if (arg('eval')) console.log('eval', JSON.stringify(await page.evaluate(arg('eval'))))
// --probeall=x,y;x,y lists every mesh the screen ray through each pixel hits, nearest first, with its distance and render group: what
// a later group's drawing shows through (the ground groups clear depth, render/city.ts setupGroundLayers)
if (arg('probeall')) {
  for (const q of arg('probeall')!.split(';')) {
    const [px2, py2] = q.split(',').map(Number)
    console.log('probeall', q, JSON.stringify(await page.evaluate(`(() => { const s = window.__scene; for (const m of s.meshes) m.isPickable = true
      const r = s.createPickingRay(${px2}, ${py2}, null, s.activeCamera)
      return (s.multiPickWithRay(r) ?? []).filter((h) => h.pickedMesh.isVisible && h.pickedMesh.isEnabled()).sort((a, b) => a.distance - b.distance).slice(0, 10).map((h) => [h.pickedMesh.name.slice(0, 36), h.pickedMesh.renderingGroupId, Math.round(h.distance * 10) / 10]) })()`)))
  }
}
// --ray=x,z lists every mesh a vertical ray hits there, top down, with its height: what is stacked on what
if (arg('ray')) {
  for (const q of arg('ray')!.split(';')) {
  const [rx, rz] = q.split(',').map(Number)
  console.log('ray', rx, rz, JSON.stringify(await page.evaluate(`(() => { const s = window.__scene, P = s.activeCamera.position.constructor; for (const m of s.meshes) m.isPickable = true
    const r = new (s.createPickingRay(1, 1, null, s.activeCamera).constructor)(new P(${rx}, 120, ${rz}), new P(0, -1, 0), 200)
    return (s.multiPickWithRay(r) ?? []).map((h) => [h.pickedMesh.name.slice(0, 40), Math.round(h.pickedPoint.y * 100) / 100]).sort((a, b) => b[1] - a[1]) })()`)))
  }
}
console.log('camera', JSON.stringify(await page.evaluate('window.__scene.activeCamera.position.asArray().map((v) => Math.round(v * 10) / 10)')))
console.log('instance at', found)
await browser.close()
console.log(fresh.ok ? `wrote ${views.map((v) => va(v, 'out')).join(' ')}; ${fresh.note}` : `STALE: ${fresh.why} — the pictures may show an older version of the code`)
if (!fresh.ok) process.exit(3)
