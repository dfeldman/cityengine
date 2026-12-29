// Godot spike: tile-by-tile scene export. Rides the real game to a grid of stops (3 tiles apart, so every tile is within one of a stop),
// waits for each stop to be fully built, and writes every not-yet-dumped tile within Chebyshev 1 as a standalone dump-scene dump.
//   node godot-spike/tools/dump-tiles.mjs --name=opera3x3 [--city=paris-centre --at=48.8735,2.3290 --n=3 | --nx=3 --nz=3]
//     [--out=~/godot-tools/tiles/<name>] [--q=tier=desktop] [--waitmax=150] [--reload=12] [--w=1440 --h=900] [--only=tx,tz]
// Output (<out>/): t_<tx>_<tz>.{json,bin} per tile; global.{json,bin} (static meshes owned by no tile); tex/ + tex.json (shared);
// grass.png + grass.json (the whole area's grass mask); index.json. Mesh recording is tools/mesh-record.mjs (shared with dump-scene).
import { chromium } from 'playwright'
import { captureTextures, saveTexturesTo, captureGrassMask } from './tex-capture.mjs'
import { captureEffects } from './fx-capture.mjs'
import { createHash } from 'node:crypto'
import { makeSink, installRecorder } from './mesh-record.mjs'
import { mkdirSync, writeFileSync, existsSync, rmSync } from 'node:fs'
import { resolve } from 'node:path'
import { homedir } from 'node:os'
import { execFileSync } from 'node:child_process'
import { deflateSync, crc32 } from 'node:zlib'

const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const W = Number(arg('w', '1440')), H = Number(arg('h', '900'))
const NAME = arg('name', 'tiles'), CITY = arg('city', 'paris-centre'), AT = arg('at', '48.8735,2.3290').split(',').map(Number)
const NX = Number(arg('nx', arg('n', '3'))), NZ = Number(arg('nz', arg('n', '3')))
const OUT = resolve(arg('out', `${homedir()}/godot-tools/tiles/${NAME}`))
const WAITMAX = Number(arg('waitmax', '150')) * 1000, RELOAD = Number(arg('reload', '12'))
const TILE = 200, R = 6378137
mkdirSync(OUT, { recursive: true })
const profile = '/private/tmp/claude-501/perf-chrome-profile-tiles'
const ctx = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: false, viewport: null,
  args: ['--ignore-gpu-blocklist', `--window-size=${W},${H + 90}`, '--window-position=0,0', '--disable-background-timer-throttling',
    '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows'] })
const page = ctx.pages()[0] ?? await ctx.newPage()
const front = async () => {
  await page.bringToFront().catch(() => {})
  try {
    const pid = execFileSync('pgrep', ['-f', `user-data-dir=${profile}`]).toString().split('\n').filter(Boolean)
      .find((p) => !execFileSync('ps', ['-o', 'command=', '-p', p]).toString().includes('--type='))
    if (pid) execFileSync('osascript', ['-e', `tell application "System Events" to set frontmost of (first process whose unix id is ${pid}) to true`], { timeout: 5000 })
  } catch { /* best effort */ }
}
await ctx.addInitScript(() => { if (!sessionStorage.getItem('abCleared')) { sessionStorage.setItem('abCleared', '1'); for (const k of Object.keys(localStorage)) if (k.startsWith('cycledash.')) localStorage.removeItem(k) } })
const url = `http://localhost:5200/dash.html?city=${CITY}&at=${AT.join(',')}&mode=debug${arg('q') ? '&' + arg('q') : ''}`
const sink = await makeSink(page)

