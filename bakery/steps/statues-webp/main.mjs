// The GLB files of the asset kit hold their pictures as KTX2 (Basis), which the game does not read. This writes the same file with one WebP picture,
// the colour, and no maps for metal, bumps and shade: the game's shader treats bronze as a painted surface, and the maps for shade are speckled where
// a model has a double skin. The shape is not touched. (Until December 2026: runtime/tools/ktx2webp.mjs.)
import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs'
import { createRequire } from 'node:module'
import sharp from 'sharp'

const job = JSON.parse(readFileSync(process.env.JOB, 'utf8'))
const require = createRequire(import.meta.url)
const RGBA32 = 13   // of the transcoder's formats

/** Babylon's copy of the Basis transcoder: a script for the browser, so it is given what it looks for */
async function transcoder() {
  const script = require.resolve('@babylonjs/core/assets/Basis/basis_transcoder.js'), wasm = script.replace(/js$/, 'wasm')
  const start = new Function('require', '__dirname', '__filename', 'process', readFileSync(script, 'utf8') + '\n;return BASIS')(require, script, script, process)
  const basis = await new Promise((ok) => { start({ wasmBinary: readFileSync(wasm) }).then((m) => ok({ m })) })   // (its promise gives itself: await would never end)
  basis.m.initializeBasis()
  return basis.m
}
const basis = await transcoder()

/** a KTX2 picture as rows of red, green and blue */
function decode(bytes) {
  const f = new basis.KTX2File(new Uint8Array(bytes))
  try {
    if (!f.isValid()) throw new Error('a broken KTX2 picture')
    f.startTranscoding()
    const { origWidth: width, origHeight: height } = f.getImageLevelInfo(0, 0, 0)
    const rgba = new Uint8Array(f.getImageTranscodedSizeInBytes(0, 0, 0, RGBA32))
    if (!f.transcodeImage(rgba, 0, 0, 0, RGBA32, 0, -1, -1)) throw new Error('a KTX2 picture that cannot be read')
    const rgb = Buffer.alloc(width * height * 3)
    for (let i = 0; i < width * height; i++) for (let c = 0; c < 3; c++) rgb[3 * i + c] = rgba[4 * i + c]
    return { rgb, width, height }
  } finally { f.close(); f.delete() }
}

const padded = (b, fill = 0) => (b.length % 4 ? Buffer.concat([b, Buffer.alloc(4 - b.length % 4, fill)]) : b)
const chunk = (type, data) => { const head = Buffer.alloc(8); head.writeUInt32LE(data.length, 0); head.writeUInt32LE(type, 4); return [head, data] }

/** the GLB with a WebP picture; as it is if it has no KTX2 picture */
async function convert(glb) {
  const length = glb.readUInt32LE(12), j = JSON.parse(glb.subarray(20, 20 + length)), bin = glb.subarray(28 + length)
  if (!j.images?.some((i) => i.mimeType === 'image/ktx2')) return glb
  if (j.bufferViews.some((v) => v.extensions)) throw new Error('its shape is compressed, which is not handled')
  const view = (k) => { const { byteOffset = 0, byteLength } = j.bufferViews[k]; return bin.subarray(byteOffset, byteOffset + byteLength) }
  const picture = ({ index }) => { const t = j.textures[index]; return view(j.images[t.extensions?.KHR_texture_basisu?.source ?? t.source].bufferView) }

  const pictures = []
  for (const m of j.materials) {
    if (!m.pbrMetallicRoughness?.baseColorTexture) continue
    const { rgb, width, height } = decode(picture(m.pbrMetallicRoughness.baseColorTexture))
    pictures.push(await sharp(rgb, { raw: { width, height, channels: 3 } }).webp({ quality: job.params.quality }).toBuffer())
    m.pbrMetallicRoughness = { ...m.pbrMetallicRoughness, baseColorTexture: { index: pictures.length - 1 }, metallicFactor: 0, roughnessFactor: 0.8 }
    delete m.pbrMetallicRoughness.metallicRoughnessTexture
    delete m.normalTexture; delete m.occlusionTexture; delete m.emissiveTexture
  }

  const views = [], parts = [], moved = new Map(), were = new Set(j.images.map((i) => i.bufferView))
  let at = 0
  const put = (data, about) => {
    const part = padded(Buffer.from(data))
    views.push({ ...about, buffer: 0, byteOffset: at, byteLength: data.length }); parts.push(part); at += part.length
    return views.length - 1
  }
  j.bufferViews.forEach((v, k) => { if (!were.has(k)) moved.set(k, put(view(k), v)) })
  for (const a of j.accessors) if (a.bufferView !== undefined) a.bufferView = moved.get(a.bufferView)
  j.images = pictures.map((p) => ({ bufferView: put(p, {}), mimeType: 'image/webp' }))
  j.textures = pictures.map((_, source) => ({ extensions: { EXT_texture_webp: { source } } }))
  delete j.samplers
  j.bufferViews = views
  j.buffers = [{ byteLength: at }]
  for (const k of ['extensionsUsed', 'extensionsRequired']) {
    if (j[k] || k === 'extensionsUsed') j[k] = [...new Set([...(j[k] ?? []).filter((e) => e !== 'KHR_texture_basisu'), 'EXT_texture_webp'])]
  }

  const body = [...chunk(0x4e4f534a, padded(Buffer.from(JSON.stringify(j)), 32)), ...chunk(0x004e4942, Buffer.concat(parts))]
  const head = Buffer.alloc(12)
  head.write('glTF', 0); head.writeUInt32LE(2, 4); head.writeUInt32LE(12 + body.reduce((n, b) => n + b.length, 0), 8)
  return Buffer.concat([head, ...body])
}

const { models, corrected } = job.in, own = new Set(readdirSync(corrected)), all = readdirSync(models).sort()
const lost = [...own].filter((id) => !all.includes(id))
if (lost.length) throw new Error(`corrected, but not among the statues of the kit: ${lost.join(', ')}`)
const { blocked } = JSON.parse(readFileSync(new URL('../../../runtime/tools/not-free-models.json', import.meta.url), 'utf8'))   // made from photographs that are not free
let made = 0
for (const id of all) {
  if (blocked[id]) { console.log('left out, not free:', id); continue }
  const seen = new Set(), folder = `${own.has(id) ? corrected : models}/${id}`
  for (const file of readdirSync(folder).sort()) {
    const lod = /lod(\d+)\.glb$/.exec(file)?.[1]
    if (lod === undefined || seen.has(lod)) throw new Error(`${id}: which level of detail is ${file}?`)
    seen.add(lod)
    const as = readFileSync(`${folder}/${file}`)
    const glb = own.has(id) ? as : await convert(as).catch((e) => { throw new Error(`${id}/${file}: ${e.message}`) })
    mkdirSync(`${job.out}/${id}`, { recursive: true })
    writeFileSync(`${job.out}/${id}/${id}.lod${lod}.glb`, glb)
    made++
  }
}
console.log(made, 'files,', own.size, 'statues as corrected')
