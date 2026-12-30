// Bakes the EXTRUDED landmark signs (tools/signgen's GLBs in public/models/signs: Blender text, extruded, with bulbs) into a compact mesh asset for the native
// port: runtime/assets/signs/ext-<name>.bin, read by geo/landmark_extruded.hpp. The TS loads the GLB at runtime (landmarks.ts loadSignModel); the port bakes it
// ahead of time: positions int16 over the primitive's box, normals octahedral int8 x2, indices u16 (u32 past 65535 vertices); an emissive primitive (the
// bulbs: flat low-poly spheres) is welded by position and carries no normals (the loader smooths them). Colours go linear -> sRGB bytes (the port's vertex colours).
//   node runtime/tools/sign-extruded.mjs [name...]     (from the repo root; default every sign a builder uses)
// layout (little endian): "EXT1" u32 nPrims; per prim: u8 emissive, u8 idx32, u8 rgb[3] (sRGB), u32 nv, u32 ni, f32 min[3], f32 max[3], i16 pos[nv*3] (pad to 4),
// i8 oct[nv*2] if !emissive (pad to 4), u16|u32 idx[ni] (pad to 4)
import { readFileSync, writeFileSync, readdirSync, statSync } from 'node:fs'
// every `model: 'signs/<name>.glb'` a landmark builder names, and its city from the builder's folder (landmarks/paris/ or landmarks/sf/);
// written to runtime/assets/signs/ext-index.json { name: city } for runtime/tools/files.py (each sign goes in its own city's basic pack)
const USED = {}
const scan = (dir) => { for (const f of readdirSync(dir)) { const p = `${dir}/${f}`; if (statSync(p).isDirectory()) scan(p); else if (p.endsWith('.ts'))
  for (const m of readFileSync(p, 'utf8').matchAll(/model:\s*'signs\/([\w-]+)\.glb'/g)) {
    const city = p.includes('/landmarks/paris/') ? 'paris-centre' : p.includes('/landmarks/sf/') ? 'san-francisco' : null
    if (USED[m[1]] && USED[m[1]] !== city) USED[m[1]] = null; else if (!(m[1] in USED)) USED[m[1]] = city   // used by both cities: shared (null)
  } } }
