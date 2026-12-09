/**
 * LIFE CENSUS (owner, 2026-11-28: "check that planes, helicopters, birds, critters, zoo animals ... are truly appearing at the
 * expected rates"). Loads the game at a real tier with no forcing flags, jumps the rider along tours every --every metres,
 * waits for the crowd and traffic to refill, and counts what is DRAWN near the rider: bird flocks, critter groups, dogs on
 * leads, two-wheelers; aircraft by kind and distance; zoo/wild herds by state. Then visits every herd (swans, geese,
 * peacocks, deer, bison, zoo animals...) and waits for its animals. Then sits still for --sit seconds logging aircraft.
 *   node --experimental-strip-types tools/life-census.ts --city=san-francisco --tours=golden-gate-park,waterfront [--tier=phone]
 *     [--every=250] [--settle=6] [--sit=120] [--herds=1]
 * Prints a summary; the raw samples go to docs/shots/census/<city>.json.
 */
import { chromium } from 'playwright'
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { shippedDir } from './bake-files.ts'
import { unpackRide, type RideFile } from '../src/city/ridefile.ts'
import { Projection } from '../src/city/geo.ts'
import { SF_TOURS } from '../src/city/sf/tours.ts'
import { PARIS_TOURS } from '../src/city/paris/tours.ts'
import { isTunnel, nearestOnGraph, planRoute, tourEdgeCost } from '../src/sim/route.ts'

const arg = (n: string, f = ''): string => (process.argv.find((a) => a.startsWith(`--${n}=`)) ?? `=${f}`).split('=').slice(1).join('=')
const city = arg('city', 'san-francisco'), tier = arg('tier', 'phone')
const EVERY = Number(arg('every', '250')), SETTLE = Number(arg('settle', '6')), SIT = Number(arg('sit', '120'))
/** what counts as "seen near the rider" (m): the drawers' own DRAW radii */
const BIRD_R = 95, CRIT_R = 75
const tours = arg('tours').split(',').filter(Boolean).map((id) => [...PARIS_TOURS, ...SF_TOURS].find((t) => t.id === id)!)

const index = JSON.parse(readFileSync(resolve(shippedDir(city), 'index.json'), 'utf8'))
const g = unpackRide(JSON.parse(readFileSync(resolve(shippedDir(city), 'ride-bike.json'), 'utf8')) as RideFile)
const proj = new Projection(index.origin)
type P = { x: number; z: number }
const stops: { tour: string; s: number; lat: number; lon: number; bearing: number }[] = []
for (const tour of tours) {
  const line: P[] = [], pts = tour.stops.map((s) => proj.toLocal(s))
  for (let i = 1; i < pts.length; i++) {
    const s0 = nearestOnGraph(g, pts[i - 1], isTunnel)
    if (!s0) continue
    const r = planRoute(g, { edgeId: s0.edgeId, s: s0.s, reversed: false }, pts[i], nearestOnGraph(g, pts[i], isTunnel), tourEdgeCost)
    if (r) line.push(...r.line)
  }
  let run = 0, next = 0
  for (let k = 1; k < line.length; k++) {
    const a = line[k - 1], b = line[k], l = Math.hypot(b.x - a.x, b.z - a.z)
    while (next <= run + l) {
      const t = (next - run) / (l || 1), p = { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }, ll = proj.toLatLon(p)
      stops.push({ tour: tour.id, s: next, lat: ll.lat, lon: ll.lon, bearing: (Math.atan2(b.x - a.x, b.z - a.z) * 180) / Math.PI })
      next += EVERY
    }
    run += l
  }
  console.log(`${tour.id}: ${(run / 1000).toFixed(1)} km`)
}

