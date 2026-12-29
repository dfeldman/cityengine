/**
 * Two big towers the audit found missing (2026-12-07, claude-sonnet-5-5), both in IGN lidar terms (MNS, tools/ign-mns.ts).
 *   tourHorizons: Boulogne-Billancourt, Jean Nouvel 2011. Plan, heights from the MNS: a 36 x 55 m rotated rectangle to 88 m
 *     standing in a 27 m U-shaped base. Colour (red/orange stacked volumes) is from the brief, not a photo.
 *   hotelMeridienEtoile: 81 bd Gouvion-Saint-Cyr, 1972. MNS: a 125 x 14 m slab to 33 m (11 levels) on the west, a curved
 *     26 m wing round a courtyard. Pale precast with dark ribbon windows: a guess from memory, not a photo.
 * Plans are in city metres (x east, z north) and the frame is registered to the footprint by centroid (registerRingEN).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { capPolygonWithHoles } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { ccwEN, registerRingEN, tools, type P2 } from '../museums/enframe.ts'

type R = P2[]
const HOR: R = [[-7244.9, -3603.9], [-7201.0, -3682.4], [-7192.3, -3674.4], [-7166.7, -3651.2], [-7164.2, -3648.2], [-7157.0, -3639.3], [-7177.9, -3602.0], [-7189.1, -3582.2], [-7193.3, -3574.7], [-7211.0, -3584.8], [-7210.0, -3586.7], [-7202.9, -3599.5], [-7218.8, -3608.4], [-7226.1, -3595.7], [-7227.1, -3593.9]]
const MER: R = [[-3465.0, 2061.8], [-3460.7, 2060.3], [-3452.8, 2051.1], [-3446.2, 2056.3], [-3450.5, 2061.4], [-3432.8, 2077.4], [-3426.1, 2083.4], [-3419.4, 2089.5], [-3412.7, 2081.2], [-3411.8, 2080.1], [-3408.5, 2076.1], [-3398.9, 2064.2], [-3397.1, 2062.1], [-3393.5, 2057.7], [-3373.8, 2073.9], [-3371.1, 2076.3], [-3368.9, 2078.6], [-3367.3, 2080.6], [-3365.9, 2082.5], [-3364.4, 2081.6], [-3350.4, 2093.1], [-3351.1, 2096.5], [-3349.5, 2096.8], [-3350.1, 2100.1], [-3347.7, 2100.5], [-3350.1, 2113.7], [-3352.6, 2128.4], [-3353.3, 2131.8], [-3346.5, 2147.9], [-3342.9, 2156.4], [-3356.8, 2161.9], [-3359.8, 2163.1], [-3360.6, 2161.2], [-3363.8, 2162.4], [-3367.4, 2153.8], [-3364.3, 2152.4], [-3366.4, 2147.3], [-3376.5, 2151.3], [-3397.3, 2132.3], [-3393.4, 2124.4], [-3398.1, 2122.7], [-3399.2, 2122.2], [-3402.1, 2120.8], [-3431.4, 2129.0], [-3424.1, 2155.3], [-3420.4, 2155.8], [-3420.6, 2158.7], [-3417.8, 2159.0], [-3418.0, 2160.1], [-3419.1, 2170.5], [-3419.8, 2176.7], [-3420.5, 2183.0], [-3426.8, 2182.1], [-3427.4, 2179.9], [-3429.8, 2180.6], [-3430.7, 2177.5], [-3431.7, 2174.0], [-3432.7, 2174.3], [-3449.8, 2114.5]]
const MER_HOLE: R = [[-3402.9, 2110.1], [-3400.7, 2105.0], [-3395.1, 2097.4], [-3388.3, 2091.9], [-3382.3, 2088.9], [-3381.3, 2089.0], [-3380.1, 2089.6], [-3379.6, 2090.1], [-3374.2, 2100.4], [-3373.1, 2105.1], [-3373.2, 2115.4], [-3373.7, 2116.9], [-3374.4, 2117.6], [-3375.9, 2118.1], [-3386.5, 2118.1], [-3394.8, 2115.5]]
const rgb = (c: string) => hex(c) as [number, number, number]

/** a continuous dark ribbon of window per floor on every wall of a ring, standing proud by OFF */
const ribbons = (T: ReturnType<typeof tools>, ringIn: R, y0: number, y1: number, floor: number, lo: number, hi: number, glass: [number, number, number], inward = false): void => {
  let ring = ccwEN(ringIn)
  if (inward) ring = [...ring].reverse()
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length]
    const l = Math.hypot(b[0] - a[0], b[1] - a[1])
    if (l < 2.5) continue
    const ox = (b[1] - a[1]) / l * 0.09, oy = -(b[0] - a[0]) / l * 0.09
    // trim the ends so the ribbon stops short of the corners
    const t = Math.min(0.45, 0.6 / l)
    const A: P2 = [a[0] + (b[0] - a[0]) * t + ox, a[1] + (b[1] - a[1]) * t + oy], B: P2 = [b[0] - (b[0] - a[0]) * t + ox, b[1] - (b[1] - a[1]) * t + oy]
    for (let y = y0; y + hi <= y1; y += floor) T.poly([[A[0], A[1], y + lo], [B[0], B[1], y + lo], [B[0], B[1], y + hi], [A[0], A[1], y + hi]], glass, [(b[1] - a[1]) / l * (inward ? -1 : 1), -(b[0] - a[0]) / l * (inward ? -1 : 1), 0])
  }
}
const grow = (r: R, k: number): R => { const cx = r.reduce((s, p) => s + p[0], 0) / r.length, cy = r.reduce((s, p) => s + p[1], 0) / r.length; return r.map(([x, y]) => [cx + (x - cx) * k, cy + (y - cy) * k]) }

