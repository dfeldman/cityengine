/**
 * The rooms, one builder per trade (render/shop-interiors-layout.ts TRADES). Each returns a trace.ts Room in the
 * layout's metres; props marked `front` go to the cut-out layer at MID_D.
 */
import { MID_D, ROOM_D, ROOM_H, ROOM_W } from '../../src/render/shop-interiors-layout.ts'
import type { Hit, Prop, Room, V3 } from './trace.ts'
import { HOMES } from './homes.ts'
import { HALLS } from './halls.ts'
import { bistroSet, box, cyl, dado, fbm, flat, glass, glow, goods, group, grout, hash2, hex, lettering, mirror, panels, pendant, person, plaster, scale, sph, tiles, trayOf, wood } from './kit.ts'

const W = ROOM_W, H = ROOM_H, D = ROOM_D, X = W / 2
const WARM: V3 = [1.0, 0.82, 0.6]
const NEUTRAL: V3 = [1.0, 0.95, 0.88]

function base(shell: Room['shell'], props: Prop[], lights: Room['lights'], ambient: V3 = [0.32, 0.3, 0.28], day: V3 = [0.35, 0.37, 0.4]): Room {
  return { W, H, D, shell, props, lights, ambient, day }
}

function lamps(list: [number, number, number][], shade: V3, warm: V3 = WARM): { props: Prop[]; lights: Room['lights'] } {
  const out = list.map(([x, y, z]) => pendant(x, y, z, shade, warm))
  return { props: out.flatMap((o) => o.props), lights: out.map((o) => o.light) }
}

/** a counter with a glass display case on top, across the shop at MID_D (the front layer) */
function displayCounter(x0: number, x1: number, body: V3, trayPal: V3[], seed: number, h = 0.95): Prop[] {
  const z0 = MID_D, z1 = MID_D + 0.6, f = { front: true }
  return [
    box([x0, 0, z0], [x1, h - 0.3, z1], wood(body, 0.16, 0.3), f),
    box([x0, h - 0.3, z0], [x1, h - 0.27, z1], flat(hex('#e8e2d8'), 0.6), f),
    ...trayOf(x0 + 0.06, x1 - 0.06, h - 0.27, z0 + 0.05, z1 - 0.05, 0.045, trayPal, seed, true),
    ...trayOf(x0 + 0.1, x1 - 0.1, h - 0.1, z0 + 0.25, z1 - 0.05, 0.04, trayPal, seed + 5, true),
    box([x0 + 0.04, h - 0.12, z0 + 0.25], [x1 - 0.04, h - 0.1, z1 - 0.02], glass(hex('#dde8e8'), 0.12), { ...f, noShadow: true }),
    box([x0, h - 0.27, z0], [x1, h + 0.12, z0 + 0.02], glass(hex('#dde8e8'), 0.14), { ...f, noShadow: true }),
    box([x0, h + 0.1, z0], [x1, h + 0.12, z1], glass(hex('#dde8e8'), 0.14), { ...f, noShadow: true }),
  ]
}

const BREAD = [hex('#c98a3e'), hex('#b8742c'), hex('#d9a35a'), hex('#a8642a')]
const PASTRY = [hex('#d8a04a'), hex('#c47a34'), hex('#e8c8a0'), hex('#8a3a2a'), hex('#e0b070'), hex('#f0e0c8'), hex('#c83a4a')]

export const ROOMS: Record<string, () => Room> = {
  // ---- Paris
  boutique: () => {
    const wall = plaster(hex('#f2efe8'))
    const L = lamps([[-1.2, 3.0, 2.5], [1.2, 3.0, 2.5], [0, 3.0, 4.6]], hex('#f4f4f0'), NEUTRAL)
    return base({
      floor: wood(hex('#b89a74'), 0.18, 0.4), ceiling: plaster(hex('#f8f6f2')),
      left: panels(wall, [{ u0: 1.5, u1: 4.5, v0: 0.3, v1: 2.4, m: goods([hex('#2a2a2a'), hex('#c8b8a0'), hex('#5a6a7a'), hex('#8a4a3a')], hex('#e8e4dc'), 0.7, 0.18, 'box', 0.9, 4) }]),
      right: panels(wall, [{ u0: 1.5, u1: 4.5, v0: 0.3, v1: 2.4, m: goods([hex('#3a3a4a'), hex('#d8d0c0'), hex('#7a5a4a')], hex('#e8e4dc'), 0.7, 0.2, 'box', 0.9, 8) }]),
      back: lettering(hex('#2a2a2a'), wall, 1.6, 3.4, 2.5, 2.75),
    }, [
      box([-0.6, 0, 3.6], [0.6, 0.8, 4.2], flat(hex('#efeae2'), 0.3)),
      ...person(-1.4, 2.4, hex('#e8e0d0'), hex('#3a3a40'), hex('#e0b090'), hex('#2a1a10')),
      ...person(1.6, 4.4, hex('#2a2a2a'), hex('#2a2a2a'), hex('#c89070'), hex('#1a1010'), 1.62),
      // a rail of clothes along the left
      box([-X + 0.35, 1.55, 1.5], [-X + 0.37, 1.57, 4.5], flat(hex('#999999'), 0.8)),
      ...Array.from({ length: 14 }, (_, i) => box([-X + 0.28, 0.75, 1.6 + i * 0.2], [-X + 0.46, 1.55, 1.66 + i * 0.2], flat([hex('#1a1a20'), hex('#c8b090'), hex('#6a2a2a'), hex('#e8e4dc'), hex('#4a5a6a')][i % 5]))),
      ...L.props,
      { kind: 'box', a: [-1.4, 0, MID_D], b: [-0.6, 1.0, MID_D + 0.4], mat: flat(hex('#efeae2'), 0.3), front: true },
      { kind: 'box', a: [-1.25, 1.0, MID_D + 0.12], b: [-0.75, 1.75, MID_D + 0.28], mat: flat(hex('#2a2a30')), front: true },
    ], L.lights)
  },

  boulangerie: () => {
    const cream = hex('#efe2c4')
    const upper = tiles(cream, cream, 0.15, 'plain', 0.004, 0.5)
    const wain = wood(hex('#6a3a20'), 0.2, 0.35)
    const wall = dado(wain, upper, 1.1, hex('#b8903a'))
    const L = lamps([[-1.4, 2.75, 2.6], [0.2, 2.75, 2.6], [1.6, 2.75, 2.6], [-0.6, 2.9, 4.8], [1.0, 2.9, 4.8]], hex('#d8c090'))
    // the racks on the back wall: a wooden frame, shelves of round loaves below, baguettes standing above
    const racks = panels(wall, [
      { u0: 0.35, u1: 4.65, v0: 0.95, v1: 1.85, m: goods(BREAD, hex('#7a4a28'), 0.3, 0.26, 'loaf', 1, 2), frame: hex('#5a3018') },
      { u0: 0.35, u1: 4.65, v0: 1.85, v1: 2.75, m: goods(BREAD, hex('#7a4a28'), 0.9, 0.07, 'baguette', 1, 5), frame: hex('#5a3018') },
    ])
    return base({
      floor: tiles(hex('#e8e0d0'), hex('#3a3a3a'), 0.2, 'cement'),
      ceiling: plaster(hex('#f4ead8')),
      left: panels(wall, [{ u0: 2.2, u1: 4.6, v0: 1.25, v1: 2.6, m: mirror, frame: hex('#b8903a') }]),
      right: panels(wall, [{ u0: 1.4, u1: 3.8, v0: 1.25, v1: 2.6, m: mirror, frame: hex('#b8903a') }]),
      back: lettering(hex('#b8903a'), racks, 1.3, 3.7, 2.9, 3.2),
    }, [
      // the back counter under the racks, and baskets of baguettes standing in it
      box([-X + 0.3, 0, D - 0.6], [X - 0.3, 0.95, D], wood(hex('#7a4a28'), 0.16, 0.3)),
      ...[-1.6, -0.9, 0.9, 1.6].map((x) => cyl([x, 0.95, D - 0.3], 0.16, 0.25, (h) => ({ c: h.face === 'top' ? BREAD[1] : hex('#a07040') }))),
      ...person(0.6, 2.3, hex('#f4f2ee'), hex('#2a2a30'), hex('#e0b090'), hex('#3a2a1a'), 1.68, hex('#ffffff')),
      ...person(-1.2, 2.5, hex('#2a3a5a'), hex('#2a2a30'), hex('#d8a080'), hex('#1a1a1a'), 1.6, hex('#e8d8c0')),
      ...L.props,
      ...displayCounter(-2.3, 1.5, hex('#6a3a20'), PASTRY, 11),
      { kind: 'box', a: [1.75, 0, MID_D + 0.1], b: [2.35, 0.95, MID_D + 0.6], mat: wood(hex('#6a3a20'), 0.16, 0.3), front: true },
      { kind: 'box', a: [1.85, 0.95, MID_D + 0.2], b: [2.25, 1.15, MID_D + 0.5], mat: flat(hex('#2a2a2a'), 0.5), front: true },
    ], L.lights, [0.34, 0.3, 0.25])
  },
}


const BOTTLES = [hex('#3a5a2a'), hex('#6a2a1a'), hex('#c8a040'), hex('#2a3a4a'), hex('#8a8a7a'), hex('#5a1a2a')]
const BOOKS = [hex('#8a2a2a'), hex('#2a4a6a'), hex('#c8b890'), hex('#3a5a3a'), hex('#e8e0d0'), hex('#6a4a2a'), hex('#1a1a1a'), hex('#c87a3a')]
const PRODUCE = [hex('#c83a2a'), hex('#e8a030'), hex('#6a9a3a'), hex('#e8d050'), hex('#8a3a5a'), hex('#4a7a2a')]
const FLOWERS = [hex('#d83a5a'), hex('#f0c040'), hex('#e87a9a'), hex('#f4f0e8'), hex('#9a4ac8'), hex('#e85a2a'), hex('#4a8a3a')]
const PHARMA = [hex('#f4f4f4'), hex('#e8f0f4'), hex('#3a8a5a'), hex('#4a7ac8'), hex('#f0e8e0'), hex('#c84a4a')]
const SNACKS = [hex('#e83a2a'), hex('#f0c020'), hex('#2a6ac8'), hex('#3aa04a'), hex('#e87a20'), hex('#8a2ac8'), hex('#f4f4f4')]

