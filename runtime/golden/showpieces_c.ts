// lmT32: SF showpieces (src/render/landmarks/sf/showpieces/*.ts), dispatch runtime/geo/landmarks/sf_showpieces_c.hpp.
// Same pattern as showpieces_b.ts: the builder is taken from SHOWPIECES; fits are the real OSM footprint (fitSnug for a
// numeric `front`, fitTo for 'street'), the reversed ring with a graded frameFit, no ring, and a small rrAt ring.
import { SHOWPIECES as SPC_SHOWPIECES } from '../../src/render/landmarks/sf/showpieces/index.ts'

const SPC_RINGS: Record<string, number[]> = {
  haasLilienthalHouse: [-20.95, -4.92, -19.70, -12.20, -17.65, -11.85, -17.07, -15.29, -3.85, -13.08, -5.37, -4.13, -1.84, -3.54, -1.64, -4.73, 4.71, -3.66, 4.30, -1.30, 7.73, -0.73, 7.88, -1.61, 14.40, -0.52, 14.08, 1.34, 16.38, 1.73, 15.61, 6.27, 17.44, 6.57, 16.56, 11.72, 10.03, 10.67, 9.79, 12.06, 3.68, 11.03, 3.91, 9.65, -11.73, 7.03, -10.98, 2.62, -12.49, 2.37, -11.72, -2.17, -11.52, -3.34],
}
// [height, front] from public/landmarks/san-francisco/*.json (front: a bearing, or null for 'street')
const SPC_META: Record<string, [number, number | null]> = { haasLilienthalHouse: [22, 80] }
// keys wired in sf_showpieces_c.hpp (add a key only with its dispatch)
export const SPC_KEYS: string[] = ['haasLilienthalHouse']
export function spc(h: { L: Record<string, (...a: any[]) => any>; frameFit: (f: any) => any; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any }): [string, any, any[]][] {
  const { L, frameFit, rrAt } = h
  return SPC_KEYS.map((k) => {
    const flat = SPC_RINGS[k]
    const ring: { x: number; z: number }[] = []
    for (let i = 0; i < flat.length; i += 2) ring.push({ x: flat[i], z: flat[i + 1] })
    const [height, front] = SPC_META[k]
    let real: any
    if (front !== null) {
      const f = L.fitSnug(ring, front)
      real = { hx: f.hx, hz: f.hz, height, ring: L.inFrame(ring, f.cx, f.cz, f.rotation) }
    } else {
      const f = L.fitTo(ring, height)
      real = { ...f.fit, ring: L.inFrame(ring, f.cx, f.cz, f.rotation) }
    }
    const fits = [real,
      frameFit({ ...real, ring: [...real.ring].reverse(), grade: 1.1, gk: [0.9, 0.03, -0.02] }),
      { hx: real.hx, hz: real.hz, height: 0 },
      { hx: 9, hz: 7, height: height * 0.7, ring: rrAt(9, 7, 0.4, 1, -1) }]
    return [k, (SPC_SHOWPIECES as any)[k], fits]
  })
}