const COUNT = `(() => {
  const cam = window.__scene.activeCamera.position, near = (o, r) => Math.hypot(o.x - cam.x, o.z - cam.z) < r
  const B = window.__birds, C = window.__critters, A = window.__aircraft, D = window.__dogs, Z = window.__zoo, T = window.__traffic
  const tally = (xs) => xs.reduce((m, k) => (m[k] = (m[k] ?? 0) + 1, m), {})
  const all = T?.traffic?.all ?? []
  return {
    birdsDrawn: B?.drawnCount ?? null, flocks: B ? tally(B.flocks.filter((f) => near(f, ${BIRD_R})).map((f) => f.spec?.name ?? '?')) : null,
    crittersDrawn: C?.drawnCount ?? null, critters: C ? tally(C.groups.filter((g) => near(g, ${CRIT_R})).map((g) => g.spec?.name ?? '?')) : null,
    dogs: D ? D.walking.size : null, walkers: window.__crowd?.all?.length ?? null,
    // why dogs are few: walkers within the dogs' 70 m, of them with a dog, and of those drawn as a body
    dog70: (() => { const ws = (window.__crowd?.all ?? []).filter((w) => near(w.at, 70)), dr = window.__strangersDrawn
      const wd = ws.filter((w) => w.dog); return [ws.length, wd.length, dr ? wd.filter((w) => dr.has(w.id)).length : -1] })(),
    cars: all.length, two: tally(all.filter((v) => v.ride).map((v) => v.ride)), twoDrawn: window.__twoWheelers?.lean?.size ?? null,
    air: A ? A.samples().map((s) => {
      const c = window.__scene.activeCamera, f = c.getForwardRay().direction, dx = s.x - cam.x, dy = s.y - cam.y, dz = s.z - cam.z
      const d = Math.hypot(dx, dy, dz), h = Math.hypot(dx, dz), fh = Math.hypot(f.x, f.z) || 1
      // the angles off the view axis: across (yaw) and up (pitch); in view inside half the vertical fov and half the horizontal
      const yaw = Math.acos(Math.max(-1, Math.min(1, (dx * f.x + dz * f.z) / (h * fh || 1))))
      const pitch = Math.atan2(dy, h) - Math.atan2(f.y, fh), vh = c.fov / 2, hh = Math.atan(Math.tan(vh) * window.__scene.getEngine().getAspectRatio(c))
      return { k: s.kind, d: Math.round(d), y: Math.round(dy), view: yaw < hh && Math.abs(pitch) < vh, el: Math.round(Math.atan2(dy, h) * 57.3) }
    }) : null,
    wild60: (window.__wildPlaced ?? []).filter((w) => Math.hypot(w[0] - cam.x, w[1] - cam.z) < 60).length,
    herds: Z ? Z.pens.filter((p) => near(p.centre, 1500)).map((p) => p.herd.name + ':' + p.state + ':' + p.beasts.length) : null,
  }
})()`

const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: { width: 480, height: 300 } })
const errs: string[] = []
page.on('pageerror', (e) => errs.push(String(e).slice(0, 200)))
page.on('requestfailed', (r) => errs.push('FAILED ' + r.url().slice(0, 160)))
page.on('console', (m) => { if (m.type() === 'error' && !m.text().includes('#define')) errs.push(m.text().slice(0, 200)) })
const first = stops[0] ?? { lat: index.start?.lat ?? 0, lon: index.start?.lon ?? 0 }
await page.goto(`${process.env.SHOTS_BASE ?? 'http://localhost:5200'}/dash.html?city=${city}&tier=${tier}&dev=1&at=${first.lat.toFixed(7)},${first.lon.toFixed(7)}`)
await page.waitForFunction('window.gameReady === true && window.riderReady === true', null, { timeout: 240_000 })
await page.waitForFunction('window.crowdReady === true', null, { timeout: 120_000 }).catch(() => console.log('(crowd never ready)'))
// the set of walkers drawn as bodies, as the dogs receive it (game.ts passes strangers.drawn)
await page.evaluate(`(() => { const D = window.__dogs; if (!D) return; const u = D.update; D.update = function (...a) { window.__strangersDrawn = a[4]; return u.apply(this, a) } })()`)
const settings = await page.evaluate(`({ ls: Object.fromEntries(Object.keys(localStorage).map((k) => [k, localStorage.getItem(k).slice(0, 300)])) })`)
const idle = () => page.waitForFunction('window.__cityIdle && window.__cityIdle()', null, { timeout: 60_000 }).catch(() => {})

