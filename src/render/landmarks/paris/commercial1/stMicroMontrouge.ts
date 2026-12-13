/**
 * STMicroelectronics, 29 boulevard Romain-Rolland, Montrouge — the blue-glass office complex just over the Périphérique,
 * the backdrop of the Monument au maréchal Leclerc at the Porte d'Orléans (owner's photos, 2026-12-12). Three OSM ways,
 * all office, cadastre levels only: way/83235547 (west, 8 levels), way/83237475 (middle, 9) and way/83234962 (east, 9).
 * Rings are the bake's outlines (paris-centre local metres, x east, z north) less ORIGIN, registered onto the claimed
 * ways' hull. From the photos: storey-high ribbon glazing in deep blue with darker spandrel bands and thin pale mullion
 * lines, the east block a greener glass, a pale aluminium parapet, and a white "STMicroelectronics" sign high on the
 * middle block's north face (the one the esplanade looks at). ST's head office moved to Avenue Aristide-Briand in 2023;
 * the sign stays as photographed. Heights by levels (no lidar fetched). Tunable in STM.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { signText } from '../../parts.ts'
import { ccwEN, registerRing, tools, type Frame, type P2 } from '../museums/enframe.ts'

const ORIGIN: P2 = [-570, -4530]
const raw = (xz: number[]): P2[] => { const o: P2[] = []; for (let i = 0; i < xz.length; i += 2) o.push([xz[i] - ORIGIN[0], xz[i + 1] - ORIGIN[1]]); return o }

const WEST = raw([-605, -4494, -607, -4493, -612, -4491, -615, -4491, -615, -4493, -627, -4489, -639, -4485, -646, -4504, -633, -4508, -630, -4501, -624, -4503, -630, -4520, -637, -4517, -641, -4529, -629, -4533, -633, -4541, -622, -4545, -621, -4542, -612, -4524, -602, -4502, -604, -4497])
const MIDDLE = raw([-569, -4538, -566, -4539, -561, -4520, -551, -4524, -547, -4514, -551, -4512, -570, -4505, -576, -4504, -579, -4506, -581, -4507, -584, -4512, -585, -4514, -591, -4526, -602, -4549, -590, -4552, -589, -4550, -576, -4554, -573, -4555, -570, -4544])
const EAST = raw([-500, -4548, -500, -4535, -502, -4535, -501, -4532, -502, -4530, -505, -4528, -509, -4526, -512, -4527, -512, -4533, -533, -4532, -532, -4519, -547, -4514, -550, -4522, -551, -4524, -551, -4565, -538, -4569, -538, -4567, -533, -4567, -533, -4551, -513, -4551, -513, -4576, -511, -4579, -506, -4579, -506, -4577, -501, -4577, -500, -4569])

export const STM = {
  H: [27.6, 30.8, 31.6] as number[], // west, middle, east
  FLOOR: 3.3, GROUND: 4.2, SPANDREL: 0.9, MULLION: 0.12, PARAPET: 0.9, MIN_EDGE: 2.5,
  PLANT_H: 2.4, PLANT_INSET: 6,
  SIGN_H: 2.6, SIGN_DROP: 1.9, SIGN_OUT: 0.15,
}

const shrink = (r: P2[], d: number): P2[] => {
  const c = r.reduce((s, p) => [s[0] + p[0] / r.length, s[1] + p[1] / r.length], [0, 0] as P2)
  return r.map((p) => { const dx = p[0] - c[0], dy = p[1] - c[1], l = Math.hypot(dx, dy) || 1; const k = Math.max(0.2, 1 - d / l); return [c[0] + dx * k, c[1] + dy * k] as P2 })
}

/*
 * The rings are city metres already, so where the loader gives toLocal they map straight through it: three disjoint
 * ways' hull did not match fit.ring's moments (the first try came out turned 90°, 2026-12-12). registerRing otherwise.
 */
const frame = (fit: Fit): Frame => {
  const base = registerRing([...WEST, ...MIDDLE, ...EAST], fit)
  const tl = fit.toLocal
  if (!tl) return base
  const o = tl(0, 0), ex = tl(1, 0), nz = tl(0, 1)
  const a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z
  const c0 = tl(ORIGIN[0], ORIGIN[1]), y0 = base.y0
  return {
    p: (e, n, h) => [a * e + b * n + c0.x, y0 + h, d * e + f * n + c0.z],
    n: (v) => [a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]],
    xz: (e, n) => ({ x: a * e + b * n + c0.x, z: d * e + f * n + c0.z }),
    y0,
  }
}

export const stMicroMontrouge =(out: MeshBuilder, fit: Fit): void => {
  const K = STM, F = frame(fit), T = tools(out, F)
  const glassBlue = hex('#3d5f86'), glassGreen = hex('#5d8288'), spandrel = hex('#24364c'), spandrelG = hex('#33494f')
  const mull = hex('#b9c3cb'), alu = hex('#c9ced2'), ground = hex('#1f2a33'), roof = hex('#8e908f'), plant = hex('#a9adb0')
  const blocks = [{ r: ccwEN(WEST), g: glassBlue, s: spandrel }, { r: ccwEN(MIDDLE), g: glassBlue, s: spandrel }, { r: ccwEN(EAST), g: glassGreen, s: spandrelG }]
  blocks.forEach((b, bi) => {
    const r = b.r, H = K.H[bi], top = H - 0.2
    for (let i = 0; i < r.length; i++) {
      const p = r[i], q = r[(i + 1) % r.length], l = Math.hypot(q[0] - p[0], q[1] - p[1])
      if (l < 0.05) continue
      T.wall(p, q, 0, K.GROUND, ground)
      if (l < K.MIN_EDGE) { T.wall(p, q, K.GROUND, H + K.PARAPET, b.s); continue }
      for (let y = K.GROUND; y < top - 0.3; y += K.FLOOR) {
        const y1 = Math.min(y + K.FLOOR, top)
        T.wall(p, q, y, y + K.MULLION, mull)
        T.wall(p, q, y + K.MULLION, y1 - K.SPANDREL, b.g, 1.6, 0.06)
        T.wall(p, q, y1 - K.SPANDREL, y1, b.s)
      }
      T.wall(p, q, top, H + K.PARAPET, alu)
    }
    T.cap(r, H + K.PARAPET, roof)
    T.prism(shrink(r, K.PLANT_INSET), H + K.PARAPET, H + K.PARAPET + K.PLANT_H, plant, alu)
  })
  // the sign: on the middle block's longest north-facing edge
  const m = ccwEN(MIDDLE)
  let best = -1, bi = 0
  for (let i = 0; i < m.length; i++) {
    const p = m[i], q = m[(i + 1) % m.length], l = Math.hypot(q[0] - p[0], q[1] - p[1])
    const nn = -(q[0] - p[0]) / l // north component of the outward normal (tn, -te)
    if (nn > 0.7 && l > best) { best = l; bi = i }
  }
  const p = m[bi], q = m[(bi + 1) % m.length], l = Math.hypot(q[0] - p[0], q[1] - p[1])
  const ne: P2 = [(q[1] - p[1]) / l, -(q[0] - p[0]) / l], mid: P2 = [(p[0] + q[0]) / 2 + ne[0] * K.SIGN_OUT, (p[1] + q[1]) / 2 + ne[1] * K.SIGN_OUT]
  const at = F.p(mid[0], mid[1], K.H[1] - K.SIGN_DROP), nv = F.n([ne[0], ne[1], 0])
  signText(out, 'STMicroelectronics', at[0], at[1], at[2], K.SIGN_H, hex('#f4f6f8'), { heading: Math.atan2(nv[0], nv[2]) })
}
