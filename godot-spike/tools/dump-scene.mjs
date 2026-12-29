// Godot spike, step 1: ride the real game to steady state, measure the Babylon baseline, record the camera path, and dump
// every built mesh (world matrix, vertices, sub-meshes, material key, instances) for the Godot loader.
//   node godot-spike/tools/dump-scene.mjs [--city=paris-centre --at=48.8606,2.3376] [--q=tier=desktop] [--settle=150]
//     [--secs=30] [--nodump] [--jitless] [--posed: unhide the skinned meshes before the dump and bake their current pose] [--out=../godot-tools/dump/louvre] [--hide=skinned] [--w=1440 --h=900]
// Writes <out>.json (meta: meshes, materials, camera path, baseline) and <out>.bin (vertex data). Headful Chrome, vsync on,
// window kept in front (copied from tools/perf/ab-headful.mjs).
import { chromium } from 'playwright'
import { captureTextures, saveTextures } from './tex-capture.mjs'
import { makeSink, installRecorder } from './mesh-record.mjs'
import { mkdirSync, writeFileSync } from 'node:fs'
import { resolve, dirname } from 'node:path'
import { execFileSync } from 'node:child_process'

const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const W = Number(arg('w', '1440')), H = Number(arg('h', '900'))
const OUT = resolve(arg('out', '../godot-tools/dump/louvre'))
mkdirSync(dirname(OUT), { recursive: true })
const SETTLE = Number(arg('settle', '150')), SECS = Number(arg('secs', '30'))
const profile = '/private/tmp/claude-501/perf-chrome-profile'
const ctx = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: false, viewport: null,
  args: ['--ignore-gpu-blocklist', `--window-size=${W},${H + 90}`, '--window-position=0,0', '--disable-background-timer-throttling',
    '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows', ...(process.argv.includes('--jitless') ? ['--js-flags=--jitless'] : [])] })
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
const url = `http://localhost:5200/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8606,2.3376')}&mode=debug${arg('q') ? '&' + arg('q') : ''}`
const t0 = Date.now()
await front()
await page.goto(url)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300_000 })
await page.waitForFunction('window.riderReady === true', null, { timeout: 120_000 }).catch(() => console.log('riderReady never came'))
console.log(`loaded ${((Date.now() - t0) / 1000) | 0}s, settling ${SETTLE}s`)
for (let t = 0; t < SETTLE; t += 30) { await front(); await page.waitForTimeout(Math.min(30, SETTLE - t) * 1000) }

