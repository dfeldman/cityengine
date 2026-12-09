/**
 * Paris's iron-and-glass market halls (audit, 2026-12-07, claude-sonnet-5-5). One parameterised routine, `ironHall`, draws a
 * Baltard-type hall over any OSM ring: a brick-and-stone plinth, round-arched glazed bays between cast-iron posts, iron
 * spandrels, a zinc hipped roof stepping up to a glazed clerestory and a small upper roof. Optional arched glazed gables
 * and a stone portal. Heights are from the IGN lidar MNS (tools/ign-mns.ts, 2 m grids); colours and bay widths from
 * Commons photos (Halle Secrétan 290, Marché Saint-Quentin 396, Marché Saint-Martin's portal); the rest is a guess.
 *   hallSecretan: 33 av. Secrétan, 19e, 1868 (Baltard school), OSM way 63212738, 49 x 37 m: eaves 9 m, clerestory 14.5, ridge 17.5.
 *   hallSaintQuentin: 85bis bd de Magenta, 10e, 1866, OSM way 63201016: eaves 9.5, ridge 12; arched glazed gable ends.
 *   hallSaintMartin: 31 rue du Château-d'Eau, 10e, 1883, OSM way 63202939: a hall in a courtyard (roof 8 m among 15-21 m blocks).
 * Plans are in city metres (x east, z north); the frame is registered to the footprint by centroid (registerRingEN).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { ccwEN, registerRingEN, tools, type P2, type V3 } from '../museums/enframe.ts'

type R = P2[]
const rgb = (c: string) => hex(c) as [number, number, number]

export interface HallKit {
  ring: R
  /** gutter height; the lower roof rises from it to LOW, the clerestory stands LOW..CLER, the upper roof reaches RIDGE */
  eave: number; low: number; cler: number; ridge: number
  /** the clerestory and the ridge as fractions of the plan (about its centre) */
  k1: number; k2: number
  /** target bay width (m), plinth height (m), roof overhang (m) */
  bay: number; plinth: number; overhang: number
  brick: string; stone: string; iron: string; glass: string; zinc: string
  /** arched glazed gables on the walls nearest these points: [e, n, rise m] */
  gables?: [number, number, number][]
  /** a stone portal on the wall nearest [e, n]: width, height */
  portal?: { at: P2; w: number; h: number }
}

/** the ring without its nearly collinear vertices */
const corners = (ring: R, deg = 5): R => {
  const r = ccwEN(ring), out: R = []
  for (let i = 0; i < r.length; i++) {
    const a = r[(i + r.length - 1) % r.length], b = r[i], c = r[(i + 1) % r.length]
    const t = Math.atan2(c[1] - b[1], c[0] - b[0]) - Math.atan2(b[1] - a[1], b[0] - a[0])
    if (Math.abs(Math.atan2(Math.sin(t), Math.cos(t))) > deg * Math.PI / 180) out.push(b)
  }
  return out
}
const about = (r: R, k: number): R => { const cx = r.reduce((s, p) => s + p[0], 0) / r.length, cy = r.reduce((s, p) => s + p[1], 0) / r.length; return r.map(([x, y]) => [cx + (x - cx) * k, cy + (y - cy) * k]) }

