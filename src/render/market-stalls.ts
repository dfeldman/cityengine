/**
 * MARKET STALLS (owner, 2026-11-28: "Right now they have just colored boxes. They should have food or flowers and have
 * sellers and customers. There are more in Paris but should be some in SF especially at the Ferry Building").
 *
 * Each stall is one of a few trades — produce, flowers, cheese, bread, fish — its goods built on its table: fruit mounded
 * in tilted crates, buckets of cut flowers on a stepped stand, cheese wheels, baguettes in baskets, fish on ice. Paris's
 * stalls stand under a striped sloping awning; San Francisco's farmers' market under a white pop-up tent. The seller and
 * the customers are the standing bodies of render/cafe-diners.ts, placed from `STALL_SELLER` / `STALL_CUSTOMERS` by
 * render/city.ts. Each along +z (3 m), its front (the table) to +x, its back (the seller) to −x.
 */
import type { MeshBuilder } from './buildings.ts'
import { box, FIXED, lathe, prism, strut, type Rgb } from './models.ts'

export type StallStyle = 'paris' | 'sf'
export type StallTrade = 'produce' | 'flowers' | 'cheese' | 'bread' | 'fish'

// ---- tunables ----
/** the table: its front-to-back centre and half depth (x), half length (z), top height */
export const TABLE_X = 0.55, TABLE_HX = 0.5, TABLE_HZ = 1.4, TABLE_Y = 0.8
/** crates across the table (along z) and deep (along x) */
const CRATES_Z = 6, CRATES_X = 2
/** a crate's tilt towards the customer (rise of the back edge, m) */
const CRATE_TILT = 0.07
/** flower buckets per step of the stand, and the stand's steps */
const BUCKETS = 6, STEPS = 3
/** where the seller stands (local), and where customers may */
export const STALL_SELLER = { x: -0.45, z: 0 }
export const STALL_CUSTOMERS: { x: number; z: number }[] = [{ x: 1.75, z: -0.85 }, { x: 1.8, z: 0.4 }, { x: 2.3, z: 1.2 }]
/** the trade mix by style (weights) */
const MIX: Record<StallStyle, [StallTrade, number][]> = {
  paris: [['produce', 5], ['flowers', 2], ['cheese', 2], ['bread', 1], ['fish', 1]],
  sf: [['produce', 6], ['flowers', 3], ['bread', 1], ['cheese', 1]],
}

const picker = (seed: number): (() => number) => {
  let h = (seed * 2654435761) >>> 0
  return () => { h = (Math.imul(h ^ (h >>> 15), 0x2c1b3c6d) + 0x9e3779b9) >>> 0; return h / 4294967296 }
}
const pickOf = <T>(r: () => number, list: T[]): T => list[Math.floor(r() * list.length) % list.length]

// produce: tomatoes, oranges, lemons, apples green, lettuce, aubergines, potatoes, peppers, grapes, carrots, strawberries
const PRODUCE: Rgb[] = [[0.78, 0.14, 0.08], [0.92, 0.5, 0.08], [0.93, 0.83, 0.2], [0.52, 0.7, 0.2], [0.3, 0.55, 0.18],
  [0.3, 0.1, 0.24], [0.66, 0.5, 0.3], [0.82, 0.2, 0.1], [0.42, 0.18, 0.36], [0.9, 0.42, 0.1], [0.7, 0.06, 0.1], [0.84, 0.66, 0.4]]
const BLOOMS: Rgb[] = [[0.9, 0.2, 0.3], [0.96, 0.85, 0.2], [0.96, 0.95, 0.92], [0.85, 0.45, 0.7], [0.55, 0.3, 0.75],
  [0.95, 0.5, 0.15], [0.98, 0.7, 0.75], [0.75, 0.08, 0.12]]
const AWNINGS: [Rgb, Rgb][] = [[[0.14, 0.42, 0.24], [0.9, 0.9, 0.86]], [[0.72, 0.14, 0.12], [0.92, 0.9, 0.85]], [[0.14, 0.26, 0.5], [0.9, 0.9, 0.86]],
  [[0.86, 0.66, 0.14], [0.92, 0.9, 0.84]], [[0.82, 0.82, 0.8], [0.62, 0.64, 0.66]]]
const TENTS: Rgb[] = [[0.95, 0.95, 0.93], [0.95, 0.95, 0.93], [0.95, 0.95, 0.93], [0.2, 0.38, 0.62], [0.24, 0.5, 0.3], [0.8, 0.22, 0.18]]
const CLOTHS: Rgb[] = [[0.9, 0.88, 0.82], [0.24, 0.46, 0.3], [0.7, 0.2, 0.18], [0.22, 0.32, 0.55], [0.85, 0.8, 0.62]]
const CRATE: Rgb = [0.7, 0.55, 0.36]
const POLE: Rgb = [0.3, 0.32, 0.33]