/** a bar counter across at MID_D (front layer): a zinc top on a panelled front, stools before it */
function bar(x0: number, x1: number, front: V3, top: V3, stools = true): Prop[] {
  const f = { front: true }, z0 = MID_D, z1 = MID_D + 0.55
  return [
    box([x0, 0, z0 + 0.05], [x1, 1.05, z1], panels(wood(front, 0.2, 0.3), []), f),
    box([x0 - 0.04, 1.05, z0], [x1 + 0.04, 1.1, z1 + 0.02], flat(top, 0.8), f),
    ...(stools ? [x0 + 0.4, x0 + 1.1, x0 + 1.8].filter((x) => x < x1 - 0.2).flatMap((x) => [
      cyl([x, 0, z0 - 0.1], 0.025, 0.72, flat(hex('#3a3a3a'), 0.6), f), cyl([x, 0.72, z0 - 0.1], 0.18, 0.06, flat(hex('#6a2a1a'), 0.4), f)]) : []),
  ]
}
/** a back bar: shelves of bottles on a mirror */
const backBar = (wall: V3) => goods(BOTTLES, wall, 0.38, 0.09, 'bottle', 1, 7)
/** dining tables down the room */
function dining(rows: [number, number][], top: V3, metal: V3, cloth?: V3): Prop[] {
  return rows.flatMap(([x, z]) => cloth ? [
    box([x - 0.4, 0, z - 0.4], [x + 0.4, 0.76, z + 0.4], (h) => ({ c: h.face === 'top' ? cloth : scale(cloth, 0.85) })),
    ...[-1, 1].map((sx) => box([x + sx * 0.6 - 0.18, 0, z - 0.18], [x + sx * 0.6 + 0.18, 0.95, z + 0.18], wood(hex('#4a2a1a'), 0.1))),
  ] : bistroSet(x, z, top, metal))
}
/** a shop counter (front layer, short) */
function counter(x0: number, x1: number, m: Room['shell']['floor'], h = 1.0, d = 0.55): Prop[] {
  return [box([x0, 0, MID_D], [x1, h, MID_D + d], m, { front: true })]
}
/** goods along both side walls (shelving), the whole height */
function sideShelves(u0: number, u1: number, v0: number, v1: number, m: Room['shell']['floor']) { return [{ u0, u1, v0, v1, m, frame: hex('#3a3a3a') }] }