export const ironHall = (out: MeshBuilder, fit: Fit, K: HallKit, ringRef: R): void => {
  const F = registerRingEN(ringRef, fit), T = tools(out, F)
  const ring = corners(ringRef)
  const brick = rgb(K.brick), stone = rgb(K.stone), iron = rgb(K.iron), glass = rgb(K.glass), zinc = rgb(K.zinc)
  const n = ring.length
  const edgeNear = (at: P2): number => {
    let best = 0, bd = 1e9
    for (let i = 0; i < n; i++) {
      const a = ring[i], b = ring[(i + 1) % n], mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2
      const d = Math.hypot(mx - at[0], my - at[1])
      if (d < bd) { bd = d; best = i }
    }
    return best
  }
  const gableEdges = new Map<number, number>((K.gables ?? []).map(([e, nn, h]) => [edgeNear([e, nn]), h]))
  const portalEdge = K.portal ? edgeNear(K.portal.at) : -1
  /** a face standing on the edge a->b: (u metres along it, h) -> east/north/height, pushed out by `off` */
  const faceOn = (a: P2, b: P2, off: number) => {
    const L = Math.hypot(b[0] - a[0], b[1] - a[1]), dx = (b[0] - a[0]) / L, dy = (b[1] - a[1]) / L
    const ox = dy * off, oy = -dx * off
    return { L, hint: [dy, -dx, 0] as V3, at: (u: number, h: number): V3 => [a[0] + dx * u + ox, a[1] + dy * u + oy, h] }
  }
  // the walls: glazed all the way up (the dark glass tone), then the plinth, the iron posts and the arch spandrels over it
  for (let i = 0; i < n; i++) {
    const a = ring[i], b = ring[(i + 1) % n]
    T.wall(a, b, 0, K.eave, glass, 3, 0.05)
    const f = faceOn(a, b, 0.06), fp = faceOn(a, b, 0.2)
    const nb = Math.max(1, Math.round(f.L / K.bay)), w = f.L / nb
    const isPortal = i === portalEdge
    for (let k = 0; k < nb; k++) {
      const u0 = k * w, u1 = u0 + w, m = 0.16
      // plinth, mottled brick (the piers stand a little proud of it, the stone coping caps it)
      T.mottled([f.at(u0, 0), f.at(u1, 0), f.at(u1, K.plinth), f.at(u0, K.plinth)], brick, f.hint, 1.4, 0.07)
      T.poly([fp.at(u0 - 0.05, K.plinth - 0.05), fp.at(u1 + 0.05, K.plinth - 0.05), fp.at(u1 + 0.05, K.plinth + 0.12), fp.at(u0 - 0.05, K.plinth + 0.12)], stone, f.hint)
      // the round arch of the glazed bay: iron spandrels in the corners
      const bw = w - 2 * m, rise = Math.min(bw / 2, K.eave - K.plinth - 1.2), spring = K.eave - rise
      const crv = (t: number): V3 => f.at(u0 + m + bw * t, spring + rise * Math.sqrt(Math.max(0, 1 - (2 * t - 1) ** 2)))
      const left: V3[] = [f.at(u0 + m, K.eave), f.at(u0 + m, spring)], right: V3[] = [f.at(u1 - m, K.eave), f.at(u1 - m, spring)]
      for (let s = 1; s <= 4; s++) { left.push(crv(0.5 * s / 4)); right.push(crv(1 - 0.5 * s / 4)) }
      left.push(f.at(u0 + w / 2, K.eave)); right.push(f.at(u0 + w / 2, K.eave))
      T.poly(left, iron, f.hint); T.poly(right, iron, f.hint)
      // a mullion up the middle of each bay and a transom a metre above the plinth
      T.beam(fp.at(u0 + w / 2, K.plinth), fp.at(u0 + w / 2, spring + rise * 0.9), 0.04, iron)
      T.beam(fp.at(u0 + m, K.plinth + 1.3), fp.at(u1 - m, K.plinth + 1.3), 0.04, iron)
      // the post between bays, up to the eaves
      T.beam(fp.at(u0, 0), fp.at(u0, K.eave + 0.2), 0.13, iron)
      if (isPortal && Math.abs(u0 + w / 2 - f.L / 2) < w) { /* the portal covers this bay below */ }
    }
    T.beam(fp.at(0, K.eave), fp.at(f.L, K.eave), 0.15, iron, 0.2)
    // the arched glazed gable standing in front of the hipped end
    const gh = gableEdges.get(i)
    if (gh) {
      const g = faceOn(a, b, 0.25), g2 = faceOn(a, b, 0.32), hw = f.L / 2 - 0.4
      const arch = (g_: ReturnType<typeof faceOn>, half: number, top: number): V3[] => {
        const pts: V3[] = [g_.at(f.L / 2 - half, K.eave)]
        for (let s = 0; s <= 12; s++) { const t = s / 12; pts.push(g_.at(f.L / 2 - half + 2 * half * t, K.eave + top * Math.sqrt(Math.max(0, 1 - (2 * t - 1) ** 2)))) }
        pts.push(g_.at(f.L / 2 + half, K.eave))
        return pts
      }
      T.poly(arch(g, hw + 0.35, gh + 0.35), iron, f.hint)
      T.poly(arch(g2, hw, gh), glass, f.hint)
      for (let s = -3; s <= 3; s++) {
        const x = f.L / 2 + s * hw / 3.2, hh = gh * Math.sqrt(Math.max(0, 1 - (s / 3.2) ** 2))
        if (hh > 0.3) T.beam(g2.at(x, K.eave), g2.at(x, K.eave + hh), 0.05, iron)
      }
      T.beam(g2.at(f.L / 2 - hw, K.eave + gh * 0.45), g2.at(f.L / 2 + hw, K.eave + gh * 0.45), 0.05, iron)
    }
    // a stone portal with a dark arched door
    if (isPortal && K.portal) {
      const pw = K.portal.w, ph = K.portal.h, p0 = faceOn(a, b, 0.4), p1 = faceOn(a, b, 0.46), c = f.L / 2
      T.poly([p0.at(c - pw / 2 - 1.1, 0), p0.at(c + pw / 2 + 1.1, 0), p0.at(c + pw / 2 + 1.1, ph + 1.2), p0.at(c - pw / 2 - 1.1, ph + 1.2)], stone, f.hint)
      const door: V3[] = [p1.at(c - pw / 2, 0)]
      for (let s = 0; s <= 10; s++) { const t = s / 10; door.push(p1.at(c - pw / 2 + pw * t, ph - pw / 2 + (pw / 2) * Math.sqrt(Math.max(0, 1 - (2 * t - 1) ** 2)))) }
      door.push(p1.at(c + pw / 2, 0))
      T.poly(door, rgb('#2e2824'), f.hint)
    }
  }
  // roofs: a fascia, the lower zinc slope to the clerestory foot, glazed clerestory walls, the upper slope, a flat ridge
  const mean = ring.reduce((s, p) => s + Math.hypot(p[0] - ring[0][0], p[1] - ring[0][1]), 0) / n || 10
  const eaveRing = about(ring, 1 + K.overhang / Math.max(8, mean * 0.7))
  const s1 = about(ring, K.k1), s2 = about(ring, K.k2)
  const up: V3 = [0, 0, 1]
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n
    T.wall(eaveRing[i], eaveRing[j], K.eave - 0.35, K.eave + 0.05, rgb('#4a4f52'))
    T.poly([[...eaveRing[i], K.eave + 0.05], [...eaveRing[j], K.eave + 0.05], [...s1[j], K.low], [...s1[i], K.low]] as V3[], zinc, up)
    T.wall(s1[i], s1[j], K.low, K.cler, glass, 3, 0.05)
    // iron posts of the clerestory
    const L = Math.hypot(s1[j][0] - s1[i][0], s1[j][1] - s1[i][1]), nb = Math.max(1, Math.round(L / (K.bay * 0.8)))
    for (let k = 0; k <= nb; k++) {
      const t = k / nb, e = s1[i][0] + (s1[j][0] - s1[i][0]) * t, nn = s1[i][1] + (s1[j][1] - s1[i][1]) * t
      T.beam([e, nn, K.low], [e, nn, K.cler], 0.07, iron)
    }
    T.poly([[...s1[i], K.cler], [...s1[j], K.cler], [...s2[j], K.ridge], [...s2[i], K.ridge]] as V3[], zinc, up)
    // a ridge-to-eave rib at each corner of the roof
    T.beam([...ring[i], K.eave] as V3, [...s1[i], K.low] as V3, 0.07, iron)
    T.beam([...s1[i], K.cler] as V3, [...s2[i], K.ridge] as V3, 0.07, iron)
  }
  T.cap(s1, K.low, zinc)
  T.cap(s2, K.ridge, zinc)
}

