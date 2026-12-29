/**
 * Flats at street level (layout HOME0 on): a kitchen, a living room and a bedroom per region. San Francisco's are
 * Edwardian/modern flats (hardwood, white walls, a grey sofa, a TV); Paris's are Haussmann rooms (chevron parquet,
 * boiserie, a marble fireplace). Lit mostly by the daylight through the glass and one or two lamps, so they read
 * dimmer and calmer than the shops; props at MID_D go to the front layer (a table by the window, a sofa's back).
 */
import { MID_D, ROOM_D, ROOM_H, ROOM_W } from '../../src/render/shop-interiors-layout.ts'
import type { Hit, Look, Mat, Prop, Room, V3 } from './trace.ts'
import { box, cyl, fbm, flat, goods, grout, hash2, hex, mirror, mix, panels, person, plaster, scale, sph, tiles, wood } from './kit.ts'

const W = ROOM_W, H = ROOM_H, D = ROOM_D, X = W / 2
/** a home's lamps: warmer and weaker than a shop's */
const HOME_WARM: V3 = [0.75, 0.58, 0.4]
const HOME_AMBIENT: V3 = [0.36, 0.35, 0.33]
/** more of the street's daylight than a shop gets */
const HOME_DAY: V3 = [0.5, 0.52, 0.56]

export interface HomeStyle {
  floor: Mat; ceiling: Mat; wall: Mat
  /** cabinet fronts, worktop, splashback */
  cab: V3; top: V3; splash: Mat
  sofa: V3; cushion: V3; rug: V3; wood: V3; bed: V3
  paris: boolean
}

function room(shell: Room['shell'], props: Prop[], lights: Room['lights']): Room {
  return { W, H, D, shell, props, lights, ambient: HOME_AMBIENT, day: HOME_DAY }
}

/** a lamp with a fabric shade, standing or on a table: props and its light */
function lamp(x: number, y: number, z: number, shade: V3, strength = 1): { props: Prop[]; light: Room['lights'][number] } {
  return {
    props: [
      cyl([x, 0, z], 0.012, y, flat(hex('#2a2a2a'), 0.4), { noShadow: true }),
      cyl([x, y, z], 0.17, 0.26, (h) => ({ c: shade, e: h.face === 'side' ? scale(HOME_WARM, 0.9) : undefined }), { noShadow: true }),
    ],
    light: { p: [x, y + 0.1, z], c: scale(HOME_WARM, strength), r: 2.0 },
  }
}

/** a sofa facing +z (its back to the glass when z0 is near), x0..x1 */
function sofa(x0: number, x1: number, z0: number, c: V3, cushion: V3, front = false): Prop[] {
  const f = { front }
  return [
    box([x0, 0.08, z0], [x1, 0.45, z0 + 0.9], flat(c), f),
    box([x0, 0.45, z0], [x1, 0.85, z0 + 0.22], flat(scale(c, 0.92)), f),
    box([x0, 0.45, z0], [x0 + 0.18, 0.65, z0 + 0.9], flat(c), f),
    box([x1 - 0.18, 0.45, z0], [x1, 0.65, z0 + 0.9], flat(c), f),
    box([x0 + 0.25, 0.45, z0 + 0.22], [x0 + 0.7, 0.75, z0 + 0.36], flat(cushion), f),
    box([x1 - 0.7, 0.45, z0 + 0.22], [x1 - 0.25, 0.75, z0 + 0.36], flat(scale(cushion, 0.85)), f),
  ]
}

/** a dining table across x, chairs either side in z */
function table(x: number, z: number, top: V3, n = 2, front = false): Prop[] {
  const f = { front }
  const out: Prop[] = [box([x - 0.6, 0.72, z - 0.4], [x + 0.6, 0.76, z + 0.4], wood(top, 0.12, 0.3), f)]
  for (const [lx, lz] of [[-0.55, -0.35], [0.55, -0.35], [-0.55, 0.35], [0.55, 0.35]]) out.push(box([x + lx - 0.03, 0, z + lz - 0.03], [x + lx + 0.03, 0.72, z + lz + 0.03], flat(scale(top, 0.8)), f))
  for (let i = 0; i < n; i++) {
    const cx = x + (n === 1 ? 0 : -0.3 + 0.6 * (i % 2)), back = i < 2 ? 1 : -1, cz = z + back * 0.62
    out.push(box([cx - 0.2, 0.44, cz - 0.2], [cx + 0.2, 0.47, cz + 0.2], flat(scale(top, 0.9)), f))
    out.push(box([cx - 0.2, 0.47, cz + back * 0.17], [cx + 0.2, 0.95, cz + back * 0.2], flat(scale(top, 0.85)), f))
  }
  return out
}

