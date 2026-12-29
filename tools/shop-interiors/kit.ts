/**
 * Materials and props for the shop rooms (trace.ts draws them). Every pattern is a function of metres on its
 * surface, so a room is tuned by its numbers, never repainted.
 */
import type { Hit, Look, Mat, Prop, V3 } from './trace.ts'

export const hex = (h: string): V3 => {
  const n = parseInt(h.replace('#', ''), 16)
  // sRGB to linear-ish
  return [((n >> 16) & 255) / 255, ((n >> 8) & 255) / 255, (n & 255) / 255].map((c) => Math.pow(c, 2.2)) as V3
}
export const mix = (a: V3, b: V3, t: number): V3 => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t]
export const scale = (a: V3, s: number): V3 => [a[0] * s, a[1] * s, a[2] * s]

export function hash2(x: number, y: number): number {
  const s = Math.sin(x * 127.1 + y * 311.7) * 43758.5453
  return s - Math.floor(s)
}
export function noise(x: number, y: number): number {
  const ix = Math.floor(x), iy = Math.floor(y), fx = x - ix, fy = y - iy
  const sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy)
  const a = hash2(ix, iy), b = hash2(ix + 1, iy), c = hash2(ix, iy + 1), d = hash2(ix + 1, iy + 1)
  return a + (b - a) * sx + (c - a) * sy + (a - b - c + d) * sx * sy
}
export const fbm = (x: number, y: number): number => 0.5 * noise(x, y) + 0.3 * noise(x * 2.1, y * 2.1) + 0.2 * noise(x * 4.3, y * 4.3)
/** 1 on a grout line of a grid of cells w × h, joint g wide */
export function grout(u: number, v: number, w: number, h: number, g: number): number {
  const fu = ((u % w) + w) % w, fv = ((v % h) + h) % h
  return Math.min(fu, w - fu) < g / 2 || Math.min(fv, h - fv) < g / 2 ? 1 : 0
}

export const flat = (c: V3, gloss = 0): Mat => () => ({ c, gloss })
export const glow = (c: V3, e: V3): Mat => () => ({ c, e })
export const glass = (tint: V3, a = 0.16): Mat => () => ({ c: tint, a, gloss: 1 })

/** painted plaster, faintly mottled */
export const plaster = (c: V3): Mat => (h) => ({ c: scale(c, 0.93 + 0.1 * fbm(h.uv[0] * 3, h.uv[1] * 3)), paint: true })

/** planks along u, w wide */
export function wood(c: V3, w = 0.14, gloss = 0.2): Mat {
  return (h) => {
    const row = Math.floor(h.uv[1] / w)
    const r = hash2(row, 3.1)
    const grain = 0.85 + 0.15 * Math.sin((h.uv[0] + r * 7) * 40 + 6 * fbm(h.uv[0] * 2, h.uv[1] * 9))
    const seam = grout(h.uv[0] + r * 3, h.uv[1], 1.3 + r, w, 0.006)
    return { c: scale(c, (0.82 + 0.3 * r) * grain * (1 - 0.5 * seam)), gloss }
  }
}

/** square tiles, s a side, grout g; two colours in a pattern: 'check' | 'plain' | 'cement' (encaustic flowers) */
export function tiles(a: V3, b: V3, s: number, pattern: 'check' | 'plain' | 'cement' | 'hex' = 'plain', g = 0.004, gloss = 0.3): Mat {
  return (h) => {
    const [u, v] = h.uv
    const i = Math.floor(u / s), j = Math.floor(v / s)
    let c = a
    if (pattern === 'check') c = (i + j) % 2 === 0 ? a : b
    else if (pattern === 'cement') {
      // a quatrefoil on each tile: four quarter-circles from its corners
      const fu = u / s - i - 0.5, fv = v / s - j - 0.5
      const rr = Math.hypot(Math.abs(fu) - 0.5, Math.abs(fv) - 0.5)
      const ring = Math.abs(rr - 0.35) < 0.07 || Math.hypot(fu, fv) < 0.12 ? 1 : 0
      c = ring ? b : a
    } else if (pattern === 'hex') {
      const q = (i * 7 + j * 13) % 9
      c = q === 0 ? b : a
    }
    const var_ = 0.94 + 0.08 * hash2(i, j)
    return { c: grout(u, v, s, s, g) ? scale(a, 0.55) : scale(c, var_), gloss }
  }
}