// ---- in the page ----
function installTileTools() {
  const w = window, c = w.__city, T = 200
  w.__focus = null
  if (!c.__patched) { const u0 = c.update.bind(c); c.update = (x, z) => (w.__focus ? u0(w.__focus.x, w.__focus.z) : u0(x, z)); c.__patched = true }
  const tk = (x, z) => `${Math.floor(x / T)},${Math.floor(z / T)}`
  // is the ring round (cx, cz) fully built: tiles, every in-range layer, no jobs; plus a signature to see it settle
  w.__built = (cx, cz) => {
    const miss = [], none = [], layers = c.layers.filter((l) => !c.off.has(l.name))
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      const k = `${cx + dx},${cz + dz}`, d = Math.max(Math.abs(dx), Math.abs(dz))
      if (c.exists && !c.exists(k)) { none.push(k); continue }
      const t = c.tiles.get(k); if (!t) { miss.push(k); continue }
      for (const l of layers) if ((l.range ?? 99) >= d && !t.layers.has(l.name)) miss.push(k + '/' + l.name)
      if (c.jobs.some((j) => j.k === k)) miss.push(k + '/job')
      for (const lj of c.layerJobs.values()) if (lj.k === k) miss.push(k + '/ljob:' + lj.layer.name)
    }
    // (what the ring owns: static once built; the pools' counts keep changing with the crowd and the traffic)
    let n = 0
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) { const t = c.tiles.get(`${cx + dx},${cz + dz}`); if (t) { n += t.meshes.length; for (const [, ms] of t.layers) n += ms.length } }
    const sig = n, thin = 0
    return { ok: miss.length === 0, miss: miss.slice(0, 6), none, idle: !!w.__cityIdle?.(), sig: `${sig}/${thin}`, tiles: c.tiles.size }
  }
  // hide what the Godot side does not draw: skinned / morphed meshes (rider, crowd bodies stay: --hide=skinned,keepcrowd)
  w.__hideSkinned = () => { let n = 0; for (const m of w.__scene.meshes) if ((m.skeleton || m.morphTargetManager) && !/\.crowd$/.test(m.material?.name ?? '') && m.isEnabled(false)) { m.setEnabled(false); m.__hiddenByDump = true; n++ } return n }
  // names of meshes that belong to no tile but are static and area-wide (everything else unowned is placed by position)
  const KIT = /^(carkit\.|crowd|buses$)/
  const GLOBAL = /^(ground:distant|ground:sea|skyline|sky|stars|cloud|moon|sun|water)/i
  w.__dumpTiles = async (wanted, globalSeen, globalBin) => {
    const s = w.__scene, want = new Map(wanted.map((t) => [t.k, t])), buckets = new Map(wanted.map((t) => [t.k, []])), bySrc = new Map()
    const gItems = [], dropped = {}, seen = new Set(globalSeen), cat = {}
    const bump = (o, k) => { o[k] = (o[k] ?? 0) + 1 }
    const own = new Map()
    for (const [k, t] of c.tiles) { for (const m of t.meshes) own.set(m, k); for (const [, ms] of t.layers) for (const m of ms) own.set(m, k) }
    const add = (k, it, how) => { const b = buckets.get(k); if (!b) { bump(dropped, how); return }; b.push(it); bySrc.set(k + '|' + it.m.uniqueId, it); bump(cat, how) }
    // trees (render/vegetation.ts, captured by __vegHook): every model's three tiers and the far crown once in `global` as a kit, and per
    // tile the plantings (model, matrix): Godot picks each tree's tier by its distance as the game does, instead of freezing the tier
    // each tile had at its stop. The thin-instanced pools themselves are left out of the tiles.
    const V = w.__veg, treeSet = new Set(), uid = (q) => q.uniqueId
    let trees = null
    if (V && V.models?.length) {
      for (const md of V.models) for (const q of [...md.parts, ...md.far, ...md.farther]) treeSet.add(q)
      if (V.crownMesh) treeSet.add(V.crownMesh)
      // meshes of models the game has since swapped out keep their last copies: still trees, never frozen into a tile
      w.__treeSeen ??= new Set(); for (const q of treeSet) w.__treeSeen.add(q); for (const q of w.__treeSeen) if (!q.isDisposed?.()) treeSet.add(q)
      for (const q of treeSet) { const key = 'treekit|' + q.uniqueId; if (q.getTotalVertices() && !seen.has(key)) { seen.add(key); gItems.push({ m: q, idx: null, insts: [], key, bare: true }); bump(cat, 'global-treekit') } }
      trees = { meta: { models: V.models.map((md) => ({ top: md.top, farTop: md.farTop ?? null, palm: !!md.palm, parts: md.parts.map(uid), far: md.far.map(uid), farther: md.farther.map(uid) })),
        crown: V.crownMesh ? V.crownMesh.uniqueId : null, farCrowns: !!V.farCrowns }, tiles: {} }
      const mi = new Map(V.models.map((md, i) => [md, i])), forms = new Set()

      for (const [k, ps] of V.byTile) {
        if (!ps.length) continue
        const seat = V.seated.get(k) ?? V.seat(ps)
        for (let i = 0; i < ps.length; i++) {
          const o = i * 16, x = seat.mats[o + 12], z = seat.mats[o + 14], tkk = tk(x, z)
          if (!want.has(tkk)) continue
          const arr = (trees.tiles[tkk] ??= [])
          // + form code, height, on a deck (the leaf map: render/leaf-map.ts splats each tree by its form's crown and fall)
          arr.push(mi.get(seat.model[i]) ?? -1, ...Array.from(seat.mats.subarray(o, o + 16), (v) => Math.round(v * 1e4) / 1e4),
            ps[i].form ?? 0, Math.round(ps[i].height * 100) / 100, ps[i].y !== undefined ? 1 : 0)
          forms.add(ps[i].form ?? 0)
        }
      }
      trees.meta.stride = 20
      trees.meta.forms = Object.fromEntries([...forms].map((f) => [f, { name: w.__treeForms.formOf(f), crown: w.__treeForms.CROWN[w.__treeForms.formOf(f)] ?? 0.3 }]))
    }
    w.__recCache = new Map(); w.__recBegin()
    try {
      for (const m of s.meshes) {
        if (!m.isEnabled() || !m.isVisible || m.getClassName() === 'InstancedMesh') continue
        if (treeSet.has(m)) { bump(cat, 'trees-replanted'); continue }
        const o = own.get(m), nm = m.name.split(':').slice(0, 2).join(':').replace(/[\d_#.\-\s,].*$/, '') || m.getClassName()
        if (o) { add(o, { m, idx: null, insts: [] }, 'tile'); continue }
        const wm = m.computeWorldMatrix(true).m, nThin = m.thinInstanceCount || 0
        // the kits Godot's own traffic and crowd are built from (car bodies and wheels, crowd variants, buses): whole, once, in `global`
        if (KIT.test(m.name)) {
          if (!m.getTotalVertices()) continue
          const key = m.name + '|' + m.getTotalIndices(); if (!seen.has(key)) { seen.add(key); gItems.push({ m, idx: null, insts: [], key }); bump(cat, 'global-kit') }
          continue
        }
        // (the grass cards/shells: every copy sits at the origin and the shader places them round the camera: nothing to slice, kept whole in `global`)
        const md0 = nThin && m._thinInstanceDataStorage?.matrixData
        let atOrigin = !!md0; if (md0) for (let i = 0; i < Math.min(nThin, 64); i++) if (Math.abs(md0[i * 16 + 12]) + Math.abs(md0[i * 16 + 14]) > 1e-3) { atOrigin = false; break }
        if (atOrigin && Math.abs(wm[12]) + Math.abs(wm[14]) < 1e-3) {
          const key = m.name + '|' + m.getTotalIndices() + '|' + nThin; if (!seen.has(key)) { seen.add(key); gItems.push({ m, idx: null, insts: [], key }); bump(cat, 'global-shader-placed') }
          continue
        }
        if (nThin && m._thinInstanceDataStorage?.matrixData) {
          // a pool (cars, lamps, crowd, plants, birds…): each tile gets the copies standing in it
          const md = m._thinInstanceDataStorage.matrixData, by = new Map()
          for (let i = 0; i < nThin; i++) {
            const lx = md[i * 16 + 12], ly = md[i * 16 + 13], lz = md[i * 16 + 14]
            const x = lx * wm[0] + ly * wm[4] + lz * wm[8] + wm[12], z = lx * wm[2] + ly * wm[6] + lz * wm[10] + wm[14]
            const k = tk(x, z); if (!want.has(k)) continue
            ;(by.get(k) ?? by.set(k, []).get(k)).push(i)
          }
          if (!by.size) bump(dropped, 'pool:' + nm)
          for (const [k, idx] of by) add(k, { m, idx, insts: [] }, 'pool')
          continue
        }
        const bb = m.getBoundingInfo().boundingBox, e = bb.extendSizeWorld, ctr = bb.centerWorld
        if (GLOBAL.test(m.name) || Math.max(e.x, e.z) > T * 2) {
          if (!m.getTotalVertices()) continue
          const key = m.name + '|' + m.getTotalIndices(); if (seen.has(key)) continue; seen.add(key); gItems.push({ m, idx: null, insts: [], key }); bump(cat, 'global'); continue
        }
        add(tk(ctr.x, ctr.z), { m, idx: null, insts: [] }, 'placed')
      }
      for (const m of s.meshes) if (m.getClassName() === 'InstancedMesh' && m.isEnabled() && m.isVisible) {
        const p = m.computeWorldMatrix(true).m, k = own.get(m) ?? tk(p[12], p[14]), it = bySrc.get(k + '|' + m.sourceMesh.uniqueId)
        if (it) it.insts.push(Array.from(p)); else bump(dropped, 'instance')
      }
      const out = []
      for (const t of wanted) {
        const t0 = performance.now()
        await w.__dumpOpen(t.path, false)
        const r = await w.__rec(buckets.get(t.k), {}), bytes = await w.__dumpClose()
        const tris = r.meshes.reduce((a, m) => a + (m.i / 3) * Math.max(1, m.thin) * (1 + m.inst.length), 0)
        out.push({ k: t.k, ...r, bytes, tris, ms: performance.now() - t0 })
      }
      let glob = null
      if (gItems.length) {
        const start = await w.__dumpOpen(globalBin, true)
        const r = await w.__rec(gItems, {}); r.keys = gItems.map((g) => g.key); r.bytes = (await w.__dumpClose()) - start; glob = r
      }
      return { tiles: out, glob, dropped, cat, trees }
    } finally { w.__recEnd() }
  }
  // per-tile grass raster (render/grass-mask.ts): { k, rect, cells (base64) }
  w.__grass = (keys) => { const gm = w.__grassMask; if (!gm) return []; const o = []
    for (const k of keys) { const t = gm.tiles.get(k); if (!t) continue; let s = ''; for (let i = 0; i < t.cells.length; i += 0x8000) s += String.fromCharCode.apply(null, t.cells.subarray(i, i + 0x8000)); o.push({ k, rect: t.rect, cells: btoa(s) }) }
    return o }
  // the live Vegetation (render/vegetation.ts keeps it to itself): the same module through Vite, its update() taken over to catch `this`
  w.__vegHook = async () => {
    w.__treeForms = await import('/src/city/tree-forms.ts')
    const mod = await import('/src/render/vegetation.ts'), P = mod.Vegetation.prototype
    if (!P.__godotHook) { const o = P.update; P.update = function (...a) { w.__veg = this; return o.apply(this, a) }; P.__godotHook = true }
  }
  // the traffic's street graph and signal controls (dump-scene.mjs)
  w.__trafficGraph = () => {
    const Tr = w.__traffic?.traffic; if (!Tr) return null
    const g = Tr.g, edges = [], nodes = [], controls = []
    for (const e of g.edges.values()) edges.push({ id: e.id, a: e.a, b: e.b, pts: e.points.flatMap((p) => [+p.x.toFixed(2), +p.z.toFixed(2)]), h: e.heights ? e.heights.map((h) => +h.toFixed(2)) : null,
      w: e.width, kind: e.kind ?? '', ow: !!e.oneway, owb: !!e.onewayBack, foot: !!e.foot, tun: !!e.tunnel, bore: !!e.bore })
    for (const n of g.nodes.values()) { nodes.push({ id: n.id, x: n.at.x, z: n.at.z, e: n.edges })
      if (n.edges.length >= 3) { const cc = Tr.signals?.control?.(n.id); if (cc && cc.kind !== 'none') controls.push({ node: n.id, kind: cc.kind, offset: cc.offset, radius: cc.radius, group: Array.from(cc.group ?? []), major: Array.from(cc.major ?? []) }) } }
    const v = Tr.all ?? Tr.vehicles
    return { edges, nodes, controls, vehicles: v.length, cfg: Tr.cfg, kinds: v.reduce((a, x) => { const k = x.kind ?? x.type ?? '?'; a[k] = (a[k] ?? 0) + 1; return a }, {}) }
  }
}

// ---- node side ----
const boot = async () => {
  await front(); await page.goto(url)
  await page.waitForFunction('window.gameReady === true', null, { timeout: 300_000 })
  await page.waitForFunction('window.riderReady === true', null, { timeout: 120_000 }).catch(() => console.log('riderReady never came'))
  await page.waitForFunction('window.treesReady === true', null, { timeout: 120_000 }).catch(() => console.log('treesReady never came'))
  await page.evaluate(installRecorder); await page.evaluate(installTileTools)
  if (!NOTREES) {
    await page.evaluate(() => window.__vegHook()).catch((e) => console.log('vegetation hook failed:', String(e).slice(0, 160)))
    const ok = await page.waitForFunction('!!window.__veg', null, { timeout: 20_000 }).then(() => true, () => false)
    console.log(ok ? 'trees: replanted by Godot (kit + plantings)' : 'trees: no Vegetation caught (a different module instance?): tiles keep their frozen pools')
  }
}

// ---- fx (tools/fx-capture.mjs) merged across stops: effects by source hash, textures by content hash (Babylon ids restart on a reload),
// bindings by material name + effect; each binding keeps the camera of its stop (bjs2godot finds camera uniforms by it)
const incomplete = []   // stops dumped before the ring had finished building
let treeMeta = null; const treeModelIx = new Map()   // the tree kit: models' tier meshes by Babylon uniqueId (global.json meshes carry uid)
const NOTREES = process.argv.includes('--notrees')
const fxAll = { effects: {}, mats: {}, textures: {}, cam: null }
const sha = (s) => createHash('sha1').update(s).digest('hex').slice(0, 16)
function mergeFx(r) {
  if (!r || r.error) { console.log('fx:', r?.error); return }
  mkdirSync(`${OUT}/fx/tex`, { recursive: true })
  const eMap = {}, tMap = {}
  for (const [id, e] of Object.entries(r.effects)) { const h = 'e' + sha(e.v + '\n//--\n' + e.f); eMap[id] = h; fxAll.effects[h] ??= e }
  for (const [id, t] of Object.entries(r.textures)) {
    const data = t.png ?? t.f32, h = 't' + sha(data ?? JSON.stringify([t.name, t.w, t.h, t.kind])); tMap[id] = h
    if (!fxAll.textures[h]) {
      const rec = { ...t }; delete rec.png; delete rec.f32
      if (t.png) { rec.file = h + '.png'; writeFileSync(`${OUT}/fx/tex/${rec.file}`, Buffer.from(t.png, 'base64')) }
      if (t.f32) { rec.file = h + '.f32'; writeFileSync(`${OUT}/fx/tex/${rec.file}`, Buffer.from(t.f32, 'base64')) }
      fxAll.textures[h] = rec
    }
  }
  let added = 0
  for (const m of Object.values(r.mats)) {
    const e = eMap[m.effect], key = m.name + '|' + e
    if (fxAll.mats[key]) continue
    const t = {}; for (const [n, id] of Object.entries(m.t)) t[n] = tMap[id]
    fxAll.mats[key] = { ...m, effect: e, t, cam: r.cam }; added++
  }
  fxAll.cam ??= r.cam
  writeFileSync(`${OUT}/fx/fx.json`, JSON.stringify(fxAll))
  console.log(`[${el()}s] fx: +${added} bindings, ${Object.keys(fxAll.mats).length} in all, ${Object.keys(fxAll.effects).length} effects, ${Object.keys(fxAll.textures).length} textures`)
}

const T0 = Date.now(), el = () => ((Date.now() - T0) / 1000).toFixed(0)
await boot()
const origin = await page.evaluate(() => window.__pkg.origin)
const kx = (Math.PI / 180) * R * Math.cos((origin.lat * Math.PI) / 180), kz = (Math.PI / 180) * R
const toLL = (x, z) => [origin.lat + z / kz, origin.lon + x / kx]
const cx0 = Math.floor((AT[1] - origin.lon) * kx / TILE), cz0 = Math.floor((AT[0] - origin.lat) * kz / TILE)
const X0 = cx0 - Math.floor(NX / 2), Z0 = cz0 - Math.floor(NZ / 2)
const area = []; for (let tz = Z0; tz < Z0 + NZ; tz++) for (let tx = X0; tx < X0 + NX; tx++) area.push([tx, tz])
const inArea = (tx, tz) => tx >= X0 && tx < X0 + NX && tz >= Z0 && tz < Z0 + NZ
const stops = []
for (let j = 0; j * 3 < NZ; j++) for (let i0 = 0; i0 * 3 < NX; i0++) { const i = j % 2 ? Math.ceil(NX / 3) - 1 - i0 : i0; stops.push([X0 + 1 + 3 * i, Z0 + 1 + 3 * j]) }
console.log(`area ${NX}x${NZ} tiles from ${X0},${Z0} (centre tile ${cx0},${cz0}), ${stops.length} stops, out ${OUT}`)

const done = new Map(), tileIdx = [], stopIdx = [], texIndex = {}, grassTiles = [], gmeta = { meshes: [], materials: [], skipped: {} }, gmat = new Map(), gseen = []
let traffic = null, gbytes = 0; const tEdges = new Map(), tNodes = new Map(), tCtl = new Map()
const gbin = `${OUT}/global.bin`; if (existsSync(gbin)) rmSync(gbin)
const dropAll = {}, catAll = {}
let stopN = 0
const FAR = Number(arg('far', '3')), farDone = new Set(), farIdx = []   // --far=0: no far variants
for (const [sx, sz] of stops) {
  const wantK = []; for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) { const tx = sx + dx, tz = sz + dz; if (inArea(tx, tz) && !done.has(`${tx},${tz}`)) wantK.push([tx, tz]) }
  if (arg('only') && !wantK.length) continue
  if (!wantK.length) continue
  if (RELOAD && stopN > 0 && stopN % RELOAD === 0) { console.log(`[${el()}s] reloading the page`); await boot() }
  const ts = Date.now()
  const [la, lo] = toLL((sx + 0.5) * TILE, (sz + 0.5) * TILE)
  await page.evaluate(([x, z]) => { window.__focus = { x, z } }, [(sx + 0.5) * TILE, (sz + 0.5) * TILE])
  const jump = () => page.evaluate(([a, b]) => window.__jump(a, b), [la, lo])
  console.log(`[${el()}s] stop ${stopN} at tile ${sx},${sz} (${la.toFixed(5)},${lo.toFixed(5)}), want ${wantK.length}`)
  await jump(); await front()
  let st = null, okSince = 0, lastSig = '', stable = 0, lastJump = Date.now(), attempt = 0
  for (;;) {
    await page.waitForTimeout(2500)
    if (Date.now() - lastJump > 8000) { await jump(); lastJump = Date.now() }
    if (Date.now() % 7 < 3) await front()
    st = await page.evaluate(([x, z]) => window.__built(x, z), [sx, sz])
    if (st.ok) { okSince ||= Date.now(); stable = st.sig === lastSig ? stable + 1 : 0; lastSig = st.sig
      if (stable >= 2 && (st.idle || Date.now() - okSince > 30_000)) break
    } else { okSince = 0; stable = 0 }
    if (Date.now() - ts > WAITMAX * (attempt + 1)) {
      // a stop that never finished building would be dumped with whole layers missing (2026-12-12: a run under heavy machine load lost
      // ~30% of its buildings this way): reload the game and wait once more, then record it as incomplete
      if (st.ok && st.idle) { console.log(`  built but still changing after ${WAITMAX * (attempt + 1) / 1000}s, dumping: ${st.sig}`); break }   // e.g. boats moving on the Seine
      if (attempt === 0) { console.log(`  not built after ${WAITMAX / 1000}s, reloading: ${JSON.stringify(st)}`); attempt = 1; for (let k = 0; ; k++) { try { await boot(); break } catch (e) { if (k >= 2) throw e; console.log(`  reload failed (${e.name}), retrying`) } } await jump(); lastJump = Date.now(); okSince = 0; stable = 0; continue }
      console.log(`  gave up waiting: ${JSON.stringify(st)}`); incomplete.push({ stop: stopN, tile: [sx, sz], miss: st.miss }); break
    }
  }
  console.log(`  [${el()}s] built after ${((Date.now() - ts) / 1000).toFixed(0)}s: ${JSON.stringify({ ok: st.ok, miss: st.miss, none: st.none, idle: st.idle, tiles: st.tiles })}`)
  // tiles that do not exist in the city (water, outside the bake) are skipped
  const skip = new Set(st.none), ready = wantK.filter(([tx, tz]) => !skip.has(`${tx},${tz}`))
  for (const [tx, tz] of wantK) if (skip.has(`${tx},${tz}`)) done.set(`${tx},${tz}`, 'none')
  const hid = await page.evaluate(() => window.__hideSkinned())
  // far variants: the tiles FAR rings out are in the state Babylon draws them at a distance (fewer detail layers); one per tile, first seen
  const farK = []
  if (FAR) for (let dz = -FAR; dz <= FAR; dz++) for (let dx = -FAR; dx <= FAR; dx++) {
    if (Math.max(Math.abs(dx), Math.abs(dz)) !== FAR) continue
    const tx = sx + dx, tz = sz + dz, k = `${tx},${tz}`
    if (inArea(tx, tz) && !farDone.has(k) && done.get(k) !== 'none') farK.push(k)
  }
  const farSet = new Set(farK)
  const wanted = [...ready.map(([tx, tz]) => ({ k: `${tx},${tz}`, path: `${OUT}/t_${tx}_${tz}.bin` })),
    ...farK.map((k) => { const [tx, tz] = k.split(','); return { k, path: `${OUT}/t_${tx}_${tz}_far.bin` } })]
  // textures first (same state as the geometry), merged by material name
  const texs = await page.evaluate(captureTextures, Object.keys(texIndex))
  saveTexturesTo(`${OUT}/tex`, `${OUT}/tex.json`, texs, texIndex)
  // the game's compiled shaders and what each material feeds them (tools/bjs2godot.mjs reads <out>/fx), merged over the stops
  if (!process.argv.includes('--nofx')) { try { mergeFx(await page.evaluate(captureEffects)) } catch (e) { console.log('fx capture failed', String(e).slice(0, 200)) } }
  const res = await page.evaluate(([a, b, c]) => window.__dumpTiles(a, b, c), [wanted, gseen, gbin])
  // the game swaps its tree models between districts: one table of every model seen (by its meshes), each stop's plantings renumbered into it
  if (res.trees) {
    const m = res.trees.meta
    if (!treeMeta) treeMeta = { ...m, models: [] }
    Object.assign(treeMeta.forms ??= {}, m.forms); treeMeta.crown ??= m.crown
    const remap = m.models.map((md) => { const k = [md.parts, md.far, md.farther].map((a) => a.join('.')).join('|')
      if (!treeModelIx.has(k)) { treeModelIx.set(k, treeMeta.models.length); treeMeta.models.push(md) } return treeModelIx.get(k) })
    for (const arr of Object.values(res.trees.tiles)) for (let i = 0; i < arr.length; i += m.stride) if (arr[i] >= 0) arr[i] = remap[arr[i]]
  }
  for (const [k, v] of Object.entries(res.dropped)) dropAll[k] = (dropAll[k] ?? 0) + v
  for (const [k, v] of Object.entries(res.cat)) catAll[k] = (catAll[k] ?? 0) + v
  const secs = (Date.now() - ts) / 1000
  for (const t of res.tiles) {
    if (farSet.has(t.k)) {
      const [tx, tz] = t.k.split(',').map(Number), base = `t_${tx}_${tz}_far`
      if (t.meshes.length < 5) { rmSync(`${OUT}/${base}.bin`, { force: true }); continue }   // not built yet at this stop: a later stop may catch it
      writeFileSync(`${OUT}/${base}.json`, JSON.stringify({ url, tile: t.k, far: FAR, stop: [sx, sz], hiddenSkinned: hid, meshes: t.meshes, materials: t.materials, skipped: t.skipped }))
      farIdx.push({ k: t.k, file: base, meshes: t.meshes.length, tris: Math.round(t.tris), bytes: t.bytes, stop: stopN }); farDone.add(t.k)
      console.log(`  ${t.k} far: ${t.meshes.length} meshes, ${(t.tris / 1e6).toFixed(2)} Mtri, ${(t.bytes / 1e6).toFixed(0)} MB`)
      continue
    }
    const [tx, tz] = t.k.split(',').map(Number), base = `t_${tx}_${tz}`
    writeFileSync(`${OUT}/${base}.json`, JSON.stringify({ url, tile: t.k, stop: [sx, sz], hiddenSkinned: hid, meshes: t.meshes, materials: t.materials, skipped: t.skipped, trees: res.trees?.tiles[t.k] ?? [] }))
    tileIdx.push({ k: t.k, file: base, meshes: t.meshes.length, tris: Math.round(t.tris), bytes: t.bytes, stop: stopN, secs: +(secs / res.tiles.length).toFixed(1) })
    done.set(t.k, 'ok')
    console.log(`  ${t.k}: ${t.meshes.length} meshes, ${(t.tris / 1e6).toFixed(2)} Mtri, ${(t.bytes / 1e6).toFixed(0)} MB`)
  }
  if (res.glob) {
    const g = res.glob, remap = g.materials.map((m) => { const { id, ...rest } = m, key = JSON.stringify(rest); if (!gmat.has(key)) { gmat.set(key, gmeta.materials.length); gmeta.materials.push({ id: gmeta.materials.length, ...rest }) } return gmat.get(key) })
    for (const m of g.meshes) { for (const s of m.sub) if (s.mat >= 0) s.mat = remap[s.mat]; gmeta.meshes.push(m) }
    gseen.push(...g.keys); gbytes += g.bytes
    console.log(`  global +${g.meshes.length} meshes, ${(g.bytes / 1e6).toFixed(0)} MB`)
  }
  // grass mask of the tiles just dumped
  for (const g of await page.evaluate((ks) => window.__grass(ks), ready.map(([tx, tz]) => `${tx},${tz}`))) grassTiles.push(g)
  // traffic graph, merged by id
  const tg = await page.evaluate(() => window.__trafficGraph())
  if (tg) { for (const e of tg.edges) tEdges.set(e.id, e); for (const n of tg.nodes) { const o = tNodes.get(n.id); if (o) n.e = [...new Set([...o.e, ...n.e])]; tNodes.set(n.id, n) } for (const c of tg.controls) tCtl.set(c.node, c)
    traffic = { vehicles: tg.vehicles, cfg: tg.cfg, kinds: tg.kinds } }
  stopIdx.push({ i: stopN, tile: [sx, sz], lat: la, lon: lo, tiles: res.tiles.map((t) => t.k), waitedOk: st.ok, idle: st.idle, secs: +secs.toFixed(1) })
  stopN++
  // progress index after every stop (the run can be resumed by hand from what is there)
  writeIndex()
}
function writeIndex() {
  writeFileSync(`${OUT}/global.json`, JSON.stringify({ url, meshes: gmeta.meshes, materials: gmeta.materials, skipped: {} }))
  const tr = traffic && { edges: [...tEdges.values()], nodes: [...tNodes.values()], controls: [...tCtl.values()], ...traffic }
  writeFileSync(`${OUT}/index.json`, JSON.stringify({ url, city: CITY, tile: TILE, origin, center: { lat: AT[0], lon: AT[1], tile: [cx0, cz0] }, area: { x0: X0, z0: Z0, nx: NX, nz: NZ },
    tiles: tileIdx, far: farIdx, trees: treeMeta, incomplete, global: 'global', tex: 'tex.json', grass: gridGrass(), traffic: tr, stops: stopIdx, dropped: dropAll, categories: catAll, skippedTiles: [...done].filter(([, v]) => v === 'none').map(([k]) => k) }))
}
// grass: one greyscale PNG over the area (value = type 0..4), frame as captureGrassMask's
function gridGrass() {
  if (!grassTiles.length) return null
  const g0 = grassTiles[0], cell = Math.round((g0.rect.x1 - g0.rect.x0) / Math.sqrt(Buffer.from(g0.cells, 'base64').length) * 1000) / 1000
  const x0 = Math.min(...grassTiles.map((t) => t.rect.x0)), z0 = Math.min(...grassTiles.map((t) => t.rect.z0))
  const w = Math.round((Math.max(...grassTiles.map((t) => t.rect.x1)) - x0) / cell), h = Math.round((Math.max(...grassTiles.map((t) => t.rect.z1)) - z0) / cell)
  const raw = Buffer.alloc((w + 1) * h)   // PNG rows: filter byte + w greys
  for (const t of grassTiles) {
    const cells = Buffer.from(t.cells, 'base64'), n = Math.round((t.rect.x1 - t.rect.x0) / cell), ox = Math.round((t.rect.x0 - x0) / cell), oz = Math.round((t.rect.z0 - z0) / cell)
    for (let r = 0; r < n; r++) for (let q = 0; q < n; q++) raw[(oz + r) * (w + 1) + 1 + ox + q] = cells[r * n + q]
  }
  const chunk = (type, data) => { const b = Buffer.alloc(12 + data.length); b.writeUInt32BE(data.length, 0); b.write(type, 4, 'latin1'); data.copy(b, 8); b.writeUInt32BE(crc32(b.subarray(4, 8 + data.length)) >>> 0, 8 + data.length); return b }
  const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(w, 0); ihdr.writeUInt32BE(h, 4); ihdr[8] = 8; ihdr[9] = 0
  writeFileSync(`${OUT}/grass.png`, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ihdr), chunk('IDAT', deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]))
  const meta = { x0, z0, w, h, cell, tiles: grassTiles.length }; writeFileSync(`${OUT}/grass.json`, JSON.stringify(meta)); return { png: 'grass.png', json: 'grass.json', ...meta }
}
writeIndex()
const sum = tileIdx.reduce((a, t) => ({ b: a.b + t.bytes, s: a.s + t.secs }), { b: 0, s: 0 })
console.log(`done in ${el()}s: ${tileIdx.length} tiles, ${(sum.b / 1e6).toFixed(0)} MB tiles (${(sum.b / 1e6 / Math.max(1, tileIdx.length)).toFixed(0)} MB/tile), global ${(gbytes / 1e6).toFixed(0)} MB, ${(sum.s / Math.max(1, tileIdx.length)).toFixed(0)} s/tile`)
console.log('categories', JSON.stringify(catAll), 'dropped', JSON.stringify(dropAll).slice(0, 600))
await ctx.close()