/** a potted plant: a pot and a ball of leaves */
function plant(x: number, z: number, big = 1, front = false): Prop[] {
  const leaf: Mat = (h) => ({ c: scale(hex('#3f6a2e'), 0.6 + 0.6 * fbm(h.n[0] * 4 + 9, h.n[1] * 4 + h.n[2] * 3)) })
  return [
    cyl([x, 0, z], 0.16 * big, 0.32 * big, flat(hex('#b8643a')), { front }),
    sph([x, 0.65 * big, z], 0.34 * big, leaf, { front }),
    sph([x + 0.12 * big, 0.95 * big, z - 0.05], 0.22 * big, leaf, { front }),
  ]
}

/** a flat-weave rug on the floor */
function rug(x0: number, x1: number, z0: number, z1: number, c: V3): Prop {
  const m: Mat = (h) => {
    const edge = Math.min(h.p[0] - x0, x1 - h.p[0], h.p[2] - z0, z1 - h.p[2]) < 0.12
    return { c: edge ? scale(c, 0.6) : scale(mix(c, hex('#e8dcc8'), 0.35 * (Math.sin(h.p[0] * 9) * Math.sin(h.p[2] * 9) > 0.3 ? 1 : 0)), 0.9 + 0.1 * fbm(h.p[0] * 8, h.p[2] * 8)) }
  }
  return box([x0, 0, z0], [x1, 0.012, z1], m)
}

// ---- kitchens

function kitchen(s: HomeStyle): Room {
  const L = lamp(0, 2.55, 3.0, hex('#e8e0d0'), 0.7)
  const doors: Mat = (h) => ({ c: grout(h.uv[0] + 0.02, h.uv[1], 0.6, s.paris ? 0.9 : 0.45, 0.008) ? scale(s.cab, 0.7) : s.cab, gloss: 0.35 })
  const fridgeX = s.paris ? 1.75 : 1.6
  return room({
    floor: s.paris ? tiles(hex('#e8e4dc'), hex('#2a2a2a'), 0.25, 'cement', 0.002, 0.3) : s.floor,
    ceiling: s.ceiling,
    left: panels(s.wall, [{ u0: 3.2, u1: 5.2, v0: 1.3, v1: 2.0, m: goods([hex('#f4f0e8'), hex('#c8a070'), hex('#6a8a9a'), hex('#c84a3a'), hex('#e8e0c0')], hex('#d8d0c4'), 0.35, 0.1, 'jar', 0.75, 611) }]),
    right: s.wall,
    back: (h) => (h.uv[1] > 0.92 && h.uv[1] < 1.55 ? s.splash(h) : s.wall(h)),
  }, [
    // base units and worktop along the back, wall units above, the fridge at the end
    box([-X, 0, D - 0.62], [fridgeX - 0.05, 0.88, D], doors),
    box([-X, 0.88, D - 0.64], [fridgeX - 0.05, 0.92, D], flat(s.top, 0.6)),
    box([-X, 1.55, D - 0.35], [fridgeX - 0.05, 2.3, D], doors),
    box([-0.6, 0.92, D - 0.5], [0.0, 0.93, D - 0.1], flat(hex('#b8bcc0'), 0.8)),
    box([fridgeX, 0, D - 0.68], [X, 1.95, D], (h) => ({ c: s.paris ? hex('#f0eee8') : hex('#b8bcc0'), gloss: 0.7 })),
    // the kettle, a fruit bowl, a bottle
    cyl([-1.6, 0.92, D - 0.35], 0.08, 0.22, flat(hex('#c8c8c8'), 0.8)),
    sph([-1.1, 1.0, D - 0.4], 0.07, flat(hex('#e8a030'))), sph([-0.98, 0.99, D - 0.35], 0.06, flat(hex('#c83a2a'))),
    cyl([0.6, 0.92, D - 0.3], 0.04, 0.3, flat(hex('#3a5a2a'), 0.6)),
    ...person(-0.5, D - 1.1, s.paris ? hex('#d8d0c4') : hex('#4a6a8a'), hex('#2a2a3a'), hex('#d8a888'), hex('#3a2a1a')),
    ...table(0.2, 2.6, s.wood, 4),
    // by the window: a stool and a plant (front layer)
    ...plant(1.7, MID_D + 0.3, 0.9, true),
    ...L.props,
  ], [L.light, { p: [0, 1.45, D - 0.5], c: scale(HOME_WARM, 0.5), r: 1.5 }])
}