/** a wall in two bands: below `at` metres one material, above another, a rail between */
export function dado(below: Mat, above: Mat, at: number, rail: V3): Mat {
  return (h) => Math.abs(h.uv[1] - at) < 0.03 ? { c: rail, gloss: 0.3 } : h.uv[1] < at ? below(h) : above(h)
}

/** u-ranges [a, b) → materials, else `base` (a back wall with a framed panel, a mirror, a menu board) */
export function panels(base: Mat, list: { u0: number; u1: number; v0: number; v1: number; m: Mat; frame?: V3 }[]): Mat {
  return (h) => {
    for (const p of list) {
      const [u, v] = h.uv
      if (u >= p.u0 && u < p.u1 && v >= p.v0 && v < p.v1) {
        const edge = Math.min(u - p.u0, p.u1 - u, v - p.v0, p.v1 - v)
        if (p.frame && edge < 0.04) return { c: p.frame, gloss: 0.4 }
        return p.m({ ...h, uv: [u - p.u0, v - p.v0] })
      }
    }
    return base(h)
  }
}

/** a mirror: the room's own warm colours, smeared, bright */
export const mirror: Mat = (h) => ({ c: scale(mix(hex('#8a7a66'), hex('#d8c8a8'), fbm(h.uv[0] * 1.5, h.uv[1] * 0.8)), 0.8), gloss: 1 })

/**
 * Goods on shelves, as a painted band: items w wide, between hLo and hHi of the row (metres up from the shelf),
 * coloured from `palette` by hash. shape: 'box' | 'bottle' | 'jar' | 'loaf' | 'baguette' | 'book' | 'frame'.
 */
export function goods(palette: V3[], back: V3, rowH: number, w: number, shape: 'box' | 'bottle' | 'jar' | 'loaf' | 'baguette' | 'book' | 'frame', fill = 0.85, seed = 1): Mat {
  return (h) => {
    const [u, v] = h.uv
    const row = Math.floor(v / rowH), fv = v - row * rowH
    const i = Math.floor(u / w), fu = u / w - i - 0.5
    const r = hash2(i + seed * 17, row + seed * 31)
    const c = scale(palette[Math.floor(r * palette.length) % palette.length], 0.85 + 0.3 * hash2(i, row + 9))
    const top = rowH * (0.45 + 0.4 * hash2(i + 3, row)) * fill
    let inside = false, shadeK = 1
    switch (shape) {
      case 'box': inside = Math.abs(fu) < 0.44 && fv < top; shadeK = 1 - 0.3 * Math.abs(fu); break
      case 'book': inside = Math.abs(fu) < 0.47 && fv < rowH * (0.6 + 0.3 * r) * fill; shadeK = 0.9 + 0.1 * Math.cos(fu * 6); break
      case 'bottle': { const neck = fv > top * 0.65; inside = Math.abs(fu) < (neck ? 0.12 : 0.36) && fv < top * 1.15; shadeK = 1 - 0.6 * fu * fu * 4; break }
      case 'jar': inside = Math.abs(fu) < 0.4 && fv < top * 0.75; shadeK = 1 - 0.5 * fu * fu * 4; break
      case 'loaf': { const cy = rowH * 0.18, ry = rowH * 0.2; const d = (fu / 0.46) ** 2 + ((fv - cy) / ry) ** 2; inside = d < 1; shadeK = 0.65 + 0.45 * (1 - d) + 0.2 * Math.sin(fu * 30) * (fv > cy ? 1 : 0); break }
      case 'baguette': { inside = Math.abs(fu) < 0.3 && fv < rowH * 0.92; shadeK = 0.75 + 0.35 * Math.cos(fu * 5) - 0.15 * (Math.sin(fv * 40) > 0.7 ? 1 : 0); break }
      case 'frame': { const a = Math.abs(fu), b = Math.abs(fv - rowH * 0.5) / rowH; inside = a < 0.42 && b < 0.12 && (Math.abs(Math.hypot((a - 0.2) * 1.4, b * 4) - 0.35) < 0.09 || (b < 0.03 && a < 0.06)); break }
    }
    // the shelf board itself, along the foot of each row
    if (fv < 0.025) return { c: scale(back, 0.7), gloss: 0.2 }
    return inside ? { c: scale(c, Math.max(0.3, shadeK)), gloss: shape === 'bottle' || shape === 'jar' ? 0.8 : 0.1 } : { c: scale(back, 0.55 + 0.25 * fv / rowH) }
  }
}

