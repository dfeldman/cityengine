// GOLDEN for runtime/geo/city_state.hpp (BUILDSTEPS-MAP job J0): builds a FRESH render/city.ts City in the recorder page (:5291, the real
// scene borrowed from the game's own city), ingests the bake's tiles in index order through adaptTile, and dumps the state ingest leaves
// plus pure queries on it (waterLevelAt, dryAt, lightsIn, streetBearing, ...). Scenario: ingest all; forget two tiles; ingest them again (light path).
//   node runtime/golden/city-state.mjs city=cite-mini [out=runtime/golden/out/city-state-<city>.jsonl] [samples=3000]
// Needs the recorder server (launch config "port-recorder", :5291). One JSON line per record: {sec, ...}.
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), SAMPLES = +arg('samples', '3000')
const OUT = arg('out', `runtime/golden/out/city-state-${CITY}.jsonl`)
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 300)))
await page.goto(`http://localhost:5291/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const lines = await page.evaluate(async ({ CITY, SAMPLES }) => {
  const out = []
  const put = (sec, v) => out.push(JSON.stringify({ sec, v }))
  const g = window.__cityObj
  const City = g.constructor
  const { adaptTile } = await import('/src/map/adapt.ts')
  const { region } = await import('/src/city/region.ts')
  const base = `/cities/${CITY}/v3/`
  const index = await (await fetch(base + 'index.json')).json()
  const meta = { ...g.pkg }; delete meta.edges; delete meta.areas
  const c = new City(g.scene, meta, g.atlas, g.assets)
  const raws = []
  for (const t of index.tiles) {
    const r = await fetch(`${base}${t.tx}_${t.ty}.json`)
    if (r.ok) raws.push(await r.json())
  }
  put('meta', { city: CITY, region: index.region ?? null, order: raws.map((m) => `${m.tx},${m.ty}`), nTiles: raws.length })
  put('region', region(index.region))
  const warn = console.warn; console.warn = () => {}
  const adapt = (m) => adaptTile(m, index)
  for (const m of raws) c.ingest(adapt(m))
  const keys = [...c.ingested]
  const R = (x) => (Number.isFinite(x) ? x : null)
  const mapDump = (name, m, f) => put(name, [...m.entries()].map(([k, v]) => [k, f(v)]))
  const dump = (stage) => {
    const S = (n) => stage + ':' + n
    put(S('ingested'), [...c.ingested]); put(S('light'), [...c.light])
    mapDump(S('edgesIn'), c.edgesIn, (l) => l.map((e) => [e.id, e.a, e.b, e.points.length, e.points[0], e.points[1]]))
    put(S('nodes'), [...c.nodes.entries()].map(([id, n]) => [id, n.at.x, n.at.z, n.radius, n.walk, n.edges, n.park ? 1 : 0, n.arms.map((a) => [a.ux, a.uz, a.half, a.foot ? 1 : 0, a.surface, a.raised ? 1 : 0, a.edgeId])]))
    mapDump(S('nodesIn'), c.nodesIn, (l) => l)
    put(S('outlines'), [...c.outlines.entries()].map(([id, o]) => [id, o.x0, o.x1, o.z0, o.z1, o.lid ?? null, o.ring.flatMap((p) => [p.x, p.z])]))
    put(S('bentOutlines'), [...c.bentOutlines.entries()].map(([id, o]) => [id, o.x0, o.x1, o.z0, o.z1, o.ring.flatMap((p) => [p.x, p.z])]))
    put(S('lidList'), c.lidList.map((o) => [o.id, o.y, o.x0, o.x1, o.z0, o.z1, o.ring.length]))
    put(S('railLeaps'), [...c.railLeaps.entries()].map(([id, r]) => [id, r.length]))
    mapDump(S('signalGrid'), c.signalGrid, (l) => l.map((p) => [p.x, p.z]))
    mapDump(S('pointsIn'), c.pointsIn, (l) => l.map((p) => [p.x, p.z, p.kind]))
    mapDump(S('shopsIn'), c.shopsIn, (l) => l.map((p) => [p.x, p.z]))
    mapDump(S('tramsIn'), c.tramsIn, (l) => l.map((s) => [s.ax, s.az, s.bx, s.bz, s.cable ? 1 : 0]))
    mapDump(S('tracksIn'), c.tracksIn, (l) => l.map((s) => [s.ax, s.az, s.bx, s.bz]))
    mapDump(S('railsIn'), c.railsIn, (l) => l.map((r) => r.id))
    mapDump(S('areasIn'), c.areasIn, (l) => l.map((a) => [a.kind, a.level ?? null, a.ring.length, a.ring[0], a.tint ?? null, a.surface ?? null]))
    mapDump(S('courtsIn'), c.courtsIn, (l) => l.length)
    mapDump(S('buildingsIn'), c.buildingsIn, (l) => l.length)
    mapDump(S('plantingsIn'), c.plantingsIn, (l) => l.length)
    put(S('raisedIds'), [...c.raisedIds]); put(S('edgeSeen'), [...c.edgeSeen]); put(S('railSeen'), [...c.railSeen])
    mapDump(S('gradeIn'), c.gradeIn, (l) => l); put(S('gradeRefs'), [...c.gradeRefs.entries()])
  }
  dump('full')
  // ---- queries (pure) ----
  let s = 12345
  const rnd = () => { s = (Math.imul(s, 1103515245) + 12345) >>> 0; return s / 4294967296 }
  const bx = index.box ?? { x0: -1000, x1: 1000, z0: -1000, z1: 1000 }
  const bb = Array.isArray(bx) ? { x0: bx[0], z0: bx[1], x1: bx[2], z1: bx[3] } : bx
  const pts = []
  for (let i = 0; i < SAMPLES; i++) pts.push([bb.x0 + rnd() * (bb.x1 - bb.x0), bb.z0 + rnd() * (bb.z1 - bb.z0)])
  const edgesAll = [...c.edgesIn.values()].flat()
  edgesAll.forEach((e, i) => { if (i % 3 === 0) { const j = 2 * Math.floor(rnd() * (e.points.length / 2)); pts.push([e.points[j] + rnd() * 6 - 3, e.points[j + 1] + rnd() * 6 - 3]) } })
  const wat = []
  for (const a of c.pkg.water ?? []) for (let i = 0; i < a.ring.length; i += 2 * 8) wat.push([a.ring[i] + rnd() * 20 - 10, a.ring[i + 1] + rnd() * 20 - 10])
  pts.push(...wat)
  put('pts', pts)
  const q = (f) => pts.map(([x, z]) => f(x, z))
  put('q', {
    waterLevelAt: q((x, z) => c.waterLevelAt(x, z)), dryAt: q((x, z) => (c.dryAt(x, z) ? 1 : 0)), inWholeWater: q((x, z) => (c.inWholeWater(x, z) ? 1 : 0)),
    gradeAt: q((x, z) => c.gradeAt(x, z)), deckAt: q((x, z) => c.deckAt(x, z)),
    heightAt: q((x, z) => c.terrain.heightAt(x, z)), rawHeightAt: q((x, z) => c.terrain.rawHeightAt(x, z)),
    onOutline: q((x, z) => (c.onOutline(x, z) ? 1 : 0)), lidOver: q((x, z) => c.lidOver(x, z, 0)), trackNear: q((x, z) => (c.trackNear(x, z, 8) ? 1 : 0)),
    streetBearing: q((x, z) => c.streetBearing(x, z)), streetBearingP: q((x, z) => c.streetBearing(x, z, true)),
    edgesNear: q((x, z) => c.edgesNear(x, z)), nearQuayWall: q((x, z) => (c.nearQuayWall(x, z, 6) ? 1 : 0)), nearWallOrCut: q((x, z) => (c.nearWallOrCut(x, z) ? 1 : 0)),
  })
  const E = edgesAll
  put('qe', {
    onModelLevel: E.map((e) => (c.onModelLevel(e) ? 1 : 0)), structured: E.map((e) => (c.structured(e) ? 1 : 0)), overTracks: E.map((e) => (c.overTracks(e) ? 1 : 0)),
    bridgeWidthAt: E.map((e) => c.bridgeWidthAt(e)), flushRamp: E.map((e) => (c.flushRamp(e, false) ? 1 : 0)), flushRampLid: E.map((e) => (c.flushRamp(e, true) ? 1 : 0)),
    cutbackA: E.map((e) => c.cutback(e.a)), cutbackB: E.map((e) => c.cutback(e.b)), ids: E.map((e) => e.id),
  })
  put('lightsIn', keys.map((k) => [k, [...c.lightsIn(k)]]))
  put('ready', [...keys, '9999,9999', '-9999,3'].map((k) => [k, c.ready(k) ? 1 : 0, c.has(k) ? 1 : 0]))
  const ready2 = []
  c.exists = (k) => keys.includes(k)
  for (const k of [...keys, '9999,9999']) ready2.push([k, c.ready(k) ? 1 : 0])
  put('readyExists', ready2); c.exists = null
  // ---- scenario: forget two tiles with data, then ingest them again (the light path) ----
  const pick = keys.filter((k) => (c.buildingsIn.get(k)?.length ?? 0) > 0)
  const gone = [pick[1], pick[pick.length >> 1]].filter(Boolean)
  for (const k of gone) c.forget(k)
  put('scenario', { gone })
  dump('forgot')
  put('forgot:q', { ready: keys.map((k) => c.ready(k) ? 1 : 0), has: keys.map((k) => (c.has(k) ? 1 : 0)), gradeAt: q((x, z) => c.gradeAt(x, z)), heightAt: q((x, z) => c.terrain.heightAt(x, z)) })
  for (const m of raws) if (gone.includes(`${m.tx},${m.ty}`)) c.ingest(adapt(m))
  dump('back')
  put('back:q', { ready: keys.map((k) => c.ready(k) ? 1 : 0), has: keys.map((k) => (c.has(k) ? 1 : 0)), gradeAt: q((x, z) => c.gradeAt(x, z)), heightAt: q((x, z) => c.terrain.heightAt(x, z)) })
  console.warn = warn
  // branch coverage, printed by the driver
  const kinds = {}
  for (const l of c.pointsIn.values()) for (const p of l) kinds[p.kind] = (kinds[p.kind] ?? 0) + 1
  put('hits', {
    edges: E.length, raised: c.raisedIds.size, flush: E.filter((e) => c.flushRamp(e, false)).length, outlines: c.outlines.size, bent: c.bentOutlines.size, lids: c.lidList.length,
    railLeaps: c.railLeaps.size, signals: [...c.signalGrid.values()].reduce((n, l) => n + l.length, 0), kiosks: kinds.kiosk ?? 0, trams: [...c.tramsIn.values()].reduce((n, l) => n + l.length, 0),
    tracks: [...c.tracksIn.values()].reduce((n, l) => n + l.length, 0), rails: c.railsIn.size, shops: [...c.shopsIn.values()].reduce((n, l) => n + l.length, 0),
    retinted: [...c.areasIn.values()].flat().filter((a) => a.tint).length, retypes: c.retypes.length, nodes: c.nodes.size, lit: keys.reduce((n, k) => n + c.lightsIn(k).size, 0),
    onModel: E.filter((e) => c.onModelLevel(e)).length, wetPts: q((x, z) => c.waterLevelAt(x, z)).filter((v) => v !== null).length, gradePts: q((x, z) => c.gradeAt(x, z)).filter((v) => v !== null).length,
    structured: E.filter((e) => c.structured(e)).length, overTracks: E.filter((e) => c.overTracks(e)).length, bridgeW: E.filter((e) => c.bridgeWidthAt(e) > 0).length, kinds,
    nearQ: q((x, z) => c.nearQuayWall(x, z, 6)).filter(Boolean).length,
  })
  return out
}, { CITY, SAMPLES })
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
const hits = lines.map((l) => JSON.parse(l)).find((r) => r.sec === 'hits')
console.log(`${lines.length} records -> ${OUT}\nhits: ${JSON.stringify(hits?.v)}`)
await browser.close()