// ---- living rooms

function living(s: HomeStyle): Room {
  const L = lamp(1.9, 1.35, 3.6, hex('#efe4cc'))
  const books = goods([hex('#8a2a2a'), hex('#2a4a6a'), hex('#c8b890'), hex('#3a5a3a'), hex('#e8e0d0'), hex('#1a1a1a')], scale(s.wood, 0.8), 0.36, 0.035, 'book', 0.85, 617)
  // the back wall: a marble fireplace and its mirror (Paris), a TV on a low console (SF)
  const back: Mat = s.paris
    ? panels(s.wall, [{ u0: 1.75, u1: 3.25, v0: 1.3, v1: 2.6, m: mirror, frame: hex('#c8a860') }])
    : panels(s.wall, [{ u0: 0.6, u1: 1.6, v0: 1.4, v1: 2.1, m: (h) => ({ c: scale(hex('#e8dcc8'), 0.9 + 0.1 * fbm(h.uv[0] * 5, h.uv[1] * 5)) }), frame: hex('#2a2a2a') }])
  const props: Prop[] = [
    rug(-1.5, 1.5, 2.2, 4.4, s.rug),
    // the sofa with its back to the window (front layer)
    ...sofa(-1.35, 1.35, MID_D + 0.05, s.sofa, s.cushion, true),
    // coffee table, armchair
    box([-0.6, 0.38, 2.9], [0.6, 0.42, 3.5], wood(s.wood, 0.2, 0.4)),
    ...[[-0.55, 2.95], [0.55, 2.95], [-0.55, 3.45], [0.55, 3.45]].map(([x, z]) => box([x - 0.02, 0, z - 0.02], [x + 0.02, 0.38, z + 0.02], flat(scale(s.wood, 0.7)))),
    box([-0.2, 0.42, 3.1], [0.1, 0.46, 3.3], flat(hex('#c84a3a'))),
    box([-X + 0.3, 0.1, 3.2], [-X + 1.1, 0.45, 4.0], flat(s.cushion)),
    box([-X + 0.3, 0.45, 3.2], [-X + 0.5, 0.95, 4.0], flat(scale(s.cushion, 0.9))),
    // bookcase on the left
    box([-X, 0, 4.4], [-X + 0.35, 2.2, 5.8], (h) => (h.n[0] > 0.5 ? books(h) : { c: s.wood })),
    ...plant(X - 0.4, D - 0.5, 1.2),
    ...person(0.9, 3.9, hex('#7a3a3a'), hex('#3a3a4a'), hex('#c89070'), hex('#1a1010'), 1.3),
    ...L.props,
  ]
  if (s.paris) {
    props.push(
      box([-0.75, 0, D - 0.3], [0.75, 1.1, D], (h) => ({ c: scale(hex('#ece6dc'), 0.88 + 0.14 * Math.abs(Math.sin((h.uv[0] + 3 * fbm(h.uv[0] * 3, h.uv[1] * 3)) * 6))), gloss: 0.6 })),
      box([-0.42, 0.05, D - 0.31], [0.42, 0.75, D - 0.29], flat(hex('#141210'))),
      box([-0.85, 1.1, D - 0.36], [0.85, 1.16, D], flat(hex('#e8e2d8'), 0.6)),
      cyl([-0.55, 1.16, D - 0.18], 0.05, 0.3, flat(hex('#c8a860'), 0.8)), cyl([0.55, 1.16, D - 0.18], 0.05, 0.3, flat(hex('#c8a860'), 0.8)),
    )
  } else {
    props.push(
      box([0.2, 0, D - 0.45], [2.2, 0.5, D], wood(s.wood, 0.3, 0.3)),
      box([0.4, 0.95, D - 0.08], [2.0, 1.78, D - 0.03], (h) => ({ c: hex('#0e1014'), gloss: 0.9, e: h.n[2] < -0.5 ? hex('#1a2a3a') : undefined })),
      ...plant(-0.5, D - 0.4, 0.7),
    )
  }
  return room({ floor: s.floor, ceiling: s.ceiling, left: s.wall, right: s.wall, back }, props, [L.light, { p: [0, 2.9, 3.4], c: scale(HOME_WARM, 0.35), r: 2.0 }])
}