/** lettering stand-in: a row of glyph-like blocks (a name on a back wall, read as text at any distance worth drawing) */
export function lettering(ink: V3, back: Mat, u0: number, u1: number, v0: number, v1: number, seed = 3): Mat {
  return (h) => {
    const [u, v] = h.uv
    if (u < u0 || u > u1 || v < v0 || v > v1) return back(h)
    const ch = (v1 - v0) * 0.62
    const i = Math.floor((u - u0) / ch), fu = (u - u0) / ch - i, fv = (v - v0) / (v1 - v0)
    const r = hash2(i + seed, 7)
    const stroke = (fu > 0.12 && fu < 0.28) || (fu > 0.62 && fu < 0.78 && r > 0.4) || (Math.abs(fv - 0.5) < 0.08 && fu > 0.12 && fu < 0.78 && r > 0.6) || ((fv < 0.12 || fv > 0.88) && fu > 0.12 && fu < 0.78 && r < 0.5)
    return stroke && fu < 0.85 ? { c: ink, gloss: 0.6 } : back(h)
  }
}

// ---- props

export const box = (a: V3, b: V3, mat: Mat, extra: Partial<Prop> = {}): Prop => ({ kind: 'box', a, b, mat, ...extra })
export const cyl = (a: V3, r: number, h: number, mat: Mat, extra: Partial<Prop> = {}): Prop => ({ kind: 'cyl', a, r, h, mat, ...extra })
export const sph = (a: V3, r: number, mat: Mat, extra: Partial<Prop> = {}): Prop => ({ kind: 'sph', a, r, mat, ...extra })

/** a person, standing: legs, body, arms, head; facing the street */
export function person(x: number, z: number, top: V3, bottom: V3, skin: V3, hair: V3, tall = 1.72, apron?: V3): Prop[] {
  const s = tall / 1.72
  const body: Mat = apron ? (h: Hit): Look => ({ c: h.p[1] < 1.35 * s && Math.abs(h.p[0] - x) < 0.13 && h.p[2] < z ? apron : top }) : flat(top)
  return [
    box([x - 0.16, 0, z - 0.1], [x + 0.16, 0.85 * s, z + 0.1], flat(bottom)),
    box([x - 0.2, 0.85 * s, z - 0.12], [x + 0.2, 1.45 * s, z + 0.12], body),
    box([x - 0.27, 0.95 * s, z - 0.07], [x - 0.2, 1.42 * s, z + 0.07], flat(top)),
    box([x + 0.2, 0.95 * s, z - 0.07], [x + 0.27, 1.42 * s, z + 0.07], flat(top)),
    cyl([x, 1.45 * s, z], 0.05, 0.07, flat(skin)),
    sph([x, 1.6 * s, z], 0.11 * s, (h) => ({ c: h.n[1] > 0.35 || h.n[2] > 0.3 ? hair : skin })),
  ]
}

