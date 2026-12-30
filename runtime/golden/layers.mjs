// LAYER-LEVEL GOLDEN (J10): per tile of a bake, the meshes one TileLayer (render/quays.ts, bridge-structures.ts, stairs.ts) builds, in the tile-section golden's
// record format ({sec:'mesh', tile, cfg: <layer>, i, name, group, mat, nv, ni, hP, hN, hU, hC, hI}): the layer's meshes in order, each followed by its
// child meshes (quays: the water seam, the three depth-only copies). {sec:'fx', tile, cfg, nMeshes, trees:[...]} carries the non-mesh output (quays' tree plantings).
// A fresh City in the recorder page (:5291), every tile of the bake adapted (no prepare), nearOf over them, then the layer's buildSteps run to the end.
//   node runtime/golden/layers.mjs city=cite-mini layer=quays [out=runtime/golden/out/layers-<layer>-<city>.jsonl] [tiles=tx,tz;tx,tz] [full=tx,tz]
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), LAYER = arg('layer', 'quays'), OUT = arg('out', `runtime/golden/out/layers-${LAYER}-${CITY}.jsonl`)
const WANT = arg('tiles', '') ? arg('tiles', '').split(';') : null
const FULL = arg('full', '')
const PORT = arg('port', '5291'), NOSHORE = arg('noshore', '') === '1'  // noshore=1: the fresh City without the game's shore (to see what it changes)
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:${PORT}/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const tiles = await page.evaluate(async ({ CITY, WANT, LAYER, NOSHORE }) => {
  const g = window.__cityObj
  const { adaptTile } = await import('/src/map/adapt.ts')
  const { nearOf, MemoryTiles } = await import('/src/city/tiles.ts')
  const { region } = await import('/src/city/region.ts')
  const base = `/cities/${CITY}/v3/`
  const index = await (await fetch(base + 'index.json')).json()
  const meta = { ...g.pkg }; delete meta.edges; delete meta.areas
  const c = new g.constructor(g.scene, meta, g.atlas, g.assets)
  c.pickable = true
  // the game's shore on the fresh City's ground (game.ts:662 city.terrain.shore = seaShore(...): the beach face, the seabed held under the sea),
  // set before any tile drapes its ground — without it the recorder's ground stood over the game's along the sea (SF stairs at Ocean Beach / Lands End)
  if (!NOSHORE) c.terrain.shore = g.terrain.shore
  const warn = console.warn; console.warn = () => {}
  const map = new Map(), want = []
  for (const t of index.tiles) {
    const r = await fetch(`${base}${t.tx}_${t.ty}.json`)
    if (!r.ok) continue
    const j = await r.text()
    const td = adaptTile(JSON.parse(j), index)
    c.ingest(adaptTile(JSON.parse(j), index))
    map.set(`${t.tx},${t.ty}`, td)
    const k = `${t.tx},${t.ty}`
    if (WANT ? WANT.includes(k) : true) want.push(k)
  }
  console.warn = warn
  const pkg = { ...meta, areas: [] }
  const rg = region(meta.region)
  const trees = new Map()
  let layer
  if (LAYER === 'quays') {
    const { quaysLayer } = await import('/src/render/quays.ts')
    layer = quaysLayer(g.scene, pkg, c.terrain, rg.riverDrop ?? 0, rg.lowerQuays, index.quayWalls ?? meta.quayWalls)
    layer.plantWith((key, ps) => trees.set(key, ps))
  } else if (LAYER === 'bridge-structures') {
    const { bridgeStructuresLayer, PARIS_BRIDGES, STEEL_OVER_WATER } = await import('/src/render/bridge-structures.ts')
    layer = bridgeStructuresLayer(g.scene, pkg, c.terrain, rg.riverDrop ?? 0, meta.region === 'paris' ? PARIS_BRIDGES : {}, (id) => c.coversOutline(id), meta.region === 'paris' ? undefined : STEEL_OVER_WATER)
  } else if (LAYER === 'stairs') {
    const { stairsLayer } = await import('/src/render/stairs.ts')
    const { SF_STAIRWAYS } = await import('/src/render/landmarks/sf/stairways.ts')
    const { Projection } = await import('/src/city/geo.ts')
    layer = stairsLayer(g.scene, c.terrain, meta.region === 'san-francisco' ? SF_STAIRWAYS : {}, (x, z) => c.inCover(x, z),
      (rg.rainbowStairs ?? []).map((r) => ({ ...new Projection(meta.origin).toLocal({ lat: r.lat, lon: r.lon }), radius: r.radius })))
  }
  window.__exists = new Set(index.tiles.map((t) => `${t.tx},${t.ty}`)); window.__layer = layer; window.__map = new MemoryTiles(map); window.__nearOf = nearOf; window.__trees = trees; window.__TILE = index.tile
  return want
}, { CITY, WANT, LAYER, NOSHORE })
console.log(`${tiles.length} tiles to build`)
const out = []
for (const k of tiles) {
  const recs = await page.evaluate(({ k, FULL }) => {
    const fnv = (arr) => { const u8 = new Uint8Array(arr.buffer, arr.byteOffset, arr.byteLength); let h = 0x811c9dc5; for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) } return (h >>> 0).toString(16).padStart(8, '0') }
    const f32 = (a) => (a ? (a instanceof Float32Array ? a : new Float32Array(a)) : new Float32Array(0))
    const near = window.__nearOf(window.__map, k, (kk) => window.__exists.has(kk))
    if (!near) return [{ sec: 'fx', tile: k, cfg: window.__layer.name, nMeshes: -1 }]
    const [tx, tz] = k.split(',').map(Number), T = window.__TILE
    const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
    let ms
    if (window.__layer.buildSteps) { const g = window.__layer.buildSteps(near, rect); for (;;) { const r = g.next(); if (r.done) { ms = r.value; break } } }
    else ms = window.__layer.build(near, rect)
    const all = []
    for (const m of ms) { all.push(m); for (const c of m.getChildMeshes()) all.push(c) }
    const rows = all.map((m, i) => {
      const P = f32(m.getVerticesData('position')), N = f32(m.getVerticesData('normal')), U = f32(m.getVerticesData('uv')), C = f32(m.getVerticesData('color'))
      const I = new Uint32Array(m.getIndices() ?? [])
      const r = { sec: 'mesh', tile: k, cfg: window.__layer.name, i, name: m.name, group: m.renderingGroupId, mat: m.material?.name ?? null, nv: P.length / 3, ni: I.length, hP: fnv(P), hN: fnv(N), hU: fnv(U), hC: fnv(C), hI: fnv(I) }
      if (FULL === k) r.full = { P: Array.from(P), N: Array.from(N), U: Array.from(U), C: Array.from(C), I: Array.from(I) }
      return r
    })
    const tr = window.__trees.get(`quays:${k}`)
    const fx = { sec: 'fx', tile: k, cfg: window.__layer.name, nMeshes: all.length }
    if (tr) fx.trees = tr.map((p) => [p.x, p.z, p.height, p.spin])
    for (const m of all) m.dispose(false, false)
    return [...rows, fx]
  }, { k, FULL })
  for (const r of recs) out.push(JSON.stringify(r))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, out.join('\n') + '\n')
console.log(`${out.length} records -> ${OUT}`)
await browser.close()
