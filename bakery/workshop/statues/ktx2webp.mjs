// node ktx2webp.mjs <list.txt: "in.glb<TAB>out.glb"> : the C++ engine reads no KTX2: the same GLB with one WebP picture, base colour times
// occlusion, and no metal map (its shader treats bronze as a painted surface). Geometry untouched.
import { readFileSync, writeFileSync, mkdirSync, existsSync } from 'node:fs'
import { dirname } from 'node:path'
import { createRequire } from 'node:module'
const AO = 0.8
const req = createRequire('/Users/OWNER/assetkit/package.json'), sharp = req('sharp')
const B = '/Users/OWNER/cityengine/node_modules/@babylonjs/core/assets/Basis/'
const src = readFileSync(B + 'basis_transcoder.js', 'utf8')
const BASIS = new Function('require', '__dirname', '__filename', 'process', src + '\n;return BASIS')(createRequire(import.meta.url), B, B + 'basis_transcoder.js', process)
const M = await new Promise((ok) => { const r = BASIS({ wasmBinary: readFileSync(B + 'basis_transcoder.wasm') }); r.then((m) => ok({ m })) }).then((x) => x.m)
M.initializeBasis()
if (!M.KTX2File) throw new Error('this transcoder has no KTX2File')
const RGBA32 = 13
function decode(bytes) {
  const f = new M.KTX2File(new Uint8Array(bytes)); if (!f.isValid()) throw new Error('bad ktx2')
  f.startTranscoding(); const i = f.getImageLevelInfo(0, 0, 0), w = i.origWidth, h = i.origHeight
  const out = new Uint8Array(f.getImageTranscodedSizeInBytes(0, 0, 0, RGBA32)); if (!f.transcodeImage(out, 0, 0, 0, RGBA32, 0, -1, -1)) throw new Error('transcode'); f.close(); f.delete()
  return { w, h, d: out }
}
const pad = (b, c = 0) => { const n = (4 - b.length % 4) % 4; return n ? Buffer.concat([b, Buffer.alloc(n, c)]) : b }
let n = 0
for (const l of readFileSync(process.argv[2], 'utf8').trim().split('\n')) {
  const [inp, outp, metal] = l.split('\t')   // metal: metallicFactor, read by godot/src/statues_port.cpp (0.3 or so for bronze)
  try {
    const b = readFileSync(inp), jl = b.readUInt32LE(12), j = JSON.parse(b.subarray(20, 20 + jl)), bin = b.subarray(28 + jl)
    const bv = (k) => { const v = j.bufferViews[k], o = v.byteOffset ?? 0; return bin.subarray(o, o + v.byteLength) }
    const tex = (t) => { const x = j.textures[t.index], s = x.extensions?.KHR_texture_basisu?.source ?? x.source; return bv(j.images[s].bufferView) }
    const plain = !j.images?.some((i) => i.mimeType === 'image/ktx2'); if (plain && !j.images?.length) { console.log('skip', inp); continue }   // plain: a JPEG or PNG from make.py
    const used = new Set(j.images.map((i) => i.bufferView)), pics = []
    for (const m of j.materials) {
      const p = m.pbrMetallicRoughness ?? {}; if (!p.baseColorTexture) continue
      const c = plain ? await sharp(tex(p.baseColorTexture)).ensureAlpha().raw().toBuffer({ resolveWithObject: true }).then((r) => ({ w: r.info.width, h: r.info.height, d: r.data })) : decode(tex(p.baseColorTexture)), o = m.occlusionTexture ? decode(tex(m.occlusionTexture)) : null, px = Buffer.alloc(c.w * c.h * 3)
      for (let y = 0; y < c.h; y++) for (let x = 0; x < c.w; x++) { const k = y * c.w + x, a = o ? 1 - AO + AO * o.d[4 * (Math.floor(y * o.h / c.h) * o.w + Math.floor(x * o.w / c.w))] / 255 : 1; for (let q = 0; q < 3; q++) px[3 * k + q] = c.d[4 * k + q] * Math.pow(a, 1 / 2.2) }
      pics.push(await sharp(px, { raw: { width: c.w, height: c.h, channels: 3 } }).webp({ quality: 86 }).toBuffer())
      m.pbrMetallicRoughness = { ...p, baseColorTexture: { index: pics.length - 1 }, metallicFactor: +(metal ?? 0), roughnessFactor: 0.8 }; delete m.pbrMetallicRoughness.metallicRoughnessTexture; delete m.normalTexture; delete m.occlusionTexture; delete m.emissiveTexture
    }
    const map = new Map(), views = [], parts = []; let at = 0
    const put = (d, v) => { const q = pad(Buffer.from(d)); views.push({ ...v, buffer: 0, byteOffset: at, byteLength: d.length }); parts.push(q); at += q.length; return views.length - 1 }
    if (j.bufferViews.some((v) => v.extensions)) throw new Error('compressed views: not handled')
    j.bufferViews.forEach((v, k) => { if (!used.has(k)) map.set(k, put(bv(k), v)) })
    for (const a of j.accessors) if (a.bufferView !== undefined) a.bufferView = map.get(a.bufferView)
    j.images = pics.map((p) => ({ bufferView: put(p, {}), mimeType: 'image/webp' })); j.textures = pics.map((_, k) => ({ extensions: { EXT_texture_webp: { source: k } } })); delete j.samplers
    j.bufferViews = views; j.buffers = [{ byteLength: at }]
    for (const k of ['extensionsUsed', 'extensionsRequired']) if (j[k] || k === 'extensionsUsed') j[k] = [...new Set([...(j[k] ?? []).filter((e) => e !== 'KHR_texture_basisu'), 'EXT_texture_webp'])]
    const js = pad(Buffer.from(JSON.stringify(j)), 32), bb = Buffer.concat(parts), h = Buffer.alloc(20), h2 = Buffer.alloc(8)
    h.write('glTF', 0); h.writeUInt32LE(2, 4); h.writeUInt32LE(28 + js.length + bb.length, 8); h.writeUInt32LE(js.length, 12); h.writeUInt32LE(0x4e4f534a, 16); h2.writeUInt32LE(bb.length, 0); h2.writeUInt32LE(0x004e4942, 4)
    mkdirSync(dirname(outp), { recursive: true }); writeFileSync(outp, Buffer.concat([h, js, h2, bb])); n++
  } catch (e) { console.log('FAIL', inp, e.message ?? e) }
}
console.log(n, 'written')
