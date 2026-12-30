// TUNNELS GOLDEN (render/tunnels.ts): a fresh City in the recorder page (:5291) ingests every tile of a bake; a Tunnels (generic styles, or SF_TUNNELS with sf=1)
// is fed every tile's bore edges in index order; its geometry (tube, mass, per mouth portal + entry) is hashed in the layer-golden record format, then a scripted
// camera path (along/before/after every tunnel at several offsets and heights) is replayed through update() and the visibility state recorded.
//   node runtime/golden/tunnels.mjs city=cite-mini [out=runtime/golden/out/tunnels-<city>.jsonl] [cams=60] [sf=1]
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'

const arg = (k, d) => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/tunnels-${CITY}.jsonl`), CAMS = +arg('cams', '60'), SF = arg('sf', '') === '1'
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] })
const page = await browser.newPage({ viewport: { width: 640, height: 400 } })
await page.addInitScript(() => { window.__recCfg = { first: 0, every: 1e9, cap: 0 } })
page.on('pageerror', (e) => console.log('pageerror:', String(e).slice(0, 200)))
await page.goto(`http://localhost:5291/dash.html?city=${CITY}&mode=debug&dev=1`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 600_000 })
const recs = await page.evaluate(async ({ CITY, CAMS, SF }) => {
  const g = window.__cityObj
  const { adaptTile } = await import('/src/map/adapt.ts')
  const { Tunnels } = await import('/src/render/tunnels.ts')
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
    tds.push(adaptTile(JSON.parse(j), index))
  }
  console.warn = warn
  let styles = {}
  if (SF) styles = (await import('/src/render/landmarks/sf/tunnels.ts')).SF_TUNNELS
  const tun = new Tunnels(g.scene, c.terrain, styles)
  for (const td of tds) tun.add(td.edges)
  const fnv = (arr) => { const u8 = new Uint8Array(arr.buffer, arr.byteOffset, arr.byteLength); let h = 0x811c9dc5; for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) } return (h >>> 0).toString(16).padStart(8, '0') }
  const f32 = (a) => (a ? (a instanceof Float32Array ? a : new Float32Array(a)) : new Float32Array(0))
  const out = []
  const cam0 = { x: 1e6, y: 1e4, z: 1e6 }
  tun.update(cam0)   // build everything, camera nowhere near
  const ts = tun.tunnels
  const row = (m, i, tag) => {
    const P = f32(m.getVerticesData('position')), N = f32(m.getVerticesData('normal')), U = f32(m.getVerticesData('uv')), C = f32(m.getVerticesData('color'))
    const I = new Uint32Array(m.getIndices() ?? [])
    return { sec: 'mesh', tile: 'all', cfg: 'tunnels', i, tun: tag, name: m.name, group: m.renderingGroupId, mat: m.material?.name ?? null, nv: P.length / 3, ni: I.length, hP: fnv(P), hN: fnv(N), hU: fnv(U), hC: fnv(C), hI: fnv(I) }
  }
  let i = 0
  ts.forEach((t, ti) => {
    out.push({ sec: 'tun', ti, name: t.name, edges: [...t.edges], n: t.line.length, L: t.cum[t.cum.length - 1], half: t.section.half, crown: t.section.crown, mouths: t.mouths.map((m) => [m.p.x, m.p.z, m.y, m.fx, m.fz]) })
    out.push(row(t.tube, i++, ti))
    if (t.mass) out.push(row(t.mass, i++, ti))
    for (const m of t.mouths) { out.push(row(m.portal, i++, ti)); out.push(row(m.entry, i++, ti)) }
  })
  // camera path
  const at = (t, d) => { // point d metres along the line, extended straight past the ends
    const L = t.cum[t.cum.length - 1], n = t.line.length
    let p, y, fx, fz
    if (d < 0 || d > L) {
      const e = d < 0 ? 0 : n - 1, j = d < 0 ? 1 : n - 2
      const l = Math.hypot(t.line[e].x - t.line[j].x, t.line[e].z - t.line[j].z) || 1
      fx = (t.line[e].x - t.line[j].x) / l; fz = (t.line[e].z - t.line[j].z) / l
      const o = d < 0 ? -d : d - L
      p = { x: t.line[e].x + fx * o, z: t.line[e].z + fz * o }; y = t.ys[e]
    } else {
      let k = 1; while (k < n - 1 && t.cum[k] < d) k++
      const u = (d - t.cum[k - 1]) / (t.cum[k] - t.cum[k - 1] || 1)
      p = { x: t.line[k - 1].x + (t.line[k].x - t.line[k - 1].x) * u, z: t.line[k - 1].z + (t.line[k].z - t.line[k - 1].z) * u }
      y = t.ys[k - 1] + (t.ys[k] - t.ys[k - 1]) * u
      fx = t.line[k].x - t.line[k - 1].x; fz = t.line[k].z - t.line[k - 1].z; const l = Math.hypot(fx, fz) || 1; fx /= l; fz /= l
    }
    return { p, y, nx: -fz, nz: fx }
  }
  const cams = [cam0]
  for (const t of ts) {
    const L = t.cum[t.cum.length - 1], step = (L + 240) / CAMS
    for (let k = 0; k <= CAMS; k++) {
      const d = -120 + k * step, a = at(t, d)
      const lat = [0, t.section.half * 0.6, t.section.half + 12, -(t.section.half + 30)][k % 4]
      const hgt = [1.5, 3.2, 12, 45, 0.2][k % 5]
      cams.push({ x: a.p.x + a.nx * lat, y: a.y + hgt, z: a.p.z + a.nz * lat })
    }
  }
  cams.push(cam0)
  const hidden = () => [...tun.edgeTunnel.keys()].filter((id) => tun.hides(id)).sort((a, b) => a - b)
  cams.forEach((cam, ci) => {
    tun.update(cam)
    out.push({ sec: 'vis', ci, cam: [cam.x, cam.y, cam.z], inside: ts.map((t) => (t.inside ? 1 : 0)), shown: ts.map((t) => t.mouths.map((m) => (m.shown ? 1 : 0))),
      portal: ts.map((t) => t.mouths.map((m) => (m.portal.isEnabled() ? 1 : 0))), first: ts.map((t) => t.mouths.map((m) => (m.portal.metadata.first ? 1 : 0))),
      tube: ts.map((t) => (t.tube.isEnabled() ? 1 : 0)), entry: ts.map((t) => t.mouths.map((m) => (m.entry.isEnabled() ? 1 : 0))),
      cameraInside: tun.cameraInside, occludersOff: tun.occludersOff, hid: hidden(), head: [tun.headroom(cam.x, cam.z, 8), tun.headroom(cam.x, cam.z, 0)] })
  })
  return out
}, { CITY, CAMS, SF })
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, recs.map((r) => JSON.stringify(r)).join('\n') + '\n')
console.log(`${recs.length} records -> ${OUT}`)
await browser.close()
