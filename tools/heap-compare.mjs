/**
 * Retained JS heap of a loaded city, after a forced GC, on the phone tier at an iPhone viewport (docs/archive/IOS_MEMORY.md):
 *   node tools/heap-compare.mjs --city=paris-centre [--q=ridejson] [--port=5200] [--top=12] [--ride=60]
 * `--q` is extra query (e.g. ridejson to compare the JSON ride graph). `--ride` seconds of riding before measuring.
 * Prints retained heap, the sampled peak over the load, and the top allocators by retained bytes.
 */
import { chromium } from 'playwright'
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--js-flags=--expose-gc'] })
const page = await browser.newPage({ viewport: { width: 390, height: 844 } })
const cdp = await page.context().newCDPSession(page)
await cdp.send('HeapProfiler.enable')
await cdp.send('HeapProfiler.startSampling', { samplingInterval: 65536 })
let peak = 0
const poll = setInterval(async () => { try { const u = await cdp.send('Runtime.getHeapUsage'); peak = Math.max(peak, u.usedSize) } catch {} }, 100)
const q = arg('q') ? `&${arg('q')}` : ''
const t0 = Date.now()
await page.goto(`http://localhost:${arg('port', '5200')}/dash.html?city=${arg('city', 'paris-centre')}&tier=ultra${q}`)
await page.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 400_000 })
const loadS = (Date.now() - t0) / 1000
await page.waitForTimeout(Number(arg('ride', '10')) * 1000)
clearInterval(poll)
await page.evaluate('window.gc && (gc(), gc())')
const u = await cdp.send('Runtime.getHeapUsage')
// the whole renderer and GPU processes, which is closer to what iOS counts than the JS heap (array buffers live outside it)
const { execSync } = await import('node:child_process')
const rss = (type) => execSync(`ps -axo rss=,command= | grep -- '--type=${type}' | grep -v grep || true`).toString().split('\n').filter((l) => l.includes('playwright') || l.includes('chromium') || l.includes('Chromium')).reduce((a, l) => a + Number(l.trim().split(/\s+/)[0] || 0), 0) / 1024
const ext = await page.evaluate('performance.memory ? performance.memory.usedJSHeapSize : 0')
console.log(`renderer RSS ${Math.round(rss('renderer'))} MB, gpu RSS ${Math.round(rss('gpu-process'))} MB, usedJSHeapSize ${Math.round(ext / 1048576)} MB`)
// GPU side and Babylon's CPU copies: vertex/index buffers (each counted once), textures by their size and format
const gpu = await page.evaluate(`(() => {
  const s = window.__scene; if (!s) return null
  const seenB = new Set(); let vb = 0, cpu = 0, ib = 0, verts = 0
  for (const g of s.geometries) {
    for (const k of g.getVerticesDataKinds()) { const b = g.getVertexBuffer(k); const buf = b && b.getBuffer(); if (buf && !seenB.has(buf)) { seenB.add(buf); vb += buf.capacity || 0 } const d = b && b.getData(); if (d) cpu += (d.byteLength ?? d.length * 8) }
    const ix = g.getIndices(false, true); if (ix) { ib += (ix.byteLength ?? ix.length * 8) }
    verts += g.getTotalVertices()
  }
  let tex = 0, nt = 0
  const texSeen = new Set(); for (const t of s.textures) { const it = t.getInternalTexture && t.getInternalTexture(); if (!it || texSeen.has(it)) continue; texSeen.add(it); nt++; tex += it.width * it.height * Math.max(1, it.depth || 1) * (it.is6Sides ? 6 : 1) * 4 * (it.generateMipMaps ? 1.33 : 1) }
  return { geometries: s.geometries.length, meshes: s.meshes.length, vbMB: vb / 1048576, cpuMB: cpu / 1048576, ibMB: ib / 1048576, verts, texMB: tex / 1048576, textures: nt }
})()`)
if (gpu) console.log(`geometries ${gpu.geometries}, meshes ${gpu.meshes}, verts ${(gpu.verts / 1e6).toFixed(1)}M; GPU vertex ${Math.round(gpu.vbMB)} MB, CPU vertex copies ${Math.round(gpu.cpuMB)} MB, indices ${Math.round(gpu.ibMB)} MB, textures ${gpu.textures} ~${Math.round(gpu.texMB)} MB`)
const { profile } = await cdp.send('HeapProfiler.getSamplingProfile')
const by = new Map()
const walk = (n) => {
  const f = n.callFrame
  const here = `${f.functionName || '(anon)'} ${f.url.split('/').slice(-2).join('/').replace(/\?.*/, '')}:${f.lineNumber + 1}`
  if (n.selfSize) by.set(here, (by.get(here) ?? 0) + n.selfSize)
  for (const c of n.children) walk(c)
}
walk(profile.head)
console.log(`${arg('city', 'paris-centre')} ${q || '(default)'}: retained heap ${Math.round(u.usedSize / 1048576)} MB, peak live ${Math.round(peak / 1048576)} MB, first frame ${loadS.toFixed(0)} s`)
for (const [k, v] of [...by].sort((a, b) => b[1] - a[1]).slice(0, Number(arg('top', '12')))) console.log(`  ${String(Math.round(v / 1048576)).padStart(5)} MB  ${k}`)
const files = new Map()
for (const [k, v] of by) { const f = k.split(' ')[1].replace(/:\d+$/, ''); files.set(f, (files.get(f) ?? 0) + v) }
console.log(`sampled total ${Math.round([...by.values()].reduce((a, b) => a + b, 0) / 1048576)} MB; by file:`)
for (const [k, v] of [...files].sort((a, b) => b[1] - a[1]).slice(0, Number(arg('files', '20')))) console.log(`  ${String(Math.round(v / 1048576)).padStart(5)} MB  ${k}`)
await browser.close()