// hide what the Godot side does not draw (skinned / morphed meshes: rider, crowd) so the baseline is the same slice
const hidden = await page.evaluate((hide) => {
  const s = window.__scene; let n = 0
  if (hide.includes('skinned')) for (const m of s.meshes) if ((m.skeleton || m.morphTargetManager) && !(hide.includes('keepcrowd') && /\.crowd$/.test(m.material?.name ?? '')) && m.isEnabled(false)) { m.setEnabled(false); m.__hiddenByDump = true; n++ }
  return n
}, arg('hide', 'skinned'))
await front()
// baseline: frame intervals, render-loop JS, GPU (timer query), draws, active meshes; camera path each frame
const base = await page.evaluate(async (secs) => {
  const s = window.__scene, e = s.getEngine(), gl = e._gl, ext = gl.getExtension('EXT_disjoint_timer_query_webgl2')
  const gpu = [], pend = []; let q = null
  const o1 = s.onBeforeAnimationsObservable.add(() => { if (ext && !q) { q = gl.createQuery(); gl.beginQuery(ext.TIME_ELAPSED_EXT, q) } })
  const o2 = s.onAfterRenderObservable.add(() => { if (q) { gl.endQuery(ext.TIME_ELAPSED_EXT); pend.push(q); q = null }
    while (pend.length && gl.getQueryParameter(pend[0], gl.QUERY_RESULT_AVAILABLE)) { const p = pend.shift(); if (!gl.getParameter(ext.GPU_DISJOINT_EXT)) gpu.push(gl.getQueryParameter(p, gl.QUERY_RESULT) / 1e6); gl.deleteQuery(p) } })
  const loops = e._activeRenderLoops, loopMs = [], orig = loops.slice()
  for (let i = 0; i < loops.length; i++) { const fn = loops[i]; loops[i] = () => { const t = performance.now(); fn(); loopMs.push(performance.now() - t) } }
  // split the loop: scene.render (Babylon's own culling + submission) and the traffic sim's update
  const renderMs = [], trafficMs = [], r0 = s.render.bind(s)
  s.render = (...a) => { const t = performance.now(); const x = r0(...a); renderMs.push(performance.now() - t); return x }
  const T = window.__traffic?.traffic, P = T && Object.getPrototypeOf(T), u0 = P?.update
  if (P) P.update = function (...a) { const t = performance.now(); try { return u0.apply(this, a) } finally { trafficMs.push(performance.now() - t) } }
  const crowdMs = [], C = window.__crowd, CP = C && Object.getPrototypeOf(C), cu0 = CP?.update
  if (CP?.update) CP.update = function (...a) { const t = performance.now(); try { return cu0.apply(this, a) } finally { crowdMs.push(performance.now() - t) } }
  const iv = [], dc = [], am = [], cam = []; let last = performance.now(), pc = null; const t0 = last
  await new Promise((done) => { const f = () => {
    const now = performance.now(); iv.push(now - last); last = now
    const c = e._drawCalls ? e._drawCalls.current : 0; if (pc !== null) dc.push(c - pc); pc = c
    am.push(s.getActiveMeshes().length)
    const k = s.activeCamera, p = k.globalPosition, m = k.getWorldMatrix().m
    // position, forward (the camera's +z in world), up, fov (vertical, radians)
    cam.push([now - t0, p.x, p.y, p.z, m[8], m[9], m[10], m[4], m[5], m[6], k.fov])
    now - t0 < secs * 1000 ? requestAnimationFrame(f) : done() }; requestAnimationFrame(f) })
  s.onBeforeAnimationsObservable.remove(o1); s.onAfterRenderObservable.remove(o2)
  for (let i = 0; i < orig.length; i++) loops[i] = orig[i]
  delete s.render; if (P) P.update = u0; if (CP?.update) CP.update = cu0
  const med = (a) => { const b = [...a].sort((x, y) => x - y); return b.length ? b[b.length >> 1] : 0 }
  const pct = (a, p) => { const b = [...a].sort((x, y) => x - y); return b.length ? b[Math.min(b.length - 1, (b.length * p) | 0)] : 0 }
  return { fps: iv.length / secs, p50: med(iv), p95: pct(iv, 0.95), p99: pct(iv, 0.99), loopJS: med(loopMs), sceneRender: med(renderMs), traffic: med(trafficMs), crowd: med(crowdMs), walkers: (C?.walkers ?? C?.all ?? C?.people)?.length, vehicles: (T?.all ?? T?.vehicles)?.length, gpu: med(gpu), draws: med(dc), active: med(am),
    meshes: s.meshes.length, px: `${e.getRenderWidth()}x${e.getRenderHeight()}`, hw: e.getHardwareScalingLevel(), cam,
    renderer: (() => { const d = gl.getExtension('WEBGL_debug_renderer_info'); return d ? gl.getParameter(d.UNMASKED_RENDERER_WEBGL) : '?' })() }
}, SECS)
const { cam, ...summary } = base
console.log('baseline', JSON.stringify(summary), 'hidden', hidden)
console.log('unnamed', await page.evaluate(() => { const s = window.__scene, act = new Set(s.getActiveMeshes().data.slice(0, s.getActiveMeshes().length)), g = {}
  for (const m of s.meshes) if (!m.name && act.has(m)) { const k = `${m.getClassName()} mat=${m.material?.name}/${m.material?.getClassName()} parent=${m.parent?.name} geo=${!!m.geometry} thin=${m.thinInstanceCount} src=${m.sourceMesh?.name}`; g[k] = (g[k] ?? 0) + 1 }
  return JSON.stringify(Object.entries(g).sort((a, b) => b[1] - a[1]).slice(0, 8)) }))
