// TILE-LEVEL GOLDEN (BUILDSTEPS-MAP task B): per tile of a bake, the meshes City.buildSteps makes, one config per section (`city.omit()` flags),
// as { tile, cfg, name, group, mat, nv, ni, hP, hN, hU, hC, hI } — name = Babylon mesh name, group = renderingGroupId, nv = vertex count,
// ni = index count, h* = FNV-1a 32 (hex) of the Float32 LE bytes of positions / normals / uvs / colors, and of the Uint32 LE indices.
// A fresh City (no landmarks, layers or game wiring) is built in the recorder page (:5291, launch config "port-recorder"), every tile of the
// bake ingested through adaptTile in index order, then each wanted tile built under each config. Side effects per tile are in {sec:'fx'}.
//   node runtime/golden/tiles-sections.mjs city=cite-mini [out=runtime/golden/out/tiles-sections-<city>.jsonl] [tiles=tx,tz;tx,tz] [cfgs=all,roads,...]
//        [prepare=1] (tiles through render/prepare.ts tilePreparer: park ways, trails)  [full=tx,tz]  (also writes the full streams of that tile's `all` meshes: {sec:'full', ...} lines)   [repeat=2] (stability: list of unstable meshes)
// Configs: `all` (nothing omitted) and one per section `only-<s>` with s in roads walks areas water furniture buildings bridges courts (every other
// section omitted; 'grade' stays on). Default tiles: every tile whose index entry has buildings and edges. Unfiltered default for cite-mini ~ 25 tiles.
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/tiles-sections-${CITY}.jsonl`)
const SECTIONS = ['roads', 'walks', 'areas', 'water', 'furniture', 'buildings', 'bridges', 'courts']
const CFGS = arg('cfgs', ['all', ...SECTIONS.map((s) => 'only-' + s)].join(',')).split(',')
const WANT = arg('tiles', '') ? arg('tiles', '').split(';') : null
const FULL = arg('full', ''), REPEAT = +arg('repeat', '1'), PREPARE = arg('prepare', '') === '1', NOGARDEN = arg('nogarden', '') === '1' // prepare=1: each tile goes through render/prepare.ts tilePreparer (as game.ts does) before ingest
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:5291/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const tiles = await page.evaluate(async ({ CITY, WANT, PREPARE, NOGARDEN }) => {
  const g = window.__cityObj
  const { adaptTile } = await import('/src/map/adapt.ts')
  const base = `/cities/${CITY}/v3/`
  const index = await (await fetch(base + 'index.json')).json()
  const meta = { ...g.pkg }; delete meta.edges; delete meta.areas
  const c = new g.constructor(g.scene, meta, g.atlas, g.assets)
  c.terrain.shore = g.terrain.shore  // the game's shore (game.ts:662 seaShore: beach face + seabed held under the sea), as layers.mjs
  if (NOGARDEN) c.gardenTiles = () => null // (J6 port: street furniture without the garden planting)
  c.pickable = true // keeps the CPU copy of the vertex data (buildSteps' last pass clears it otherwise)
  let prep = (t) => t
  if (PREPARE) {
    const { tilePreparer } = await import('/src/render/prepare.ts')
    const { landmarkManifest } = await import('/src/render/landmarks.ts')
    const { adaptIndex } = await import('/src/map/adapt.ts')
    prep = tilePreparer(await landmarkManifest(document.baseURI, CITY, index.region), adaptIndex(index))
  }
  const warn = console.warn; console.warn = () => {}
  const want = []
  for (const t of index.tiles) {
    const r = await fetch(`${base}${t.tx}_${t.ty}.json`)
    if (!r.ok) continue
    c.ingest(prep(adaptTile(await r.json(), index)))
    const k = `${t.tx},${t.ty}`
    if (WANT ? WANT.includes(k) : t.buildings > 0 && t.edges > 0) want.push(k)
  }
  console.warn = warn
  window.__tc = c
  return want
}, { CITY, WANT, PREPARE, NOGARDEN })
console.log(`${tiles.length} tiles to build`)
const out = []
const seen = new Map()
for (const k of tiles) {
  for (const cfg of CFGS) for (let rep = 0; rep < REPEAT; rep++) {
    const recs = await page.evaluate(({ k, cfg, FULL, SECTIONS }) => {
      const c = window.__tc
      const fnv = (arr) => { // FNV-1a 32 over little-endian bytes
        const u8 = new Uint8Array(arr.buffer, arr.byteOffset, arr.byteLength)
        let h = 0x811c9dc5
        for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
        return (h >>> 0).toString(16).padStart(8, '0')
      }
      const f32 = (a) => (a ? (a instanceof Float32Array ? a : new Float32Array(a)) : new Float32Array(0))
      const off = new Set(cfg === 'all' ? [] : SECTIONS.filter((s) => cfg !== 'only-' + s))
      c.omit(off)
      const litBefore = new Set(c.lit)
      const meshes = []
      for (const _ of c.buildSteps(k, meshes)) { /* run to the end */ }
      const rows = meshes.map((m, i) => {
        const P = f32(m.getVerticesData('position')), N = f32(m.getVerticesData('normal')), U = f32(m.getVerticesData('uv')), C = f32(m.getVerticesData('color'))
        const ix = m.getIndices() ?? []
        const I = new Uint32Array(ix)
        const r = { sec: 'mesh', tile: k, cfg, i, name: m.name, group: m.renderingGroupId, mat: m.material?.name ?? null, nv: P.length / 3, ni: I.length, hP: fnv(P), hN: fnv(N), hU: fnv(U), hC: fnv(C), hI: fnv(I) }
        if (FULL === k && cfg === 'all') r.full = { P: Array.from(P), N: Array.from(N), U: Array.from(U), C: Array.from(C), I: Array.from(I) }
        return r
      })
      const fx = { sec: 'fx', tile: k, cfg, lit: [...c.lit].filter((x) => !litBefore.has(x)), heads: (c.heads.get(k) ?? []).length, nMeshes: meshes.length }
      for (const m of meshes) m.dispose(false, false)
      c.tiles.delete(k)
      return [...rows, fx]
    }, { k, cfg, FULL, SECTIONS })
    for (const r of recs) {
      if (REPEAT > 1 && r.sec === 'mesh') {
        const id = `${r.tile}|${r.cfg}|${r.i}|${r.name}`, sig = `${r.nv},${r.ni},${r.hP},${r.hN},${r.hU},${r.hC},${r.hI}`
        if (rep === 0) seen.set(id, sig)
        else if (seen.get(id) !== sig) console.log('UNSTABLE', id)
        if (rep > 0) continue
      }
      if (rep === 0 || REPEAT === 1) out.push(JSON.stringify(r))
    }
  }
  console.log(k, 'done', out.length)
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, out.join('\n') + '\n')
console.log(`${out.length} records -> ${OUT}`)
await browser.close()
