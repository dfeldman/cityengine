// GRASS GOLDEN (render/grass-mask.ts + the placement side of render/grass-near.ts). A fresh City in the recorder page (:5291) ingests every tile of a bake; per tile,
// rasterTile (garden-flat `extra`, no dry zone, then a synthetic dry zone over the tile's middle) is hashed with per-type counts; a GrassMask built from those tiles runs
// near() at scripted rider positions (hashing the type window, the height window, origin, the redraw flag) and typeAt at points; GrassNear's geometry (shell patch, card mesh,
// thin-instance buffers, per-quality uniforms) and the blade texture's blade list are recorded once.
//   node runtime/golden/grass.mjs city=cite-mini [out=runtime/golden/out/grass-<city>.jsonl] [tiles=60]
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/grass-${CITY}.jsonl`), MAXT = +arg('tiles', '100000')
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:5291/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const recs = await page.evaluate(async ({ CITY, MAXT }) => {
  const g = window.__cityObj
  const { adaptTile } = await import('/src/map/adapt.ts')
  const { rasterTile, GrassMask, GM } = await import('/src/render/grass-mask.ts')
  const { GN } = await import('/src/render/grass-near.ts')
  const base = `/cities/${CITY}/v3/`
  const index = await (await fetch(base + 'index.json')).json()
  const meta = { ...g.pkg }; delete meta.edges; delete meta.areas
  const c = new g.constructor(g.scene, meta, g.atlas, g.assets)
  c.terrain.shore = g.terrain.shore  // the game's shore (game.ts:662 seaShore: beach face + seabed held under the sea), as layers.mjs
  const warn = console.warn; console.warn = () => {}
  const tds = []
  for (const t of index.tiles) {
    const r = await fetch(`${base}${t.tx}_${t.ty}.json`)
    if (!r.ok) continue
    const j = await r.text()
    c.ingest(adaptTile(JSON.parse(j), index))
    tds.push({ tx: t.tx, tz: t.ty, td: adaptTile(JSON.parse(j), index) })
  }
  console.warn = warn
  const T = index.tile
  const fnv = (arr) => { const u8 = new Uint8Array(arr.buffer, arr.byteOffset, arr.byteLength); let h = 0x811c9dc5; for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) } return (h >>> 0).toString(16).padStart(8, '0') }
  const out = []
  const inRing = (r, x, z) => { let cc = false; for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) { if ((r[i + 1] > z) !== (r[j + 1] > z) && x < (r[j] - r[i]) * (z - r[i + 1]) / (r[j + 1] - r[i + 1]) + r[i]) cc = !cc } return cc }
  const extra = (rect) => (c.gardenTiles()?.flatsIn(Math.floor(rect.x0 / 200 + 0.5), Math.floor(rect.z0 / 200 + 0.5)) ?? []).map((f) => ({ ring: f.ring.flatMap((p) => [p.x, p.z]), type: f.kind === 'lawn' ? 1 : 0 }))
  const base0 = { heightAt: (x, z) => c.terrain.grassHeightAt(x, z), extra }
  // a synthetic dry zone: the tile's middle diamond (exercises the per-cell value function)
  const dryOf = (rect) => { const mx = (rect.x0 + rect.x1) / 2, mz = (rect.z0 + rect.z1) / 2, r = (rect.x1 - rect.x0) * 0.4; const ring = [mx - r, mz, mx, mz - r, mx + r, mz, mx, mz + r]; return (x, z) => inRing(ring, x, z) }
  const mask = new GrassMask(g.scene, base0)
  let nt = 0
  for (const { tx, tz, td } of tds) {
    if (nt++ >= MAXT) break
    const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
    const key = `${tx},${tz}`
    const cells = rasterTile(td.areas, td.edges, rect, base0, td.courts)
    const cnt = [0, 0, 0, 0, 0]; for (const v of cells) cnt[v]++
    const dcells = rasterTile(td.areas, td.edges, rect, { ...base0, dry: dryOf(rect) }, td.courts)
    const dcnt = [0, 0, 0, 0, 0]; for (const v of dcells) dcnt[v]++
    out.push({ sec: 'tile', key, n: Math.round(T / GM.cell), h: fnv(cells), cnt, hd: fnv(dcells), cntd: dcnt, areas: td.areas.length, courts: (td.courts ?? []).length })
    mask.layer(1).build({ key, tile: td }, rect)
  }
  // the rider window at scripted positions (tile corners/centres, small moves inside the recentre box, a jump back)
  const keys = out.filter((r) => r.sec === 'tile' && r.cnt[1] + r.cnt[2] + r.cnt[3] + r.cnt[4] > 0)
  const pos = []
  for (const r of keys.slice(0, 6)) { const [tx, tz] = r.key.split(',').map(Number); pos.push([tx * T + T / 2, tz * T + T / 2], [tx * T + T / 2 + 3, tz * T + T / 2 - 2], [tx * T + T / 2 + 9, tz * T + T / 2], [tx * T + 7.5, tz * T + 0.25]) }
  pos.push([-1e5, 3e5], pos[0])
  pos.forEach(([x, z], i) => {
    const redrawn = mask.near(x, z)
    out.push({ sec: 'near', i, x, z, redrawn, ox: mask.origin.x, oz: mask.origin.z, hB: fnv(mask.bytes), hH: fnv(mask.heights) })
  })
  // typeAt
  const tp = []
  for (const r of keys.slice(0, 6)) { const [tx, tz] = r.key.split(',').map(Number); for (let k = 0; k < 40; k++) tp.push([tx * T + ((k * 37) % 200) + 0.37, tz * T + ((k * 91) % 200) + 0.61]) }
  out.push({ sec: 'typeAt', pts: tp, v: tp.map(([x, z]) => mask.typeAt(x, z)) })
  // GrassNear: the real object, its geometry and uniform values read back (the blade texture's canvas calls logged through a Proxy on getContext)
  const { GrassNear } = await import('/src/render/grass-near.ts')
  const ops = []
  const origGet = HTMLCanvasElement.prototype.getContext
  HTMLCanvasElement.prototype.getContext = function (...a) {
    const ctx = origGet.apply(this, a)
    return new Proxy(ctx, {
      get(t, k) { const v = t[k]; return typeof v === 'function' ? (...args) => { ops.push(`${String(k)}(${args.join(',')})`); return v.apply(t, args) } : v },
      set(t, k, v) { ops.push(`${String(k)}=${v}`); t[k] = v; return true },
    })
  }
  const geom = {}
  for (const qn of ['high', 'medium']) {
    ops.length = 0
    const near = new GrassNear(g.scene, mask, { quality: qn })
    const vecs = (m) => { const o = {}; for (const [k, v] of Object.entries(m._vectors4)) o[k] = [v.x, v.y, v.z, v.w]; return o }
    const meshes = near.meshes.map((m) => ({ name: m.name, P: fnv(new Float32Array(m.getVerticesData('position'))), U: m.getVerticesData('uv') ? fnv(new Float32Array(m.getVerticesData('uv'))) : null,
      I: fnv(new Uint32Array(m.getIndices())), nv: m.getTotalVertices(), ni: m.getIndices().length, buf: fnv(m._thinInstanceDataStorage.matrixData), nbuf: m._thinInstanceDataStorage.matrixData.length, vec: vecs(m.material) }))
    geom[qn] = { meshes, tris: near.tris, instances: near.instances, layers: near.cardLayers.map((l) => ({ layer: l.layer, inOut: l.inOut })), ops: [...ops] }
    near.dispose()
  }
  HTMLCanvasElement.prototype.getContext = origGet
  out.push({ sec: 'geom', geom })
  return out
}, { CITY, MAXT })
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, recs.map((r) => JSON.stringify(r)).join('\n') + '\n')
console.log(`${recs.length} records -> ${OUT}`)
await browser.close()