Object.assign(ROOMS, {
  patisserie: () => {
    const pink = hex('#f2d8d4'), mint = hex('#cfe6dc')
    const wall = dado(tiles(mint, mint, 0.3, 'plain', 0.003, 0.4), plaster(pink), 1.2, hex('#c8a050'))
    const L = lamps([[-1.3, 2.9, 2.4], [1.3, 2.9, 2.4], [0, 2.9, 4.4]], hex('#e8d8a0'))
    return base({
      floor: tiles(hex('#f4f0ea'), hex('#2a2a2a'), 0.25, 'check', 0.003, 0.5), ceiling: plaster(hex('#faf2ee')),
      left: panels(wall, [{ u0: 1.8, u1: 4.8, v0: 1.3, v1: 2.6, m: goods(PASTRY.concat([hex('#e8a0b0'), hex('#a0d0b0')]), pink, 0.32, 0.12, 'jar', 1, 3), frame: hex('#c8a050') }]),
      right: panels(wall, [{ u0: 1.2, u1: 4.2, v0: 1.3, v1: 2.6, m: mirror, frame: hex('#c8a050') }]),
      back: lettering(hex('#c8a050'), panels(wall, [{ u0: 0.6, u1: 4.4, v0: 1.0, v1: 2.4, m: goods([hex('#e8a0b0'), hex('#a0d0b0'), hex('#f0e0a0'), hex('#c8a0d8'), hex('#f4f0e8'), hex('#6a3a2a')], hex('#f8f0ea'), 0.28, 0.1, 'box', 0.7, 9), frame: hex('#c8a050') }]), 1.4, 3.6, 2.6, 2.85),
    }, [
      box([-X + 0.3, 0, D - 0.6], [X - 0.3, 0.95, D], flat(hex('#f4f0ea'), 0.4)),
      ...person(0.4, 2.6, hex('#f4f2ee'), hex('#2a2a30'), hex('#e8c0a0'), hex('#6a4020'), 1.65, hex('#f8d8e0')),
      ...L.props,
      ...displayCounter(-2.35, 2.35, hex('#f0e8e0'), [hex('#e8a0b0'), hex('#a0d0b0'), hex('#f0d080'), hex('#6a3a2a'), hex('#c83a4a'), hex('#f4f0e8'), hex('#c8a0d8')], 21, 1.0),
    ], L.lights, [0.36, 0.33, 0.32])
  },

  cafe: () => {
    const wall = dado(wood(hex('#5a3420'), 0.25, 0.35), plaster(hex('#e8c890')), 1.3, hex('#a07a3a'))
    const L = lamps([[-1.6, 2.7, 2.4], [0, 2.7, 3.4], [1.6, 2.7, 2.4]], hex('#e8d0a0'))
    return base({
      floor: tiles(hex('#e8e0d0'), hex('#8a3a2a'), 0.12, 'hex', 0.003, 0.3), ceiling: plaster(hex('#e8d8b8')),
      left: panels(wall, [{ u0: 1.0, u1: 5.0, v0: 1.4, v1: 2.6, m: mirror, frame: hex('#a07a3a') }]),
      right: panels(wall, [{ u0: 0.8, u1: 3.4, v0: 1.4, v1: 2.6, m: lettering(hex('#f4f0e0'), flat(hex('#1e2a22')), 0.2, 2.4, 0.8, 1.0, 5), frame: hex('#6a4a2a') }]),
      back: panels(wall, [{ u0: 0.3, u1: 4.7, v0: 1.1, v1: 2.7, m: backBar(hex('#8a7a5a')), frame: hex('#6a4a2a') }]),
    }, [
      box([-X + 0.2, 0, D - 1.2], [X - 0.2, 1.05, D - 0.7], wood(hex('#5a3420'), 0.2, 0.3)),
      box([-X + 0.2, 1.05, D - 1.25], [X - 0.2, 1.1, D - 0.65], flat(hex('#b0b4b8'), 0.9)),
      box([0.6, 1.1, D - 1.1], [1.1, 1.55, D - 0.8], flat(hex('#9a9a9a'), 0.9)),
      ...person(-0.6, D - 0.4, hex('#f4f2ee'), hex('#1a1a1a'), hex('#e0b090'), hex('#2a1a10'), 1.75, hex('#1a1a1a')),
      ...dining([[-1.4, 2.4], [1.3, 2.6], [-0.1, 3.6]], hex('#d8d0c0'), hex('#3a3a3a')),
      ...person(1.3, 3.1, hex('#6a3a3a'), hex('#2a2a3a'), hex('#d8a080'), hex('#3a2a1a'), 1.3),
      ...L.props,
      ...bistroSet(-1.2, MID_D + 0.2, hex('#d8d0c0'), hex('#3a3a3a'), true),
      ...bistroSet(1.4, MID_D + 0.2, hex('#d8d0c0'), hex('#3a3a3a'), true),
    ], L.lights, [0.3, 0.27, 0.22])
  },

  bistrot: () => {
    const wall = dado(wood(hex('#4a2418'), 0.3, 0.4), plaster(hex('#8a2a22')), 1.2, hex('#b08a40'))
    const L = lamps([[-1.4, 2.8, 2.2], [1.4, 2.8, 2.2], [-1.4, 2.8, 4.4], [1.4, 2.8, 4.4]], hex('#f0d8a0'))
    return base({
      floor: tiles(hex('#d8ccb8'), hex('#2a2a2a'), 0.1, 'hex', 0.002, 0.3), ceiling: plaster(hex('#d8c8a8')),
      left: panels(wall, [{ u0: 0.8, u1: 5.2, v0: 1.35, v1: 2.5, m: mirror, frame: hex('#b08a40') }]),
      right: panels(wall, [{ u0: 0.8, u1: 5.2, v0: 1.35, v1: 2.5, m: mirror, frame: hex('#b08a40') }]),
      back: panels(wall, [{ u0: 1.0, u1: 4.0, v0: 1.4, v1: 2.6, m: lettering(hex('#f4f0e0'), flat(hex('#1e2420')), 0.2, 2.8, 0.85, 1.05, 11), frame: hex('#4a2418') }]),
    }, [
      ...dining([[-1.5, 2.2], [1.5, 2.2], [-1.5, 3.6], [1.5, 3.6], [-1.5, 5.0], [1.5, 5.0]], hex('#f4f0e8'), hex('#2a2a2a'), hex('#f4f0e8')),
      ...person(-1.5, 2.8, hex('#2a3a5a'), hex('#2a2a2a'), hex('#e0b090'), hex('#5a3a1a'), 1.3),
      ...person(1.5, 3.0, hex('#c8b090'), hex('#2a2a2a'), hex('#c89070'), hex('#1a1a1a'), 1.3),
      ...person(0.2, 4.2, hex('#f4f2ee'), hex('#1a1a1a'), hex('#e0b090'), hex('#1a1a1a'), 1.78, hex('#1a1a1a')),
      ...L.props,
      ...counter(-2.4, -1.0, wood(hex('#4a2418'), 0.3, 0.4), 0.7, 0.4),
      cyl([1.7, 0, MID_D + 0.2], 0.22, 0.4, flat(hex('#6a4a2a')), { front: true }),
      sph([1.7, 0.75, MID_D + 0.2], 0.38, (h) => ({ c: scale(hex('#3a6a2a'), 0.7 + 0.4 * h.n[1]) }), { front: true }),
    ], L.lights, [0.26, 0.22, 0.18])
  },

  restaurant: () => {
    const wall = plaster(hex('#e8e0d4'))
    const L = lamps([[-1.3, 2.6, 2.4], [1.3, 2.6, 2.4], [-1.3, 2.6, 4.4], [1.3, 2.6, 4.4]], hex('#c8a060'), [1.0, 0.75, 0.5])
    return base({
      floor: wood(hex('#6a4a30'), 0.12, 0.4), ceiling: plaster(hex('#e0d8cc')),
      left: panels(wall, [{ u0: 1.5, u1: 2.7, v0: 1.3, v1: 2.3, m: plaster(hex('#3a5a6a')), frame: hex('#c8a050') }, { u0: 3.5, u1: 4.7, v0: 1.3, v1: 2.3, m: plaster(hex('#8a5a3a')), frame: hex('#c8a050') }]),
      right: panels(wall, [{ u0: 0.8, u1: 5.2, v0: 0.3, v1: 2.2, m: goods(BOTTLES, hex('#4a3020'), 0.3, 0.09, 'bottle', 1, 13), frame: hex('#3a2418') }]),
      back: panels(wall, [{ u0: 1.0, u1: 4.0, v0: 1.2, v1: 2.5, m: plaster(hex('#5a3a4a')), frame: hex('#c8a050') }]),
    }, [
      ...dining([[-1.5, 2.3], [1.2, 2.3], [-1.5, 3.9], [1.2, 3.9], [-0.2, 5.2]], hex('#f4f0e8'), hex('#2a2a2a'), hex('#f8f6f0')),
      ...person(1.2, 2.9, hex('#2a2a2a'), hex('#2a2a2a'), hex('#e0b090'), hex('#6a4a2a'), 1.3),
      ...person(-1.5, 4.5, hex('#7a2a3a'), hex('#2a2a2a'), hex('#c89070'), hex('#1a1a1a'), 1.3),
      ...L.props,
      cyl([-1.9, 0, MID_D + 0.2], 0.2, 0.5, flat(hex('#e8e0d0'), 0.4), { front: true }),
      sph([-1.9, 0.9, MID_D + 0.2], 0.35, (h) => ({ c: scale(hex('#4a7a3a'), 0.6 + 0.4 * h.n[1]) }), { front: true }),
      box([1.4, 0, MID_D], [2.2, 1.1, MID_D + 0.5], wood(hex('#3a2418'), 0.2, 0.4), { front: true }),
    ], L.lights, [0.22, 0.19, 0.16])
  },

  asian: () => {
    const red = hex('#a8282a'), wall = dado(wood(hex('#2a1a14'), 0.2, 0.4), plaster(hex('#e8d8b8')), 1.0, red)
    const lanterns = [[-1.4, 2.7, 2.2], [0, 2.7, 3.0], [1.4, 2.7, 2.2], [0, 2.7, 4.8]].map(([x, y, z]) => pendant(x, y, z, hex('#c82a2a'), [1.0, 0.6, 0.4], 0.22))
    return base({
      floor: tiles(hex('#4a3a30'), hex('#4a3a30'), 0.4, 'plain', 0.004, 0.4), ceiling: plaster(hex('#3a2a24')),
      left: panels(wall, [{ u0: 1.5, u1: 4.5, v0: 1.3, v1: 2.6, m: (h) => ({ c: h.uv[1] > 0.6 + 0.3 * Math.sin(h.uv[0] * 2) ? hex('#e8e0c8') : hex('#3a5a4a') }), frame: hex('#2a1a14') }]),
      right: panels(wall, [{ u0: 1.0, u1: 4.6, v0: 1.6, v1: 2.6, m: lettering(hex('#f0c040'), flat(red), 0.2, 3.4, 0.25, 0.75, 17), frame: hex('#2a1a14') }]),
      back: panels(wall, [{ u0: 1.2, u1: 3.8, v0: 1.4, v1: 2.7, m: lettering(hex('#f4f0e0'), flat(hex('#1a1a1a')), 0.15, 2.4, 0.5, 0.9, 23), frame: red }]),
    }, [
      box([-X + 0.3, 0, D - 0.9], [X - 0.3, 1.05, D - 0.4], flat(hex('#2a1a14'), 0.5)),
      ...person(0.5, D - 0.2, hex('#f4f2ee'), hex('#1a1a1a'), hex('#e0b890'), hex('#0a0a0a'), 1.7),
      ...dining([[-1.4, 2.4], [1.4, 2.4], [-1.4, 3.8], [1.4, 3.8]], hex('#2a1a14'), hex('#2a1a14'), hex('#3a2418')),
      ...person(-1.4, 3.0, hex('#4a6a8a'), hex('#2a2a2a'), hex('#e0b890'), hex('#0a0a0a'), 1.3),
      ...lanterns.flatMap((o) => o.props),
      box([-2.3, 0, MID_D], [-0.8, 0.9, MID_D + 0.5], flat(hex('#2a1a14'), 0.4), { front: true }),
      ...trayOf(-2.2, -0.9, 0.9, MID_D + 0.05, MID_D + 0.45, 0.06, [hex('#f4f0e0'), hex('#e8a040'), hex('#c83a2a'), hex('#4a8a3a')], 31, true),
    ], lanterns.map((o) => o.light), [0.2, 0.15, 0.13])
  },

  tabac: () => {
    const wall = dado(wood(hex('#3a2418'), 0.2, 0.4), plaster(hex('#c8b89a')), 1.0, hex('#8a2a22'))
    const L = lamps([[-1.2, 3.0, 2.2], [1.2, 3.0, 2.2], [0, 3.0, 4.2]], hex('#e8d8b0'))
    return base({
      floor: tiles(hex('#6a5a4a'), hex('#3a2a22'), 0.25, 'check', 0.004, 0.3), ceiling: plaster(hex('#d8ccb4')),
      left: panels(wall, [{ u0: 0.5, u1: 5.5, v0: 0.5, v1: 2.4, m: goods(SNACKS.concat([hex('#f4f4f4'), hex('#1a1a1a')]), hex('#3a2418'), 0.38, 0.24, 'box', 1.3, 19), frame: hex('#2a1810') }]),
      right: panels(wall, [{ u0: 0.5, u1: 5.5, v0: 1.2, v1: 2.5, m: mirror, frame: hex('#8a6a3a') }]),
      back: panels(wall, [{ u0: 0.4, u1: 4.6, v0: 1.0, v1: 2.6, m: goods(SNACKS.concat([hex('#f4f4f4'), hex('#c8c8c8')]), hex('#3a3a3a'), 0.2, 0.06, 'box', 0.9, 37), frame: hex('#c83a2a') }]),
    }, [
      box([-X + 0.3, 0, D - 1.1], [X - 0.3, 1.05, D - 0.6], wood(hex('#4a2a1a'), 0.2, 0.4)),
      box([-X + 0.3, 1.05, D - 1.1], [X - 0.3, 1.08, D - 0.6], flat(hex('#b0b4b8'), 0.8)),
      ...[-1.4, -0.7].flatMap((x) => [box([x - 0.25, 1.08, D - 1.0], [x + 0.25, 1.5, D - 0.8], flat(hex('#d8d4cc'), 0.6))]),
      ...person(0.3, D - 0.3, hex('#3a4a5a'), hex('#2a2a2a'), hex('#d8a080'), hex('#8a8a8a'), 1.72),
      ...person(-0.9, 3.2, hex('#5a4a3a'), hex('#2a2a3a'), hex('#e0b090'), hex('#2a1a10'), 1.8),
      ...L.props,
      box([-2.3, 0, MID_D], [-0.3, 1.2, MID_D + 0.35], (h) => ({ c: h.face === 'front' && h.uv[1] > 0.4 ? goods(BOOKS, hex('#e8e4dc'), 0.4, 0.22, 'book', 1, 41)(h).c : hex('#4a4a4a') }), { front: true }),
    ], L.lights, [0.3, 0.3, 0.3])
  },

  pharmacie: () => {
    const wall = plaster(hex('#f4f6f4'))
    const L = lamps([[-1.2, 3.1, 2.0], [1.2, 3.1, 2.0], [-1.2, 3.1, 4.2], [1.2, 3.1, 4.2]], hex('#f8f8f8'), [0.9, 0.95, 1.0])
    const shelf = (seed: number) => goods(PHARMA, hex('#f0f4f2'), 0.32, 0.11, 'box', 0.85, seed)
    return base({
      floor: tiles(hex('#e8ece8'), hex('#e8ece8'), 0.6, 'plain', 0.003, 0.6), ceiling: plaster(hex('#f8f8f8')),
      left: panels(wall, sideShelves(0.6, 5.6, 0.2, 2.5, shelf(43))), right: panels(wall, sideShelves(0.6, 5.6, 0.2, 2.5, shelf(47))),
      back: lettering(hex('#2a9a4a'), panels(wall, sideShelves(0.3, 4.7, 0.2, 2.4, shelf(53))), 1.4, 3.6, 2.6, 2.9),
    }, [
      box([-1.4, 0, D - 1.6], [1.4, 1.0, D - 1.1], flat(hex('#f4f6f4'), 0.4)),
      box([-1.4, 0.3, D - 1.62], [1.4, 0.38, D - 1.6], glow(hex('#2a9a4a'), [0.1, 0.5, 0.2])),
      ...person(0.5, D - 0.8, hex('#ffffff'), hex('#3a3a4a'), hex('#e0b090'), hex('#3a2a1a'), 1.7),
      ...person(-1.0, 2.6, hex('#8a4a5a'), hex('#2a2a3a'), hex('#d8a080'), hex('#a0a0a0'), 1.62),
      box([-0.4, 0, 3.0], [0.4, 1.5, 3.4], panels(flat(hex('#f0f0f0')), [{ u0: 0.04, u1: 0.76, v0: 0.1, v1: 1.45, m: shelf(59) }])),
      ...L.props,
      box([-2.3, 0, MID_D], [-1.0, 1.3, MID_D + 0.35], panels(flat(hex('#f0f4f2'), 0.3), [{ u0: 0.05, u1: 1.25, v0: 0.1, v1: 1.25, m: shelf(61) }]), { front: true }),
      box([1.2, 0, MID_D], [2.3, 1.1, MID_D + 0.35], panels(flat(hex('#f0f4f2'), 0.3), [{ u0: 0.05, u1: 1.05, v0: 0.1, v1: 1.05, m: shelf(67) }]), { front: true }),
    ], L.lights, [0.34, 0.36, 0.36])
  },

  opticien: () => {
    const wall = plaster(hex('#f2f0ec'))
    const L = lamps([[-1.0, 3.1, 2.2], [1.0, 3.1, 2.2], [0, 3.1, 4.3]], hex('#e8e8e8'), NEUTRAL)
    const frames = (seed: number) => goods([hex('#1a1a1a'), hex('#6a3a2a'), hex('#8a8a8a'), hex('#2a4a8a'), hex('#c8a050')], hex('#e8e4de'), 0.22, 0.24, 'frame', 1, seed)
    return base({
      floor: wood(hex('#c8b498'), 0.2, 0.4), ceiling: plaster(hex('#f8f8f6')),
      left: panels(wall, [{ u0: 0.8, u1: 5.4, v0: 0.9, v1: 2.4, m: frames(71), frame: hex('#d8d0c4') }]),
      right: panels(wall, [{ u0: 0.8, u1: 5.4, v0: 0.9, v1: 2.4, m: frames(73), frame: hex('#d8d0c4') }]),
      back: lettering(hex('#3a3a3a'), panels(wall, [{ u0: 0.6, u1: 4.4, v0: 0.9, v1: 2.3, m: frames(79), frame: hex('#d8d0c4') }]), 1.6, 3.4, 2.55, 2.75),
    }, [
      box([-0.9, 0, 3.6], [0.9, 0.76, 4.3], wood(hex('#e8e0d4'), 0.3, 0.4)),
      box([-0.15, 0.76, 3.9], [0.15, 1.1, 3.95], flat(hex('#f0f0f0'), 0.8)),
      ...person(0.5, 4.6, hex('#e8e8e8'), hex('#2a2a2a'), hex('#e0b090'), hex('#4a3a2a'), 1.3),
      ...person(-0.5, 3.1, hex('#3a5a7a'), hex('#2a2a3a'), hex('#c89070'), hex('#1a1a1a'), 1.3),
      ...L.props,
      box([-2.3, 0, MID_D], [-0.8, 0.9, MID_D + 0.4], flat(hex('#f0ece6'), 0.4), { front: true }),
      box([-2.25, 0.9, MID_D + 0.05], [-0.85, 1.3, MID_D + 0.35], (h) => ({ ...frames(83)({ ...h, uv: [h.uv[0], h.uv[1] * 0.55] }), a: 1 }), { front: true }),
    ], L.lights, [0.34, 0.33, 0.32])
  },

  epicerie: () => {
    const wall = dado(wood(hex('#3a4a3a'), 0.3, 0.3), plaster(hex('#e8dcc4')), 0.9, hex('#a08a5a'))
    const L = lamps([[-1.2, 2.9, 2.2], [1.2, 2.9, 2.2], [0, 2.9, 4.2]], hex('#d8c8a0'))
    return base({
      floor: tiles(hex('#c8b8a0'), hex('#8a3a2a'), 0.2, 'check', 0.003, 0.2), ceiling: plaster(hex('#e8e0d0')),
      left: panels(wall, sideShelves(0.5, 5.6, 0.3, 2.6, goods(BOTTLES.concat(PRODUCE), hex('#c8b898'), 0.36, 0.1, 'jar', 1, 89))),
      right: panels(wall, sideShelves(0.5, 5.6, 0.3, 2.6, goods(BOTTLES, hex('#c8b898'), 0.38, 0.09, 'bottle', 1, 97))),
      back: panels(wall, sideShelves(0.3, 4.7, 0.3, 2.6, goods(SNACKS.concat(PRODUCE), hex('#c8b898'), 0.3, 0.12, 'box', 1, 101))),
    }, [
      box([-0.5, 0, 2.4], [0.5, 1.4, 4.4], panels(wood(hex('#5a4030'), 0.2), [{ u0: 0.05, u1: 1.95, v0: 0.1, v1: 1.35, m: goods(BOTTLES, hex('#8a6a4a'), 0.42, 0.09, 'bottle', 1, 103) }])),
      ...person(1.4, 3.6, hex('#5a6a4a'), hex('#2a2a2a'), hex('#d8a080'), hex('#2a1a10'), 1.7, hex('#e8dcc4')),
      ...L.props,
      // crates of fruit and veg tilted towards the street
      ...[-1.9, -1.1, -0.3, 0.5, 1.3, 2.0].flatMap((x, i) => [
        box([x - 0.38, 0.5, MID_D], [x + 0.38, 0.8, MID_D + 0.45], (h) => ({ c: h.face === 'top' ? scale(PRODUCE[i % PRODUCE.length], 0.75 + 0.4 * Math.abs(Math.sin(h.uv[0] * 40) * Math.sin(h.uv[1] * 40))) : hex('#a07a4a') }), { front: true }),
      ]),
      box([-2.35, 0, MID_D + 0.05], [2.35, 0.5, MID_D + 0.45], wood(hex('#6a4a30'), 0.12), { front: true }),
    ], L.lights, [0.3, 0.28, 0.24])
  },

  fleuriste: () => {
    const wall = plaster(hex('#dfe6dc'))
    const L = lamps([[-1.2, 2.9, 2.2], [1.2, 2.9, 2.2], [0, 2.9, 4.2]], hex('#e0e0d0'))
    // a wall of bunches: leaves below, heads of colour above, in buckets along each shelf
    const blooms = (seed: number) => (h: Parameters<typeof wall>[0]) => {
      const [u, v] = h.uv, row = Math.floor(v / 0.55), fv = v - row * 0.55
      const n1 = fbm(u * 9 + seed, v * 9), n2 = fbm(u * 3.1 + seed * 2, v * 2.7)
      if (fv < 0.03) return { c: hex('#5a4a3a') }
      if (fv < 0.16) return { c: scale(hex('#6a6a66'), 0.8 + 0.3 * Math.sin(u * 18)), gloss: 0.4 }
      const head = fv > 0.3 && n1 > 0.48
      const col = FLOWERS[Math.floor(n2 * 13 + row * 3) % FLOWERS.length]
      return head ? { c: scale(col, 0.7 + 0.5 * n1) } : { c: scale(hex('#3a6a32'), 0.5 + 0.6 * n1) }
    }
    return base({
      floor: tiles(hex('#8a8a84'), hex('#8a8a84'), 0.4, 'plain', 0.004, 0.2), ceiling: plaster(hex('#eef0ea')),
      left: panels(wall, [{ u0: 0.6, u1: 5.4, v0: 0.2, v1: 1.8, m: blooms(107) }]), right: panels(wall, [{ u0: 0.6, u1: 5.4, v0: 0.2, v1: 1.8, m: blooms(109) }]),
      back: panels(wall, [{ u0: 0.3, u1: 4.7, v0: 0.2, v1: 2.2, m: blooms(113) }]),
    }, [
      box([-0.8, 0, 3.8], [0.8, 0.9, 4.4], wood(hex('#6a5a40'), 0.2)),
      ...person(0.2, 4.7, hex('#4a5a3a'), hex('#2a2a2a'), hex('#e0b090'), hex('#6a3a1a'), 1.65, hex('#6a7a5a')),
      ...L.props,
      ...[-1.9, -1.2, -0.5, 0.3, 1.0, 1.8].flatMap((x, i) => [
        cyl([x, 0, MID_D + 0.2], 0.17, 0.4 + 0.15 * (i % 2), flat(hex('#7a7a76'), 0.5), { front: true }),
        group(Array.from({ length: 16 }, (_, j) => {
          const a = j * 2.4, rr = 0.06 + 0.17 * Math.sqrt(j / 16), y = 0.45 + 0.15 * (i % 2) + 0.22 + 0.12 * Math.cos(j)
          const c = j % 4 === 3 ? hex('#3a6a32') : FLOWERS[(i * 2 + (j % 2)) % FLOWERS.length]
          return sph([x + rr * Math.cos(a), y, MID_D + 0.2 + rr * Math.sin(a) * 0.5], 0.075, (h) => ({ c: scale(c, 0.65 + 0.4 * h.n[1]) }))
        }), { front: true }),
      ]),
    ], L.lights, [0.32, 0.34, 0.3])
  },

  librairie: () => {
    const wall = plaster(hex('#e8e0d0'))
    const L = lamps([[-1.2, 2.8, 2.2], [1.2, 2.8, 2.2], [0, 2.8, 4.4]], hex('#d8c098'))
    const books = (seed: number) => goods(BOOKS, hex('#4a3020'), 0.34, 0.035, 'book', 1, seed)
    return base({
      floor: wood(hex('#7a5a3a'), 0.16, 0.3), ceiling: plaster(hex('#e8e0d4')),
      left: panels(wall, sideShelves(0.3, 5.8, 0.1, 3.0, books(127))), right: panels(wall, sideShelves(0.3, 5.8, 0.1, 3.0, books(131))),
      back: panels(wall, sideShelves(0.2, 4.8, 0.1, 3.0, books(137))),
    }, [
      box([-0.9, 0, 2.6], [0.9, 0.8, 3.6], (h) => ({ c: h.face === 'top' ? goods(BOOKS, hex('#5a3a22'), 0.25, 0.2, 'box', 1, 139)(h).c : hex('#5a3a22') })),
      ...person(-1.4, 3.8, hex('#6a5a4a'), hex('#2a2a3a'), hex('#e0b090'), hex('#4a3a2a'), 1.75),
      ...person(1.2, 4.6, hex('#3a3a4a'), hex('#2a2a2a'), hex('#c89070'), hex('#8a8a8a'), 1.68),
      ...L.props,
      box([-2.3, 0, MID_D], [-0.7, 0.75, MID_D + 0.6], (h) => ({ c: h.face === 'top' ? goods(BOOKS, hex('#5a3a22'), 0.25, 0.18, 'box', 1, 149)(h).c : hex('#5a3a22') }), { front: true }),
      box([0.8, 0, MID_D], [2.3, 0.75, MID_D + 0.6], (h) => ({ c: h.face === 'top' ? goods(BOOKS, hex('#5a3a22'), 0.25, 0.18, 'box', 1, 151)(h).c : hex('#5a3a22') }), { front: true }),
    ], L.lights, [0.26, 0.23, 0.2])
  },

  mode: () => {
    const wall = plaster(hex('#ece6dc'))
    const L = lamps([[-1.2, 3.0, 2.4], [1.2, 3.0, 2.4], [0, 3.0, 4.6]], hex('#e8e0d0'), [0.95, 0.9, 0.82])
    const mannequin = (x: number, z: number, c: V3, front = false): Prop[] => [
      cyl([x, 0, z], 0.12, 0.05, flat(hex('#2a2a2a')), { front }), cyl([x, 0.05, z], 0.015, 0.8, flat(hex('#2a2a2a')), { front }),
      box([x - 0.18, 0.85, z - 0.1], [x + 0.18, 1.5, z + 0.1], flat(c), { front }), sph([x, 1.62, z], 0.1, flat(hex('#e8e0d4'), 0.3), { front }),
    ]
    return base({
      floor: tiles(hex('#d8d0c4'), hex('#d8d0c4'), 0.6, 'plain', 0.002, 0.7), ceiling: plaster(hex('#f6f2ec')),
      left: panels(wall, [{ u0: 1.2, u1: 5.0, v0: 0.4, v1: 2.4, m: goods([hex('#1a1a1a'), hex('#c8a080'), hex('#8a2a2a'), hex('#e8e0d0'), hex('#3a4a6a')], hex('#e0d8cc'), 0.6, 0.12, 'book', 1.2, 157) }]),
      right: panels(wall, [{ u0: 1.0, u1: 5.0, v0: 1.2, v1: 2.6, m: mirror, frame: hex('#c8a050') }]),
      back: lettering(hex('#1a1a1a'), wall, 1.7, 3.3, 2.5, 2.7, 163),
    }, [
      box([-0.7, 0, 3.4], [0.7, 0.9, 4.0], flat(hex('#2a2a2a'), 0.6)),
      ...mannequin(-1.0, 4.6, hex('#8a2a2a')), ...mannequin(1.4, 3.2, hex('#e8e0d0')),
      ...person(0.4, 4.6, hex('#1a1a1a'), hex('#1a1a1a'), hex('#e8c0a0'), hex('#1a1a1a'), 1.68),
      ...L.props,
      ...mannequin(-1.5, MID_D + 0.2, hex('#2a2a2a'), true), ...mannequin(1.5, MID_D + 0.2, hex('#c8a070'), true),
      box([-0.6, 0, MID_D], [0.6, 0.35, MID_D + 0.5], flat(hex('#f0ece6'), 0.4), { front: true }),
    ], L.lights, [0.3, 0.29, 0.28])
  },

  // ---- San Francisco
  coffee: () => {
    const wall = (h: Parameters<ReturnType<typeof plaster>>[0]) => h.uv[1] < 1.0 ? tiles(hex('#f4f4f0'), hex('#f4f4f0'), 0.15, 'plain', 0.004, 0.5)({ ...h, uv: [h.uv[0], h.uv[1] * 2] }) : plaster(hex('#2a3a3a'))(h)
    const L = lamps([[-1.3, 2.7, 2.2], [0, 2.7, 3.2], [1.3, 2.7, 2.2]], hex('#2a2a2a'))
    return base({
      floor: wood(hex('#8a6a4a'), 0.1, 0.3), ceiling: (h) => ({ c: grout(h.uv[0], h.uv[1], 0.6, 6, 0.04) ? hex('#3a3a3a') : hex('#5a5048') }),
      left: panels(wall, [{ u0: 1.0, u1: 5.0, v0: 1.2, v1: 2.4, m: plaster(hex('#c87a4a')), frame: hex('#1a1a1a') }]),
      right: panels(wall, [{ u0: 1.0, u1: 4.5, v0: 1.3, v1: 2.2, m: goods([hex('#3a2a1a'), hex('#c8a060'), hex('#e8e0d0'), hex('#2a6a5a')], hex('#e8e0d4'), 0.3, 0.14, 'jar', 1, 167) }]),
      back: panels(wall, [{ u0: 0.6, u1: 4.4, v0: 1.6, v1: 2.6, m: lettering(hex('#f4f0e0'), flat(hex('#1a1a1a')), 0.2, 3.6, 0.6, 0.85, 173), frame: hex('#6a4a2a') }]),
    }, [
      box([-X + 0.3, 0, D - 1.2], [X - 0.3, 1.0, D - 0.7], wood(hex('#c8a070'), 0.12, 0.3)),
      box([0.2, 1.0, D - 1.1], [0.9, 1.45, D - 0.75], flat(hex('#c8c8c8'), 0.9)),
      ...person(-0.7, D - 0.4, hex('#3a3a3a'), hex('#2a2a3a'), hex('#c89070'), hex('#2a1a10'), 1.72, hex('#6a4a2a')),
      ...person(1.0, 3.4, hex('#5a6a8a'), hex('#2a2a3a'), hex('#e0b090'), hex('#c8a060'), 1.66),
      ...L.props,
      box([-X + 0.1, 1.0, MID_D], [X - 0.1, 1.05, MID_D + 0.4], wood(hex('#c8a070'), 0.12, 0.4), { front: true }),
      ...[-1.6, -0.6, 0.6, 1.6].flatMap((x) => [cyl([x, 0, MID_D + 0.1], 0.02, 0.75, flat(hex('#2a2a2a')), { front: true }), cyl([x, 0.75, MID_D + 0.1], 0.17, 0.04, wood(hex('#8a6a4a')), { front: true })]),
      ...person(-1.6, MID_D + 0.35, hex('#4a5a3a'), hex('#2a2a3a'), hex('#d8a080'), hex('#1a1a1a'), 1.32).map((p) => ({ ...p, front: true })),
    ], L.lights, [0.27, 0.25, 0.22])
  },

  diner: () => {
    const wall = dado(tiles(hex('#e8e8e4'), hex('#c83a3a'), 0.15, 'check', 0.003, 0.5), plaster(hex('#f0e8d8')), 1.0, hex('#c0c4c8'))
    const L = lamps([[-1.2, 3.0, 2.0], [1.2, 3.0, 2.0], [-1.2, 3.0, 4.0], [1.2, 3.0, 4.0]], hex('#f0f0f0'), NEUTRAL)
    const booth = (x: number, z: number, front = false): Prop[] => [
      box([x - 0.45, 0, z - 0.35], [x + 0.45, 0.74, z + 0.35], flat(hex('#e8e4dc'), 0.6), { front }),
      ...[-1, 1].map((s) => box([x - 0.5, 0, z + s * 0.6 - 0.15], [x + 0.5, 1.15, z + s * 0.6 + 0.15], (h) => ({ c: h.p[1] > 0.45 && h.p[1] < 0.5 ? hex('#c0c4c8') : hex('#b02a2a'), gloss: 0.6 }), { front })),
    ]
    return base({
      floor: tiles(hex('#f0f0ec'), hex('#1a1a1a'), 0.3, 'check', 0.002, 0.5), ceiling: plaster(hex('#f4f4f0')),
      left: panels(wall, [{ u0: 1.5, u1: 5.0, v0: 1.4, v1: 2.4, m: lettering(hex('#1a1a1a'), flat(hex('#f4f0e0')), 0.2, 3.0, 0.3, 0.6, 179), frame: hex('#c0c4c8') }]),
      right: wall,
      back: panels(wall, [{ u0: 0.4, u1: 4.6, v0: 1.6, v1: 2.6, m: lettering(hex('#c83a3a'), flat(hex('#f4f0e0')), 0.2, 3.8, 0.4, 0.7, 181), frame: hex('#c0c4c8') }]),
    }, [
      box([-X + 0.3, 0, D - 1.4], [X - 0.3, 1.05, D - 0.9], (h) => ({ c: h.p[1] > 0.95 ? hex('#e8e4dc') : hex('#c0c4c8'), gloss: 0.8 })),
      ...[-1.6, -0.8, 0, 0.8, 1.6].flatMap((x) => [cyl([x, 0, D - 1.7], 0.03, 0.7, flat(hex('#c0c4c8'), 0.8)), cyl([x, 0.7, D - 1.7], 0.2, 0.08, flat(hex('#b02a2a'), 0.6))]),
      ...person(0.3, D - 0.5, hex('#f4f4f4'), hex('#2a2a3a'), hex('#c89070'), hex('#1a1a1a'), 1.75, hex('#f4f4f4')),
      ...booth(-1.6, 3.2), ...person(-1.6, 3.85, hex('#4a6a9a'), hex('#2a2a3a'), hex('#e0b090'), hex('#c8a060'), 1.3),
      ...L.props,
      ...booth(1.4, MID_D + 0.6, true),
    ], L.lights, [0.34, 0.33, 0.32])
  },

  taqueria: () => {
    const wall = dado(tiles(hex('#2a7a8a'), hex('#e8c040'), 0.15, 'check', 0.003, 0.5), plaster(hex('#e8783a')), 1.1, hex('#e8e0d0'))
    const L = lamps([[-1.3, 2.9, 2.3], [1.3, 2.9, 2.3], [0, 2.9, 4.3]], hex('#e8c040'))
    return base({
      floor: tiles(hex('#b85a3a'), hex('#b85a3a'), 0.3, 'plain', 0.006, 0.3), ceiling: plaster(hex('#f0e0c0')),
      left: panels(wall, [{ u0: 1.0, u1: 5.0, v0: 1.4, v1: 2.6, m: (h) => ({ c: [hex('#e83a5a'), hex('#3aa04a'), hex('#e8c040'), hex('#2a7ac8')][Math.floor(h.uv[0] * 3) % 4] }) }]),
      right: wall,
      back: panels(wall, [{ u0: 0.3, u1: 4.7, v0: 1.7, v1: 2.8, m: lettering(hex('#1a1a1a'), flat(hex('#f4f0d8')), 0.15, 4.2, 0.2, 0.5, 191), frame: hex('#2a2a2a') }]),
    }, [
      box([-X + 0.3, 0, D - 1.5], [X - 0.3, 1.1, D - 0.9], flat(hex('#c0c4c8'), 0.8)),
      ...trayOf(-1.8, 1.8, 1.1, D - 1.45, D - 0.95, 0.07, [hex('#c83a2a'), hex('#3aa04a'), hex('#f0e0c0'), hex('#6a3a2a'), hex('#e8c040')], 193),
      ...person(-0.4, D - 0.5, hex('#2a2a2a'), hex('#2a2a3a'), hex('#b07a50'), hex('#0a0a0a'), 1.7, hex('#f4f4f4')),
      ...person(0.9, 3.6, hex('#8a3a2a'), hex('#2a3a5a'), hex('#c89070'), hex('#1a1a1a'), 1.75),
      ...dining([[-1.5, 2.6]], hex('#e8e0d0'), hex('#c83a2a')),
      ...L.props,
      ...bistroSet(1.3, MID_D + 0.2, hex('#e8c040'), hex('#c83a2a'), true),
    ], L.lights, [0.3, 0.27, 0.22])
  },
})