if (process.argv.includes('--nodump')) { await ctx.close(); process.exit(0) }

// the dump: one pass in the page (mesh-record.mjs) builds the metadata and streams the typed-array pieces to the .bin
const sink = await makeSink(page); sink.open(OUT + '.bin')
await page.evaluate(installRecorder)
// colour textures of the Standard/PBR materials (trees, plants, crowd), in the same state as the geometry below
console.log('textures', saveTextures(OUT, await page.evaluate(captureTextures)))
const meta = await page.evaluate(async (posed) => {
  const s = window.__scene
  window.__recBegin()
  if (posed) for (const m of s.meshes) if ((m.skeleton || m.morphTargetManager) && !m.isEnabled(false) && m.__hiddenByDump) m.setEnabled(true)
  const k = s.activeCamera, cm = k.getWorldMatrix().m, cp = k.globalPosition
  window.__camAtDump = [0, cp.x, cp.y, cp.z, cm[8], cm[9], cm[10], cm[4], cm[5], cm[6], k.fov]
  const r = await window.__rec(window.__recAllItems(), { posed })
  return { ...r, camAtDump: window.__camAtDump }
}, process.argv.includes('--posed'))
const off = sink.close()
// the traffic's street graph and signal controls, for the C++ port (godot-spike/src/traffic.cpp)
const traffic = await page.evaluate(() => {
  const T = window.__traffic?.traffic; if (!T) return null
  const g = T.g, edges = [], nodes = [], controls = []
  for (const e of g.edges.values()) edges.push({ id: e.id, a: e.a, b: e.b, pts: e.points.flatMap((p) => [+p.x.toFixed(2), +p.z.toFixed(2)]), h: e.heights ? e.heights.map((h) => +h.toFixed(2)) : null,
    w: e.width, kind: e.kind ?? '', ow: !!e.oneway, owb: !!e.onewayBack, foot: !!e.foot, tun: !!e.tunnel, bore: !!e.bore })
  for (const n of g.nodes.values()) { nodes.push({ id: n.id, x: n.at.x, z: n.at.z, e: n.edges })
    if (n.edges.length >= 3) { const c = T.signals?.control?.(n.id); if (c && c.kind !== 'none') controls.push({ node: n.id, kind: c.kind, offset: c.offset, radius: c.radius, group: Array.from(c.group ?? []), major: Array.from(c.major ?? []) }) } }
  const v = T.all ?? T.vehicles
  return { edges, nodes, controls, vehicles: v.length, cfg: T.cfg, kinds: v.reduce((a, x) => { const k = x.kind ?? x.type ?? '?'; a[k] = (a[k] ?? 0) + 1; return a }, {}) }
})
console.log('traffic', traffic ? `${traffic.edges.length} edges, ${traffic.nodes.length} nodes, ${traffic.controls.length} controls, ${traffic.vehicles} vehicles ${JSON.stringify(traffic.kinds)}` : 'none')
const tris = meta.meshes.reduce((a, m) => a + (m.i / 3) * Math.max(1, m.thin) * (1 + m.inst.length), 0)
writeFileSync(OUT + '.json', JSON.stringify({ url, baseline: summary, hiddenSkinned: hidden, cam, traffic, ...meta }))
console.log('skipped', JSON.stringify(meta.skipped)); console.log(`dumped ${meta.meshes.length} meshes, ${meta.materials.length} materials, ${(off / 1e6).toFixed(0)} MB, ${(tris / 1e6).toFixed(2)} M tris (instances counted) → ${OUT}.{json,bin}`)
await ctx.close()
