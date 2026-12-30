// lmT20: the last SF notable.ts builders (runtime/geo/landmarks/sf_notable_i.hpp, dispatch sf_lmt20.hpp). Keys are added with their dispatch.
// Pack-frame builders get their own fits (rings built from the builders' pack plans).
export const LT20_KEYS: string[] = [
  'pier43FerryArch', 'thePacific_2121_Webster',
  'chinaBasinLanding_185_Berry', 'zyngaHQ_650_Townsend', 'gapHQ_2_Folsom', 'ritzCarlton_600_Stockton', 'mallochBuilding_1360_Montgomery', 'fugaziBank_4_Columbus', 'templeEmanuEl', 'whittierMansion_2090_Jackson', 'zincApartments_8th_Brannan', 'brannanApartments_200_Brannan', 'apartments_2400_Pacific',
]
type Pt = { x: number; z: number }
export const xf = (pts: number[][] | Pt[], k: number, dx: number, dz: number): Pt[] => (pts as any[]).map((p) => {
  const x = Array.isArray(p) ? p[0] : p.x, z = Array.isArray(p) ? p[1] : p.z
  return { x: Math.cos(k) * x - Math.sin(k) * z + dx, z: Math.sin(k) * x + Math.cos(k) * z + dz }
})
export function lt20Fits(h: { frameFit: (f: any) => any }): Record<string, any[]> {
  const fits: Record<string, any[]> = {}
  // Pier 43: a plain 20.6 x 8 block, an annex beyond either end of the face, the loader's own default ring, no ring at all
  const blk = [[0, 0], [20.6, 0], [20.6, 8], [0, 8]]
  const annexR = [[0, 0], [20.6, 0], [20.6, 2], [26, 2], [26, 6], [20.6, 6], [20.6, 8], [0, 8]]
  const annexL = [[0, 0], [20.6, 0], [20.6, 8], [0, 8], [0, 6], [-5.4, 6], [-5.4, 2], [0, 2]]
  fits.pier43FerryArch = [{ hx: 10.3, hz: 4, height: 15 }, { hx: 10.3, hz: 4, height: 15, ring: xf(blk, 0.4, 3, -2) }, { hx: 13, hz: 4, height: 12, ring: xf(annexR, -0.7, -5, 4) },
    { hx: 13, hz: 4, height: 15, ring: xf(annexL, 2.2, 8, 1) }, h.frameFit({ hx: 10.3, hz: 4, height: 15, ring: xf(blk, 0.1, 0, 0), grade: 1.1, gk: [0.5, 0.01, 0.02] }),
    { hx: 8, hz: 4, height: 14.9, ring: xf([[0, 0], [14, 0], [14, 5], [0, 5]], -1.3, 1, 1) }]
  // The Pacific: the loader's ring is the evidence outline turned by the entry's front (171 deg + 180) and moved; only its centroid is used
  const PAC = [[-40.8, 19.0], [-39.5, 11.0], [-34.8, -17.8], [-34.7, -18.5], [-25.3, -17.0], [-17.8, -15.8], [15.7, -10.5], [15.6, -10.1], [33.0, -7.3], [34.2, -7.1], [34.1, -6.4], [37.1, 0.1], [32.1, 30.7], [31.9, 30.7]]
  const th = ((171 + 180) * Math.PI) / 180
  fits.thePacific_2121_Webster = [{ hx: 40, hz: 25, height: 43, ring: xf(PAC, th, 0, 0) }, { hx: 40, hz: 25, height: 43, ring: xf(PAC, th, 37.5, -12.25) },
    h.frameFit({ hx: 40, hz: 25, height: 43, ring: xf(PAC, th, -9, 21), grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 30, hz: 20, height: 30 }]
  // China Basin Landing: long water-side blocks (a 40 m+ front facing -z), one with a notched corner and a 2 m jog, one small and one with no ring
  const cbA = [[-48, -12], [48, -12], [48, 12], [-48, 12]]
  const cbB = [[-45, -11], [30, -11], [30, -10], [45.5, -10.2], [46, 12], [-45, 12], [-45, 4], [-47, 4], [-47, -3], [-45, -3]]
  fits.chinaBasinLanding_185_Berry = [{ hx: 48, hz: 12, height: 25, ring: cbA.map(([x, z]) => ({ x, z })) }, { hx: 48, hz: 12, height: 23, ring: xf(cbB, 0, 3, 2) },
    { hx: 48, hz: 12, height: 25, ring: xf(cbA, 0.9, 5, -4) }, { hx: 20, hz: 8, height: 0 }, h.frameFit({ hx: 48, hz: 12, height: 30, ring: xf(cbA, -0.3, 0, 0), grade: 1.2, gk: [0.5, 0.01, 0.02] }),
    { hx: 30, hz: 14, height: 25, ring: xf([[-30, -14], [30, -14], [30, 0], [10, 0], [10, 14], [-30, 14]], 0, 0, 0) }]
  // 650 Townsend: the four long edges of the ring are intersected into corners (a 140 x 83 m block, turned and moved, one with notches / an extra vertex, one without a ring)
  const zyR = [[-73, -47], [67, -48], [67, 35], [-73, 35]]
  fits.zyngaHQ_650_Townsend = [{ hx: 70, hz: 41, height: 22 }, { hx: 70, hz: 41, height: 22, ring: xf(zyR, 0, 0, 0) }, { hx: 70, hz: 41, height: 22, ring: xf(zyR, 0.35, 12, -9) },
    { hx: 70, hz: 41, height: 22, ring: xf([[-73, -47], [-3, -47.5], [67, -48], [67, 35], [-73, 35]], -0.8, 3, 3) },
    { hx: 50, hz: 30, height: 22, ring: xf([[-50, -30], [50, -30], [50, 30], [-50, 30]], 2.5, -4, 8) }, h.frameFit({ hx: 70, hz: 41, height: 22, ring: xf(zyR, 0.1, 0, 0), grade: 1.2, gk: [0.5, 0.01, 0.02] })]
  // 2 Folsom: the 19-vertex outline turned and moved (a Procrustes match), reversed, bent past 1.5 m RMS, the loader's 8-point box, and no ring
  const GAP = [[-39.3, -0.9], [9.4, -49.3], [12.6, -46.2], [15.5, -49.1], [39.0, -25.9], [36.8, -23.6], [46.4, -14.1], [48.7, -16.5], [72.1, 6.8], [17.5, 61.1], [-5.6, 38.1], [-3.4, 35.8], [-13.0, 26.2], [-15.5, 28.7], [-34.0, 10.3], [-36.3, 8.0], [-38.9, 5.5], [-37.0, 3.6], [-35.9, 2.5]]
  const gth = ((53 + 180) * Math.PI) / 180
  const gbent = xf(GAP, gth, 10, 5).map((p, i) => (i % 3 === 0 ? { x: p.x + 4, z: p.z - 3 } : p))
  fits.gapHQ_2_Folsom = [{ hx: 55, hz: 55, height: 88, ring: xf(GAP, gth, 0, 0) }, { hx: 55, hz: 55, height: 88, ring: xf(GAP, gth + 0.3, 20, -15) },
    { hx: 55, hz: 55, height: 88, ring: xf(GAP, gth, -7, 9).reverse() }, { hx: 55, hz: 55, height: 88, ring: gbent },
    { hx: 55, hz: 55, height: 88, ring: xf([[-60, -45], [60, -45], [60, 45], [-60, 45]], gth + 0.2, 3, 4) }, { hx: 55, hz: 55, height: 88 },
    h.frameFit({ hx: 55, hz: 55, height: 88, ring: xf(GAP, gth, 0, 0), grade: 1.3, gk: [0.5, 0.01, 0.02] })]
  // The Ritz-Carlton: the 28-vertex outline turned and moved (Procrustes), reversed, with the closing vertex, with an extra vertex (the edge-matching fit), bent past 2 m, a plain box (no fit), and none
  const RZ = [[-46.6, 1.1], [-44.7, -10.1], [-42.4, -9.7], [-38.4, -9.1], [-37.7, -13.2], [-35.3, -12.8], [-30.4, -42.7], [-2.6, -38.2], [-2.0, -41.3], [42.2, -34.1], [40.9, -26.2], [40.3, -23.1], [39.1, -15.5], [38.0, -8.9], [43.6, -8.0], [40.8, 9.2], [34.6, 8.1], [31.0, 29.8], [38.6, 30.9], [41.2, 31.3], [41.8, 31.4], [38.6, 49.9], [25.6, 47.7], [-44.1, 36.4], [-39.2, 6.3], [-41.3, 5.9], [-40.6, 2.1], [-44.3, 1.5]]
  const rzr = (k: number, dx: number, dz: number) => xf(RZ, k, dx, dz)
  const rzExtra = [...RZ.slice(0, 7), [-16.5, -40.45], ...RZ.slice(7)]
  const rzBent = rzr(0.2, 5, 5).map((p, i) => (i % 4 === 0 ? { x: p.x + 5, z: p.z + 4 } : p))
  fits.ritzCarlton_600_Stockton = [{ hx: 46, hz: 46, height: 31, ring: rzr(0, 0, 0) }, { hx: 46, hz: 46, height: 31, ring: rzr(0.6, 30, -12) },
    { hx: 46, hz: 46, height: 31, ring: rzr(-1.1, -8, 14).reverse() }, { hx: 46, hz: 46, height: 31, ring: [...rzr(0.3, 0, 0), rzr(0.3, 0, 0)[0]] },
    { hx: 46, hz: 46, height: 31, ring: xf(rzExtra, 0.4, 3, 3) }, { hx: 46, hz: 46, height: 31, ring: rzBent },
    { hx: 46, hz: 46, height: 31, ring: xf([[-60, -45], [60, -45], [60, 45], [-60, 45]], 0.2, 3, 4) }, { hx: 46, hz: 46, height: 31 },
    h.frameFit({ hx: 46, hz: 46, height: 31, ring: rzr(0.1, 0, 0), grade: 1.6, gk: [0.5, 0.01, 0.02] }), h.frameFit({ hx: 46, hz: 46, height: 31, grade: 2.2, gk: [0.3, 0.02, 0.01] })]
  // Malloch: the 13-vertex plan turned and moved (Procrustes), reversed, closed, an extra vertex (edge matching), bent past 2.5 m, a box, none; with and without a slope
  const MBP = [[-15.7, 9.2], [-15.7, -12.8], [10.8, -12.8], [10.8, -7.4], [10.8, -5.6], [1.0, -5.5], [1.0, -1.5], [2.7, -1.5], [2.7, -1.4], [2.7, 9.2], [2.7, 10.4], [-6.9, 10.5], [-6.9, 9.2]]
  const mbBent = xf(MBP, 0.2, 2, 2).map((p, i) => (i % 3 === 0 ? { x: p.x + 4, z: p.z - 3 } : p))
  fits.mallochBuilding_1360_Montgomery = [{ hx: 13, hz: 12, height: 14, ring: xf(MBP, 0, 0, 0) }, { hx: 13, hz: 12, height: 14, ring: xf(MBP, 1.3, 20, -9) },
    { hx: 13, hz: 12, height: 14, ring: xf(MBP, -0.4, 4, 6).reverse() }, { hx: 13, hz: 12, height: 14, ring: [...xf(MBP, 0.7, 0, 0), xf(MBP, 0.7, 0, 0)[0]] },
    { hx: 13, hz: 12, height: 14, ring: xf([...MBP.slice(0, 2), [-15.7, -1.8], ...MBP.slice(2)], 0.5, 3, -2) }, { hx: 13, hz: 12, height: 14, ring: mbBent },
    { hx: 13, hz: 12, height: 14, ring: xf([[-20, -15], [20, -15], [20, 12], [-20, 12]], 0.3, 1, 1) }, { hx: 13, hz: 12, height: 14 }, { hx: 13, hz: 12, height: 14, grade: 6 },
    h.frameFit({ hx: 13, hz: 12, height: 14, ring: xf(MBP, 0.1, 0, 0), grade: 2.1, gk: [0.5, 0.15, 0.1] }), h.frameFit({ hx: 13, hz: 12, height: 14, ring: xf(MBP, -2.0, 7, -3), grade: 1.2, gk: [0.2, 0.3, 0.05] })]
  // Fugazi: the 8-vertex flatiron plan turned and moved (Procrustes), reversed, closed, an extra vertex (edge matching), bent, a box (none fits), none
  const FGP = [[-28.2, 19.3], [6.0, -10.3], [7.5, -11.3], [8.7, -11.7], [9.7, -11.2], [10.2, -10.2], [10.2, -8.8], [4.3, 24.8]]
  fits.fugaziBank_4_Columbus = [{ hx: 20, hz: 20, height: 17, ring: xf(FGP, 0, 0, 0) }, { hx: 20, hz: 20, height: 17, ring: xf(FGP, 2.1, 15, -8) },
    { hx: 20, hz: 20, height: 17, ring: xf(FGP, -0.6, 3, 9).reverse() }, { hx: 20, hz: 20, height: 17, ring: [...xf(FGP, 0.9, 0, 0), xf(FGP, 0.9, 0, 0)[0]] },
    { hx: 20, hz: 20, height: 17, ring: xf([...FGP.slice(0, 1), [-11.1, 4.5], ...FGP.slice(1)], 0.4, 5, 5) },
    { hx: 20, hz: 20, height: 17, ring: xf(FGP, 0.2, 0, 0).map((p, i) => (i % 2 ? { x: p.x + 3.5, z: p.z - 3 } : p)) },
    { hx: 20, hz: 20, height: 17, ring: xf([[-20, -15], [20, -15], [20, 15], [-20, 15]], 0.3, 1, 1) }, { hx: 20, hz: 20, height: 17 }]
  // Temple Emanu-El: the 24-vertex outline turned and moved (Procrustes), reversed, closed (25), one vertex short or long (edge matching), bent past 2 m, a box, none
  const EMR = [[8.2, 41.5], [0.3, 41.6], [0.3, 34.0], [0.0, 34.0], [0.0, -2.1], [0.4, -2.1], [0.4, -17.1], [-26.6, -17.1], [-26.6, -16.3], [-36.2, -16.3], [-36.2, -17.0], [-36.7, -17.0], [-36.6, -36.6], [-36.1, -37.2], [-36.1, -43.9], [36.3, -43.9], [36.2, -2.3], [36.6, -2.3], [36.7, 4.1], [36.3, 4.2], [36.4, 41.3], [27.9, 41.4], [27.9, 43.8], [8.2, 43.9]]
  const emfit = (ring: any): any => ({ hx: 37, hz: 44, height: 45, ring })
  fits.templeEmanuEl = [emfit(xf(EMR, 0, 0, 0)), emfit(xf(EMR, 0.8, 30, -20)), emfit(xf(EMR, -2.4, 5, 9).reverse()), emfit([...xf(EMR, 0.3, 0, 0), xf(EMR, 0.3, 0, 0)[0]]),
    emfit(xf([...EMR.slice(0, 4), ...EMR.slice(5)], 0.5, 3, 3)), emfit(xf([...EMR.slice(0, 15), [0, -43.9], ...EMR.slice(15)], -0.2, 0, 0)),
    emfit(xf(EMR, 0.2, 0, 0).map((p, i) => (i % 3 === 1 ? { x: p.x + 5, z: p.z - 4 } : p))), emfit(xf([[-37, -44], [37, -44], [37, 44], [-37, 44]], 0.1, 1, 1)), { hx: 37, hz: 44, height: 45 }]
  // Whittier: only the ring's bounding-box centre is used; a ring, a turned one, a 2-point degenerate ring (ignored) and none
  fits.whittierMansion_2090_Jackson = [{ hx: 11, hz: 13, height: 14, ring: xf([[-10, -12], [10, -12], [10, 13], [-10, 13]], 0.15, 0, 0) }, { hx: 11, hz: 13, height: 14, ring: xf([[-10, -12], [10, -12], [10, 13], [-10, 13]], -1.2, 30, -17) },
    { hx: 11, hz: 13, height: 14, ring: [{ x: 1, z: 1 }, { x: 2, z: 5 }] }, { hx: 11, hz: 13, height: 14 }]
  // Zinc apartments (37-vertex plan) and 200 Brannan (54): turned and moved (Procrustes), reversed, closed, one vertex more (edge matching), bent past 2 m, a box, none
  const ZAP = [[-53.1, -11.6], [-47.2, -17.4], [-44.2, -14.5], [-41.8, -16.8], [-43.1, -18.1], [-40.8, -20.4], [-42.6, -22.2], [-34.6, -30.0], [-31.9, -34.1], [-25.6, -39.2], [-23.9, -42.1], [-19.8, -44.6], [-8.6, -57.3], [-5.9, -59.0], [-2.3, -59.0], [-0.0, -58.0], [40.8, -15.5], [50.0, -5.9], [49.1, -5.0], [51.6, -2.4], [50.1, -0.3], [14.4, 35.2], [21.2, 42.0], [18.7, 44.5], [36.6, 62.2], [45.8, 72.5], [47.7, 74.3], [39.9, 82.0], [3.1, 45.1], [5.1, 43.2], [-2.6, 35.5], [35.6, -2.3], [31.7, -6.1], [27.7, -10.2], [-9.9, 27.0], [-18.1, 18.9], [-20.3, 21.1]]
  const BAP = [[-47.1, -2.3], [-42.2, -7.2], [-37.6, -2.8], [-0.7, -38.4], [-5.9, -43.2], [7.6, -56.3], [56.8, -6.4], [65.7, 2.7], [38.6, 30.4], [17.3, 52.2], [-19.7, 15.8], [-15.5, 11.3], [-13.4, 13.4], [-3.7, 4.0], [-1.9, 8.0], [0.1, 7.0], [1.7, 11.1], [3.3, 10.1], [5.3, 14.7], [6.9, 13.6], [8.7, 18.1], [10.2, 17.4], [11.9, 22.2], [16.9, 23.8], [18.7, 25.8], [21.7, 23.4], [18.7, 20.3], [37.1, 3.5], [16.4, -17.3], [21.8, -22.5], [17.7, -27.1], [12.2, -24.8], [10.6, -19.8], [8.6, -20.4], [7.1, -16.1], [5.4, -17.0], [4.0, -13.0], [2.1, -13.5], [1.0, -10.3], [-1.3, -10.9], [-2.3, -7.2], [-4.3, -7.9], [-5.6, -4.0], [-7.9, -5.0], [-9.3, -1.1], [-11.3, -1.9], [-12.8, 2.1], [-17.4, 0.2], [-19.2, 4.5], [-20.7, 4.0], [-22.2, 7.8], [-25.2, 6.5], [-28.0, 13.0], [-32.2, 11.6]]
  const plans = (P: number[][], f: any, mid: number[]): any[] => [{ ...f, ring: xf(P, 0, 0, 0) }, { ...f, ring: xf(P, 0.9, 25, -14) }, { ...f, ring: xf(P, -2.2, 6, 11).reverse() },
    { ...f, ring: [...xf(P, 0.4, 0, 0), xf(P, 0.4, 0, 0)[0]] }, { ...f, ring: xf([...P.slice(0, 3), mid, ...P.slice(3)], 0.5, 3, 3) },
    { ...f, ring: xf(P, 0.2, 0, 0).map((p, i) => (i % 5 === 2 ? { x: p.x + 4, z: p.z - 3 } : p)) }, { ...f, ring: xf([[-60, -40], [60, -40], [60, 40], [-60, 40]], 0.2, 1, 1) }, f]
  fits.zincApartments_8th_Brannan = plans(ZAP, { hx: 55, hz: 60, height: 22 }, [-45.2, -12.5])
  fits.brannanApartments_200_Brannan = plans(BAP, { hx: 60, hz: 50, height: 30 }, [-45, -5])
  // 2400 Pacific: a ring with canted-bay jogs on the front (one at the Fillmore corner), a long east edge; turned a little, reversed, closed, with a slope, a box and none
  const APR = [[-30, -20], [-14, -20], [-14, -20.6], [-11, -20.6], [-11, -20], [-4, -20], [-4, -20.6], [-1, -20.6], [-1, -20], [8, -20], [8, -20.6], [11, -20.6], [11, -20], [26, -20], [26, -20.6], [29, -20.6], [29, -20], [31, -20], [31, 25], [-30, 25]]
  const apf = (ring?: any): any => ({ hx: 31, hz: 22, height: 30, ring })
  fits.apartments_2400_Pacific = [apf(xf(APR, 0, 0, 0)), apf(xf(APR, 0.1, 5, -3)), apf(xf(APR, 0, 2, 2).reverse()), apf([...xf(APR, 0, 0, 0), xf(APR, 0, 0, 0)[0]]),
    h.frameFit({ ...apf(xf(APR, 0, 0, 0)), grade: 3, gk: [3, 0.05, 0.02] }), h.frameFit({ ...apf(xf(APR.filter((_, i) => i < 9 || i > 11), 0.05, 0, 0)), grade: 8, gk: [8, -0.1, 0.1] }),
    apf(xf([[-30, -20], [31, -20], [31, 25], [-30, 25]], 0, 0, 0)), apf()]
  return fits
}