const out: Record<string, unknown> = { city, tier, settings, walk: [], herds: [], sit: [] }
for (const q of stops) {
  await page.evaluate(`window.__jump(${q.lat}, ${q.lon}, ${q.bearing})`)
  await page.waitForTimeout(400); await idle(); await page.waitForTimeout(SETTLE * 1000)
  ;(out.walk as unknown[]).push({ ...q, ...(await page.evaluate(COUNT)) as object })
  process.stdout.write('.')
}
console.log()
if (arg('herds', '1') === '1') {
  const pens = await page.evaluate(`window.__zoo ? window.__zoo.pens.map((p, i) => ({ i, name: p.herd.name, species: p.herd.species, lat: p.herd.paddock.reduce((s, q) => s + q[0], 0) / p.herd.paddock.length, lon: p.herd.paddock.reduce((s, q) => s + q[1], 0) / p.herd.paddock.length })) : []`) as { i: number; name: string; species: string; lat: number; lon: number }[]
  for (const p of pens) {
    const local = proj.toLocal(p)
    // the other city's herds (the list is both cities'); `radius` is not the bake's extent
    if (Math.abs(p.lat - index.origin.lat) > 1) continue
    void local
    const jumped = await page.evaluate(`window.__jump(${p.lat}, ${p.lon}, 0)`)
    let r = ''
    for (let t = 0; t < 30; t++) {
      await page.waitForTimeout(1000)
      r = await page.evaluate(`(() => { const z = window.__zoo.pens[${p.i}], cam = window.__scene.activeCamera.position
        const vis = z.beasts.filter((b) => b.root ? b.root.isEnabled() : true).length
        return z.state + ' ' + z.beasts.length + ' beasts, ' + vis + ' enabled, cam ' + Math.round(Math.hypot(z.centre.x - cam.x, z.centre.z - cam.z)) + ' m off' })()`) as string
      if (/ [1-9]\d* beasts/.test(r)) break
    }
    ;(out.herds as unknown[]).push({ ...p, jumped, result: r })
    console.log(' ', p.name.padEnd(32), r)
  }
}
for (let t = 0; t < SIT; t += 3) { (out.sit as unknown[]).push((await page.evaluate(COUNT) as { air: unknown }).air); await page.waitForTimeout(3000) }
out.errors = errs.slice(-10)
await browser.close()
mkdirSync(resolve(import.meta.dirname, '..', 'docs/shots/census'), { recursive: true })
writeFileSync(resolve(import.meta.dirname, '..', `docs/shots/census/${city}-${tier}.json`), JSON.stringify(out, null, 1))

// summary
const walk = out.walk as Record<string, any>[]
const n = walk.length, km = (n * EVERY) / 1000
const sum = (f: (w: Record<string, any>) => Record<string, number> | null) => walk.reduce((m, w) => { for (const [k, v] of Object.entries(f(w) ?? {})) m[k] = (m[k] ?? 0) + (v as number); return m }, {} as Record<string, number>)
const hit = (f: (w: Record<string, any>) => boolean) => walk.filter(f).length
console.log(`\n${city} @ ${tier}: ${n} stops (${km.toFixed(1)} km)`)
console.log(`birds: drawn at ${hit((w) => w.birdsDrawn > 0)}/${n} stops; flocks within ${BIRD_R} m`, sum((w) => w.flocks))
console.log(`critters: drawn at ${hit((w) => w.crittersDrawn > 0)}/${n} stops; groups within ${CRIT_R} m`, sum((w) => w.critters))
console.log(`dogs: at ${hit((w) => w.dogs > 0)}/${n} stops, mean ${(walk.reduce((s, w) => s + (w.dogs ?? 0), 0) / n).toFixed(1)}; walkers mean ${(walk.reduce((s, w) => s + (w.walkers ?? 0), 0) / n).toFixed(0)}`)
const d70 = walk.map((w) => w.dog70 ?? [0, 0, 0]); console.log(`dogs, mean per stop within 70 m: walkers ${(d70.reduce((s, x) => s + x[0], 0) / n).toFixed(1)}, with a dog ${(d70.reduce((s, x) => s + x[1], 0) / n).toFixed(2)}, of those drawn ${(d70.reduce((s, x) => s + x[2], 0) / n).toFixed(2)}`)
console.log(`traffic: cars mean ${(walk.reduce((s, w) => s + w.cars, 0) / n).toFixed(0)}; two-wheelers (sum over stops)`, sum((w) => w.two), `drawn-map mean ${(walk.reduce((s, w) => s + (w.twoDrawn ?? 0), 0) / n).toFixed(1)}`)
console.log(`wild posting: a wall within 60 m at ${hit((w) => w.wild60 > 0)}/${n} stops, mean ${(walk.reduce((s, w) => s + (w.wild60 ?? 0), 0) / n).toFixed(1)}`)
const air = [...walk.map((w) => w.air ?? []), ...(out.sit as any[][])].flat() as { k: string; d: number; view?: boolean; el?: number }[]
for (const k of [...new Set(air.map((a) => a.k))]) { const xs = air.filter((a) => a.k === k), els = xs.map((a) => a.el ?? 0).sort((a, b) => a - b); console.log(`air ${k}: in the camera's view ${xs.filter((a) => a.view).length}/${xs.length}; elevation median ${els[els.length >> 1]}°`) }
const airK = [...new Set(air.map((a) => a.k))]
for (const k of airK) { const ds = air.filter((a) => a.k === k).map((a) => a.d).sort((a, b) => a - b); console.log(`air ${k}: ${ds.length} sightings, nearest ${ds[0]} m, median ${ds[ds.length >> 1]} m, <1500 m: ${ds.filter((d) => d < 1500).length}`) }
console.log('errors:', errs.slice(-5).join('\n'))