Object.assign(ROOMS, {
  laundromat: () => {
    const wall = plaster(hex('#e4ecf0'))
    const L = lamps([[-1.2, 3.2, 2.0], [1.2, 3.2, 2.0], [-1.2, 3.2, 4.2], [1.2, 3.2, 4.2]], hex('#f4f4f4'), [0.85, 0.95, 1.0])
    const washer = (x: number, z: number, side: 1 | -1, stack = false): Prop[] => {
      const m = (h: Parameters<ReturnType<typeof flat>>[0]) => {
        const lx = h.p[2] - z, ly = h.p[1] - (stack && h.p[1] > 0.95 ? 1.4 : 0.5)
        const door = Math.hypot(lx, ly) < 0.22
        return h.face === (side > 0 ? 'right' : 'left') && door ? { c: Math.hypot(lx, ly) > 0.18 ? hex('#a0a4a8') : hex('#3a4a5a'), gloss: 1 } : { c: hex('#eef0f0'), gloss: 0.5 }
      }
      return [box([x - 0.35, 0, z - 0.33], [x + 0.35, stack ? 1.85 : 0.95, z + 0.33], m)]
    }
    return base({
      floor: tiles(hex('#c8ccc8'), hex('#5a6a7a'), 0.3, 'check', 0.003, 0.4), ceiling: plaster(hex('#f0f4f4')),
      left: wall, right: wall, back: lettering(hex('#2a5a9a'), wall, 1.2, 3.8, 2.6, 2.9, 199),
    }, [
      ...[1.6, 2.3, 3.0, 3.7, 4.4, 5.1].flatMap((z) => washer(-X + 0.38, z, 1, true)),
      ...[2.3, 3.0, 3.7, 4.4, 5.1].flatMap((z) => washer(X - 0.38, z, -1)),
      box([-0.6, 0, 3.0], [0.6, 0.85, 4.0], flat(hex('#c8ccd0'), 0.6)),
      ...person(0.3, 4.4, hex('#8a3a4a'), hex('#2a3a5a'), hex('#c89070'), hex('#1a1a1a'), 1.68),
      ...L.props,
      ...[-1.5, -0.9, -0.3].flatMap((x) => [box([x - 0.25, 0.42, MID_D], [x + 0.25, 0.47, MID_D + 0.45], flat(hex('#e8c040'), 0.4), { front: true }), box([x - 0.03, 0, MID_D + 0.2], [x + 0.03, 0.42, MID_D + 0.26], flat(hex('#8a8a8a')), { front: true })]),
    ], L.lights, [0.36, 0.38, 0.4])
  },
  corner: () => {
    const wall = plaster(hex('#f0f0ea'))
    const L = lamps([[-1.2, 3.25, 2.0], [1.2, 3.25, 2.0], [0, 3.25, 4.2]], hex('#f8f8f8'), [0.9, 1.0, 0.95])
    return base({
      floor: tiles(hex('#d8d8d0'), hex('#b8b8b0'), 0.3, 'check', 0.002, 0.4), ceiling: plaster(hex('#f4f4f0')),
      left: panels(wall, [{ u0: 0.4, u1: 5.8, v0: 0.1, v1: 2.2, m: (h) => ({ ...goods(BOTTLES.concat(SNACKS), hex('#202428'), 0.42, 0.08, 'bottle', 1, 211)(h), e: [0.05, 0.06, 0.06] }), frame: hex('#c0c4c8') }]),
      right: panels(wall, sideShelves(0.4, 5.8, 0.1, 2.2, goods(SNACKS, hex('#e8e8e0'), 0.32, 0.13, 'box', 1, 223))),
      back: panels(wall, sideShelves(0.3, 4.7, 0.1, 2.3, goods(SNACKS.concat(BOTTLES), hex('#e8e8e0'), 0.3, 0.1, 'box', 1, 227))),
    }, [
      box([-0.5, 0, 2.2], [0.5, 1.4, 4.6], panels(flat(hex('#e8e8e0')), [{ u0: 0.05, u1: 2.35, v0: 0.05, v1: 1.35, m: goods(SNACKS, hex('#e0e0d8'), 0.33, 0.12, 'box', 1, 229) }])),
      ...person(1.6, 3.4, hex('#2a2a3a'), hex('#2a2a3a'), hex('#b07a50'), hex('#0a0a0a'), 1.74),
      ...L.props,
      box([1.0, 0, MID_D], [2.35, 1.0, MID_D + 0.6], (h) => ({ c: h.face === 'top' ? goods(SNACKS, hex('#e0e0d8'), 0.2, 0.1, 'box', 1, 233)(h).c : hex('#3a3a3a') }), { front: true }),
      box([1.6, 1.0, MID_D + 0.3], [2.1, 1.35, MID_D + 0.55], flat(hex('#1a1a1a'), 0.6), { front: true }),
    ], L.lights, [0.36, 0.37, 0.36])
  },
})

