// J5 furniture trace golden: per tile and config, the street furniture builder's content by section, from the generator's own yields
// (the builder is found by patching WeakMap.set at `RIGID.set(furniture, [])`). Segment A = everything before `yield 'lanterns'` (S10 lamps/benches, S11 tree pits,
// square benches, hydrants, call boxes); segment B = what the signals loop wrote between `yield 'pads'` and `yield 'points'`. Pre-drape; B's indices are rebased.
//   node runtime/golden/furniture-trace.mjs city=cite-mini [tiles=..] [prepare=1] [out=..]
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
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/furniture-trace-${CITY}.jsonl`)
const SECTIONS = ['roads', 'walks', 'areas', 'water', 'furniture', 'buildings', 'bridges', 'courts']
const CFGS = arg('cfgs', 'all,only-furniture').split(',')
const WANT = arg('tiles', '') ? arg('tiles', '').split(';') : null
const FULL = arg('full', ''), REPEAT = +arg('repeat', '1'), PREPARE = arg('prepare', '') === '1' // prepare=1: each tile goes through render/prepare.ts tilePreparer (as game.ts does) before ingest
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:5291/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const tiles = await page.evaluate(async ({ CITY, WANT, PREPARE }) => {
  const g = window.__cityObj
  const { adaptTile } = await import('/src/map/adapt.ts')
  const base = `/cities/${CITY}/v3/`
  const index = await (await fetch(base + 'index.json')).json()
  const meta = { ...g.pkg }; delete meta.edges; delete meta.areas
  const c = new g.constructor(g.scene, meta, g.atlas, g.assets)
  c.terrain.shore = g.terrain.shore  // the game's shore (game.ts:662 seaShore: beach face + seabed held under the sea), as layers.mjs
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
}, { CITY, WANT, PREPARE })
console.log(`${tiles.length} tiles to build`)

const out = []
for (const k of tiles) {
  for (const cfg of CFGS) {
    const recs = await page.evaluate(({ k, cfg, SECTIONS }) => {
      const c = window.__tc
      const fnv = (arr, from, to, f32, rebase) => {
        const a = f32 ? new Float32Array(arr.slice(from, to)) : new Uint32Array(Array.from(arr.slice(from, to), (v) => v - rebase))
        const u8 = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
        let h = 0x811c9dc5
        for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
        return (h >>> 0).toString(16).padStart(8, '0')
      }
      const seg = (b, v0, v1, i0, i1) => ({ nv: v1 - v0, ni: i1 - i0, hP: fnv(b.positions, v0 * 3, v1 * 3, true), hN: fnv(b.normals, v0 * 3, v1 * 3, true), hU: fnv(b.uvs, v0 * 2, v1 * 2, true), hC: fnv(b.colors, v0 * 4, v1 * 4, true), hI: fnv(b.indices, i0, i1, false, v0) })
      const off = new Set(cfg === 'all' ? [] : SECTIONS.filter((s) => cfg !== 'only-' + s))
      c.omit(off)
      let cap = null
      const orig = WeakMap.prototype.set
      WeakMap.prototype.set = function (key, val) { if (!cap && key && key.constructor && key.constructor.name === 'MeshBuilder' && Array.isArray(val) && val.length === 0) cap = key; return orig.call(this, key, val) }
      const meshes = []
      const rec = { A: null, B: null, marks: {} }
      let nvP = 0, niP = 0
      try {
        const g = c.buildSteps(k, meshes)
        for (;;) {
          const r = g.next()
          if (r.done) break
          if (cap && typeof r.value === 'string') {
            const nv = cap.positions.length / 3, ni = cap.indices.length
            if (r.value === 'lanterns') { rec.A = seg(cap, 0, nv, 0, ni) }
            if (r.value === 'pads') { nvP = nv; niP = ni }
            if (r.value === 'points') { rec.B = seg(cap, nvP, nv, niP, ni) }
          }
        }
      } finally { WeakMap.prototype.set = orig }
      const heads = (c.heads.get(k) ?? []).map((h) => ({ nodeId: h.nodeId, edgeId: h.edgeId, facing: h.facing, scale: h.scale, at: h.at, ped: h.ped ?? null }))
      for (const m of meshes) m.dispose(false, false)
      c.tiles.delete(k)
      return [{ sec: 'furn', tile: k, cfg, A: rec.A, B: rec.B, heads }]
    }, { k, cfg, SECTIONS })
    for (const r of recs) out.push(JSON.stringify(r))
  }
  console.log(k, 'done', out.length)
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, out.join('\n') + '\n')
console.log(`${out.length} records -> ${OUT}`)
await browser.close()