export const HORIZONS = {
  /* the lidar rectangle of the tower, east/north metres from the lat/lon 48.82777, 2.23390 (city x -7195.0, z -3639.5) */
  CX: -7195.0, CZ: -3639.5,
  TOWER: [[-30, 20.3], [2.3, 35.3], [27.8, -10.5], [-0.8, -27.8]] as R,
  H: 88, BASE_H: 27, FLOOR: 4, WIN_LO: 1.1, WIN_HI: 3.0,
  /* stacked volumes: the height each tone band ends at, and the tones (red/orange, brief) */
  BANDS: [[27, '#b3452c'], [47, '#d7582b'], [66, '#e0702e'], [88, '#cf4a27']] as [number, string][],
  BASE: '#9c3b2b', GLASS: '#2b2523', ROOF: '#6a625c', LEDGE: '#7d2f22', LEDGE_OUT: 1.012,
}

export const tourHorizons = (out: MeshBuilder, fit: Fit): void => {
  const K = HORIZONS
  const F = registerRingEN(HOR, fit), T = tools(out, F)
  const tower: R = K.TOWER.map(([e, n]) => [K.CX + e, K.CZ + n] as P2)
  // the U-shaped base: the whole OSM outline at base height; the tower stands through it
  T.prism(HOR, 0, K.BASE_H, rgb(K.BASE), rgb(K.ROOF), 4, 0.05)
  ribbons(T, HOR, 3, K.BASE_H, 3.5, 1.0, 2.6, rgb(K.GLASS))
  // the tower: tone bands, a ledge at each change, ribbon windows every floor
  let lo = 0
  for (const [hi, c] of K.BANDS) {
    T.prism(tower, lo, hi, rgb(c), hi >= K.H ? rgb(K.ROOF) : null, 4, 0.05)
    if (hi < K.H) T.prism(grow(tower, K.LEDGE_OUT), hi - 0.5, hi + 0.3, rgb(K.LEDGE), rgb(K.LEDGE))
    lo = hi
  }
  ribbons(T, tower, K.BASE_H + 1, K.H - 2, K.FLOOR, K.WIN_LO, K.WIN_HI, rgb(K.GLASS))
  // roof plant
  T.prism(grow(tower, 0.55), K.H, K.H + 3.5, rgb('#8a847d'), rgb('#6a625c'))
}

export const MERIDIEN = {
  SLAB: [[-3431.1, 2181.5], [-3418.6, 2180.7], [-3418.7, 2158.2], [-3429.4, 2129.3], [-3434.4, 2111.9], [-3446.0, 2075.5], [-3454.3, 2056.4], [-3463.0, 2061.4]] as R,
  WING_H: 26, SLAB_H: 33, FLOOR: 3, WIN_LO: 0.9, WIN_HI: 2.2,
  WALL: '#d9d4c8', SLAB_WALL: '#cfcabd', GLASS: '#2a3138', ROOF: '#8c8a84', BASEH: 4.5, BASE: '#7b7468',
}

export const hotelMeridienEtoile = (out: MeshBuilder, fit: Fit): void => {
  const K = MERIDIEN
  const F = registerRingEN(MER, fit), T = tools(out, F)
  const ring = ccwEN(MER), hole = [...ccwEN(MER_HOLE)].reverse()
  const wallC = rgb(K.WALL)
  for (let i = 0; i < ring.length; i++) T.wall(ring[i], ring[(i + 1) % ring.length], 0, K.WING_H, wallC, 4, 0.04)
  for (let i = 0; i < hole.length; i++) T.wall(hole[i], hole[(i + 1) % hole.length], 0, K.WING_H, wallC, 4, 0.04)
  capPolygonWithHoles(out, [ring, hole].map((r) => r.map(([e, n]) => F.xz(e, n))), F.y0 + K.WING_H, rgb(K.ROOF), 0)
  ribbons(T, MER, K.BASEH, K.WING_H, K.FLOOR, K.WIN_LO, K.WIN_HI, rgb(K.GLASS))
  ribbons(T, MER_HOLE, K.BASEH, K.WING_H, K.FLOOR, K.WIN_LO, K.WIN_HI, rgb(K.GLASS), true)
  // the slab rising above the wing on the west
  T.prism(K.SLAB, K.WING_H, K.SLAB_H, rgb(K.SLAB_WALL), rgb(K.ROOF), 4, 0.04)
  ribbons(T, K.SLAB, K.WING_H, K.SLAB_H, K.FLOOR, K.WIN_LO, K.WIN_HI, rgb(K.GLASS))
}
