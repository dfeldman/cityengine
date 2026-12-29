/**
 * Big rooms behind big glass (owner, 2026-12-10: downtown's tall glazed ground storeys read "just black"): an office tower's lobby
 * and a mall's atrium, each HALL_W × HALL_H × HALL_D metres (the shader's SHOP_HALL_* match). Front-layer props stand at the same
 * fraction of the depth as a shop's (MID_D / ROOM_D).
 */
import { HALL_D, HALL_H, HALL_W, MID_D, ROOM_D } from '../../src/render/shop-interiors-layout.ts'
import type { Mat, Prop, Room, V3 } from './trace.ts'
import { box, cyl, fbm, flat, goods, grout, hash2, hex, lettering, person, plaster, scale, sph, tiles } from './kit.ts'

const W = HALL_W, H = HALL_H, D = HALL_D, X = W / 2
/** where the front layer stands in a hall, metres */
const MID = MID_D / ROOM_D * D

const stone = (c: V3, w = 1.2, h = 0.6): Mat => (hh) => ({ c: scale(c, (grout(hh.uv[0], hh.uv[1], w, h, 0.004) ? 0.8 : 1) * (0.9 + 0.12 * fbm(hh.uv[0] * 2, hh.uv[1] * 2))), gloss: 0.3 })
const people = (list: [number, number, number][]): Prop[] => list.flatMap(([x, z, s], i) =>
  person(x, z, [hex('#2a2a30'), hex('#e8e4dc'), hex('#3a4a6a'), hex('#8a3a3a'), hex('#c8a070'), hex('#4a5a4a')][i % 6], [hex('#2a2a32'), hex('#3a3a3a'), hex('#4a4a5a')][i % 3],
    [hex('#e0b090'), hex('#c89070'), hex('#8a5a3a')][i % 3], [hex('#2a1a10'), hex('#8a6a4a'), hex('#1a1a1a')][i % 3], s))
const planter = (x: number, z: number, front = false): Prop[] => [
  box([x - 0.6, 0, z - 0.6], [x + 0.6, 0.6, z + 0.6], stone(hex('#5a5a58'), 2, 2), { front }),
  ...[0, 1, 2, 3, 4].map((j) => sph([x + 0.25 * Math.cos(j * 2.4), 1.0 + 0.3 * j, z + 0.25 * Math.sin(j * 2.4)], 0.5 - 0.05 * j, (h) => ({ c: scale(hex('#3a6a32'), 0.55 + 0.5 * h.n[1]) }), { front })),
]

function lobby(): Room {
  const strips: Mat = (h) => (Math.abs((h.uv[0] % 2.0) - 1.0) < 0.06 ? { c: hex('#f4f4f4'), e: [1.2, 1.2, 1.15] } : { c: hex('#d8d8d4') })
  const lifts: Mat = (h) => {
    const u = h.uv[0] - 2.0, k = Math.floor(u / 2.0), f = u - k * 2.0
    const door = k >= 0 && k < 4 && f > 0.4 && f < 1.6 && h.uv[1] < 2.6
    return door ? { c: scale(hex('#b8bcc0'), Math.abs(f - 1.0) < 0.01 ? 0.5 : 1), gloss: 0.8 } : stone(hex('#c8c0b0'))(h)
  }
  return {
    W, H, D,
    shell: {
      floor: tiles(hex('#d8d4cc'), hex('#c8c4bc'), 1.2, 'plain', 0.003, 0.85), ceiling: strips,
      left: stone(hex('#c8c0b0')), right: (h) => ({ c: scale(hex('#8a6440'), (h.uv[0] % 0.25) < 0.04 ? 0.6 : 1), gloss: 0.25 }),
      back: lettering(hex('#f4f4f0'), lifts, 4.0, 8.0, 5.2, 6.0, 401),
    },
    props: [
      // the reception desk, the turnstiles
      box([-3.5, 0, 7.0], [0.5, 1.1, 8.0], (h) => ({ c: h.face === 'top' ? hex('#f0ece6') : hex('#2a2a2a'), gloss: 0.6 })),
      ...[1.5, 2.3, 3.1, 3.9].map((x) => box([x, 0, 9.0], [x + 0.25, 1.0, 10.0], flat(hex('#b8bcc0'), 0.8))),
      ...people([[-2.0, 8.5, 1.72], [-0.5, 8.6, 1.68], [2.5, 5.0, 1.75], [3.6, 11.5, 1.7], [-4.0, 4.2, 1.66], [1.0, 12.5, 1.74], [-3.0, 11.0, 1.7]]),
      ...planter(-4.6, 12.5), ...planter(4.6, 6.0),
      // a pair of sofas and a low table, by the window (front layer)
      box([-4.8, 0, MID], [-2.6, 0.45, MID + 0.9], flat(hex('#3a3a40')), { front: true }),
      box([-4.8, 0.45, MID + 0.7], [-2.6, 0.85, MID + 0.9], flat(hex('#3a3a40')), { front: true }),
      box([-2.2, 0.35, MID + 0.2], [-1.2, 0.4, MID + 0.8], flat(hex('#f0ece6'), 0.6), { front: true }),
      ...planter(4.4, MID + 0.6, true),
    ],
    lights: [[-3, 7.5, 4], [3, 7.5, 4], [-3, 7.5, 10], [3, 7.5, 10], [0, 7.5, 13.5]].map(([x, y, z]) => ({ p: [x, y, z] as V3, c: [1.0, 0.97, 0.92] as V3, r: 6 })),
    ambient: [0.42, 0.41, 0.4], day: [0.45, 0.47, 0.5],
  }
}

