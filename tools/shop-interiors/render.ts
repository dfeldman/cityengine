/**
 * Paints each region's shop-interior sheet, public/shop-interiors/<region>.png: per trade a pre-projected room and
 * its front cut-out (render/shop-interiors-layout.ts), traced on the CPU by trace.ts from the rooms in rooms.ts.
 *
 *   npx vite-node tools/shop-interiors/render.ts -- [paris|sf] [--only=boulangerie,...] [--px=512] [--ss=2] [--ao=6]
 *
 * --out=<dir> writes there instead (drafts). --only re-traces just those trades and keeps the rest of the existing sheet. SHOP_PREVIEW=1 also writes
 * <region>-preview.png at half size with the front layers composited over their rooms (as seen square on).
 */
import { existsSync, mkdirSync } from 'node:fs'
import { resolve } from 'node:path'
import sharp from 'sharp'
import { LAYER_PX, MID_D, MID_H, ROOM_D, ROOM_H, ROOM_K, SHEET_COLS, TRADES, cellOf, type ShopRegion } from '../../src/render/shop-interiors-layout.ts'
import { renderFront, renderRoom } from './trace.ts'
import { roomFor } from './rooms.ts'

const args = process.argv.slice(2)
const opt = (k: string): string | undefined => args.find((a) => a.startsWith(`--${k}=`))?.split('=')[1]
const regions = (args.filter((a) => !a.startsWith('--')) as ShopRegion[])
const px = Number(opt('px') ?? LAYER_PX)
const ss = Number(opt('ss') ?? 2)
const ao = Number(opt('ao') ?? 6)
const only = opt('only')?.split(',')
/** where the sheets go (default public/shop-interiors): a draft elsewhere leaves the shipped ones alone */
const dir = resolve(opt('out') ?? 'public/shop-interiors')

for (const region of regions.length ? regions : (['paris', 'sf'] as ShopRegion[])) {
  const trades = TRADES[region]
  const rows = Math.ceil((trades.length * 2) / SHEET_COLS)
  const W = SHEET_COLS * px, Hh = rows * px
  const out = resolve(dir, `${region}.png`)
  mkdirSync(dir, { recursive: true })
  let sheet: Uint8Array
  if (only && existsSync(out)) {
    const { data, info } = await sharp(out).ensureAlpha().raw().toBuffer({ resolveWithObject: true })
    // (a sheet that grew by trades added at the end keeps its old rows: cells are row-major and the old trades keep their indices)
    sheet = new Uint8Array(W * Hh * 4)
    if (info.width === W) sheet.set(new Uint8Array(data).subarray(0, Math.min(data.length, sheet.length)))
  } else sheet = new Uint8Array(W * Hh * 4)
  const put = (img: Uint8Array, col: number, row: number): void => {
    for (let y = 0; y < px; y++) sheet.set(img.subarray(y * px * 4, (y + 1) * px * 4), ((row * px + y) * W + col * px) * 4)
  }
  for (let t = 0; t < trades.length; t++) {
    if (only && !only.includes(trades[t])) continue
    const t0 = Date.now()
    const room = roomFor(trades[t])
    const r = cellOf(t, false), f = cellOf(t, true)
    put(renderRoom(room, ROOM_K, px, ss, ao), r.col, r.row)
    put(renderFront(room, room.H === ROOM_H ? MID_H : room.H, px, ss, ao), f.col, f.row)
    console.log(`${region} ${trades[t]}: ${((Date.now() - t0) / 1000).toFixed(1)} s`)
  }
  await sharp(Buffer.from(sheet), { raw: { width: W, height: Hh, channels: 4 } }).png({ compressionLevel: 9 }).toFile(out)
  // what the game loads: lossy, a fifth the size (the PNG is the master --only reads back)
  await sharp(out).webp({ quality: 88, alphaQuality: 90, effort: 5 }).toFile(out.replace(/\.png$/, '.webp'))
  console.log(`wrote ${out} (${W}×${Hh})`)

  if (process.env.SHOP_PREVIEW) {
    // each room with its front composited where the front plane lands in the room's projection, square on
    const k = 1 / (1 + ROOM_K * MID_D / ROOM_D)
    const comps: { input: Buffer; left: number; top: number }[] = []
    for (let t = 0; t < trades.length; t++) {
      const r = cellOf(t, false), f = cellOf(t, true)
      const room = await sharp(Buffer.from(sheet), { raw: { width: W, height: Hh, channels: 4 } }).extract({ left: r.col * px, top: r.row * px, width: px, height: px }).png().toBuffer()
      const fs = Math.round(px * k)
      const front = await sharp(Buffer.from(sheet), { raw: { width: W, height: Hh, channels: 4 } }).extract({ left: f.col * px, top: f.row * px, width: px, height: px }).resize(fs, Math.round(fs * MID_H / ROOM_H)).png().toBuffer()
      const floorY = Math.round(px / 2 + (px / 2) * k)
      const one = await sharp(room).composite([{ input: front, left: Math.round((px - fs) / 2), top: floorY - Math.round(fs * MID_H / ROOM_H) }]).png().toBuffer()
      comps.push({ input: one, left: (t % 4) * px, top: Math.floor(t / 4) * px })
    }
    const pw = 4 * px, ph = Math.ceil(trades.length / 4) * px
    const prev = await sharp({ create: { width: pw, height: ph, channels: 4, background: '#000' } }).composite(comps).png().toBuffer()
    await sharp(prev).resize(pw / 2).toFile(resolve(dir, `${region}-preview.png`))
  }
}