/* 49 x 37 m (min rectangle), ring from OSM way 63212738, city metres */
const SEC: R = [[3101.1, 2330.1], [3093.8, 2335], [3070.5, 2351], [3042.8, 2310.1], [3058.2, 2299.6], [3073.6, 2289.2], [3085.2, 2306.4], [3091.3, 2315.5], [3096.9, 2323.8]]
const SQ: R = [[1667.8, 1840.2], [1666.7, 1834.5], [1664.6, 1824.3], [1662.6, 1814.9], [1660.1, 1802.6], [1668.4, 1800.8], [1670.7, 1800.4], [1678.7, 1798.7], [1686.5, 1797.1], [1693.5, 1795.6], [1701.1, 1794], [1710.2, 1792.1], [1716.7, 1790.8], [1717.9, 1796.7], [1718.2, 1798.1], [1719.1, 1803], [1717.9, 1805.1], [1717, 1806.5], [1712.9, 1813.5], [1709.3, 1819.6], [1706.3, 1824.6], [1701.9, 1832], [1697, 1840.3], [1690.6, 1851.3], [1687.5, 1856.6], [1686, 1859.2], [1681.5, 1860], [1678.8, 1860.5], [1677.6, 1860.7], [1671.6, 1861.7], [1670.4, 1855.1], [1669.6, 1850.3], [1668.2, 1842.7]]
const SM: R = [[1896.8, 1119.1], [1913.4, 1111.3], [1924, 1106.3], [1926.3, 1111.3], [1929.8, 1118.9], [1932.7, 1125.3], [1935.7, 1131.7], [1936.7, 1134], [1937.4, 1135.5], [1945.2, 1152.7], [1948.1, 1159.1], [1949.9, 1161.2], [1946.7, 1163.8], [1941.7, 1167.9], [1939.3, 1169.8], [1926.3, 1171.9], [1925.7, 1170.9], [1917.8, 1171.9], [1913.4, 1170.1], [1909.5, 1161.7], [1903.6, 1148.8], [1898.7, 1138], [1896.7, 1133.9], [1894.3, 1128.5], [1891.2, 1121.8]]