/** a low dome of goods (a mound of fruit, a bunch of flowers) at (x, y, z), radius r, height h */
function mound(out: MeshBuilder, x: number, y: number, z: number, r: number, h: number, c: Rgb, sides = 6): void {
  lathe(out, x, z, [[r, y], [r * 0.92, y + h * 0.45], [r * 0.6, y + h * 0.85], [0, y + h]], sides, c, FIXED, { capTop: false })
}

function pickTrade(style: StallStyle, r: () => number): StallTrade {
  const mix = MIX[style]
  let t = r() * mix.reduce((s, [, w]) => s + w, 0)
  for (const [k, w] of mix) { if ((t -= w) < 0) return k }
  return mix[0][0]
}

/** produce in tilted crates: each crate its own fruit, a price card stuck in some */
function produce(out: MeshBuilder, r: () => number): void {
  const w = (TABLE_HZ * 2) / CRATES_Z, d = (TABLE_HX * 2) / CRATES_X
  for (let i = 0; i < CRATES_Z; i++) for (let j = 0; j < CRATES_X; j++) {
    const z = -TABLE_HZ + (i + 0.5) * w, x = TABLE_X - TABLE_HX + (j + 0.5) * d
    const y = TABLE_Y + (CRATES_X - 1 - j) * CRATE_TILT                          // the back crates higher
    box(out, x, y + 0.05, z, d / 2 - 0.02, 0.05, w / 2 - 0.02, CRATE, FIXED)
    const c = pickOf(r, PRODUCE)
    mound(out, x, y + 0.08, z, Math.min(d, w) / 2 - 0.03, 0.09 + r() * 0.05, c)
    if (r() < 0.35) box(out, x + d / 2 - 0.04, y + 0.2, z, 0.005, 0.04, 0.06, [0.97, 0.97, 0.95], FIXED)
  }
  // spare crates stacked on the ground at one end, and a sack
  for (let k = 0; k < 2; k++) box(out, -0.2, 0.12 + k * 0.24, 1.25, 0.22, 0.11, 0.16, CRATE, FIXED)
  mound(out, -0.2, 0.48, 1.25, 0.18, 0.1, pickOf(r, PRODUCE))
}

/** flowers: zinc buckets on a stepped stand rising to the back, each a bunch of one colour with a few stems out of it */
function flowers(out: MeshBuilder, r: () => number): void {
  const zinc: Rgb = [0.55, 0.58, 0.6], green: Rgb = [0.22, 0.42, 0.16]
  for (let s = 0; s < STEPS; s++) {
    const x = TABLE_X + TABLE_HX - 0.17 - s * 0.32, y = 0.3 + s * 0.28
    box(out, x, y - 0.02, 0, 0.16, 0.02, TABLE_HZ, [0.4, 0.3, 0.2], FIXED)
    if (s > 0) box(out, x, (y - 0.04) / 2, 0, 0.14, (y - 0.04) / 2, TABLE_HZ - 0.05, [0.34, 0.26, 0.18], FIXED)
    for (let b = 0; b < BUCKETS; b++) {
      const z = -TABLE_HZ + (b + 0.5) * ((TABLE_HZ * 2) / BUCKETS)
      prism(out, x, z, y, y + 0.26, 0.11, 7, zinc, FIXED, 0.13, false)
      box(out, x, y + 0.34, z, 0.08, 0.08, 0.08, green, FIXED)                   // the stems in a mass
      const c = pickOf(r, BLOOMS)
      mound(out, x, y + 0.4, z, 0.15, 0.14, c, 7)
      for (let k = 0; k < 2; k++) {
        const a = r() * Math.PI * 2
        const tip: [number, number, number] = [x + Math.sin(a) * 0.12, y + 0.62 + r() * 0.12, z + Math.cos(a) * 0.12]
        strut(out, [x, y + 0.36, z], tip, 0.012, 0.012, green, FIXED, false)
        prism(out, tip[0], tip[2], tip[1] - 0.03, tip[1] + 0.03, 0.05, 5, r() < 0.5 ? c : pickOf(r, BLOOMS))
      }
    }
  }
  // a few buckets on the ground in front
  for (const z of [-1.0, 0.0, 1.0]) {
    prism(out, TABLE_X + TABLE_HX + 0.3, z, 0, 0.3, 0.13, 7, zinc, FIXED, 0.15, false)
    mound(out, TABLE_X + TABLE_HX + 0.3, 0.32, z, 0.18, 0.18, pickOf(r, BLOOMS), 7)
  }
}

