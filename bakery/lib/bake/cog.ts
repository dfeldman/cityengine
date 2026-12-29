/**
 * Reads heights out of a Cloud Optimized GeoTIFF of any size: only the blocks that are asked for, each a download of its own, pinned as
 * it came. Knows what such surveys use: one band of float32, in blocks, plain, LZW or deflate, no predictor.
 *
 *   tools/cache/<folder>/head.bin            the start of the file: its tags and where each block lies
 *   tools/cache/<folder>/<row>_<column>.bin  a block, as it is packed
 */
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { inflateSync } from 'node:zlib'
import { ROOT } from './root.ts'

/** the bytes of the file at `url`, from the cache or else from the network (downloads.ts) */
async function bytes(url: string, file: string, from: number, count: number): Promise<Buffer> {
  if (!existsSync(file)) {
    const r = await fetch(url, { headers: { Range: `bytes=${from}-${from + count - 1}` } })
    if (r.status !== 206) throw new Error(`${url}: ${r.status}, not a part of the file`)
    writeFileSync(file, Buffer.from(await r.arrayBuffer()))
  }
  return readFileSync(file)
}

/** TIFF's LZW: codes of 9 to 12 bits, high bits first */
export function unLzw(from: Uint8Array, length: number): Uint8Array {
  const out = new Uint8Array(length), at = new Int32Array(4097), long = new Int32Array(4097)   // (each word of the table is a stretch of what is out already)
  let next = 258, width = 9, n = 0, hold = 0, bits = 0, last = -1
  for (const byte of from) {
    hold = ((hold << 8) | byte) & 0xffffff
    bits += 8
    if (bits < width) continue
    bits -= width
    const code = (hold >> bits) & ((1 << width) - 1)
    if (code === 257 || n >= length) break
    if (code === 256) { next = 258; width = 9; last = -1; continue }
    const start = n
    if (last >= 0 && next < 4097) { at[next] = start - long[last]; long[next] = long[last] + 1 }
    if (code < 256) { out[n++] = code; at[code] = start; long[code] = 1 }
    else {
      if (code > next || last < 0) throw new Error('a block that is no LZW')
      const p = at[code], l = long[code]
      for (let i = 0; i < l && n < length; i++) out[n++] = out[p + i]
      at[code] = start
    }
    if (last >= 0) next++
    last = code
    if (next >= (1 << width) - 1 && width < 12) width++
  }
  return out
}

type Head = { width: number; height: number; block: number; packed: number; nothing: number; x: number; y: number; metres: number; tileAt: (i: number) => [from: number, count: number] }

/** the tags of the first picture in the file; `size`: how many bytes from the start hold them and the list of blocks */
function headOf(b: Buffer): Head & { size: number } {
  const big = b.readUInt16LE(2) === 43
  if (b.toString('latin1', 0, 2) !== 'II' || (!big && b.readUInt16LE(2) !== 42)) throw new Error('no little-endian TIFF')
  const long = (o: number): number => (big ? Number(b.readBigUInt64LE(o)) : b.readUInt32LE(o))
  const ifd = long(big ? 8 : 4), n = big ? long(ifd) : b.readUInt16LE(ifd), first = ifd + (big ? 8 : 2), row = big ? 20 : 12
  const SIZE: Record<number, number> = { 1: 1, 2: 1, 3: 2, 4: 4, 5: 8, 12: 8, 16: 8 }
  const tags = new Map<number, { type: number; count: number; at: number }>()
  let size = first + n * row
  for (let i = 0; i < n; i++) {
    const o = first + i * row, type = b.readUInt16LE(o + 2), count = long(o + 4), inside = o + (big ? 12 : 8), all = count * SIZE[type]
    const at = all <= (big ? 8 : 4) ? inside : long(inside)
    tags.set(b.readUInt16LE(o), { type, count, at })
    size = Math.max(size, at + all)
  }
  const value = (tag: number, i = 0): number => {
    const t = tags.get(tag)
    if (!t) return NaN
    const o = t.at + i * SIZE[t.type]
    return t.type === 3 ? b.readUInt16LE(o) : t.type === 4 ? b.readUInt32LE(o) : t.type === 16 ? Number(b.readBigUInt64LE(o)) : b.readDoubleLE(o)
  }
  const text = tags.get(42113), nothing = text ? parseFloat(b.toString('latin1', text.at, text.at + text.count)) : NaN
  if (value(258) !== 32 || value(339) !== 3 || (value(277) || 1) !== 1 || value(322) !== value(323) || (value(317) || 1) !== 1) throw new Error('not one band of float32 in square blocks without a predictor')
  return {
    size, width: value(256), height: value(257), block: value(322), packed: value(259), nothing,
    x: value(33922, 3), y: value(33922, 4), metres: value(33550), tileAt: (i) => [value(324, i), value(325, i)],
  }
}

