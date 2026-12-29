import { chromium } from 'playwright'
const city=process.argv[2]
const b = await chromium.launch({ args: ['--use-gl=angle','--use-angle=metal','--ignore-gpu-blocklist','--js-flags=--expose-gc'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.addInitScript(() => {
  const live = new Map(); let id = 0; const MIN = 8 * 1024
  const reg = new FinalizationRegistry((k) => live.delete(k))
  const note = (buf) => { if (!buf || buf.byteLength < MIN || buf.__t) return; try { Object.defineProperty(buf, '__t', { value: 1 }) } catch {}
    const st = (new Error().stack || '').split('\n').slice(2, 9).map(l => l.trim().replace(/^at /, '').replace(/https?:\/\/[^/]+\/(assets\/)?/, '').replace(/\?[^:)]*/, '')).join(' < ')
    const k = ++id; live.set(k, [buf.byteLength, st]); reg.register(buf, k) }
  window.__abLive = live
  const R = Response.prototype.arrayBuffer; Response.prototype.arrayBuffer = async function () { const x = await R.call(this); note(x); return x }
  for (const T of [Float32Array, Uint32Array, Int32Array, Uint16Array, Int16Array, Uint8Array, Int8Array, Float64Array, Uint8ClampedArray]) {
    const P = new Proxy(T, { construct(t, a, nt) { const o = Reflect.construct(t, a, nt); note(o.buffer); return o } })
    window[T.name] = P }
  const AB = ArrayBuffer; window.ArrayBuffer = new Proxy(AB, { construct(t, a, nt) { const o = Reflect.construct(t, a, nt); note(o); return o } })
})
await p.goto(`http://localhost:${process.env.PORT??5310}/dash.html?city=${city}&tier=ultra`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
await p.waitForTimeout(8000); await p.evaluate('gc(),gc()'); await p.waitForTimeout(1000); await p.evaluate('gc(),gc()')
const r = await p.evaluate(() => { const by = new Map(); let tot = 0; for (const [sz, st] of window.__abLive.values()) { tot += sz; const k = st.split(' < ').slice(0, 3).join(' < '); const e = by.get(k) ?? [0, 0]; e[0] += sz; e[1]++; by.set(k, e) } return [tot, [...by].sort((a, b) => b[1][0] - a[1][0]).slice(0, 22)] })
console.log(`live tracked >=256KB: ${r[0]/1048576|0} MB`)
for (const [k, [v, c]] of r[1]) console.log(String((v/1048576).toFixed(1)).padStart(6), String(c).padStart(4), k.slice(0, 260))
await b.close()