Object.assign(ROOMS, {
  bar: () => {
    const wall = dado(wood(hex('#2a1a12'), 0.25, 0.4), plaster(hex('#3a2a2a')), 1.1, hex('#8a6a3a'))
    const L = lamps([[-1.4, 2.6, 2.6], [0, 2.6, 2.6], [1.4, 2.6, 2.6], [0, 2.8, 5.0]], hex('#c88a3a'), [1.0, 0.7, 0.42])
    return base({
      floor: wood(hex('#4a3020'), 0.14, 0.4), ceiling: plaster(hex('#2a201c')),
      left: panels(wall, [{ u0: 1.2, u1: 4.8, v0: 1.3, v1: 2.4, m: mirror, frame: hex('#8a6a3a') }]),
      right: panels(wall, [{ u0: 1.0, u1: 2.6, v0: 1.3, v1: 2.3, m: glow(hex('#c83a3a'), [0.5, 0.08, 0.06]), frame: hex('#1a1a1a') }]),
      back: panels(wall, [{ u0: 0.3, u1: 4.7, v0: 1.0, v1: 2.8, m: (h) => ({ ...backBar(hex('#5a4a3a'))(h), e: [0.04, 0.03, 0.02] }), frame: hex('#1a1210') }]),
    }, [
      box([-X + 0.3, 0, D - 1.3], [X - 0.3, 1.05, D - 0.8], wood(hex('#3a2418'), 0.2, 0.4)),
      ...person(0.4, D - 0.5, hex('#1a1a1a'), hex('#1a1a1a'), hex('#d8a080'), hex('#2a1a10'), 1.78),
      ...person(-1.2, 3.2, hex('#5a6a4a'), hex('#2a2a3a'), hex('#c89070'), hex('#1a1a1a'), 1.76),
      ...person(-0.6, 3.4, hex('#8a2a3a'), hex('#2a2a2a'), hex('#e0b090'), hex('#6a3a1a'), 1.64),
      ...L.props,
      ...bar(-2.35, 2.35, hex('#3a2418'), hex('#b0b4b8')),
    ], L.lights, [0.16, 0.13, 0.11])
  },
})