// ---- bedrooms

function bedroom(s: HomeStyle): Room {
  const L = lamp(-X + 0.35, 0.82, 1.75, hex('#f0e4d0'), 0.6)
  const L2 = lamp(-X + 0.35, 0.82, 4.25, hex('#f0e4d0'), 0.5)
  const duvet: Mat = (h) => ({ c: scale(s.bed, 0.9 + 0.1 * Math.sin(h.p[2] * 7 + h.p[0] * 3) * fbm(h.p[0] * 2, h.p[2] * 2)) })
  return room({ floor: s.floor, ceiling: s.ceiling, left: s.wall, right: s.wall, back: panels(s.wall, [{ u0: 1.9, u1: 3.1, v0: 1.4, v1: 2.2, m: (h) => ({ c: mix(hex('#6a8aa8'), hex('#e8d8b8'), fbm(h.uv[0] * 3, h.uv[1] * 3)) }), frame: hex('#e8e4dc') }]) }, [
    // a double bed, its head against the left wall
    box([-X, 0, 2.2], [-X + 0.08, 1.15, 3.8], flat(scale(s.wood, 0.9))),
    box([-X + 0.08, 0.15, 2.25], [-X + 2.1, 0.5, 3.75], flat(hex('#e8e4dc'))),
    box([-X + 0.55, 0.5, 2.2], [-X + 2.15, 0.62, 3.8], duvet),
    box([-X + 0.15, 0.5, 2.35], [-X + 0.55, 0.68, 2.95], flat(hex('#f4f2ee'))),
    box([-X + 0.15, 0.5, 3.05], [-X + 0.55, 0.68, 3.65], flat(hex('#f4f2ee'))),
    // nightstands
    box([-X, 0, 1.5], [-X + 0.5, 0.55, 2.0], wood(s.wood, 0.2, 0.3)), box([-X, 0, 4.0], [-X + 0.5, 0.55, 4.5], wood(s.wood, 0.2, 0.3)),
    // wardrobe at the back right, a dresser with a mirror
    box([X - 0.62, 0, D - 2.0], [X, 2.3, D], (h) => ({ c: grout(h.uv[0], h.uv[1] + 0.1, 0.5, 2.6, 0.01) ? scale(s.wood, 0.6) : s.paris ? hex('#ece6da') : s.wood, gloss: 0.3 })),
    box([-0.6, 0, D - 0.5], [0.6, 0.85, D], wood(s.wood, 0.28, 0.3)),
    box([-0.35, 1.0, D - 0.04], [0.35, 1.7, D - 0.02], mirror),
    // laundry on a chair by the window (front layer), a plant
    box([1.2, 0.45, MID_D + 0.1], [1.65, 0.48, MID_D + 0.55], flat(scale(s.wood, 0.85)), { front: true }),
    box([1.2, 0.48, MID_D + 0.5], [1.65, 0.95, MID_D + 0.55], flat(scale(s.wood, 0.85)), { front: true }),
    box([1.25, 0.48, MID_D + 0.15], [1.6, 0.6, MID_D + 0.48], flat(hex('#4a6a9a')), { front: true }),
    ...[[1.22, 0.12], [1.63, 0.12], [1.22, 0.53], [1.63, 0.53]].map(([x, dz]) => box([x - 0.02, 0, MID_D + dz - 0.02], [x + 0.02, 0.45, MID_D + dz + 0.02], flat(scale(s.wood, 0.7)), { front: true })),
    ...plant(X - 0.45, 3.0, 0.8),
    rug(-X + 1.0, -X + 3.0, 1.9, 4.1, s.rug),
    ...L.props, ...L2.props,
  ], [L.light, L2.light])
}