scan('src/render/landmarks')
writeFileSync('runtime/assets/signs/ext-index.json', JSON.stringify(Object.fromEntries(Object.entries(USED).sort()), null, 1) + '\n')
const NAMES = process.argv.slice(2).length ? process.argv.slice(2) : Object.keys(USED).sort()
const srgb = (c) => Math.round(255 * (c <= 0.0031308 ? 12.92 * c : 1.055 * Math.pow(c, 1 / 2.4) - 0.055))
const pad4 = (n) => (n + 3) & ~3
for (const name of NAMES) {
  const b = readFileSync(`public/models/signs/${name}.glb`)
  const jl = b.readUInt32LE(12), j = JSON.parse(b.subarray(20, 20 + jl).toString()), bin = b.subarray(20 + jl + 8)
  const acc = (i) => { const a = j.accessors[i], v = j.bufferViews[a.bufferView], o = (v.byteOffset || 0) + (a.byteOffset || 0); return { a, o } }
  const f32 = (i) => { const { a, o } = acc(i); const n = a.count * (a.type === 'VEC3' ? 3 : 1); return new Float32Array(bin.buffer.slice(bin.byteOffset + o, bin.byteOffset + o + n * 4)) }
  const ids = (i) => { const { a, o } = acc(i); return a.componentType === 5125 ? new Uint32Array(bin.buffer.slice(bin.byteOffset + o, bin.byteOffset + o + a.count * 4)) : Uint32Array.from(new Uint16Array(bin.buffer.slice(bin.byteOffset + o, bin.byteOffset + o + a.count * 2))) }
  const prims = []
  for (const nd of j.nodes) for (const p of j.meshes[nd.mesh].primitives) {
    const mat = j.materials[p.material], emissive = !!mat.emissiveFactor
    const col = emissive ? mat.pbrMetallicRoughness.baseColorFactor : mat.pbrMetallicRoughness.baseColorFactor
    let pos = f32(p.attributes.POSITION), nrm = f32(p.attributes.NORMAL), idx = ids(p.indices)
    if (emissive) {  // weld by position (1 um), drop the normals
      const map = new Map(), np = []; const remap = new Uint32Array(pos.length / 3)
      for (let v = 0; v < remap.length; v++) {
        const k = `${Math.round(pos[v * 3] * 1e4)},${Math.round(pos[v * 3 + 1] * 1e4)},${Math.round(pos[v * 3 + 2] * 1e4)}`
        let w = map.get(k); if (w === undefined) { w = np.length / 3; map.set(k, w); np.push(pos[v * 3], pos[v * 3 + 1], pos[v * 3 + 2]) }
        remap[v] = w
      }
      pos = Float32Array.from(np); idx = idx.map((i) => remap[i])
    }
    prims.push({ emissive, col: col.slice(0, 3).map(srgb), pos, nrm, idx })
  }
  const parts = [Buffer.from('EXT1'), Buffer.alloc(4)]; parts[1].writeUInt32LE(prims.length)
  for (const p of prims) {
    const nv = p.pos.length / 3, ni = p.idx.length, mn = [1e9, 1e9, 1e9], mx = [-1e9, -1e9, -1e9]
    for (let v = 0; v < nv; v++) for (let k = 0; k < 3; k++) { mn[k] = Math.min(mn[k], p.pos[v * 3 + k]); mx[k] = Math.max(mx[k], p.pos[v * 3 + k]) }
    const head = Buffer.alloc(40); head[0] = p.emissive ? 1 : 0; head[1] = nv > 65535 ? 1 : 0; head[2] = p.col[0]; head[3] = p.col[1]; head[4] = p.col[2]
    head.writeUInt32LE(nv, 8); head.writeUInt32LE(ni, 12); for (let k = 0; k < 3; k++) { head.writeFloatLE(mn[k], 16 + k * 4); head.writeFloatLE(mx[k], 28 + k * 4) }
    parts.push(head)
    const q = Buffer.alloc(pad4(nv * 6))
    for (let v = 0; v < nv; v++) for (let k = 0; k < 3; k++) { const span = mx[k] - mn[k] || 1; q.writeInt16LE(Math.round(((p.pos[v * 3 + k] - mn[k]) / span) * 65535 - 32768), (v * 3 + k) * 2) }
    parts.push(q)
    if (!p.emissive) {
      const o = Buffer.alloc(pad4(nv * 2))
      for (let v = 0; v < nv; v++) {
        let x = p.nrm[v * 3], y = p.nrm[v * 3 + 1], z = p.nrm[v * 3 + 2]; const s = Math.abs(x) + Math.abs(y) + Math.abs(z); x /= s; y /= s; z /= s
        if (z < 0) { const ox = (1 - Math.abs(y)) * (x >= 0 ? 1 : -1), oy = (1 - Math.abs(x)) * (y >= 0 ? 1 : -1); x = ox; y = oy }
        o.writeInt8(Math.round(x * 127), v * 2); o.writeInt8(Math.round(y * 127), v * 2 + 1)
      }
      parts.push(o)
    }
    const I = Buffer.alloc(pad4(ni * (nv > 65535 ? 4 : 2)))
    for (let i = 0; i < ni; i++) nv > 65535 ? I.writeUInt32LE(p.idx[i], i * 4) : I.writeUInt16LE(p.idx[i], i * 2)
    parts.push(I)
  }
  const out = Buffer.concat(parts); writeFileSync(`runtime/assets/signs/ext-${name}.bin`, out)
  console.log(name, prims.map((p) => `${p.emissive ? 'bulbs' : 'letters'} ${p.pos.length / 3}v ${p.idx.length / 3}t`).join(', '), '->', out.length, 'bytes')
}