/** an abstract canvas, seeded: colour fields, a few strokes, never two alike */
function painting(seed: number): Room['shell']['floor'] {
  const pal = [hex('#c83a2a'), hex('#2a4a8a'), hex('#e8c040'), hex('#1a1a1a'), hex('#e8e0d0'), hex('#3a7a5a'), hex('#e87a5a'), hex('#6a3a7a'), hex('#8ab0c8')]
  const k = Math.floor(hash2(seed, 1) * 3)
  return (h) => {
    const [u, v] = h.uv
    const a = pal[Math.floor(hash2(seed, 2) * pal.length)], b = pal[Math.floor(hash2(seed, 3) * pal.length)], c = pal[Math.floor(hash2(seed, 4) * pal.length)]
    const n = fbm(u * 3 + seed, v * 3)
    const col = k === 0 ? (v > 0.4 + 0.2 * n ? a : u > 0.5 ? b : c)                    // fields
      : k === 1 ? (Math.abs(Math.sin(u * 9 + n * 6 + seed)) < 0.25 ? c : n > 0.55 ? a : b) // strokes
      : (Math.hypot(u - 0.4 - 0.2 * hash2(seed, 5), v - 0.5) < 0.25 ? a : n > 0.5 ? b : c) // a circle on a ground
    return { c: scale(col, 0.85 + 0.25 * fbm(u * 20, v * 20)), gloss: 0.15 }
  }
}
/** framed pictures hung on a wall at eye height, spaced along it */
function hang(base: Room['shell']['floor'], u0: number, u1: number, n: number, seed: number, frame: V3 = hex('#1a1a1a'), v0 = 1.15, big = false) {
  const step = (u1 - u0) / n
  return panels(base, Array.from({ length: n }, (_, i) => {
    const w = step * (big ? 0.8 : 0.55 + 0.25 * hash2(seed, i)), hgt = big ? 1.5 : 0.6 + 0.6 * hash2(i, seed)
    const c = u0 + step * (i + 0.5)
    return { u0: c - w / 2, u1: c + w / 2, v0, v1: v0 + hgt, m: painting(seed * 13 + i), frame }
  }))
}
/** a track of spots along the ceiling, aimed at the walls */
function spots(list: [number, number][], c: V3 = [1.1, 1.05, 0.95]): { props: Prop[]; lights: Room['lights'] } {
  return {
    props: list.map(([x, z]) => cyl([x, ROOM_H - 0.18, z], 0.05, 0.12, flat(hex('#1a1a1a'), 0.5), { noShadow: true })),
    lights: list.map(([x, z]) => ({ p: [x * 1.25, ROOM_H - 0.3, z] as V3, c, r: 2.6 })),
  }
}