/** cheese: wheels whole and cut, stacked, on a cloth; a few wedges at the front */
function cheese(out: MeshBuilder, r: () => number): void {
  const rinds: Rgb[] = [[0.9, 0.78, 0.4], [0.94, 0.9, 0.78], [0.72, 0.5, 0.25], [0.95, 0.94, 0.88], [0.55, 0.42, 0.25]]
  for (let i = 0; i < 6; i++) {
    const z = -1.15 + i * 0.46
    for (const [x, stack] of [[TABLE_X - 0.22, 2], [TABLE_X + 0.2, 1]] as [number, number][]) {
      const c = pickOf(r, rinds), rr = 0.13 + r() * 0.06
      for (let k = 0; k < stack; k++) prism(out, x, z, TABLE_Y + 0.02 + k * 0.1, TABLE_Y + 0.11 + k * 0.1, rr, 10, c)
    }
  }
  for (let i = 0; i < 5; i++) box(out, TABLE_X + TABLE_HX - 0.08, TABLE_Y + 0.04, -1.1 + i * 0.55, 0.05, 0.03, 0.08, [0.96, 0.88, 0.5], FIXED)
}

/** bread: baguettes upright in tall baskets at the back, round loaves in flat baskets at the front */
function bread(out: MeshBuilder, r: () => number): void {
  const crust: Rgb = [0.72, 0.48, 0.22], wicker: Rgb = [0.6, 0.46, 0.28]
  for (const z of [-1.0, 0, 1.0]) {
    prism(out, TABLE_X - 0.25, z, TABLE_Y, TABLE_Y + 0.25, 0.17, 8, wicker, FIXED, 0.19, false)
    for (let k = 0; k < 6; k++) {
      const a = (k / 6) * Math.PI * 2, ox = Math.sin(a) * 0.09, oz = Math.cos(a) * 0.09
      strut(out, [TABLE_X - 0.25 + ox, TABLE_Y + 0.05, z + oz], [TABLE_X - 0.25 + ox * 2.2, TABLE_Y + 0.7, z + oz * 2.2], 0.05, 0.05, crust, FIXED)
    }
  }
  for (let i = 0; i < 5; i++) {
    const z = -1.1 + i * 0.55
    box(out, TABLE_X + 0.25, TABLE_Y + 0.03, z, 0.2, 0.03, 0.22, wicker, FIXED)
    for (let k = 0; k < 2; k++) mound(out, TABLE_X + 0.25 + (k - 0.5) * 0.18, TABLE_Y + 0.06, z, 0.09, 0.08, r() < 0.5 ? crust : [0.55, 0.34, 0.16], 6)
  }
}

/** fish: a bed of ice tilted to the customer, silver and pink fish laid across it, lemons */
function fish(out: MeshBuilder, r: () => number): void {
  const ice: Rgb = [0.92, 0.95, 0.97]
  strut(out, [TABLE_X - TABLE_HX + 0.05, TABLE_Y + 0.25, 0], [TABLE_X + TABLE_HX - 0.05, TABLE_Y + 0.06, 0], TABLE_HZ * 2 - 0.05, 0.08, ice, FIXED)
  const scales: Rgb[] = [[0.62, 0.66, 0.7], [0.5, 0.55, 0.6], [0.85, 0.55, 0.5], [0.4, 0.42, 0.45]]
  for (let i = 0; i < 9; i++) for (let j = 0; j < 3; j++) {
    const z = -1.2 + i * 0.3, x = TABLE_X - 0.3 + j * 0.3
    const y = TABLE_Y + 0.25 - (x - (TABLE_X - TABLE_HX + 0.05)) * 0.19 + 0.05
    box(out, x, y, z, 0.12, 0.02, 0.04, pickOf(r, scales), FIXED)
  }
  for (let i = 0; i < 4; i++) prism(out, TABLE_X + TABLE_HX - 0.1, -1.2 + i * 0.8, TABLE_Y + 0.08, TABLE_Y + 0.14, 0.04, 6, [0.95, 0.85, 0.2])
}

/** Paris: the striped sloping awning (3 m along z, over x −1.1 high back to 1.3 low front) on four poles */
function awning(out: MeshBuilder, pair: [Rgb, Rgb], y: number): void {
  for (const x of [-1.05, 1.25]) for (const z of [-1.45, 1.45]) box(out, x, x < 0 ? 1.3 : 1.1, z, 0.025, x < 0 ? 1.3 : 1.1, 0.025, POLE, FIXED)
  const n = 8, w = 3.1 / n
  for (let i = 0; i < n; i++) {
    const z = -1.55 + (i + 0.5) * w
    strut(out, [-1.1, y + 0.45, z], [1.3, y, z], w, 0.03, pair[i % 2])
    box(out, 1.31, y - 0.12, z, 0.01, 0.12, w / 2, pair[i % 2], FIXED)         // the valance
  }
}