// ---- the two styles

/** a Haussmann room: cream boiserie panels with gilt-free mouldings, chevron oak */
function boiserie(c: V3): Mat {
  const p = plaster(c)
  return (h: Hit): Look => {
    const base = p(h)
    // a dado rail at 0.95 m, a picture rail at 2.85, moulded panels between
    if (Math.abs(h.uv[1] - 0.95) < 0.025 || Math.abs(h.uv[1] - 2.85) < 0.03) return { ...base, c: scale(base.c, 0.86) }
    const u = h.uv[0] % 1.25, inPanel = h.uv[1] > 1.15 && h.uv[1] < 2.65 && u > 0.18 && u < 1.07
    const edge = inPanel && (Math.abs(h.uv[1] - 1.15) < 0.05 || Math.abs(h.uv[1] - 2.65) < 0.05 || u < 0.23 || u > 1.02)
    return { ...base, c: edge ? scale(base.c, 0.9) : base.c }
  }
}

function chevron(c: V3): Mat {
  return (h) => {
    const u = h.uv[0] * 1.4, v = h.uv[1] * 1.4
    const col = Math.floor(u / 0.5), s = col % 2 === 0 ? 1 : -1
    const along = v + s * (u - col * 0.5)
    const plank = Math.floor(along / 0.12)
    const r = hash2(plank, col)
    const seam = (along % 0.12) < 0.006 || Math.abs(u - (col + 0.5) * 0.5) < 0.004
    return { c: scale(c, (0.8 + 0.3 * r) * (0.9 + 0.1 * fbm(along * 6, u * 30)) * (seam ? 0.6 : 1)), gloss: 0.35 }
  }
}

const PARIS: HomeStyle = {
  floor: chevron(hex('#a8804e')), ceiling: plaster(hex('#f6f2ea')), wall: boiserie(hex('#efe8da')),
  cab: hex('#e8e4da'), top: hex('#4a4440'), splash: tiles(hex('#f4f2ec'), hex('#f4f2ec'), 0.1, 'plain', 0.004, 0.5),
  sofa: hex('#3a4a5a'), cushion: hex('#c8a870'), rug: hex('#8a3a3a'), wood: hex('#7a5a3a'), bed: hex('#d8cfc0'), paris: true,
}

const SF: HomeStyle = {
  floor: wood(hex('#a87a4c'), 0.08, 0.4), ceiling: plaster(hex('#f8f8f6')),
  wall: (h) => (h.uv[1] > 2.75 && h.uv[1] < 2.8 ? { c: hex('#e8e8e4') } : plaster(hex('#ece8e0'))(h)),
  cab: hex('#f2f2ee'), top: hex('#d8d4cc'), splash: (h) => ({ c: grout(h.uv[0] + (Math.floor(h.uv[1] / 0.075) % 2) * 0.075, h.uv[1], 0.15, 0.075, 0.004) ? hex('#c8c8c4') : hex('#f6f6f2'), gloss: 0.6 }),
  sofa: hex('#8a8c90'), cushion: hex('#c8b090'), rug: hex('#5a6a7a'), wood: hex('#9a7a54'), bed: hex('#a8b4c0'), paris: false,
}

export const HOMES: Record<string, () => Room> = {
  'home-cuisine': () => kitchen(PARIS),
  'home-salon': () => living(PARIS),
  'home-chambre': () => bedroom(PARIS),
  'home-kitchen': () => kitchen(SF),
  'home-living': () => living(SF),
  'home-bedroom': () => bedroom(SF),
}