Object.assign(ROOMS, {
  galerie: () => {
    const wall = plaster(hex('#f6f5f2'))
    const S = spots([[-1.6, 1.8], [1.6, 1.8], [-1.6, 3.6], [1.6, 3.6], [0, 4.8]])
    return base({
      floor: (h) => ({ c: scale(hex('#a8a49c'), 0.85 + 0.2 * fbm(h.uv[0] * 1.5, h.uv[1] * 1.5)), gloss: 0.7 }), ceiling: plaster(hex('#f8f8f6')),
      left: hang(wall, 0.8, 5.6, 3, 241), right: hang(wall, 0.8, 5.6, 3, 251), back: hang(wall, 0.6, 4.4, 1, 257, hex('#e8e4dc'), 0.9, true),
    }, [
      ...person(-0.6, 3.4, hex('#1a1a1a'), hex('#1a1a1a'), hex('#e0b090'), hex('#8a8a8a'), 1.7),
      ...person(1.0, 4.4, hex('#c8a070'), hex('#3a3a4a'), hex('#c89070'), hex('#2a1a10'), 1.66),
      ...S.props,
      // a plinth with a sculpture, in the window
      box([-1.9, 0, MID_D], [-1.3, 0.95, MID_D + 0.6], flat(hex('#f4f2ee'), 0.2), { front: true }),
      sph([-1.6, 1.2, MID_D + 0.3], 0.24, (h) => ({ c: scale(hex('#b87a3a'), 0.55 + 0.5 * h.n[1]), gloss: 0.9 }), { front: true }),
      cyl([-1.6, 0.95, MID_D + 0.3], 0.05, 0.1, flat(hex('#8a5a2a'), 0.9), { front: true }),
      box([0.9, 0.2, MID_D + 0.3], [2.0, 1.6, MID_D + 0.34], painting(263), { front: true }),
      box([1.4, 0, MID_D + 0.34], [1.5, 0.2, MID_D + 0.6], flat(hex('#3a3a3a')), { front: true }),
    ], S.lights, [0.42, 0.42, 0.41], [0.3, 0.32, 0.34])
  },
  gallery: () => {
    const brick: Room['shell']['floor'] = (h) => {
      const row = Math.floor(h.uv[1] / 0.075), off = row % 2 ? 0.11 : 0
      return grout(h.uv[0] + off, h.uv[1], 0.22, 0.075, 0.012) ? { c: hex('#9a9088') } : { c: scale(hex('#8a4a36'), 0.8 + 0.35 * hash2(Math.floor((h.uv[0] + off) / 0.22), row)) }
    }
    const S = spots([[-1.5, 2.0], [1.5, 2.0], [-1.5, 4.0], [1.5, 4.0]])
    return base({
      floor: (h) => ({ c: scale(hex('#7a7670'), 0.8 + 0.3 * fbm(h.uv[0], h.uv[1] * 2)), gloss: 0.5 }),
      ceiling: (h) => ({ c: grout(h.uv[0], h.uv[1], 5, 1.2, 0.12) ? hex('#2a2a2a') : hex('#e8e8e4') }),
      left: hang(brick, 0.8, 5.6, 2, 271, hex('#f4f4f4'), 0.9, true), right: hang(plaster(hex('#f4f4f2')), 0.8, 5.6, 4, 277),
      back: hang(plaster(hex('#f4f4f2')), 0.8, 4.2, 2, 281, hex('#1a1a1a'), 1.0),
    }, [
      box([-0.5, 0, 3.4], [0.5, 0.9, 4.0], flat(hex('#f4f4f2'))),
      ...person(0.4, 2.8, hex('#2a2a3a'), hex('#4a5a7a'), hex('#c89070'), hex('#1a1a1a'), 1.75),
      ...S.props,
      box([-2.0, 0.1, MID_D + 0.3], [-0.6, 1.9, MID_D + 0.34], painting(283), { front: true }),
      box([-1.4, 0, MID_D + 0.34], [-1.2, 0.1, MID_D + 0.6], flat(hex('#3a3a3a')), { front: true }),
    ], S.lights, [0.38, 0.37, 0.36])
  },

  'cafe-zinc': () => {
    // a café-tabac: the zinc across the front, mirrors, a red banquette, the brown of a century of smoke
    const wall = dado(wood(hex('#4a2a18'), 0.3, 0.4), plaster(hex('#c8a46a')), 1.2, hex('#a07a3a'))
    const L = lamps([[-1.5, 2.8, 2.2], [0, 2.8, 2.2], [1.5, 2.8, 2.2], [0, 2.9, 4.6]], hex('#e8c890'))
    return base({
      floor: tiles(hex('#e8e0d0'), hex('#2a4a3a'), 0.1, 'hex', 0.002, 0.3), ceiling: plaster(hex('#c8b088')),
      left: panels(wall, [{ u0: 0.6, u1: 5.6, v0: 1.3, v1: 2.6, m: mirror, frame: hex('#a07a3a') }]),
      right: panels(wall, [{ u0: 0.6, u1: 5.6, v0: 1.3, v1: 2.6, m: mirror, frame: hex('#a07a3a') }]),
      back: panels(wall, [{ u0: 0.4, u1: 4.6, v0: 1.1, v1: 2.7, m: backBar(hex('#6a5a40')), frame: hex('#3a2418') }]),
    }, [
      box([-X + 0.05, 0, 2.0], [-X + 0.55, 0.45, 5.6], flat(hex('#8a2a22'), 0.4)),
      box([-X + 0.05, 0.45, 2.0], [-X + 0.2, 1.1, 5.6], flat(hex('#8a2a22'), 0.4)),
      ...dining([[-1.3, 2.8], [-1.3, 4.2], [0.8, 3.5]], hex('#d8d0c0'), hex('#3a3a3a')),
      ...person(-1.6, 2.8, hex('#3a3a3a'), hex('#2a2a2a'), hex('#d8a080'), hex('#8a8a8a'), 1.3),
      ...person(0.3, D - 0.4, hex('#f4f2ee'), hex('#1a1a1a'), hex('#e0b090'), hex('#1a1a1a'), 1.75, hex('#1a1a1a')),
      ...person(1.2, 4.6, hex('#5a4a6a'), hex('#2a2a3a'), hex('#c89070'), hex('#3a2a1a'), 1.7),
      ...L.props,
      ...bar(-0.6, 2.35, hex('#4a2a18'), hex('#a8acb0')),
    ], L.lights, [0.24, 0.2, 0.16])
  },
  'salon-the': () => {
    const wall = plaster(hex('#e6d4dc'))
    const chandelier = pendant(0, 2.6, 3.0, hex('#f0e0b0'), [1.0, 0.9, 0.75], 0.3)
    const L = lamps([[-1.6, 2.9, 2.0], [1.6, 2.9, 2.0]], hex('#f4f0e8'))
    const marble: Room['shell']['floor'] = (h) => ({ c: scale(hex('#f2eeea'), 0.9 + 0.1 * Math.abs(Math.sin((h.uv[0] + 3 * fbm(h.uv[0] * 2, h.uv[1] * 2)) * 8))), gloss: 0.8 })
    const stand = (x: number, z: number, front = false): Prop[] => [
      cyl([x, 0.76, z], 0.015, 0.35, flat(hex('#c8a050'), 0.8), { front }),
      ...[0.82, 0.96, 1.08].map((y, i) => cyl([x, y, z], 0.16 - i * 0.04, 0.01, flat(hex('#f8f8f8'), 0.6), { front })),
      ...trayOf(x - 0.12, x + 0.12, 0.83, z - 0.06, z + 0.06, 0.035, [hex('#e8a0b0'), hex('#a0d0b0'), hex('#f0e0a0'), hex('#c8a0d8')], Math.round(x * 10 + z), front),
    ]
    return base({
      floor: tiles(hex('#f0ece6'), hex('#3a3a3a'), 0.3, 'check', 0.002, 0.6), ceiling: plaster(hex('#f8f2ee')),
      left: panels(wall, [{ u0: 1.0, u1: 5.0, v0: 1.2, v1: 2.6, m: mirror, frame: hex('#c8a050') }]),
      right: hang(wall, 1.0, 5.4, 3, 293, hex('#c8a050'), 1.4),
      back: panels(wall, [{ u0: 0.8, u1: 4.2, v0: 0.9, v1: 2.3, m: goods([hex('#e8a0b0'), hex('#a0d0b0'), hex('#f0e0a0'), hex('#c8a0d8'), hex('#f4f0e8')], hex('#f4ece8'), 0.35, 0.12, 'jar', 0.8, 297), frame: hex('#c8a050') }]),
    }, [
      ...[[-1.4, 2.4], [1.3, 2.6], [-1.3, 4.2], [1.2, 4.4]].flatMap(([x, z]) => [
        cyl([x, 0.74, z], 0.34, 0.03, marble), cyl([x, 0, z], 0.03, 0.74, flat(hex('#c8a050'), 0.8)),
        ...[-1, 1].map((sx) => box([x + sx * 0.55 - 0.2, 0, z - 0.2], [x + sx * 0.55 + 0.2, 0.92, z + 0.2], (h) => ({ c: h.p[1] > 0.42 && h.p[1] < 0.5 ? hex('#a8c8b8') : hex('#e8e0d4'), gloss: 0.4 }))),
      ]),
      ...stand(-1.4, 2.4), ...stand(1.2, 4.4),
      ...person(1.3, 3.1, hex('#d8b8c8'), hex('#3a3a4a'), hex('#e0b090'), hex('#8a6a4a'), 1.3),
      ...person(-1.4, 2.95, hex('#4a5a7a'), hex('#2a2a2a'), hex('#c89070'), hex('#c8c8c8'), 1.3),
      ...chandelier.props, ...L.props,
      ...displayCounter(-0.6, 2.35, hex('#e8d8d8'), [hex('#e8a0b0'), hex('#a0d0b0'), hex('#f0d080'), hex('#c8a0d8'), hex('#f4f0e8')], 301, 1.0),
    ], [chandelier.light, ...L.lights], [0.36, 0.33, 0.34])
  },

  'coffee-mod': () => {
    const wall = plaster(hex('#f2f0ec'))
    const L = lamps([[-1.0, 2.5, 2.4], [0.2, 2.5, 2.4], [1.4, 2.5, 2.4]], hex('#e8e8e4'), NEUTRAL)
    const plant = (x: number, z: number, front = false): Prop[] => [
      cyl([x, 0, z], 0.18, 0.4, flat(hex('#e8e4dc'), 0.4), { front }),
      group(Array.from({ length: 10 }, (_, j) => sph([x + 0.2 * Math.cos(j * 2.4), 0.75 + 0.09 * j, z + 0.1 * Math.sin(j * 2.4)], 0.14, (h) => ({ c: scale(hex('#3a7a3a'), 0.55 + 0.5 * h.n[1]) }))), { front }),
    ]
    return base({
      floor: (h) => ({ c: scale(hex('#b8b4ac'), 0.85 + 0.2 * fbm(h.uv[0], h.uv[1])), gloss: 0.5 }), ceiling: plaster(hex('#f6f6f4')),
      left: panels(wall, [{ u0: 0.8, u1: 5.4, v0: 1.5, v1: 2.2, m: goods([hex('#3a2a1a'), hex('#e8e0d0'), hex('#c87a4a'), hex('#5a8a7a')], hex('#d8c8a8'), 0.35, 0.14, 'box', 0.8, 307) }]),
      right: hang(wall, 1.0, 5.0, 2, 311, hex('#d8c8a8')),
      back: panels(tiles(hex('#f4f4f2'), hex('#f4f4f2'), 0.1, 'plain', 0.004, 0.6), [{ u0: 1.5, u1: 3.5, v0: 1.9, v1: 2.3, m: glow(hex('#f4f4f4'), [0.9, 0.45, 0.6]) }]),
    }, [
      box([-X + 0.3, 0, D - 1.2], [X - 0.3, 1.0, D - 0.7], wood(hex('#d8c098'), 0.1, 0.3)),
      box([-0.6, 1.0, D - 1.1], [0.1, 1.42, D - 0.8], flat(hex('#e8e8e8'), 0.9)),
      ...person(0.7, D - 0.4, hex('#e8e4dc'), hex('#2a2a3a'), hex('#c89070'), hex('#1a1a1a'), 1.72, hex('#3a3a3a')),
      ...person(-1.2, 3.2, hex('#c8784a'), hex('#2a3a5a'), hex('#e0b090'), hex('#3a2a1a'), 1.68),
      ...plant(1.9, 4.2), ...L.props,
      box([-2.35, 0.72, MID_D], [0.6, 0.76, MID_D + 0.45], wood(hex('#d8c098'), 0.1, 0.4), { front: true }),
      box([-2.3, 0, MID_D + 0.38], [0.55, 0.72, MID_D + 0.45], flat(hex('#e8e4dc'), 0.2), { front: true }),
      ...person(-1.3, MID_D + 0.1, hex('#5a6a8a'), hex('#2a2a2a'), hex('#c89070'), hex('#1a1a1a'), 1.3).map((p) => ({ ...p, front: true })),
      ...plant(1.6, MID_D + 0.25, true),
    ], L.lights, [0.36, 0.35, 0.34])
  },
  smoke: () => {
    const wall = plaster(hex('#1e1c22'))
    const L = lamps([[-1.2, 3.1, 2.4], [1.2, 3.1, 2.4]], hex('#2a2a2a'), [0.8, 0.8, 0.9])
    const neon = (c: V3): Room['shell']['floor'] => (h) => ({ c, e: scale(c, 1.6) })
    return base({
      floor: tiles(hex('#2a2a2e'), hex('#2a2a2e'), 0.5, 'plain', 0.004, 0.5), ceiling: plaster(hex('#1a1a1e')),
      left: panels(wall, [{ u0: 0.6, u1: 5.6, v0: 0.3, v1: 2.2, m: (h) => ({ ...goods(SNACKS.concat(BOTTLES), hex('#18181c'), 0.36, 0.09, 'bottle', 1, 317)(h), e: [0.03, 0.03, 0.05] }), frame: hex('#6a3ac8') }]),
      right: panels(wall, [{ u0: 0.6, u1: 5.6, v0: 0.3, v1: 2.2, m: goods(SNACKS, hex('#18181c'), 0.3, 0.12, 'box', 0.9, 331), frame: hex('#2ac8c8') }, { u0: 1.0, u1: 3.0, v0: 2.5, v1: 2.6, m: neon(hex('#2ac8c8')) }]),
      back: panels(wall, [{ u0: 0.4, u1: 4.6, v0: 1.0, v1: 2.4, m: goods(SNACKS, hex('#202024'), 0.2, 0.06, 'box', 0.9, 337), frame: hex('#3a3a3a') }, { u0: 1.2, u1: 3.8, v0: 2.6, v1: 2.75, m: neon(hex('#e83ac8')) }]),
    }, [
      box([-X + 0.3, 0, D - 1.2], [X - 0.3, 1.0, D - 0.7], (h) => ({ c: h.face === 'front' && h.p[1] > 0.3 ? hex('#a8c8c8') : hex('#2a2a2e'), a: h.face === 'front' && h.p[1] > 0.3 ? 0.5 : 1, gloss: 0.8, e: h.face === 'front' && h.p[1] > 0.3 ? [0.1, 0.12, 0.14] : undefined })),
      ...person(-0.3, D - 0.4, hex('#2a2a2a'), hex('#2a2a3a'), hex('#b07a50'), hex('#0a0a0a'), 1.76),
      ...L.props,
      box([-2.35, 0, MID_D], [-0.4, 1.0, MID_D + 0.5], () => ({ c: hex('#a8c0c8'), a: 0.35, gloss: 1, e: [0.05, 0.08, 0.1] }), { front: true, noShadow: true }),
      ...trayOf(-2.25, -0.5, 0.5, MID_D + 0.05, MID_D + 0.45, 0.05, [hex('#e83ac8'), hex('#2ac8c8'), hex('#e8c040'), hex('#f4f4f4'), hex('#3aa04a')], 341, true),
    ], [...L.lights, { p: [0, 2.5, D - 0.3], c: [0.6, 0.25, 0.6], r: 2.0 }, { p: [X - 0.4, 2.4, 3], c: [0.15, 0.5, 0.5], r: 2.0 }], [0.12, 0.11, 0.14], [0.2, 0.21, 0.24])
  },
  optician: () => {
    // SF's: brighter and plainer than the Paris opticien, a long white wall of frames
    const r = ROOMS.opticien()
    return { ...r, shell: { ...r.shell, floor: (h: Hit) => ({ c: scale(hex('#d8d4cc'), 0.9 + 0.1 * fbm(h.uv[0], h.uv[1])), gloss: 0.6 }), back: plaster(hex('#f4f4f2')) }, ambient: [0.4, 0.4, 0.4] }
  },
})

