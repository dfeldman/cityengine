// LANDMARK COVERS GOLDEN (render/city.ts coverRaised, takeEdge, coversOutline, coversBuilding, outsideCovers, inCover, coverEdges, decksNear): a fresh City in the
// recorder page (:5291) ingests every tile of a bake; covers are DERIVED FROM THE BAKE'S OWN DATA (real landmarks publish theirs from builders that are not ported
// yet): a rotated rectangle round the midpoint of every Nth raised edge (several sizes, some covering only the first half of a way), round building:part stacks and
// tall buildings, round bridge outlines, round steps / metro points. Each is fed to coverRaised in order (rebuild is recorded, not run); then the order-free queries.
//   node runtime/golden/covers.mjs city=neuilly-mini [out=runtime/golden/out/covers-<city>.jsonl] [n=14]
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'neuilly-mini'), OUT = arg('out', `runtime/golden/out/covers-${CITY}.jsonl`), N = +arg('n', '14')
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:5291/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const recs = await page.evaluate(async ({ CITY, N }) => {
  const g = window.__cityObj
  const { adaptTile } = await import('/src/map/adapt.ts')
  const base = `/cities/${CITY}/v3/`
  const index = await (await fetch(base + 'index.json')).json()
  const meta = { ...g.pkg }; delete meta.edges; delete meta.areas
  const c = new g.constructor(g.scene, meta, g.atlas, g.assets)
  c.terrain.shore = g.terrain.shore  // the game's shore (game.ts:662 seaShore: beach face + seabed held under the sea), as layers.mjs
  const warn = console.warn, info = console.info; console.warn = () => {}; console.info = () => {}
  const order = []
  for (const t of index.tiles) {
    const r = await fetch(`${base}${t.tx}_${t.ty}.json`)
    if (!r.ok) continue
    c.ingest(adaptTile(JSON.parse(await r.text()), index))
    order.push(`${t.tx},${t.ty}`)
  }
  const out = []
  const stale = []
  c.rebuild = (k) => { stale.push(k); return true }
  const rect = (cx, cz, ux, uz, hl, hw) => [[-hl, -hw], [hl, -hw], [hl, hw], [-hl, hw]].map(([a, b]) => ({ x: cx + ux * a - uz * b, z: cz + uz * a + ux * b }))
  const covers = []
  const edges = []
  for (const [k, list] of c.edgesIn) for (const e of list) edges.push(e)
  const raised = edges.filter((e) => c.raisedIds.has(e.id))
  const step = Math.max(1, Math.floor(raised.length / N))
  let q = 0
  for (let i = 0; i < raised.length; i += step, q++) {
    const e = raised[i], mid = Math.floor(e.points.length / 4) * 2
    const mx = e.points[mid], mz = e.points[mid + 1]
    const ax = e.points[Math.max(0, mid - 2)], az = e.points[Math.max(0, mid - 1)], bx = e.points[Math.min(e.points.length - 2, mid + 2)], bz = e.points[Math.min(e.points.length - 1, mid + 3)]
    let ux = bx - ax, uz = bz - az; const l = Math.hypot(ux, uz) || 1; ux /= l; uz /= l
    const h = e.heights?.[mid / 2] ?? 5
    const hl = [8, 20, 45, 120][q % 4], hw = [6, 12, 30][q % 3]
    const shift = q % 5 === 4 ? hl * 0.8 : 0   // a cover over only one end: the way runs on outside it (outsideCovers)
    const dy = [[-2, 4], [-9, -4], [h + 1, h + 30], [-5, 100]][q % 4]
    covers.push({ ring: rect(mx + ux * shift, mz + uz * shift, ux, uz, hl, hw), y0: h + dy[0], y1: h + dy[1] })
  }
  // building:part stacks and tall buildings
  const { unpackPoints } = await import('/src/city/package.ts')
  const big = []
  for (const [, list] of c.buildingsIn) for (const b of list) if ((b.minHeight ?? 0) > 0 || (b.height ?? 0) > 45 || (b.height !== undefined && b.height < 0.5)) big.push(b)
  for (let i = 0; i < big.length && i < 6; i++) {
    const r = unpackPoints((big[i * Math.max(1, Math.floor(big.length / 6))] ?? big[i]).ring)
    let mx = 0, mz = 0; for (const p of r) { mx += p.x; mz += p.z }
    mx /= r.length; mz /= r.length
    covers.push({ ring: rect(mx, mz, 1, 0, 25, 25), y0: 0, y1: 80 })
  }
  // bridge outlines
  let oi = 0
  for (const [, o] of c.outlines) { if (oi++ % 3) continue; let mx = 0, mz = 0; for (const p of o.ring) { mx += p.x; mz += p.z }; mx /= o.ring.length; mz /= o.ring.length; covers.push({ ring: rect(mx, mz, 0.6, 0.8, 30, 20), y0: -5, y1: 40 }); if (oi > 40) break }
  // metro points and steps
  let mi = 0
  for (const [, list] of c.pointsIn) for (const f of list) if (f.kind === 'metro' && mi++ < 3) covers.push({ ring: rect(f.x, f.z, 1, 0, 10, 10), y0: 0, y1: 8 })
  let si = 0
  for (const e of edges) if (e.kind === 'steps' && si++ < 3) { const m = Math.floor(e.points.length / 4) * 2; covers.push({ ring: rect(e.points[m], e.points[m + 1], 0, 1, 6, 6), y0: 0, y1: 8 }) }
  for (let i = 0; i < covers.length; i++) out.push({ sec: 'cover', i, ring: covers[i].ring.flatMap((p) => [p.x, p.z]), y0: covers[i].y0, y1: covers[i].y1 })
  // the box the "model deck" predicate covers: the middle of the third cover
  const mb = covers.length > 2 ? covers[2].ring : covers[0]?.ring ?? [{ x: 0, z: 0 }]
  const bx0 = Math.min(...mb.map((p) => p.x)), bx1 = Math.max(...mb.map((p) => p.x)), bz0 = Math.min(...mb.map((p) => p.z)), bz1 = Math.max(...mb.map((p) => p.z))
  const box = [bx0 + (bx1 - bx0) * 0.25, bx1 - (bx1 - bx0) * 0.25, bz0 + (bz1 - bz0) * 0.25, bz1 - (bz1 - bz0) * 0.25]
  out.push({ sec: 'box', box })
  // sample points for inCover
  const pts = []
  for (const cv of covers) {
    let x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18
    for (const p of cv.ring) { x0 = Math.min(x0, p.x); x1 = Math.max(x1, p.x); z0 = Math.min(z0, p.z); z1 = Math.max(z1, p.z); pts.push(p.x, p.z, p.x + 0.9, p.z, p.x - 1.1, p.z + 0.4) }
    pts.push((x0 + x1) / 2, (z0 + z1) / 2, x1 + 0.99, (z0 + z1) / 2, x1 + 1.01, (z0 + z1) / 2, x0 - 1, z1 + 1)
  }
  for (const e of edges) if (e.kind === 'steps') { const m = Math.floor(e.points.length / 4) * 2; pts.push(e.points[m], e.points[m + 1]) }
  out.push({ sec: 'pts', pts })
  // phase 1: each cover in order, the tiles dropped and the running counts
  for (let i = 0; i < covers.length; i++) {
    stale.length = 0
    c.coverRaised(covers[i])
    out.push({ sec: 'after', i, stale: [...stale], decks: c.coveredDecks.size, outlines: c.coveredOutlines.size })
  }
  out.push({ sec: 'decks', ids: [...c.coveredDecks], outlines: [...c.coveredOutlines] })
  // order-free queries
  const bl = []; let bn = 0
  for (const [, list] of c.buildingsIn) for (const b of list) { if (c.coversBuilding(b)) bl.push(bn); bn++ }
  const ic = []; for (let i = 0; i < pts.length; i += 2) if (c.inCover(pts[i], pts[i + 1])) ic.push(i / 2)
  const cleared = new Set(c.coveredOutlines); c.coveredOutlines.clear()
  const co = []; for (const [id] of c.outlines) if (c.coversOutline(id)) co.push(id)
  out.push({ sec: 'q', builds: bl, nb: bn, inCover: ic, outlines: co, outlinesBefore: [...cleared] })
  // outsideCovers of every covered way, with and without a model-deck predicate
  const oc = (e) => c.outsideCovers(e).map((p) => [Array.from(p.points), Array.from(p.heights)])
  const oc0 = {}; const oc1 = {}
  const decksSet = [...c.coveredDecks]
  for (const e of edges) if (c.coveredDecks.has(e.id)) oc0[e.id] = oc(e)
  c.modelDeck = (x, z) => x >= box[0] && x <= box[1] && z >= box[2] && z <= box[3]
  for (const e of edges) if (c.coveredDecks.has(e.id)) oc1[e.id] = oc(e)
  c.modelDeck = null
  out.push({ sec: 'oc', ids: decksSet, oc0, oc1 })
  // landmark-first order: clear the taken ways, then every tile's coverEdges (and decksNear) in tile order
  c.coveredDecks.clear()
  for (const k of order) c.coverEdges(k)
  out.push({ sec: 'cedges', ids: [...c.coveredDecks] })
  c.coveredDecks.clear()
  for (const k of order) { c.coverEdges(k); c.decksNear(k) }
  out.push({ sec: 'dn', ids: [...c.coveredDecks], walk: [...c.deckWalk] })
  console.warn = warn; console.info = info
  return out
}, { CITY, N })
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, recs.map((r) => JSON.stringify(r)).join('\n') + '\n')
console.log(`${recs.length} records -> ${OUT}`)
await browser.close()
