// LAMP GLOW GOLDEN (render/lamp-glow.ts, fed by city.ts LAMP_SINK/placeModel): the tile pipeline of tiles-sections.mjs run AT NIGHT (facade-material setTimeOfDay('night') before
// the first buildSteps, so glowWanted() is true), furniture section only; per tile the `street:k` and `lampglow:k` meshes are hashed (hP hN hU hC hI, the tiles-sections record
// format), plus an `lamps` record with the glow mesh's lights count. A day run (NIGHT=0, cfg `day`) records that no glow mesh is built.
// Runs on the plain game server :5200, NOT the recorder :5291 (its wrappers hook function arguments, so LAMP_LIGHTS.get(model) would miss).
//   node runtime/golden/lampglow.mjs city=cite-mini [out=runtime/golden/out/lampglow-<city>.jsonl] [tiles=tx,tz;tx,tz]
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/lampglow-${CITY}.jsonl`)
const SECTIONS = ['roads', 'walks', 'areas', 'water', 'furniture', 'buildings', 'bridges', 'courts']
const CFGS = ['night', 'day']
const WANT = arg('tiles', '') ? arg('tiles', '').split(';') : null
const FULL = arg('full', ''), REPEAT = +arg('repeat', '1'), PREPARE = arg('prepare', '') === '1', NOGARDEN = arg('nogarden', '') === '1' // prepare=1: each tile goes through render/prepare.ts tilePreparer (as game.ts does) before ingest
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:5200/dash.html?city=${CITY}&mode=debug&dev=1`)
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
    const recs = await page.evaluate(async ({ k, cfg, FULL, SECTIONS }) => {
      const fm = await import('/src/render/facade-material.ts')
      const c = window.__tc
      const fnv = (arr) => { // FNV-1a 32 over little-endian bytes
        const u8 = new Uint8Array(arr.buffer, arr.byteOffset, arr.byteLength)
        let h = 0x811c9dc5
        for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
        return (h >>> 0).toString(16).padStart(8, '0')
      }
      const f32 = (a) => (a ? (a instanceof Float32Array ? a : new Float32Array(a)) : new Float32Array(0))
      const off = new Set(SECTIONS.filter((s) => s !== 'furniture'))
      await fm.setTimeOfDay(cfg)
      c.omit(off)
      const litBefore = new Set(c.lit)
      const meshes = []
      for (const _ of c.buildSteps(k, meshes)) { /* run to the end */ }
      const rows = meshes.filter((m) => /^(street|lampglow):/.test(m.name)).map((m, i) => {
        const P = f32(m.getVerticesData('position')), N = f32(m.getVerticesData('normal')), U = f32(m.getVerticesData('uv')), C = f32(m.getVerticesData('color'))
        const ix = m.getIndices() ?? []
        const I = new Uint32Array(ix)
        const r = { sec: 'mesh', tile: k, cfg, i, name: m.name, group: m.renderingGroupId, mat: m.material?.name ?? null, nv: P.length / 3, ni: I.length, hP: fnv(P), hN: fnv(N), hU: fnv(U), hC: fnv(C), hI: fnv(I) }
        if (FULL === k && cfg === 'night') r.full = { P: Array.from(P), N: Array.from(N), U: Array.from(U), C: Array.from(C), I: Array.from(I) }
        return r
      })
      const fx = { sec: 'fx', tile: k, cfg, night: fm.NIGHT, nMeshes: meshes.length, glow: meshes.filter((m) => m.name.startsWith('lampglow:')).length }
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
// synthetic lights straight into lampGlowMesh: explicit radius, warm 0..1, heights under/over the radius clamp, a 70k-vertex tile (Uint32 indices), none (null)
const synth = await page.evaluate(async () => {
  const fm = await import('/src/render/facade-material.ts'); fm.setTimeOfDay('night')
  const { lampGlowMesh } = await import('/src/render/lamp-glow.ts')
  const g = window.__cityObj
  const fnv = (arr) => { const u8 = new Uint8Array(arr.buffer, arr.byteOffset, arr.byteLength); let h = 0x811c9dc5; for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) } return (h >>> 0).toString(16).padStart(8, '0') }
  const f32 = (a) => (a ? (a instanceof Float32Array ? a : new Float32Array(a)) : new Float32Array(0))
  const H = (x, z) => 0.03 * x - 0.02 * z + 1.5 + 0.4 * Math.sin(x * 0.7) * Math.cos(z * 0.5)
  const sets = {
    basic: [{ x: 10, z: -20, h: 4.3 }, { x: -3.25, z: 7.5, h: 9.5, r: 6.5 }, { x: 1e3 + 0.123, z: -2e3, h: 3, warm: 0.5 }, { x: 0, z: 0, h: 12.5, r: 11, warm: 1 }, { x: 5, z: 5, h: 1, warm: 0 }, { x: 6, z: 6, h: 20 }],
    big: Array.from({ length: 5000 }, (_, i) => ({ x: (i * 37) % 997 - 400.5, z: (i * 91) % 883 - 300.25, h: 3 + (i % 11) * 0.9, r: i % 7 === 0 ? 4 + (i % 5) : undefined, warm: i % 3 === 0 ? (i % 10) / 10 : undefined })),
    none: [],
  }
  const out = []
  for (const [name, lights] of Object.entries(sets)) {
    const m = lampGlowMesh('s:' + name, g.scene, lights, H, 3)
    if (!m) { out.push({ sec: 'synth', set: name, null: true, n: lights.length }); continue }
    const P = f32(m.getVerticesData('position')), C = f32(m.getVerticesData('color')), U = f32(m.getVerticesData('uv')), N = f32(m.getVerticesData('normal'))
    const I = new Uint32Array(m.getIndices())
    out.push({ sec: 'synth', set: name, n: lights.length, nv: P.length / 3, ni: I.length, hP: fnv(P), hN: fnv(N), hU: fnv(U), hC: fnv(C), hI: fnv(I), mat: m.material.name, group: m.renderingGroupId })
  }
  fm.setTimeOfDay('day')
  out.push({ sec: 'synth', set: 'day', null: lampGlowMesh('s:day', g.scene, sets.basic, H, 3) === null })
  return out
})
for (const r of synth) out.push(JSON.stringify(r))
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, out.join('\n') + '\n')
console.log(`${out.length} records -> ${OUT}`)
await browser.close()