/** The heights of the file at `url` inside the box [x0, y0, x1, y1] of its own metres; `at` is null where it has none. */
export async function cog(url: string, folder: string, box: [number, number, number, number]): Promise<{ blocks: number; at: (x: number, y: number) => number | null }> {
  const dir = resolve(ROOT, 'tools', 'cache', folder), head = resolve(dir, 'head.bin')
  mkdirSync(dir, { recursive: true })
  if (!existsSync(head)) {
    const start = await fetch(url, { headers: { Range: 'bytes=0-65535' } })
    if (start.status !== 206) throw new Error(`${url}: ${start.status}, not a part of the file`)
    await bytes(url, head, 0, headOf(Buffer.from(await start.arrayBuffer())).size)
  }
  const h = headOf(readFileSync(head)), across = Math.ceil(h.width / h.block), blocks = new Map<string, Float32Array>()
  // (a pixel's height is that of its middle: half a pixel off the grid's corner)
  const col = (x: number): number => (x - h.x) / h.metres - 0.5, row = (y: number): number => (h.y - y) / h.metres - 0.5
  const from = (v: number): number => Math.max(0, Math.floor(v / h.block)), to = (v: number, n: number): number => Math.min(Math.ceil(n / h.block) - 1, Math.floor((v + 1) / h.block))
  for (let r = from(row(box[3])); r <= to(row(box[1]), h.height); r++) {
    for (let c = from(col(box[0])); c <= to(col(box[2]), h.width); c++) {
      const [start, count] = h.tileAt(r * across + c)
      if (!count) continue
      const got = await bytes(url, resolve(dir, `${r}_${c}.bin`), start, count), n = h.block * h.block * 4
      const plain = h.packed === 1 ? got : h.packed === 5 ? unLzw(got, n) : h.packed === 8 || h.packed === 32946 ? inflateSync(got) : null
      if (!plain) throw new Error(`${url}: blocks packed in way ${h.packed}`)
      blocks.set(`${r}_${c}`, new Float32Array(new Uint8Array(plain).buffer))
    }
  }
  const pixel = (r: number, c: number): number => {
    const v = blocks.get(`${Math.floor(r / h.block)}_${Math.floor(c / h.block)}`)?.[(r % h.block) * h.block + (c % h.block)] ?? NaN
    return v === h.nothing ? NaN : v
  }
  return {
    blocks: blocks.size,
    at: (x, y) => {
      const c = col(x), r = row(y), c0 = Math.floor(c), r0 = Math.floor(r), u = c - c0, v = r - r0
      const z = (pixel(r0, c0) * (1 - u) + pixel(r0, c0 + 1) * u) * (1 - v) + (pixel(r0 + 1, c0) * (1 - u) + pixel(r0 + 1, c0 + 1) * u) * v
      return Number.isFinite(z) ? z : null
    },
  }
}

/** Metres of a Lambert conformal conic projection with two parallels on GRS80, as most national grids of wide countries are; degrees in, [x, y] out. */
export function lambert(o: { parallels: [number, number]; lat: number; lon: number; x?: number; y?: number }): (lat: number, lon: number) => [number, number] {
  const A = 6378137, F = 1 / 298.257222101, E = Math.sqrt(2 * F - F * F), rad = Math.PI / 180
  const m = (p: number): number => Math.cos(p) / Math.sqrt(1 - (E * Math.sin(p)) ** 2)
  const t = (p: number): number => Math.tan(Math.PI / 4 - p / 2) / ((1 - E * Math.sin(p)) / (1 + E * Math.sin(p))) ** (E / 2)
  const [a, b] = o.parallels.map((p) => p * rad)
  const n = a === b ? Math.sin(a) : Math.log(m(a) / m(b)) / Math.log(t(a) / t(b)), k = m(a) / (n * t(a) ** n), top = A * k * t(o.lat * rad) ** n
  return (lat, lon) => {
    const r = A * k * t(lat * rad) ** n, turn = n * (lon - o.lon) * rad
    return [(o.x ?? 0) + r * Math.sin(turn), (o.y ?? 0) + top - r * Math.cos(turn)]
  }
}