/** a pendant lamp: a shade glowing under, a cord; returns props and its light */
export function pendant(x: number, y: number, z: number, shade: V3, warm: V3, r = 0.18): { props: Prop[]; light: { p: V3; c: V3; r: number } } {
  return {
    props: [
      cyl([x, y, z], 0.006, 3.4 - y, flat(hex('#222222')), { noShadow: true }),
      sph([x, y, z], r, (h) => (h.n[1] < -0.2 ? { c: shade, e: scale(warm, 2.5) } : { c: shade, gloss: 0.5 }), { noShadow: true }),
    ],
    light: { p: [x, y - r - 0.05, z], c: warm, r: 2.2 },
  }
}

/** a bistro table and two chairs (front-layer friendly: shallow) */
export function bistroSet(x: number, z: number, top: V3, metal: V3, front = false): Prop[] {
  const f = { front }
  return [
    cyl([x, 0.72, z], 0.32, 0.03, flat(top, 0.6), f),
    cyl([x, 0, z], 0.025, 0.72, flat(metal, 0.5), f),
    cyl([x, 0, z], 0.2, 0.02, flat(metal), f),
    ...[-1, 1].flatMap((s) => [
      box([x + s * 0.55 - 0.2, 0.44, z - 0.2], [x + s * 0.55 + 0.2, 0.47, z + 0.2], flat(hex('#6b4a2f')), f),
      box([x + s * 0.55 - 0.2, 0, z + 0.17], [x + s * 0.55 - 0.17, 0.95, z + 0.2], flat(metal), f),
      box([x + s * 0.55 + 0.17, 0, z + 0.17], [x + s * 0.55 + 0.2, 0.95, z + 0.2], flat(metal), f),
      box([x + s * 0.55 - 0.2, 0.7, z + 0.17], [x + s * 0.55 + 0.2, 0.95, z + 0.2], (h) => ({ c: grout(h.uv[0], h.uv[1], 0.05, 0.05, 0.02) ? metal : hex('#b89a60') }), f),
    ]),
  ]
}

/** rows of small round things on a tray (pastries, buns), each a sphere squashed into its colour */
export function trayOf(x0: number, x1: number, y: number, z0: number, z1: number, r: number, palette: V3[], seed: number, front = false): Prop[] {
  const out: Prop[] = []
  let k = 0
  for (let z = z0 + r; z <= z1 - r; z += 2.3 * r) {
    for (let x = x0 + r; x <= x1 - r; x += 2.2 * r) {
      const c = palette[Math.floor(hash2(k + seed, 2) * palette.length)]
      out.push(sph([x, y + r * 0.55, z], r, (h) => ({ c: scale(c, 0.75 + 0.35 * h.n[1]), gloss: 0.3 }), { front }))
      k++
    }
  }
  return [group(out, { front })]
}

/** props wrapped in their bounding box, so a ray that misses the box skips them all */
export function group(list: Prop[], extra: Partial<Prop> = {}): Prop {
  const a: V3 = [Infinity, Infinity, Infinity], b: V3 = [-Infinity, -Infinity, -Infinity]
  for (const p of list) {
    const lo: V3 = p.kind === 'box' || p.kind === 'grp' ? p.a : p.kind === 'cyl' ? [p.a[0] - p.r!, p.a[1], p.a[2] - p.r!] : [p.a[0] - p.r!, p.a[1] - p.r!, p.a[2] - p.r!]
    const hi: V3 = p.kind === 'box' || p.kind === 'grp' ? p.b! : p.kind === 'cyl' ? [p.a[0] + p.r!, p.a[1] + p.h!, p.a[2] + p.r!] : [p.a[0] + p.r!, p.a[1] + p.r!, p.a[2] + p.r!]
    for (let i = 0; i < 3; i++) { a[i] = Math.min(a[i], lo[i] - 1e-3); b[i] = Math.max(b[i], hi[i] + 1e-3) }
  }
  return { kind: 'grp', a, b, kids: list, mat: () => ({ c: [1, 0, 1] }), ...extra }
}