Object.assign(ROOMS, {
  // a Paris coffee shop (third wave): the SF counter and its pale wood on cement tiles, a chalk menu
  'coffee-shop': () => {
    const r = ROOMS['coffee-mod']()
    const wall = plaster(hex('#e8e2d6'))
    return { ...r, shell: { ...r.shell, floor: tiles(hex('#ece6dc'), hex('#3a4a4a'), 0.2, 'cement', 0.002, 0.3), left: panels(wall, [{ u0: 1.0, u1: 3.4, v0: 1.4, v1: 2.4, m: lettering(hex('#e8e8e0'), flat(hex('#1e2220')), 1.1, 3.3, 1.5, 2.3, 331), frame: hex('#8a6a4a') }]) } }
  },

  // a caviste: wooden racks of bottles floor to ceiling, crates and a barrel in the middle
  caviste: () => {
    const wall = plaster(hex('#e4d8c4'))
    const rack = (seed: number) => goods(BOTTLES, hex('#4a3420'), 0.3, 0.075, 'bottle', 0.95, seed)
    const L = lamps([[-1.0, 3.0, 2.3], [1.0, 3.0, 2.3], [0, 3.0, 4.4]], hex('#2a2a2a'))
    return base({
      floor: tiles(hex('#b8704a'), hex('#a8603a'), 0.3, 'hex', 0.004, 0.2), ceiling: plaster(hex('#efe6d6')),
      left: panels(wall, [{ u0: 0.6, u1: 5.8, v0: 0.05, v1: 2.6, m: rack(341), frame: hex('#5a3a22') }]),
      right: panels(wall, [{ u0: 0.6, u1: 5.8, v0: 0.05, v1: 2.6, m: rack(347), frame: hex('#5a3a22') }]),
      back: panels(wall, [{ u0: 0.4, u1: 4.6, v0: 0.9, v1: 2.6, m: rack(349), frame: hex('#5a3a22') }]),
    }, [
      cyl([0, 0, 3.2], 0.36, 0.95, (h) => ({ c: scale(hex('#7a5232'), Math.abs(h.p[1] - 0.2) < 0.03 || Math.abs(h.p[1] - 0.75) < 0.03 ? 0.35 : 0.9 + 0.1 * Math.sin(h.uv[0] * 40)) })),
      ...[-0.12, 0.05, 0.18].map((dx, i) => cyl([dx, 0.95, 3.2 + (i - 1) * 0.08], 0.04, 0.32, flat(BOTTLES[i * 2], 0.7))),
      box([-0.8, 0, D - 1.2], [0.8, 0.95, D - 0.6], wood(hex('#6a4a2a'), 0.16, 0.3)),
      ...person(0.3, D - 0.3, hex('#e8e0d0'), hex('#2a2a2a'), hex('#d8a888'), hex('#4a3a2a'), 1.76, hex('#3a2a1a')),
      ...person(-1.2, 3.6, hex('#2a3a4a'), hex('#4a4a4a'), hex('#c89070'), hex('#9a9a9a'), 1.7),
      ...L.props,
      // wine crates by the window (front layer)
      ...[[-2.2, 0], [-1.5, 0], [-1.85, 0.32]].map(([x, y]) => box([x, y, MID_D + 0.05], [x + 0.65, y + 0.32, MID_D + 0.5], (h) => (h.n[2] < -0.5 && h.p[1] > y + 0.05 ? { c: hex('#1a1410') } : { c: scale(hex('#c8a070'), 0.9 + 0.1 * Math.sin(h.uv[0] * 60)) }), { front: true })),
      ...[0, 1, 2, 3].map((i) => cyl([-1.75 + i * 0.12, 0.64, MID_D + 0.25], 0.035, 0.3, flat(BOTTLES[i], 0.7), { front: true })),
    ], L.lights, [0.33, 0.3, 0.27])
  },

  // an SF liquor store: tube light, glowing glass-door coolers down the right, bottles to the ceiling behind the counter
  liquor: () => {
    const wall = plaster(hex('#e8eae4'))
    const L = lamps([[-1.2, 3.3, 2.0], [1.2, 3.3, 2.0], [0, 3.3, 4.3]], hex('#f8f8f8'), [0.9, 1.0, 0.97])
    const cooler: Room['shell']['floor'] = (h) => {
      const g = goods(SNACKS.concat(BOTTLES), hex('#e8f0f4'), 0.34, 0.07, 'bottle', 1, 361)(h)
      const mullion = (h.uv[0] % 0.8) < 0.04
      return mullion ? { c: hex('#2a2a2a'), gloss: 0.6 } : { c: g.c, e: scale([0.75, 0.85, 0.9], 0.35), gloss: 0.9 }
    }
    return base({
      floor: tiles(hex('#d8d4cc'), hex('#c8c4bc'), 0.3, 'check', 0.002, 0.5), ceiling: plaster(hex('#f4f4f0')),
      left: panels(wall, sideShelves(0.6, 5.8, 0.1, 2.3, goods(BOTTLES, hex('#f0f0ea'), 0.34, 0.08, 'bottle', 1, 367))),
      right: panels(wall, [{ u0: 0.4, u1: 5.6, v0: 0.05, v1: 2.25, m: cooler, frame: hex('#2a2a2a') }]),
      back: panels(wall, [{ u0: 0.3, u1: 4.7, v0: 1.0, v1: 2.9, m: goods(BOTTLES.concat([hex('#c8a040'), hex('#e8e0c8')]), hex('#2a2620'), 0.32, 0.07, 'bottle', 1, 371), frame: hex('#3a3a3a') }, { u0: 1.6, u1: 3.4, v0: 2.95, v1: 3.2, m: glow(hex('#c83a2a'), [0.9, 0.2, 0.15]) }]),
    }, [
      box([-X + 0.4, 0, D - 1.3], [X - 0.6, 1.05, D - 0.8], (h) => ({ c: h.face === 'top' ? hex('#d8d4cc') : hex('#3a3a40'), gloss: 0.4 })),
      box([-0.5, 1.05, D - 1.2], [-0.1, 1.4, D - 0.9], flat(hex('#1a1a1a'), 0.6)),
      ...person(0.2, D - 0.45, hex('#3a4a3a'), hex('#2a2a3a'), hex('#b07a50'), hex('#0a0a0a'), 1.74),
      box([-0.4, 0, 2.4], [0.4, 1.3, 4.4], panels(flat(hex('#e8e8e0')), [{ u0: 0.05, u1: 1.95, v0: 0.05, v1: 1.25, m: goods(SNACKS, hex('#e0e0d8'), 0.3, 0.11, 'box', 1, 373) }])),
      ...L.props,
      // a stack of beer cases by the window (front layer)
      ...[[-2.3, 0], [-2.3, 0.3], [-1.75, 0]].map(([x, y], i) => box([x, y, MID_D], [x + 0.52, y + 0.3, MID_D + 0.38], flat([hex('#c83a2a'), hex('#2a5aa8'), hex('#e8c030')][i], 0.3), { front: true })),
    ], L.lights, [0.38, 0.39, 0.38])
  },
})

Object.assign(ROOMS, {
  // an open-plan office: carpet tiles, a grid ceiling of panel lights, two rows of desks with glowing screens, a whiteboard
  office: () => {
    const wall = plaster(hex('#e8e8e4'))
    const ceiling: Room['shell']['floor'] = (h) => {
      const u = h.uv[0] % 1.2, v = h.uv[1] % 1.2
      const panel = u > 0.3 && u < 0.9 && v > 0.3 && v < 0.9 && Math.floor(h.uv[1] / 1.2) % 2 === 0
      return panel ? { c: hex('#f4f6f8'), e: [1.0, 1.05, 1.1] } : { c: grout(h.uv[0], h.uv[1], 0.6, 0.6, 0.01) ? hex('#b8b8b4') : hex('#ecece8') }
    }
    const desk = (x: number, z: number, face: 1 | -1, seed: number): Prop[] => {
      const out: Prop[] = [
        box([x - 0.75, 0.72, z - 0.38], [x + 0.75, 0.75, z + 0.38], flat(hex('#e8e4dc'), 0.3)),
        box([x - 0.73, 0, z - 0.36], [x - 0.7, 0.72, z + 0.36], flat(hex('#8a8a8a'))), box([x + 0.7, 0, z - 0.36], [x + 0.73, 0.72, z + 0.36], flat(hex('#8a8a8a'))),
        // the screen, lit on the side facing the chair
        box([x - 0.3, 0.85, z - face * 0.2 - 0.02], [x + 0.3, 1.2, z - face * 0.2 + 0.02], (h) => (h.n[2] * face > 0.5 ? { c: hex('#202830'), e: scale([0.35, 0.45, 0.6], 0.8 + 0.4 * hash2(seed, 1)), gloss: 0.8 } : { c: hex('#1a1a1a') })),
        box([x - 0.03, 0.75, z - face * 0.2 - 0.03], [x + 0.03, 0.85, z - face * 0.2 + 0.03], flat(hex('#2a2a2a'))),
        // chair
        box([x - 0.25, 0.45, z + face * 0.55 - 0.25], [x + 0.25, 0.52, z + face * 0.55 + 0.25], flat(hex('#2a2a30'))),
        box([x - 0.24, 0.52, z + face * 0.78 - 0.04], [x + 0.24, 1.05, z + face * 0.78 + 0.04], flat(hex('#2a2a30'))),
        cyl([x, 0, z + face * 0.55], 0.03, 0.45, flat(hex('#5a5a5a'), 0.5)),
      ]
      if (hash2(seed, 3) < 0.6) out.push(...person(x, z + face * 0.6, [hex('#e8e8e8'), hex('#3a4a6a'), hex('#8a3a3a'), hex('#4a5a4a')][seed % 4], hex('#2a2a32'), [hex('#e0b090'), hex('#c89070'), hex('#8a5a3a')][seed % 3], hex('#2a1a10'), 1.3))
      return [group(out)]
    }
    return base({
      floor: (h) => ({ c: scale(hex('#5a6068'), (grout(h.uv[0], h.uv[1], 0.5, 0.5, 0.004) ? 0.8 : 1) * (0.85 + 0.25 * hash2(Math.floor(h.uv[0] * 2), Math.floor(h.uv[1] * 2)))) }),
      ceiling,
      left: panels(wall, [{ u0: 2.0, u1: 4.2, v0: 1.0, v1: 2.1, m: (h) => ({ c: hex('#f8f8f6'), gloss: 0.7, ...((Math.sin(h.uv[0] * 11) * Math.sin(h.uv[1] * 17) > 0.85) ? { c: hex('#2a4a8a') } : {}) }), frame: hex('#b8b8b8') }]),
      right: panels(wall, sideShelves(1.5, 5.6, 0.0, 1.1, goods([hex('#e8e8e4'), hex('#2a3a5a'), hex('#c8c8c0'), hex('#8a2a2a')], hex('#d8d8d4'), 0.35, 0.08, 'book', 0.8, 389))),
      back: panels(plaster(hex('#3a5a7a')), [{ u0: 1.8, u1: 3.2, v0: 1.6, v1: 1.85, m: lettering(hex('#f4f4f4'), plaster(hex('#3a5a7a')), 1.8, 3.2, 1.6, 1.85, 391) }]),
    }, [
      ...desk(-1.2, 2.7, 1, 1), ...desk(0.6, 2.7, 1, 2), ...desk(-1.2, 4.3, -1, 3), ...desk(0.6, 4.3, -1, 4),
      cyl([2.0, 0, 5.4], 0.2, 0.45, flat(hex('#e8e8e4'), 0.4)),
      group(Array.from({ length: 9 }, (_, j) => sph([2.0 + 0.18 * Math.cos(j * 2.4), 0.8 + 0.1 * j, 5.4 + 0.12 * Math.sin(j * 2.4)], 0.16, (h) => ({ c: scale(hex('#3a7a3a'), 0.55 + 0.5 * h.n[1]) })))),
      // a low cabinet under the window (front layer)
      box([-2.3, 0, MID_D], [-0.6, 0.75, MID_D + 0.45], (h) => ({ c: grout(h.uv[0], h.uv[1], 0.42, 0.75, 0.006) ? hex('#a8a8a4') : hex('#e4e4e0'), gloss: 0.3 }), { front: true }),
      cyl([-1.0, 0.75, MID_D + 0.22], 0.05, 0.12, flat(hex('#f4f4f0'), 0.4), { front: true }),
    ], [{ p: [-1.2, 3.2, 2.4], c: [0.9, 0.95, 1.0], r: 2.6 }, { p: [1.2, 3.2, 2.4], c: [0.9, 0.95, 1.0], r: 2.6 }, { p: [0, 3.2, 4.8], c: [0.9, 0.95, 1.0], r: 2.6 }], [0.4, 0.41, 0.42])
  },
})

/** SF trades that are a Paris room in another coat */
const ALIAS: Record<string, string> = { pizza: 'restaurant', pharmacy: 'pharmacie', bakery: 'boulangerie', books: 'librairie', chinese: 'asian' }

/** a trade with no builder yet borrows the boutique */
export function roomFor(trade: string): Room {
  return (ROOMS[trade] ?? HOMES[trade] ?? HALLS[trade] ?? ROOMS[ALIAS[trade]] ?? ROOMS.boutique)()
}
export { scale }