/** SF: a 3 × 3 m pop-up tent: four white legs, a flat skirt and a shallow pyramid top, a banner on the front valance */
function tent(out: MeshBuilder, c: Rgb, banner: Rgb): void {
  const leg: Rgb = [0.85, 0.85, 0.85], H = 2.25, S = 1.5, cx = 0.55
  for (const x of [cx - S, cx + S]) for (const z of [-S, S]) box(out, x, H / 2, z, 0.02, H / 2, 0.02, leg, FIXED)
  for (const [x, z, hx, hz] of [[cx, -S, S, 0.01], [cx, S, S, 0.01], [cx - S, 0, 0.01, S], [cx + S, 0, 0.01, S]] as [number, number, number, number][]) {
    box(out, x, H + 0.1, z, hx, 0.1, hz, c, FIXED)
  }
  prism(out, cx, 0, H + 0.2, H + 0.75, S * Math.SQRT2, 4, c, FIXED, 0.05, true, Math.PI / 4)
  box(out, cx + S + 0.012, H + 0.1, 0, 0.004, 0.08, 0.9, banner, FIXED)
}

/** A market stall of the given style; its trade and colours from the seed. */
/** `trade`: this trade rather than the style's mix (a game's food stand that sells bread, say) */
export function marketStall(seed: number, style: StallStyle = 'paris', only?: StallTrade): (out: MeshBuilder) => void {
  return (out) => {
    const r = picker(seed)
    const mixed = pickTrade(style, r)
    const trade = only ?? mixed
    // the table (trestles under a cloth or plank top)
    const cloth: Rgb = style === 'sf' ? pickOf(r, CLOTHS) : [0.32, 0.26, 0.2]
    for (const z of [-TABLE_HZ + 0.15, TABLE_HZ - 0.15]) box(out, TABLE_X, TABLE_Y / 2, z, TABLE_HX - 0.1, TABLE_Y / 2, 0.03, [0.35, 0.3, 0.25], FIXED)
    box(out, TABLE_X, TABLE_Y - 0.01, 0, TABLE_HX + 0.03, 0.02, TABLE_HZ + 0.05, cloth, FIXED)
    if (style === 'sf') box(out, TABLE_X + TABLE_HX + 0.03, TABLE_Y - 0.22, 0, 0.005, 0.22, TABLE_HZ + 0.05, cloth, FIXED)   // the cloth's front drop
    else box(out, TABLE_X, 0.4, 0, TABLE_HX - 0.05, 0.38, TABLE_HZ - 0.05, [0.82, 0.8, 0.74], FIXED)                         // the sheeted-in trestles
    if (trade === 'produce') produce(out, r)
    else if (trade === 'flowers') flowers(out, r)
    else if (trade === 'cheese') cheese(out, r)
    else if (trade === 'bread') bread(out, r)
    else fish(out, r)
    // the seller's till box and a crate behind
    box(out, -0.75, 0.2, -1.0, 0.2, 0.2, 0.18, CRATE, FIXED)
    if (style === 'sf') tent(out, pickOf(r, TENTS), pickOf(r, CLOTHS))
    else awning(out, pickOf(r, AWNINGS), 2.15)
  }
}

/**
 * Markets OSM does not map as points, placed at runtime (no rebake): a row of stalls each side of an aisle, centred at
 * lat/lon, the aisle along `bearing` (radians from north; the nearest street's when absent). San Francisco's Ferry
 * Building farmers' market fills the plaza in front of the terminal (OSM way 24460886, its front face at 324°), each
 * side of the tower; the Heart of the City market fills the UN Plaza.
 */
export interface HandMarket { lat: number; lon: number; bearing?: number; n: number; style: StallStyle }
const FERRY = (324 * Math.PI) / 180
export const HAND_MARKETS: Record<string, HandMarket[]> = {
  'san-francisco': [
    { lat: 37.795666, lon: -122.394076, bearing: FERRY, n: 10, style: 'sf' },
    { lat: 37.795012, lon: -122.393476, bearing: FERRY, n: 10, style: 'sf' },
    { lat: 37.77995, lon: -122.41395, bearing: (300 * Math.PI) / 180, n: 8, style: 'sf' },
  ],
}
/** a market's two rows: the aisle between the stalls' centres (m), and the pitch along the row */
export const ROW_GAP = 5.0, ROW_PITCH = 3.4
/** customers at a stall: the chance of each of the STALL_CUSTOMERS spots being taken */
export const CUSTOMER_CHANCE = 0.45
/** the standing body's yaw for facing (sin a, cos a) is a + SELLER_YAW (the kit's bodies face +z at yaw 0) */
export const SELLER_YAW = 0