function mall(): Room {
  const SHOP_PAL = [hex('#c83a3a'), hex('#e8c040'), hex('#3a6ac8'), hex('#f4f4f4'), hex('#2a2a2a'), hex('#e87a9a'), hex('#3a9a5a')]
  // a side wall: a row of lit shopfronts on each level, a fascia over each
  const shops = (seed: number): Mat => (h) => {
    const lvl = h.uv[1] < 4.5 ? 0 : 1, y = h.uv[1] - lvl * 4.8
    const k = Math.floor(h.uv[0] / 3.0), f = h.uv[0] - k * 3.0
    const r = hash2(k + seed, lvl)
    if (y > 3.2 && y < 3.9) return f > 0.1 && f < 2.9 ? { c: SHOP_PAL[Math.floor(r * SHOP_PAL.length)], e: scale(SHOP_PAL[Math.floor(r * SHOP_PAL.length)], 0.5) } : { c: hex('#e8e4dc') }
    if (y > 0.05 && y < 3.2 && f > 0.15 && f < 2.85) {
      const g = goods(SHOP_PAL, hex('#f4f0e8'), 0.6, 0.3, 'box', 0.6, seed + k * 7 + lvl * 13)(h)
      return { c: g.c, e: scale([1.0, 0.95, 0.85], 0.45), gloss: 0.6 }
    }
    return { c: hex('#ece8e0'), gloss: 0.3 }
  }
  const skylight: Mat = (h) => (grout(h.uv[0], h.uv[1], 1.5, 1.5, 0.03) ? { c: hex('#4a4a4a') } : { c: hex('#dfe8f0'), e: [0.9, 0.95, 1.05] })
  const balcony = (x0: number, x1: number): Prop[] => [
    box([x0, 4.5, 0.5], [x1, 4.8, D], flat(hex('#f0ece6'))),
    box([x0 < 0 ? x1 - 0.02 : x0, 4.8, 0.5], [x0 < 0 ? x1 : x0 + 0.02, 5.85, D], (() => ({ c: hex('#d8e4e8'), a: 0.25, gloss: 1 })) as Mat, { noShadow: true }),
    box([x0 < 0 ? x1 - 0.06 : x0, 5.82, 0.5], [x0 < 0 ? x1 : x0 + 0.06, 5.9, D], flat(hex('#b8bcc0'), 0.8)),
  ]
  // the escalator up the middle at the back: a stepped run and its side panels
  const esc: Prop[] = []
  for (let i = 0; i < 16; i++) esc.push(box([-0.6, 0, 9.0 + i * 0.32], [0.6, 0.3 * (i + 1), 9.32 + i * 0.32], flat(hex('#8a8c90'), 0.6)))
  return {
    W, H, D,
    shell: { floor: tiles(hex('#ece8e2'), hex('#d8d2c8'), 0.8, 'check', 0.003, 0.8), ceiling: skylight, left: shops(411), right: shops(419), back: plaster(hex('#f2eee8')) },
    props: [
      ...balcony(-X, -X + 2.5), ...balcony(X - 2.5, X),
      box([-X + 2.5, 4.5, D - 3], [X - 2.5, 4.8, D], flat(hex('#f0ece6'))),
      ...esc,
      ...people([[-3.0, 5.0, 1.7], [-2.2, 5.3, 1.3], [1.8, 6.5, 1.72], [2.6, 8.0, 1.68], [-1.5, 9.5, 1.74], [3.2, 12.0, 1.7], [-4.6, 7.5, 1.66], [4.8, 4.8, 1.7]]),
      ...people([[-5.0, 8.0, 1.7], [5.0, 11.0, 1.66], [-4.8, 12.5, 1.72]]).map((p) => ({ ...p, a: [p.a[0], p.a[1] + 4.8, p.a[2]] as V3, ...(p.b ? { b: [p.b[0], p.b[1] + 4.8, p.b[2]] as V3 } : {}) })),
      cyl([0, 0, 5.5], 1.2, 0.45, flat(hex('#d8d4cc'), 0.5)), ...planter(0, 5.5).slice(1),
      // a bench and a planter by the glass (front layer)
      box([-3.5, 0.42, MID + 0.1], [-1.5, 0.48, MID + 0.55], flat(hex('#9a7a54'), 0.3), { front: true }),
      box([-3.4, 0, MID + 0.2], [-3.3, 0.42, MID + 0.45], flat(hex('#3a3a3a')), { front: true }), box([-1.7, 0, MID + 0.2], [-1.6, 0.42, MID + 0.45], flat(hex('#3a3a3a')), { front: true }),
      ...planter(3.5, MID + 0.6, true),
    ],
    lights: [[-4, 4.2, 5], [4, 4.2, 5], [-4, 4.2, 11], [4, 4.2, 11], [0, 8.0, 7]].map(([x, y, z]) => ({ p: [x, y, z] as V3, c: [1.0, 0.95, 0.88] as V3, r: 5 })),
    ambient: [0.45, 0.44, 0.43], day: [0.5, 0.52, 0.55],
  }
}

export const HALLS: Record<string, () => Room> = { 'hall-lobby': lobby, 'hall-mall': mall }
