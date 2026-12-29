// In-page capture (runs in the browser through page.evaluate): every Standard/PBR material's colour texture as PNG,
// keyed by material name. Used by dump-scene.mjs (--tex) at the moment of the geometry dump, and by dump-textures.mjs.
import { mkdirSync, writeFileSync } from 'node:fs'
export async function captureTextures(skip) {
  const s = window.__scene, out = {}, why = {}, seen = new Set(skip ?? [])
  const toPng = (px, w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; const g = c.getContext('2d')
    const id = g.createImageData(w, h); id.data.set(px); g.putImageData(id, 0, 0); return c.toDataURL('image/png').slice(22) }
  for (const m of s.materials) {
    if (out[m.name] || seen.has(m.name)) continue
    const t = m.albedoTexture ?? m.diffuseTexture ?? m.emissiveTexture; if (!t) { if (/crowd|page_|leaves|Rider/.test(m.name)) why[m.name] = 'no tex ' + m.getClassName(); continue }
    if (!t.isReady?.()) { why[m.name] = 'not ready'; continue }
    const { width: w, height: h } = t.getSize(); if (!w || w * h > 4096 * 4096) { why[m.name] = `size ${w}x${h} ${t.getClassName()} ${t._texture?.format}`; continue }
    let px; try { px = await t.readPixels() } catch (e) { why[m.name] = 'read ' + e; continue }
    if (px && !(px instanceof Uint8Array || px instanceof Uint8ClampedArray)) { const f = px; px = new Uint8Array(f.length); for (let i = 0; i < f.length; i++) px[i] = Math.min(255, Math.max(0, f[i] * 255)) }
    if (!px) { why[m.name] = 'null pixels ' + w + 'x' + h; continue }
    out[m.name] = { png: toPng(px, w, h), w, h, cut: m.alphaCutOff ?? 0.4, test: !!(m.needAlphaTesting?.() || t.hasAlpha), blend: !!m.needAlphaBlending?.(),
      invertY: !!t.invertY, u: [t.uScale, t.vScale, t.uOffset, t.vOffset], back: m.backFaceCulling, url: (t.url ?? '').slice(0, 120) }
  }
  window.__texWhy = why; return out
}

export function saveTextures(OUT, mats) {
  mkdirSync(OUT + '.tex', { recursive: true })
  const index = {}
  for (const [name, r] of Object.entries(mats)) { const f = name.replace(/[^\w.-]+/g, '_') + '.png'; writeFileSync(`${OUT}.tex/${f}`, Buffer.from(r.png, 'base64')); delete r.png; index[name] = { file: f, ...r } }
  writeFileSync(OUT + '.tex.json', JSON.stringify(index, null, 1))
  return Object.keys(index).length
}

// Tile exporter: the textures into <dir> and the index into <jsonFile>, merged into `index` (names already in it are kept)
export function saveTexturesTo(dir, jsonFile, mats, index) {
  mkdirSync(dir, { recursive: true })
  for (const [name, r] of Object.entries(mats)) { const f = name.replace(/[^\w.-]+/g, '_') + '.png'; writeFileSync(`${dir}/${f}`, Buffer.from(r.png, 'base64')); delete r.png; index[name] = { file: f, ...r } }
  writeFileSync(jsonFile, JSON.stringify(index, null, 1))
  return Object.keys(index).length
}

// In-page: every built tile's grass raster (render/grass-mask.ts, needs window.__grassMask from game.ts) stitched into one
// byte grid over their union, as a greyscale PNG (value = type 0..4) plus its frame (Babylon x, z; metres per cell)
export function captureGrassMask() {
  const gm = window.__grassMask; if (!gm) return null
  const tiles = [...gm.tiles.values()]; if (!tiles.length) return null
  const cell = Math.round((tiles[0].rect.x1 - tiles[0].rect.x0) / Math.sqrt(tiles[0].cells.length) * 1000) / 1000
  const x0 = Math.min(...tiles.map((t) => t.rect.x0)), z0 = Math.min(...tiles.map((t) => t.rect.z0))
  const w = Math.round((Math.max(...tiles.map((t) => t.rect.x1)) - x0) / cell), h = Math.round((Math.max(...tiles.map((t) => t.rect.z1)) - z0) / cell)
  const c = document.createElement('canvas'); c.width = w; c.height = h; const g = c.getContext('2d'), id = g.createImageData(w, h)
  for (const t of tiles) {
    const n = Math.round((t.rect.x1 - t.rect.x0) / cell), ox = Math.round((t.rect.x0 - x0) / cell), oz = Math.round((t.rect.z0 - z0) / cell)
    for (let r = 0; r < n; r++) for (let q = 0; q < n; q++) { const v = t.cells[r * n + q], o = ((oz + r) * w + ox + q) * 4; id.data[o] = id.data[o + 1] = id.data[o + 2] = v; id.data[o + 3] = 255 }
  }
  g.putImageData(id, 0, 0)
  return { png: c.toDataURL('image/png').slice(22), x0, z0, w, h, cell, tiles: tiles.length }
}

export function saveGrassMask(OUT, m) {
  if (!m) return 'none'
  writeFileSync(OUT + '.grass.png', Buffer.from(m.png, 'base64')); delete m.png
  writeFileSync(OUT + '.grass.json', JSON.stringify(m))
  return `${m.w}x${m.h} from ${m.tiles} tiles`
}