export const HALLS = {
  secretan: { ring: SEC, eave: 9, low: 11.5, cler: 14.5, ridge: 17.5, k1: 0.62, k2: 0.3, bay: 4.6, plinth: 2.0, overhang: 0.6,
    brick: '#b7826a', stone: '#d3c8b4', iron: '#2f3f38', glass: '#566772', zinc: '#7f878d' } as HallKit,
  saintQuentin: { ring: SQ, eave: 9.5, low: 10.8, cler: 11.4, ridge: 12.3, k1: 0.7, k2: 0.5, bay: 4.2, plinth: 2.6, overhang: 0.5,
    brick: '#a65b43', stone: '#a79f92', iron: '#232d29', glass: '#6f858c', zinc: '#6d767b',
    gables: [[1689, 1798, 3.2], [1678, 1861, 3.2]] } as HallKit,
  saintMartin: { ring: SM, eave: 6.3, low: 7.4, cler: 8.0, ridge: 8.8, k1: 0.7, k2: 0.45, bay: 4.0, plinth: 2.2, overhang: 0.4,
    brick: '#b0674a', stone: '#c9bfa8', iron: '#2c3a34', glass: '#5d707a', zinc: '#757d83',
    portal: { at: [1933, 1171], w: 3.2, h: 3.6 } } as HallKit,
}

export const hallSecretan = (out: MeshBuilder, fit: Fit): void => ironHall(out, fit, HALLS.secretan, SEC)
export const hallSaintQuentin = (out: MeshBuilder, fit: Fit): void => ironHall(out, fit, HALLS.saintQuentin, SQ)
export const hallSaintMartin = (out: MeshBuilder, fit: Fit): void => ironHall(out, fit, HALLS.saintMartin, SM)
