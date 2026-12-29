import { MeshBuilder } from '../../buildings.ts'
import { surfaceTag } from '../../cartoon-material.ts'
import { box, prism, type Rgb } from '../../models.ts'
import { classicalColumn } from '../column.ts'
import { block, hex, roof, shade } from '../kit.ts'
import { clockFace, sign } from '../parts.ts'
import { arcade, archOn, archRing, pedimentOn, rectOn, segmentOn, squareDome } from './palaces/common.ts'

const FIXED = 0
const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
type P = [number, number]

/**
 * THE PALAIS DU LOUVRE (top-25 audit, 2026-10-30). It was OSM's outline, 25 m high, in the city's classical dress: an apartment block 700 m
 * long with no pavilions and no colonnade (the entry's own note: "the pavilions' own taller roofs are wanted next"). Now the palace as its
 * parts, each wing on its line off OSM's relation 3262297 and IGN's aerial, because they do not run parallel: the Seine gallery and the Rue
 * de Rivoli range close on each other by 7 degrees, the Cour Carrée stands a little off both. Local x is east, z north (the entry turns it
 * nothing and stands at the outline's middle), so a number here can be checked against the aerial.
 *
 * - THE COUR NAPOLÉON: Lefuel's fronts off "Musée de Louvre, Richelieu Wing and Sully Wing, 10 September 2008.jpg": an arcade, statues of the
 *   great men on the string, tall windows with pediments, balustrade and slate; PAVILLON SULLY off "Pavillon Sully 2012-05-25.jpg", feature by
 *   feature (the rose columns at the passage, the clock, the caryatids, the pediment, the square dome, the flag), Richelieu and Denon on the
 *   same body; Colbert, Daru, Turgot, Mollien with their truncated roofs;
 * - THE COUR CARRÉE: three tiers round the court, frontispieces in the middle of each side; to the east PERRAULT'S COLONNADE over its moat
 *   (paired columns, central pediment, end pavilions, the flat balustraded skyline that is the point of it); the giant order on the Seine and
 *   Rivoli sides, no roof to be seen, as it is;
 * - the GRANDE GALERIE along the river with its alternating pediments, PORTE DES LIONS and the GUICHETS DU CARROUSEL, the PAVILLON DE FLORE;
 *   the Rivoli range, the Rohan guichets, the PAVILLON DE MARSAN; the glazed roofs of the Cours Marly, Puget and Khorsabad.
 *
 * Every passage the ride graph runs through this outline (`passages.ts` draws the vault) is an open arch here; the numbers are where those
 * edges cross each wing. The ground is +1 m round the palace, +2.4 in the Cour Carrée and −3 in the Colonnade's moat, so everything stands
 * from y = −5 and the entry gives its own `baseY`.
 */
/**
 * The palette (owner, 2026-12-09: "nowhere near distinctive enough in colour and shading"; it was a grey #c4baa4 that read as the
 * city's generic block). The Louvre's limestone is a warm honey cream, warmer and lighter than the Haussmann fronts round it, its
 * cornices and string courses brighter still, its recesses deep. Tunable.
 */
const STONE: Rgb = hex('#d9c49c')
const TRIM: Rgb = hex('#f0e2c2') // cornices, string courses, surrounds, pediments: the bright lines
const BAND: Rgb = shade(STONE, 0.86)
const DEEP: Rgb = shade(STONE, 0.4) // recesses, the dark of a balustrade, reveals
const COURT: Rgb = shade(STONE, 0.95)
/** banded rustication (Lefuel's Rivoli front, the pavilions' ground storeys): a rough band every course, a shadowed channel under it. Tunable. */
const RUST_COURSE = 0.62 // course height, m
const RUST_BAND_H = 0.26 // the rough (vermiculated) band's height, m
const RUST_D = 0.04 // the band's stand-off from the wall, m
const RUST_CHAN_H = 0.07 // the channel's height, under the band, m
const RUST: Rgb = shade(STONE, 0.76) // the rough band
const JOINT: Rgb = shade(STONE, 0.5) // the channels, and the joints of the plainer rustication
/** window reveals: a dark rim round the glass, the shadow of a deep reveal the face does not model. Tunable. */
const WIN_REVEAL = 0.16 // m beyond the glass
const ARCH_REVEAL = 0.18 // the same for the arched ground-floor windows, m (0: none)
/** carved panels between the upper windows (the photographs: a moulded frame, a sunk field, a carved boss). Tunable. */
const PANEL_FIELD: Rgb = shade(STONE, 0.86) // (0.74 when it was flat: the carving now darkens it, LV_FIELD in the shader)
const PANEL_BOSS: Rgb = shade(STONE, 1.05)
const PANEL_W = 1.3 // m
/** faces that would lie in one plane are kept this far apart, so neither flickers through the other (owner, 2026-12-09). Tunable. */
const ZF = 0.03
const GLASS: Rgb = [0.16, 0.18, 0.2]
const PANE: Rgb = [0.27, 0.3, 0.33]
/** Window joinery (the photographs: pale painted casements of small panes). Tunable. */
const FRAME: Rgb = [0.74, 0.73, 0.69]
const WIN_FRAME_W = 0.1 // the casement frame round the opening, m
const WIN_BAR_W = 0.06 // a glazing bar, m
const WIN_PANE_H = 1.2 // the height of a row of panes, m (0.95 was truer, but 25k of the palace's 115k triangles were window joinery)
/** Chimney stacks on the pitched wings' ridges. Tunable. */
/** the grand pavilions' square dome: its rise over the caryatid storey (the photographs: as tall again as that storey) */
const DOME_H = 9.6
/** the Cour Carrée's court faces, W N S E: metres from each face's start and end to the court's corners (where the faces' lines cross) */
const CC_CORNERS: [number, number][] = [[1.3, 0.3], [15.3, 24.4], [28.3, 21], [32.8, 33]]
/** the Cour Carrée frontispieces: how far they stand out of the face, and their pediment's rise */
const FRONT_D = 0.8
const FRONT_PED_H = 3.6
/** the lesser pavilions' roof profile: bands, and how convex (1 a quarter-ellipse, below 1 fuller) */
const PAV_BANDS = 5
const PAV_BULGE = 0.8
const CHIM_GAP = 17 // spacing along the wing, m
const CHIM_W = 1.1 // along the wing, m
const CHIM_D = 2.6 // across the wing, m
const CHIM_H = 3.4 // above the ridge, m
const SLATE: Rgb = hex('#2b323b') // (the photographs' blue-grey slate: #50575e read near white on a sunlit slope)
const LEAD: Rgb = hex('#696e72')
const ROSE: Rgb = hex('#b08f84')
const DARK: Rgb = hex('#3a3d3c')
const GILT: Rgb = hex('#c09a48') // the gilded lead of the pavilions' crowns
const GLAZED: Rgb = hex('#86aaa2')
const plain = surfaceTag('stucco')
/**
 * THE LOUVRE'S STONEWORK (owner, 2026-12-10: "covered in a unique, intricate stone work pattern"). Every face of the palace's
 * own stone and trim is handed to the shader's LOUVRE look (cartoon-material.ts, LV_ there) with what it is and how big:
 * plain walls get fine ashlar, the rustication bands vermiculation, the panels carved rinceaux, the bosses rosettes, and the
 * trim moulded edges, with a running frieze of scrolls or egg-and-dart where it is a long band. The face's kind and its own
 * metres ride in its uv: x = −(kind+1)·10000 + u + 100·W(dm), y = v + 100·H(dm), u and v from its bottom-left corner. Only
 * this builder's vertices, and only stone and trim tones (any shade of STONE or TRIM): the shared helpers stay as they were.
 */
/** plain stone bands this high (m), and four times as long, are carved friezes. Tunable. */
const FRIEZE_H = [0.35, 1.3]
const LV = { wall: 0, rust: 1, panel: 2, boss: 3, trim: 4 } as const
/** the quad just drawn is this kind, whatever its tone */
function mark(q: MeshBuilder, kind: number): void {
  for (let i = q.uvs.length - 8; i < q.uvs.length; i += 2) { q.uvs[i] = -100 - kind; q.uvs[i + 1] = 0 }
}
/** a colour's family: STONE, TRIM, or neither (its tone is a shade of one, so its ratios are the same) */
function family(r: number, g: number, b: number): number {
  if (r <= 0.05) return -1
  const near = (c: Rgb): boolean => Math.abs(g / r - c[1] / c[0]) < 0.012 && Math.abs(b / r - c[2] / c[0]) < 0.012
  return near(STONE) ? LV.wall : near(TRIM) ? LV.trim : -1
}
function stonework(out: MeshBuilder, v0: number, i0: number): void {
  const n = out.positions.length / 3 - v0
  const up = new Int32Array(n).map((_, i) => i)
  const root = (i: number): number => { while (up[i] !== i) { up[i] = up[up[i]]; i = up[i] } return i }
  for (let t = i0; t < out.indices.length; t += 3) {
    const a = root(out.indices[t] - v0)
    up[root(out.indices[t + 1] - v0)] = a
    up[root(out.indices[t + 2] - v0)] = a
  }
  const faces = new Map<number, number[]>()
  for (let i = 0; i < n; i++) { const r = root(i); let f = faces.get(r); if (!f) faces.set(r, f = []); f.push(i + v0) }
  const tag = surfaceTag('ashlar')
  for (const vs of faces.values()) {
    const k0 = vs[0]
    if (out.colors[k0 * 4 + 3] !== FIXED) continue
    let kind = out.uvs[k0 * 2] <= -100 ? -100 - out.uvs[k0 * 2] : family(out.colors[k0 * 4], out.colors[k0 * 4 + 1], out.colors[k0 * 4 + 2])
    if (kind < 0) continue
    const nx = out.normals[k0 * 3], ny = out.normals[k0 * 3 + 1], nz = out.normals[k0 * 3 + 2]
    const flat = Math.abs(ny) > 0.7
    if (flat && kind === LV.trim) kind = LV.wall
    const tl = Math.hypot(nx, nz) || 1, tx = -nz / tl, tz = nx / tl
    let u0 = Infinity, u1 = -Infinity, y0 = Infinity, y1 = -Infinity
    for (const v of vs) {
      const u = out.positions[v * 3] * tx + out.positions[v * 3 + 2] * tz, y = out.positions[v * 3 + 1]
      u0 = Math.min(u0, u); u1 = Math.max(u1, u); y0 = Math.min(y0, y); y1 = Math.max(y1, y)
    }
    const W = Math.min(99, Math.round((u1 - u0) * 10)), H = Math.min(599, Math.round((y1 - y0) * 10))
    // a long low band of plain stone (a frieze, an apron under the windows) is carved like the trim's
    if (kind === LV.wall && !flat && y1 - y0 >= FRIEZE_H[0] && y1 - y0 <= FRIEZE_H[1] && u1 - u0 > 4 * (y1 - y0)) kind = LV.trim
    for (const v of vs) {
      const u = flat ? 0 : out.positions[v * 3] * tx + out.positions[v * 3 + 2] * tz - u0, y = flat ? 0 : out.positions[v * 3 + 1] - y0
      out.uvs[v * 2] = -(kind + 1) * 10000 + Math.min(u, 99.99) + 100 * (flat ? 0 : W)
      out.uvs[v * 2 + 1] = Math.min(y, 99.99) + 100 * (flat ? 0 : H)
      out.colors[v * 4 + 3] = tag
    }
  }
}
const LOW = -5
/**
 * The Passage Richelieu as OSM and the ride graph have it (ways 202347/202348): it crosses the pavilion 2.4 m west of its
 * middle, on the pier between the gates at −9.6 and 3.9, and the rider went through solid stone (owner, 2026-12-08). Its
 * arch in the pavilion (x along the pavilion's front) and in the Richelieu wing behind (s along the wing from its west end).
 */
const RICHELIEU_PASSAGE_X = -2.4
const RICHELIEU_PASSAGE_S = 87.2
/** Cour Napoléon arcade (owner photo, 2026-12-06): paired Corinthian columns stand on each pier, between the arches. Tunable. */
const COL_R = 0.5 // column radius, m
const COL_SPREAD = 0.8 // each column of a pair, from the pier's centre, m
const COL_OUT = 0.9 // how far the columns stand proud of the wall, m
const COL_TOP = 9.4 // top of the shaft, under the entablature (cornice at 9.5), m
/** Cour Napoléon arcade: a low balustrade across the arch bases, on the paving (reference: Commons "Cour Napoléon" east-of-pyramid view). */
const BAL_Y = 1.2 // the balustrade's base, m (the paving is near +1 round the palace)
/** the balustrade, bollards and lamps stand this far clear of a gate's jambs, m. Tunable. */
const GATE_CLEAR = 0.4
/** Attic statues on the Cour Napoléon piers (h, m). The statue on a 2.6 m tall plinth is too small at the shot's distance; raise to ~3.2 if it reads small. */
const ATTIC_FIG_H = 2.6
/** Cour Napoléon bollards (owner photo: black posts on the paving before the arcade). Tunable. */
const BOLL_Z = -3.2 // how far out from the arcade front, m
const BOLL_GAP = 5 // spacing along the front, m
const BOLL_R = 0.13 // post radius, m
const BOLL_H = 0.9 // post height above the paving, m
/** Cour Napoléon lamp posts, between the bollards (owner photo). Tunable. */
const LAMP_GAP = 10 // spacing along the front, m (offset half a gap from the bollards' line)
const LAMP_R = 0.09 // pole radius at its foot, m
const LAMP_TIP_R = 0.05 // pole radius under the lantern, m (the pole tapers)
const LAMP_H = 3.4 // pole height above the paving, m
const LAMP_TOP = 0.75 // lantern height on the pole, m
const LAMP_LANTERN_R = 0.19 // lantern half-width at its middle, m
const LAMP_PLINTH = 0.32 // square plinth width and height, m
const LAMP_COLLAR_H = 0.1 // collar where the pole meets the lantern, m
const LAMP_CAP_R = 0.27 // flared cap half-width, m
const LAMP_FINIAL_H = 0.22 // finial above the cap, m
const LAMP_SIDES = 6 // the pole's and collar's sides
const LAMP_GLASS: Rgb = [0.85, 0.8, 0.62] // lantern glass, warm

/** One lamp post at (x, z) standing on y0: plinth, tapering pole, collar, glazed lantern, flared cap and finial. */
function lampPost(q: MeshBuilder, x: number, z: number, y0: number): void {
  const ph = LAMP_PLINTH / 2
  box(q, x, y0 + ph / 2, z, ph, ph / 2, ph, [0.62, 0.6, 0.56], plain)
  const pole0 = y0 + LAMP_PLINTH, pole1 = y0 + LAMP_H
  prism(q, x, z, pole0, pole1, LAMP_R, LAMP_SIDES, DARK, plain, LAMP_TIP_R)
  prism(q, x, z, pole1, pole1 + LAMP_COLLAR_H, LAMP_TIP_R * 1.8, LAMP_SIDES, DARK, plain, LAMP_TIP_R * 1.8)
  const lant0 = pole1 + LAMP_COLLAR_H, lant1 = lant0 + LAMP_TOP
  prism(q, x, z, lant0, lant1, LAMP_LANTERN_R, 4, LAMP_GLASS, plain, LAMP_LANTERN_R * 0.8, true, Math.PI / 4)
  prism(q, x, z, lant1, lant1 + 0.08, LAMP_CAP_R, 4, DARK, plain, LAMP_CAP_R * 0.7, true, Math.PI / 4)
  prism(q, x, z, lant1 + 0.08, lant1 + 0.08 + LAMP_FINIAL_H, LAMP_CAP_R * 0.25, 4, DARK, plain, 0.02)
}

/** Everything is drawn in a frame of its own (x along, −z out) and set into the plan by this, a turn about y: no spread, these are long. */
export function into(out: MeshBuilder, q: MeshBuilder, a: P, c: number, s: number): void {
  const base = out.positions.length / 3
  const n = q.positions.length
  for (let i = 0; i < n; i += 3) {
    const x = q.positions[i], z = q.positions[i + 2]
    out.positions.push(a[0] + x * c - z * s, q.positions[i + 1], a[1] + x * s + z * c)
    const nx = q.normals[i], nz = q.normals[i + 2]
    out.normals.push(nx * c - nz * s, q.normals[i + 1], nx * s + nz * c)
  }
  for (let i = 0; i < q.uvs.length; i++) out.uvs.push(q.uvs[i])
  for (let i = 0; i < q.colors.length; i++) out.colors.push(q.colors[i])
  for (let i = 0; i < q.indices.length; i++) out.indices.push(base + q.indices[i])
  // (signs and clock hands are not geometry: they go with it, turned the same way)
  const th = Math.atan2(s, c)
  for (const g of q.signs) out.signs.push({ ...g, x: a[0] + g.x * c - g.z * s, z: a[1] + g.x * s + g.z * c, heading: g.heading - th })
  for (const k of q.clocks) out.clocks.push({ ...k, x: a[0] + k.x * c - k.z * s, z: a[1] + k.x * s + k.z * c, nx: k.nx * c - k.nz * s, nz: k.nx * s + k.nz * c })
}
/** A wall from A to B, its outside on the right as you walk it: `draw` makes it on z = 0, x from 0 to L, looking at −z. */
export function along(out: MeshBuilder, A: P, B: P, draw: (q: MeshBuilder, L: number) => void): void {
  const L = Math.hypot(B[0] - A[0], B[1] - A[1])
  const q = new MeshBuilder()
  draw(q, L)
  into(out, q, A, (B[0] - A[0]) / L, (B[1] - A[1]) / L)
}

/** A strip standing `d` proud of the wall: its face, its two sides, its top. */
export function fin(q: MeshBuilder, x0: number, x1: number, y0: number, y1: number, d: number, c: Rgb): void {
  q.quad([[x0, y0, -d], [x1, y0, -d], [x1, y1, -d], [x0, y1, -d]], [0, 0, -1], UV, c, FIXED)
  q.quad([[x0, y0, 0], [x0, y0, -d], [x0, y1, -d], [x0, y1, 0]], [-1, 0, 0], UV, shade(c, 0.9), FIXED)
  q.quad([[x1, y0, -d], [x1, y0, 0], [x1, y1, 0], [x1, y1, -d]], [1, 0, 0], UV, shade(c, 0.9), FIXED)
  q.quad([[x0, y1, -d], [x1, y1, -d], [x1, y1, 0], [x0, y1, 0]], [0, 1, 0], UV, shade(c, 1.04), FIXED)
}
/** A cornice: the fin that overhangs, its underside shaded, because that is the line that draws the building from below. */
export function cornice(q: MeshBuilder, x0: number, x1: number, y0: number, y1: number, d: number, c: Rgb): void {
  fin(q, x0, x1, y0, y1, d, c)
  q.quad([[x0, y0, 0], [x1, y0, 0], [x1, y0, -d], [x0, y0, -d]], [0, -1, 0], UV, shade(c, 0.6), FIXED)
}
/** A window: a surround, a pane, its glazing bars. */
export function win(q: MeshBuilder, x: number, y: number, w: number, h: number, bars = true): void {
  rectOn(q, '-z', 0, x - w / 2 - 0.28, x + w / 2 + 0.28, y - 0.25, y + h + 0.25, TRIM, 0.04)
  if (WIN_REVEAL > 0) rectOn(q, '-z', 0, x - w / 2 - WIN_REVEAL, x + w / 2 + WIN_REVEAL, y - WIN_REVEAL * 0.5, y + h + WIN_REVEAL, DEEP, 0.055)
  rectOn(q, '-z', 0, x - w / 2, x + w / 2, y, y + h, GLASS, 0.07)
  if (bars) {
    // the painted casement (photographs: pale grey-white wood, French windows of small panes): the frame round the opening,
    // the meeting stiles down the middle, a glazing bar every WIN_PANE_H
    const f = WIN_FRAME_W
    // (no head or sill rail: against the surround they did not read, and they were 4 of a window's 22 triangles)
    rectOn(q, '-z', 0, x - w / 2, x - w / 2 + f, y, y + h, FRAME, 0.09)
    rectOn(q, '-z', 0, x + w / 2 - f, x + w / 2, y, y + h, FRAME, 0.09)
    rectOn(q, '-z', 0, x - f * 0.8, x + f * 0.8, y, y + h, FRAME, 0.09)
    const n = Math.max(2, Math.round(h / WIN_PANE_H))
    for (let i = 1; i < n; i++) {
      const yy = y + (h * i) / n
      rectOn(q, '-z', 0, x - w / 2, x + w / 2, yy - WIN_BAR_W / 2, yy + WIN_BAR_W / 2, FRAME, 0.09)
    }
  }
}
/** The joinery of an arched window drawn by archOn (same x, y, w, h): its stiles, its glazing bars, and the bar at the springing. */
export function archBars(q: MeshBuilder, x: number, y: number, w: number, h: number): void {
  const spring = y + Math.max(0, h - w / 2)
  rectOn(q, '-z', 0, x - WIN_FRAME_W * 0.8, x + WIN_FRAME_W * 0.8, y, spring + w / 2 - 0.1, FRAME, 0.09)
  rectOn(q, '-z', 0, x - w / 2, x + w / 2, spring - WIN_BAR_W, spring + WIN_BAR_W, FRAME, 0.09)
  const n = Math.max(1, Math.round((spring - y) / WIN_PANE_H))
  for (let i = 1; i < n; i++) {
    const yy = y + ((spring - y) * i) / n
    rectOn(q, '-z', 0, x - w / 2, x + w / 2, yy - WIN_BAR_W / 2, yy + WIN_BAR_W / 2, FRAME, 0.09)
  }
}
/** A short figure on the string or the balustrade: a mass, shoulders, a head. */
export function fig(q: MeshBuilder, x: number, y: number, z: number, h: number, c: Rgb): void {
  prism(q, x, z, y, y + h * 0.74, h * 0.15, 5, shade(c, 0.94), plain, h * 0.11)
  prism(q, x, z, y + h * 0.74, y + h, h * 0.075, 5, c, plain, h * 0.05)
}
/** The balustrade along x0..x1 on a wall's top: a plinth, the dark of the gap, a rail, the posts. */
export function balus(q: MeshBuilder, x0: number, x1: number, y: number, pitch = 4.2): void {
  fin(q, x0, x1, y, y + 0.25, 0.25, TRIM)
  rectOn(q, '-z', 0, x0, x1, y + 0.25, y + 0.95, DEEP, 0.08)
  const n = Math.max(1, Math.round((x1 - x0) / 0.75))
  // (the balusters, on the wall's face, wider apart than the real ones and two triangles each)
  for (let i = 0; i < n; i++) rectOn(q, '-z', 0, x0 + ((i + 0.5) * (x1 - x0)) / n - 0.11, x0 + ((i + 0.5) * (x1 - x0)) / n + 0.11, y + 0.25, y + 0.95, TRIM, 0.13)
  fin(q, x0, x1, y + 0.95, y + 1.15, 0.28, TRIM)
  const m = Math.max(1, Math.round((x1 - x0) / pitch))
  for (let i = 0; i <= m; i++) { const x = x0 + ((x1 - x0) * i) / m; fin(q, x - 0.25, x + 0.25, y, y + 1.3, 0.3, TRIM) }
}
/** Stone lucarne on a roof's slope. */
function dormer(q: MeshBuilder, x: number, y: number, z: number, w = 1.5, h = 2.6): void {
  block(q, x - w / 2 - 0.3, x + w / 2 + 0.3, z, z + 1.6, y, y + h, TRIM)
  q.quad([[x - w / 2, y + 0.3, z - 0.04], [x + w / 2, y + 0.3, z - 0.04], [x + w / 2, y + h - 0.4, z - 0.04], [x - w / 2, y + h - 0.4, z - 0.04]], [0, 0, -1], UV, GLASS, FIXED)
  q.quad([[x - w / 2 - 0.5, y + h, z], [x + w / 2 + 0.5, y + h, z], [x, y + h + 1, z], [x, y + h + 1, z]], [0, 0, -1], UV, TRIM, FIXED)
  q.quad([[x - w / 2 - 0.5, y + h, z], [x, y + h + 1, z], [x, y + h + 1, z + 1.6], [x - w / 2 - 0.5, y + h, z + 1.6]], [-0.5, 0.8, 0], UV, SLATE, FIXED)
  q.quad([[x, y + h + 1, z], [x + w / 2 + 0.5, y + h, z], [x + w / 2 + 0.5, y + h, z + 1.6], [x, y + h + 1, z + 1.6]], [0.5, 0.8, 0], UV, SLATE, FIXED)
}

interface Gate { x: number; w: number; crown: number }
/** The spans of a course from y to y1 that run clear of the arches cut through the wall (a line across an opening: owner, 2026-10-31). */
function clearRuns(L: number, holes: Gate[], y: number, y1: number): [number, number][] {
  const halfAt = (h: Gate, yy: number): number => {
    const r = h.w / 2, spring = h.crown - r
    return yy > h.crown ? 0 : yy <= spring ? r : Math.sqrt(Math.max(0, r * r - (yy - spring) * (yy - spring)))
  }
  const cuts = holes.map((h) => [h.x - Math.max(halfAt(h, y), halfAt(h, y1)) - 0.12, h.x + Math.max(halfAt(h, y), halfAt(h, y1)) + 0.12] as [number, number]).filter((c) => c[1] - c[0] > 0.3).sort((a, b) => a[0] - b[0])
  const out: [number, number][] = []
  let at = 0
  for (const [a, b] of cuts) { if (a > at + 0.05) out.push([at, a]); at = Math.max(at, b) }
  if (at < L - 0.05) out.push([at, L])
  return out
}
/** Banded rustication from y0 to y1 on a face 0..L: each course a rough band with its shadowed channel under it, stopped at the arches. */
function rusticate(q: MeshBuilder, L: number, y0: number, y1: number, holes: Gate[]): void {
  for (let y = y0 + RUST_COURSE - RUST_BAND_H; y + RUST_BAND_H < y1; y += RUST_COURSE) {
    for (const [a, b] of clearRuns(L, holes, y - RUST_CHAN_H, y + RUST_BAND_H)) {
      rectOn(q, '-z', 0, a, b, y, y + RUST_BAND_H, RUST, RUST_D)
      mark(q, LV.rust)
      rectOn(q, '-z', 0, a, b, y - RUST_CHAN_H, y, JOINT, RUST_D * 0.5)
    }
  }
}
/** A carved panel on a pier: the moulded frame, the sunk field, the boss in the middle (a lozenge). */
function panel(q: MeshBuilder, x: number, y0: number, y1: number, w = PANEL_W): void {
  rectOn(q, '-z', 0, x - w / 2, x + w / 2, y0, y1, TRIM, 0.04)
  rectOn(q, '-z', 0, x - w / 2 + 0.14, x + w / 2 - 0.14, y0 + 0.14, y1 - 0.14, PANEL_FIELD, 0.06)
  mark(q, LV.panel)
  const ym = (y0 + y1) / 2, r = Math.min(w * 0.3, (y1 - y0) * 0.22)
  q.quad([[x, ym - r * 1.3, -0.08], [x + r, ym, -0.08], [x, ym + r * 1.3, -0.08], [x - r, ym, -0.08]], [0, 0, -1], UV, PANEL_BOSS, FIXED)
  mark(q, LV.boss)
}
/** The ground storey up to `top`: a wall from LOW with every arch in it, the decorative ones `depth` deep to a dark back, the gates open through it. */
function ground(q: MeshBuilder, L: number, top: number, gates: Gate[], D: number, blind: { x: number; w: number; crown: number; depth: number }[] = [], c: Rgb = STONE, rust?: [number, number]): void {
  const all = [...gates.map((g) => ({ ...g, depth: D / 2, open: true })), ...blind.filter((b) => !gates.some((g) => Math.abs(g.x - b.x) < g.w / 2 + b.w / 2 + 0.6)).map((b) => ({ ...b, open: false }))]
  all.sort((a, b) => a.x - b.x)
  let x = 0
  all.forEach((a, i) => {
    const next = all[i + 1]
    const end = next ? (a.x + a.w / 2 + next.x - next.w / 2) / 2 : L
    arcade(q, 0, x, end, LOW, top, [a.x], a.w, a.crown - LOW, a.depth, c, DEEP, a.open ? null : GLASS, a.open ? 8 : 4)
    x = end
  })
  if (x < L) q.quad([[x, LOW, 0], [L, LOW, 0], [L, top, 0], [x, top, 0]], [0, 0, -1], UV, c, FIXED)
  if (rust) rusticate(q, L, rust[0], rust[1], all)
}

type Face = (q: MeshBuilder, L: number, g: Gate[], D: number) => void

/** Lefuel's front on the Cour Napoléon and the Carrousel: the arcade, statues on the string, tall pedimented windows, balustrade. */
function napoleon(statues: boolean): Face {
  return (q, L, g, D) => {
    const n = Math.max(1, Math.round(L / 6.8))
    const bay = L / n
    const xs = Array.from({ length: n }, (_, i) => (i + 0.5) * bay)
    const blind = xs.map((x) => ({ x, w: 3.7, crown: 8.8, depth: 1.3 }))
    ground(q, L, 21, g, D, blind)
    for (const x of xs) {
      if (!g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.5)) archRing(q, 0, x, 8.8 - 1.85, 1.85, 2.2, 0.12, TRIM, BAND, 4)
    }
    cornice(q, 0, L, 9.5, 10.4, 0.55, TRIM)
    // (the balustrade, the bollards and the lamps stop at a gate: run across it, the balustrade stood in the Passage
    //  Richelieu's arch and the rider went through it, owner 2026-12-08)
    const inGate = (x: number): boolean => g.some((h) => Math.abs(h.x - x) < h.w / 2 + GATE_CLEAR)
    if (statues) {
      let x0 = 0
      for (const h of [...g].sort((a, b) => a.x - b.x)) {
        const a = h.x - h.w / 2 - GATE_CLEAR
        if (a > x0 + 0.5) balus(q, x0, a, BAL_Y, bay * 2)
        x0 = Math.max(x0, h.x + h.w / 2 + GATE_CLEAR)
      }
      if (L > x0 + 0.5) balus(q, x0, L, BAL_Y, bay * 2)
    }
    if (statues) for (let x = BOLL_GAP / 2; x < L; x += BOLL_GAP) if (!inGate(x)) prism(q, x, BOLL_Z, BAL_Y - 0.2, BAL_Y - 0.2 + BOLL_H, BOLL_R, 8, DARK, plain, BOLL_R)
    // the lamp posts (owner photo): a stone plinth, a tapering black pole with a collar, and a glazed lantern under a flared cap and finial
    if (statues) for (let x = LAMP_GAP / 2; x < L; x += LAMP_GAP) if (!inGate(x)) lampPost(q, x, BOLL_Z, BAL_Y - 0.2)
    xs.forEach((x, i) => {
      win(q, x, 11.5, 2.2, 5.6)
      if (i % 2) pedimentOn(q, '-z', 0, x - 1.7, x + 1.7, 17.4, 1, 0.3, TRIM)
      else segmentOn(q, '-z', 0, x, 17.4, 3.3, 0.9, TRIM, 0.3)
      // the piers between: rusticated every other, the great men in front of them
      if (i < n - 1) {
        const xp = x + bay / 2
        if (i % 3 === 2) fin(q, xp - 1, xp + 1, 10.4, 19.4, 0.3, BAND)
        else if (statues) {
          panel(q, xp, 14.8, 18.9)
          block(q, xp - 0.45, xp + 0.45, -0.95, 0, 10.4, 11, TRIM); fig(q, xp, 11, -0.55, 3.2, TRIM)
          for (const s of [-COL_SPREAD, COL_SPREAD]) classicalColumn(q, xp + s, -COL_OUT, LOW, COL_TOP, COL_R, shade(STONE, 1.08), { order: 'corinthian', tier: 'mid', tag: plain, trim: TRIM })
        }
      }
    })
    cornice(q, 0, L, 19.4, 20.5, 0.8, TRIM)
    balus(q, 0, L, 20.5, bay * 2)
    // the attic's great men: one on each pier above the cornice (reference: ref4, statues over the windows)
    if (statues) xs.forEach((x, i) => { if (i < n - 1 && i % 3 !== 2) fig(q, x + bay / 2, 20.5, -0.55, ATTIC_FIG_H, TRIM) })
  }
}
/** The Rue de Rivoli, and whatever is not meant to be looked at: two tiers of plain windows over an arched ground floor. */
const rivoli: Face = (q, L, g, D) => {
  const n = Math.max(1, Math.round(L / 5.6))
  const bay = L / n
  const blind: { x: number; w: number; crown: number; depth: number }[] = []
  ground(q, L, 20, g, D, blind, STONE, [0.3, 7.1])
  for (let i = 0; i < n; i++) {
    const x = (i + 0.5) * bay
    if (g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.6)) { win(q, x, 14.8, 1.9, 3.1); continue }
    if (ARCH_REVEAL > 0) archOn(q, '-z', 0, x, 1.4 - ARCH_REVEAL * 0.5, 2.5 + 2 * ARCH_REVEAL, 5.2 + ARCH_REVEAL * 1.5, DEEP, 0.055)
    archOn(q, '-z', 0, x, 1.4, 2.5, 5.2, GLASS)
    // the carved panels on the pier to the right, both storeys (not behind a pilaster, nor beside a gate)
    const xp = x + bay / 2
    if (i < n - 1 && (i + 1) % 3 !== 0 && !g.some((h) => Math.abs(h.x - xp) < h.w / 2 + 2.4)) { panel(q, xp, 8.6, 12.6); panel(q, xp, 14.9, 17.7) }
    win(q, x, 8.4, 2, 4.6, false)
    if (i % 2) pedimentOn(q, '-z', 0, x - 1.5, x + 1.5, 13.1, 0.8, 0.25, TRIM)
    win(q, x, 14.8, 1.9, 3.1, false)
    if (i % 3 === 0) fin(q, x - bay / 2 - 0.35, x - bay / 2 + 0.35, 7.3, 18.8, 0.22, BAND)
  }
  cornice(q, 0, L, 7.1, 7.5, 0.3, TRIM)
  cornice(q, 0, L, 18.8, 20, 0.8, TRIM)
}
/** A court's walls: unseen but from above and across a roof. */
const inner: Face = (q, L, g, D) => {
  const n = Math.max(1, Math.round(L / 7))
  ground(q, L, 20, g, D, [], COURT)
  for (let i = 0; i < n; i++) {
    const x = (i + 0.5) * (L / n)
    if (g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.6)) continue
    win(q, x, 3, 2.2, 5)
    win(q, x, 11, 2.2, 5.5)
  }
  cornice(q, 0, L, 18.8, 20, 0.6, TRIM)
}
/** The Grande Galerie to the Seine: rusticated mezzanine and ground floor, a giant order in pairs, each second bay carrying a triangular pediment and the others a segmental one. */
const seine: Face = (q, L, g, D) => {
  const bay = 7.6
  const n = Math.max(1, Math.round(L / bay))
  const b = L / n
  ground(q, L, 20.5, g, D, [])
  // (the courses and the string stop at a gate's arch: run straight along the wall they drew lines across the Guichets du Carrousel's openings,
  //  and the pilasters over them started in mid air inside the arch. Owner, 2026-10-31, 48.860171, 2.333390: "have lines across")
  const halfAt = (h: Gate, y: number): number => {
    const r = h.w / 2, spring = h.crown - r
    return y > h.crown ? 0 : y <= spring ? r : Math.sqrt(Math.max(0, r * r - (y - spring) * (y - spring)))
  }
  const runs = (y: number, y1: number): [number, number][] => {
    const cuts = g.map((h) => [h.x - Math.max(halfAt(h, y), halfAt(h, y1)) - 0.12, h.x + Math.max(halfAt(h, y), halfAt(h, y1)) + 0.12] as [number, number]).filter((c) => c[1] - c[0] > 0.3).sort((a, b) => a[0] - b[0])
    const out: [number, number][] = []
    let at = 0
    for (const [a, b] of cuts) { if (a > at) out.push([at, a]); at = Math.max(at, b) }
    if (at < L) out.push([at, L])
    return out
  }
  for (let y = 2; y < 8.4; y += 1) for (const [a, b] of runs(y, y + 0.09)) rectOn(q, '-z', 0, a, b, y, y + 0.09, JOINT, 0.025)
  for (let i = 0; i < n; i++) {
    const x = (i + 0.5) * b
    const hit = g.some((h) => Math.abs(h.x - x) < h.w / 2 + 2)
    if (!hit && ARCH_REVEAL > 0) archOn(q, '-z', 0, x, 1.5 - ARCH_REVEAL * 0.5, 2.6 + 2 * ARCH_REVEAL, 4.4 + ARCH_REVEAL * 1.5, DEEP, 0.055)
    if (!hit) archOn(q, '-z', 0, x, 1.5, 2.6, 4.4, GLASS)
    if (!hit) rectOn(q, '-z', 0, x - 0.9, x + 0.9, 6.2, 8, GLASS, 0.06)
    if (!g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.2 && h.crown > 10)) win(q, x, 10.2, 2.4, 6)
    if (i % 2) pedimentOn(q, '-z', 0, x - b * 0.45, x + b * 0.45, 19.9, 1.7, 0.5, TRIM)
    else segmentOn(q, '-z', 0, x, 19.9, b * 0.9, 1.5, TRIM, 0.5)
    for (const s of [-0.42, -0.26, 0.26, 0.42]) {
      const px = x + s * b
      const foot = g.filter((h) => Math.abs(h.x - px) < h.w / 2 + 0.3).reduce((v, h) => Math.max(v, h.crown + 0.4), 8.8)
      fin(q, px - 0.3, px + 0.3, foot, 18.8, 0.3, TRIM)
    }
  }
  for (const [a, b] of runs(8.6, 9.2)) cornice(q, a, b, 8.6, 9.2, 0.5, TRIM)
  cornice(q, 0, L, 18.7, 19.9, 0.8, TRIM)
}
/** The Cour Carrée: three tiers of pilasters, windows with pediments, a frontispiece in the middle. */
function courCarree(y0: number): Face {
  return (q, L, g, D) => {
    const n = Math.max(1, Math.round(L / 6.3))
    const b = L / n
    ground(q, L, 24, g, D, [], STONE)
    for (let i = 0; i < n; i++) {
      const x = (i + 0.5) * b
      const mid = Math.abs(x - L / 2) < 9.5
      if (!g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.6)) { archOn(q, '-z', 0, x, y0, 2.6, 5.2, GLASS); archBars(q, x, y0, 2.6, 5.2) }
      win(q, x, y0 + 7, 2.2, 4.9)
      if (i % 2) pedimentOn(q, '-z', 0, x - 1.6, x + 1.6, y0 + 12.05, 0.9, 0.25, TRIM)
      else segmentOn(q, '-z', 0, x, y0 + 12.05, 3.2, 0.8, TRIM, 0.25)
      win(q, x, y0 + 15.25, 1.8, 2.2)
      if (!mid) {
        const xp = x - b / 2
        fin(q, xp - 0.34, xp + 0.34, y0 - 0.4, y0 + 6, 0.24, TRIM)
        fin(q, xp - 0.3, xp + 0.3, y0 + 6.6, y0 + 13.8, 0.22, TRIM)
        fin(q, xp - 0.26, xp + 0.26, y0 + 14.4, y0 + 18.6, 0.2, TRIM)
      }
    }
    cornice(q, 0, L, y0 + 5.8, y0 + 6.5, 0.4, TRIM)
    cornice(q, 0, L, y0 + 13.5, y0 + 14.3, 0.4, TRIM)
    cornice(q, 0, L, y0 + 18.6, y0 + 19.8, 0.8, TRIM)
    balus(q, 0, L, y0 + 19.8, b * 2)
    // the frontispiece: four columns on each tier and the pediment over the attic
    const m = L / 2
    fin(q, m - 9.5, m + 9.5, y0 - 1, y0 + 18.6, FRONT_D, COURT)
    // its three bays on each tier: the arched door and windows below, tall windows with pediments over them, the attic's (the photographs)
    for (const dx of [-5.5, 0, 5.5]) {
      const x = m + dx, d = FRONT_D + 0.06
      archOn(q, '-z', 0, x, y0, dx === 0 ? 3.2 : 2.4, 5.2, GLASS, d)
      if (dx !== 0) archBars(q, x, y0, 2.4, 5.2)
      rectOn(q, '-z', 0, x - 1.4, x + 1.4, y0 + 6.75, y0 + 12.15, TRIM, d)
      rectOn(q, '-z', 0, x - 1.1, x + 1.1, y0 + 7, y0 + 11.9, GLASS, d + 0.02)
      if (dx === 0) pedimentOn(q, '-z', 0, x - 1.9, x + 1.9, y0 + 12.15, 1.0, d + 0.3, TRIM)
      else segmentOn(q, '-z', 0, x, y0 + 12.15, 3.6, 0.9, TRIM, d + 0.3)
      rectOn(q, '-z', 0, x - 0.9, x + 0.9, y0 + 15.2, y0 + 17.6, GLASS, d)
    }
    // the cornices carried round it, and the pediment over the attic with its raking cornices
    fin(q, m - 9.9, m + 9.9, y0 + 5.8, y0 + 6.5, FRONT_D + 0.45, TRIM)
    fin(q, m - 9.9, m + 9.9, y0 + 13.5, y0 + 14.3, FRONT_D + 0.45, TRIM)
    fin(q, m - 10.2, m + 10.2, y0 + 18.6, y0 + 19.8, FRONT_D + 0.6, TRIM)
    fin(q, m - 9.5, m + 9.5, y0 + 19.8, y0 + 20.1, FRONT_D, COURT)
    pedimentOn(q, '-z', 0, m - 10.4, m + 10.4, y0 + 19.8, FRONT_PED_H, FRONT_D + 0.5, TRIM)
    // a figure group massed in the tympanum
    rectOn(q, '-z', 0, m - 3.5, m + 3.5, y0 + 20.3, y0 + 21.5, shade(TRIM, 0.85), FRONT_D + 0.25)
    rectOn(q, '-z', 0, m - 1.4, m + 1.4, y0 + 21.5, y0 + 22.6, shade(TRIM, 0.85), FRONT_D + 0.25)
    // the coupled columns of the two orders, on their pedestals, standing clear of it
    for (const s of [-8.2, -2.8, 2.8, 8.2]) {
      const z = -FRONT_D - 0.55
      block(q, m + s - 0.6, m + s + 0.6, z - 0.6, z + 0.6, y0 - 0.4, y0 + 0.5, TRIM)
      classicalColumn(q, m + s, z, y0 + 0.5, y0 + 5.8, 0.4, TRIM, { order: 'corinthian', tier: 'mid', heading: Math.PI })
      block(q, m + s - 0.55, m + s + 0.55, z - 0.55, z + 0.55, y0 + 6.5, y0 + 7.1, TRIM)
      classicalColumn(q, m + s, z, y0 + 7.1, y0 + 13.5, 0.36, TRIM, { order: 'corinthian', tier: 'mid', heading: Math.PI })
    }
  }
}
/**
 * A face drawn only between `c0` from its start and `c1` from its end: the Cour Carrée's court faces run their wings' whole length,
 * and past the court's corners their end bays, cornices and window surrounds stood through the next wing's wall (owner, 2026-12-07:
 * "the corner windows intersect with the wall"). The corners are where the four court faces' lines cross.
 */
function between(face: Face, c0: number, c1: number, wallH = 24): Face {
  return (q, L, g, D) => {
    const part = new MeshBuilder()
    face(part, Math.max(1, L - c0 - c1), g.map((k) => ({ ...k, x: k.x - c0 })), D)
    into(q, part, [c0, 0], 1, 0)
    // the plain wall still runs on past the corners: where the crossing wing does not cover it (the south wing's west
    // end, out past the west wing's Cour Napoléon face) it is the building's skin, and without it you see inside
    if (c0 > 0) ground(q, c0, wallH, [], D, [], STONE)
    if (c1 > 0) { const end = new MeshBuilder(); ground(end, c1, wallH, [], D, [], STONE); into(q, end, [L - c1, 0], 1, 0) }
  }
}
/** A medallion on the wall: a round frame proud of it and its dark field (the oculi over the giant order's windows). */
function medallion(q: MeshBuilder, x: number, y: number, r: number): void {
  const n = 12
  for (let i = 0; i < n; i++) {
    const a0 = (i / n) * Math.PI * 2, a1 = ((i + 1) / n) * Math.PI * 2
    const P = (a: number, rr: number, d: number): [number, number, number] => [x + Math.cos(a) * rr, y + Math.sin(a) * rr, -d]
    q.quad([P(a0, r * 0.72, 0.14), P(a1, r * 0.72, 0.14), P(a1, r, 0.14), P(a0, r, 0.14)], [0, 0, -1], UV, TRIM, FIXED)
    q.quad([P(a0, 0, 0.06), P(a1, 0, 0.06), P(a1, r * 0.72, 0.06), P(a0, r * 0.72, 0.06)], [0, 0, -1], UV, shade(STONE, 0.86), FIXED)
  }
}
/**
 * The outside of the Cour Carrée to the Seine and to the Rivoli (Perrault and Le Vau, 1668), off the owner's view from the Pont des Arts:
 * a rusticated ground storey of pedimented windows; a giant order of COUPLED pilasters through the two floors over it, a tall window in each
 * bay under alternating pediments and an oculus or a little attic window above; the entablature, the balustrade, no roof. In the middle a
 * frontispiece a step out: coupled columns, the great arched window over the gate, the pediment with its relief.
 */
const perrault: Face = (q, L, g, D) => {
  const n = Math.max(1, Math.round(L / 7.4))
  const b = L / n
  const m = L / 2
  const FW = 14
  ground(q, L, 27, g, D, [])
  // the ground storey's rustication: shadowed joints every 0.7 m, and its cornice
  for (let y = 0.7; y < 9; y += 0.7) rectOn(q, '-z', 0, 0, L, y, y + 0.07, JOINT, 0.02)
  cornice(q, 0, L, 9, 10, 0.55, TRIM)
  fin(q, 0, L, 10, 10.6, 0.12, TRIM)
  for (let i = 0; i < n; i++) {
    const x = (i + 0.5) * b
    const inFront = Math.abs(x - m) < FW + 1
    const gate = g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.6)
    if (!gate) {
      win(q, x, 2.4, 1.9, 4.6)
      if (i % 2) pedimentOn(q, '-z', 0, x - 1.5, x + 1.5, 7.3, 0.7, 0.22, TRIM)
      else segmentOn(q, '-z', 0, x, 7.3, 3, 0.6, TRIM, 0.22)
    }
    if (inFront) continue
    // the tall window and its pediment, then an oculus over the pedimented ones and a little attic window over the others
    win(q, x, 11.6, 2.4, 6.2)
    fin(q, x - 1.55, x + 1.55, 11.1, 11.35, 0.25, TRIM)
    if (i % 2) pedimentOn(q, '-z', 0, x - 1.8, x + 1.8, 18.2, 1, 0.3, TRIM)
    else segmentOn(q, '-z', 0, x, 18.2, 3.6, 0.85, TRIM, 0.3)
    if (i % 2) medallion(q, x, 21.4, 1.05)
    else win(q, x, 20.4, 1.5, 1.8, false)
  }
  // the coupled pilasters at every bay's end, with their capitals
  for (let i = 0; i <= n; i++) {
    const xp = i * b
    if (Math.abs(xp - m) < FW - 0.5) continue
    for (const s of xp <= 0.1 ? [0.55] : xp >= L - 0.1 ? [-0.55] : [-0.55, 0.55]) {
      fin(q, xp + s - 0.36, xp + s + 0.36, 10.6, 23.2, 0.32, TRIM)
      fin(q, xp + s - 0.48, xp + s + 0.48, 23.2, 24, 0.42, shade(TRIM, 1.03))
    }
  }
  // the entablature: architrave, frieze, the cornice, the balustrade
  fin(q, 0, L, 24, 24.6, 0.45, TRIM)
  cornice(q, 0, L, 25, 25.8, 1, TRIM)
  balus(q, 0, L, 25.8, b * 2)
  // ---- the frontispiece
  const P = 1.3
  block(q, m - FW, m + FW, -P, 0, 10.6, 25, COURT)
  // (its soffit a hair under the block's own bottom and the column plinths': in their plane it flickered through them, owner 2026-12-09 at 48.861108, 2.338977)
  q.quad([[m - FW, 10.6 - ZF, -P], [m + FW, 10.6 - ZF, -P], [m + FW, 10.6 - ZF, 0], [m - FW, 10.6 - ZF, 0]], [0, -1, 0], UV, BAND, FIXED)
  const F = new MeshBuilder()
  // (drawn on the frontispiece's face, then pushed out to it)
  archOn(F, '-z', 0, m, 11.4, 4.2, 9.6, GLASS, 0.06)
  rectOn(F, '-z', 0, m - 0.05, m + 0.05, 11.4, 21, PANE, 0.09)
  for (const s of [-1, 1]) {
    win(F, m + s * 7.2, 11.8, 2.2, 6)
    medallion(F, m + s * 7.2, 21.2, 1)
  }
  shift(q, F, -P)
  for (const s of [-12.6, -11, -3.8, -2.2, 2.2, 3.8, 11, 12.6]) classicalColumn(q, m + s, -P - 0.5, 10.6, 24, 0.55, shade(STONE, 1.08), { order: 'corinthian', tier: 'mid', tag: plain, trim: TRIM })
  block(q, m - FW - 0.6, m + FW + 0.6, -P - 1.2, 0, 24, 25.8 + ZF, TRIM)
  // the pediment: the tympanum, its relief, the raking cornices
  const Y = 25.8, H = 4.6, z = -P - 1.2
  q.quad([[m - FW - 0.6, Y, z], [m + FW + 0.6, Y, z], [m, Y + H, z], [m, Y + H, z]], [0, 0, -1], UV, TRIM, FIXED)
  prism(q, m, z + 0.15, Y + 0.3, Y + 3, 1.1, 6, BAND, plain, 0.5)
  for (const s of [-1, 1]) {
    q.quad([[m + s * 1.8, Y + 0.3, z - 0.05], [m + s * 9.5, Y + 0.3, z - 0.05], [m + s * 1.8, Y + 2.6, z - 0.05], [m + s * 1.8, Y + 2.6, z - 0.05]], [0, 0, -1], UV, BAND, FIXED)
    const a: [number, number, number] = [m + s * (FW + 1), Y - 0.1, z - 0.3], c: [number, number, number] = [m, Y + H + 0.2, z - 0.3]
    q.quad([a, c, [c[0], c[1] + 0.6, c[2]], [a[0], a[1] + 0.6, a[2]]], [0, 0, -1], UV, shade(TRIM, 1.03), FIXED)
    q.quad([[a[0], a[1] + 0.6, z - 0.3], [c[0], c[1] + 0.6, z - 0.3], [c[0], c[1] + 0.6, 0], [a[0], a[1] + 0.6, 0]], [s * 0.4, 0.92, 0], UV, TRIM, FIXED)
  }
}
/** Copy `F` into `q` pushed `dz` along z (onto a face standing proud of the wall). */
function shift(q: MeshBuilder, F: MeshBuilder, dz: number): void {
  for (let i = 2; i < F.positions.length; i += 3) F.positions[i] += dz
  into(q, F, [0, 0], 1, 0)
}
/** Perrault's Colonnade: a high base, the paired columns standing clear of a recessed wall, the end and middle pavilions, the balustrade. */
const colonnade: Face = (q, L, g, D) => {
  const END = 24
  const m = L / 2
  ground(q, L, 10.4, g, D, [])
  // the base's windows, small and square in plain stone, and the moat wall's cornice
  for (let x = 5; x < L - 2; x += 7.2) {
    if (g.some((h) => Math.abs(h.x - x) < h.w / 2 + 1.6)) continue
    rectOn(q, '-z', 0, x - 1, x + 1, 3.2, 7, GLASS, 0.06)
  }
  cornice(q, 0, L, 9.3, 10.4, 0.8, TRIM)
  const Y0 = 10.4
  const CAP = 25
  const REC = 4.2
  // the recessed wall and its tall niched windows, ceiling and floor of the peristyle
  block(q, END, m - 13, REC, REC + 1, Y0, CAP, shade(STONE, 0.66))
  block(q, m + 13, L - END, REC, REC + 1, Y0, CAP, shade(STONE, 0.66))
  for (const [a, b] of [[END, m - 13], [m + 13, L - END]] as const) {
    const n = Math.round((b - a) / 7.2)
    for (let i = 0; i < n; i++) {
      const x = a + ((i + 0.5) * (b - a)) / n
      const pair = (b - a) / n
      q.quad([[x - 1.2, Y0 + 2.6, REC - 0.04], [x + 1.2, Y0 + 2.6, REC - 0.04], [x + 1.2, Y0 + 10.2, REC - 0.04], [x - 1.2, Y0 + 10.2, REC - 0.04]], [0, 0, -1], UV, GLASS, FIXED)
      q.quad([[x - 1.5, Y0 + 10.3, REC - 0.04], [x + 1.5, Y0 + 10.3, REC - 0.04], [x + 1.5, Y0 + 11.5, REC - 0.04], [x - 1.5, Y0 + 11.5, REC - 0.04]], [0, 0, -1], UV, TRIM, FIXED)
      // the columns in pairs, at the bay's ends
      for (const e of [-pair / 2, pair / 2]) {
        for (const s of [-0.75, 0.75]) classicalColumn(q, x + e + s, 0.1, Y0, CAP, 0.56, shade(STONE, 1.08), { order: 'corinthian', tier: 'mid', tag: plain, trim: TRIM })
      }
    }
    q.quad([[a, Y0 + 0.02, -0.6], [b, Y0 + 0.02, -0.6], [b, Y0 + 0.02, REC], [a, Y0 + 0.02, REC]], [0, 1, 0], UV, BAND, FIXED)
    q.quad([[a, CAP - ZF, -0.6], [b, CAP - ZF, -0.6], [b, CAP - ZF, REC], [a, CAP - ZF, REC]], [0, -1, 0], UV, shade(STONE, 0.72), FIXED)
  }
  // the entablature and the balustrade, the length of it
  block(q, 0, L, -0.65, REC + 1, CAP, CAP + 3, TRIM)
  q.quad([[0, CAP + 1, -0.67], [L, CAP + 1, -0.67], [L, CAP + 1.8, -0.67], [0, CAP + 1.8, -0.67]], [0, 0, -1], UV, STONE, FIXED)
  q.quad([[0, CAP + 3, -0.9], [L, CAP + 3, -0.9], [L, CAP + 3, 0], [0, CAP + 3, 0]], [0, 1, 0], UV, TRIM, FIXED)
  q.quad([[0, CAP + 2.7, -0.9], [L, CAP + 2.7, -0.9], [L, CAP + 3, -0.9], [0, CAP + 3, -0.9]], [0, 0, -1], UV, TRIM, FIXED)
  balus(q, 0, L, CAP + 3, 6)
  // the end pavilions: solid, an order of pilasters on a great arched niche
  for (const x0 of [0, L - END]) {
    block(q, x0, x0 + END, -0.2, REC + 1, Y0, CAP, STONE)
    const c = x0 + END / 2
    q.quad([[c - 3.4, Y0 + 2.4, -0.25], [c + 3.4, Y0 + 2.4, -0.25], [c + 3.4, Y0 + 9, -0.25], [c - 3.4, Y0 + 9, -0.25]], [0, 0, -1], UV, DEEP, FIXED)
    archOn(q, '-z', -0.2, c, Y0 + 2.4, 5.4, 11, GLASS, 0.1)
    for (const s of [-10.6, -6.2, 6.2, 10.6]) fin(q, c + s - 0.5, c + s + 0.5, Y0, CAP, 0.42, TRIM)
  }
  // the middle pavilion: eight columns, a great arched door over the gate, the pediment
  block(q, m - 13, m + 13, -0.4, REC + 1, Y0, CAP, STONE)
  win(q, m, Y0 + 3, 3, 7)
  for (const s of [-11.2, -9.6, -3.6, -2, 2, 3.6, 9.6, 11.2]) classicalColumn(q, m + s, -1, Y0, CAP, 0.56, shade(STONE, 1.08), { order: 'corinthian', tier: 'mid', tag: plain, trim: TRIM })
  q.quad([[m - 14.5, CAP + 3, -1], [m + 14.5, CAP + 3, -1], [m, CAP + 8.2, -1], [m, CAP + 8.2, -1]], [0, 0, -1], UV, TRIM, FIXED)
  for (const s of [-1, 1]) {
    const a: [number, number, number] = [m + s * 15, CAP + 2.8, -1.4], b: [number, number, number] = [m, CAP + 8.6, -1.4]
    q.quad([a, b, [b[0], b[1] + 0.7, b[2]], [a[0], a[1] + 0.7, a[2]]], [0, 0, -1], UV, TRIM, FIXED)
    q.quad([[a[0], a[1] + 0.7, -1.4], [b[0], b[1] + 0.7, -1.4], [b[0], b[1] + 0.7, 2], [a[0], a[1] + 0.7, 2]], [s * 0.34, 0.94, 0], UV, TRIM, FIXED)
    fig(q, m + s * 7.4, CAP + 3, -0.6, 0.01, TRIM)
  }
  // a low figure in the tympanum: the bust and the groups of the real one, massed
  prism(q, m, -1.06, CAP + 3.4, CAP + 6.4, 1, 6, BAND, plain, 0.4)
  for (const s of [-1, 1]) q.quad([[m + s * 2, CAP + 3.3, -1.06], [m + s * 8.4, CAP + 3.3, -1.06], [m + s * 2, CAP + 5.4, -1.06], [m + s * 2, CAP + 5.4, -1.06]], [0, 0, -1], UV, BAND, FIXED)
}

/** A wing: its two faces (walk A→B: `right`, then `left` coming back), its ends, its roof. */
interface WingOpts { right: Face; left: Face; eaves: number; roof?: number; set?: number; flat?: boolean; gates?: Gate[]; dormers?: number; ends?: boolean; roofY?: number; endIn?: number }
function wing(out: MeshBuilder, A: P, B: P, D: number, o: WingOpts): void {
  const L = Math.hypot(B[0] - A[0], B[1] - A[1])
  const ex = (B[0] - A[0]) / L, ez = (B[1] - A[1]) / L
  const rx = ez, rz = -ex
  const h = D / 2
  const g = o.gates ?? []
  // the faces. `gates` count from A along the wing; going back on the left, from the other end
  // (each face's top, read off what it drew: a roof that starts above a lower face floated over a gap, owner #229)
  // (the LOWEST top along the face, in 2 m slices: its highest point is a frontispiece's pediment, and a wall carried up only from
  //  there left the whole length between the balustrade and the roof open, the Cour Carrée's sky showing through. Owner, 2026-12-07)
  const topOf = (t: MeshBuilder): number => {
    const bins = new Map<number, number>()
    for (let i = 0; i < t.positions.length; i += 3) { const k = Math.floor(t.positions[i] / 2); bins.set(k, Math.max(bins.get(k) ?? -Infinity, t.positions[i + 1])) }
    let m = Infinity
    for (const v of bins.values()) m = Math.min(m, v)
    return m
  }
  let topR = Infinity, topL = Infinity
  along(out, [A[0] + rx * h, A[1] + rz * h], [B[0] + rx * h, B[1] + rz * h], (q) => { o.right(q, L, g, D); topR = topOf(q) })
  along(out, [B[0] - rx * h, B[1] - rz * h], [A[0] - rx * h, A[1] - rz * h], (q) => { o.left(q, L, g.map((k) => ({ ...k, x: L - k.x })), D); topL = topOf(q) })
  const q = new MeshBuilder()
  // the wall carried up plain to where the roof starts, on a side whose face stops short of it (the right is −z here, the left +z)
  const rise = o.roofY ?? o.eaves
  // (a hair behind the face's plane, so where the face does reach higher it wins, not a flicker)
  const hi = h - 0.05
  if (topR < rise - 0.02) q.quad([[0, topR, -hi], [L, topR, -hi], [L, rise, -hi], [0, rise, -hi]], [0, 0, -1], UV, STONE, FIXED)
  if (topL < rise - 0.02) q.quad([[L, topL, hi], [0, topL, hi], [0, rise, hi], [L, rise, hi]], [0, 0, 1], UV, STONE, FIXED)
  // the ends (x along the wing, z = 0 its axis)
  // (`endIn` sets them back, for a wing whose end lies in the plane of its neighbour's face: the Colonnade's ends were the Cour
  //  Carrée's outer fronts, and flickered through their pilasters and strings)
  if (o.ends) {
    const e0 = o.endIn ?? 0, e1 = L - e0
    q.quad([[e0, LOW, -h], [e0, LOW, h], [e0, o.eaves, h], [e0, o.eaves, -h]], [-1, 0, 0], UV, STONE, FIXED)
    q.quad([[e1, LOW, h], [e1, LOW, -h], [e1, o.eaves, -h], [e1, o.eaves, h]], [1, 0, 0], UV, STONE, FIXED)
  }
  const ry = o.roofY ?? o.eaves
  if (o.flat) {
    q.quad([[0, ry - 0.1, -h], [L, ry - 0.1, -h], [L, ry - 0.1, h], [0, ry - 0.1, h]], [0, 1, 0], UV, LEAD, FIXED)
    // the low leads behind the balustrade
    roof(q, 1, L - 1, -h + 2.5, h - 2.5, ry, 1.2, 0.5, h - 2.6, LEAD)
  } else {
    const R = o.roof ?? 7
    const set = o.set ?? 3.6
    roof(q, 0, L, -h - 0.1, h + 0.1, ry, R, 0.01, set + 0.1, SLATE)
    q.quad([[0, ry + R + ZF, -h + set], [L, ry + R + ZF, -h + set], [L, ry + R + ZF, h - set], [0, ry + R + ZF, h - set]], [0, 1, 0], UV, shade(LEAD, 0.9), FIXED)
    if (o.dormers) {
      const n = Math.max(1, Math.round(L / o.dormers))
      for (let i = 0; i < n; i++) {
        const x = (i + 0.5) * (L / n)
        // (the −z slope's only: the other looks at a court or at a street too close under it to see it)
        dormer(q, x, ry + 0.2, -h + 1.1)
      }
    }
    // the chimney stacks on the ridge, court side (photographs: tall stone souches with a moulded cap, every few bays)
    const m = Math.round(L / CHIM_GAP)
    for (let i = 1; i < m; i++) {
      const x = (i * L) / m, z = -h + set + CHIM_D / 2 + 0.3
      block(q, x - CHIM_W / 2, x + CHIM_W / 2, z - CHIM_D / 2, z + CHIM_D / 2, ry + R - 1, ry + R + CHIM_H, STONE)
      block(q, x - CHIM_W / 2 - 0.15, x + CHIM_W / 2 + 0.15, z - CHIM_D / 2 - 0.15, z + CHIM_D / 2 + 0.15, ry + R + CHIM_H, ry + R + CHIM_H + 0.35, TRIM)
      for (const s of [-1, 1]) block(q, x - 0.2, x + 0.2, z + s * CHIM_D / 4 - 0.2, z + s * CHIM_D / 4 + 0.2, ry + R + CHIM_H + 0.35, ry + R + CHIM_H + 0.75, BAND)
    }
  }
  into(out, q, A, ex, ez)
}

/** The hip of a court's glazed roof (the turquoise of the aerial): a quadrilateral pitched in to its middle, with ribs. */
function glazed(out: MeshBuilder, ring: P[], y: number, h: number): void {
  const cx = ring.reduce((a, p) => a + p[0], 0) / ring.length
  const cz = ring.reduce((a, p) => a + p[1], 0) / ring.length
  const top = ring.map((p): P => [cx + (p[0] - cx) * 0.3, cz + (p[1] - cz) * 0.3])
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length], c = top[(i + 1) % ring.length], d = top[i]
    const n: [number, number, number] = [(a[0] + b[0]) / 2 - cx, 18, (a[1] + b[1]) / 2 - cz]
    const l = Math.hypot(n[0], n[1], n[2])
    out.quad([[a[0], y, a[1]], [b[0], y, b[1]], [c[0], y + h, c[1]], [d[0], y + h, d[1]]], [n[0] / l, n[1] / l, n[2] / l], UV, GLAZED, FIXED)
    // the ribs, up the slope
    for (let k = 1; k < 5; k++) {
      const t = k / 5
      const p: P = [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]
      const r: P = [d[0] + (c[0] - d[0]) * t, d[1] + (c[1] - d[1]) * t]
      const tx = b[0] - a[0], tz = b[1] - a[1]
      const tl = Math.hypot(tx, tz)
      const wx = (tx / tl) * 0.1, wz = (tz / tl) * 0.1
      out.quad([[p[0] - wx, y + 0.05, p[1] - wz], [p[0] + wx, y + 0.05, p[1] + wz], [r[0] + wx, y + h + 0.05, r[1] + wz], [r[0] - wx, y + h + 0.05, r[1] - wz]], [n[0] / l, n[1] / l, n[2] / l], UV, LEAD, FIXED)
    }
  }
  out.quad([[top[0][0], y + h, top[0][1]], [top[1][0], y + h, top[1][1]], [top[2][0], y + h, top[2][1]], [top[3 % top.length][0], y + h, top[3 % top.length][1]]], [0, 1, 0], UV, GLAZED, FIXED)
}

/** The shell of a pavilion, front and back open at a gate: its side walls, so a body has no inside to block the way through. */
function shell(q: MeshBuilder, hw: number, d: number, top: number): void {
  q.quad([[-hw, LOW, d], [-hw, LOW, 0], [-hw, top, 0], [-hw, top, d]], [-1, 0, 0], UV, STONE, FIXED)
  q.quad([[hw, LOW, 0], [hw, LOW, d], [hw, top, d], [hw, top, 0]], [1, 0, 0], UV, STONE, FIXED)
}

/**
 * The front of a Pavillon of the Sully kind, off its photograph: the x and y are the picture's, 0.0305 m to the pixel.
 */
function grandFront(p: MeshBuilder, name: string, hw: number, gates: number[], clock: boolean): void {
  // ---- the ground storey to y = 11.6: the middle arch between its rose columns, the side arches, the oculi
  const arches: { x: number; w: number; crown: number }[] = gates.map((x) => ({ x, w: 4.4, crown: 8.8 }))
  const blind = [{ x: -11.6, w: 4.4, crown: 8.8, depth: 1.8 }, { x: 11.6, w: 4.4, crown: 8.8, depth: 1.8 }, { x: 0, w: 4.8, crown: 8.8, depth: 1.6 }]
  const q = p
  groundOf(q, hw, 24.4, arches, blind)
  for (const x of [...new Set([-11.6, 11.6, 0, ...gates])]) if (!gates.some((g) => g !== x && Math.abs(g - x) < 3.6)) archRing(q, 0, x, 8.8 - 2.3, 2.3, 2.7, 0.15, TRIM, BAND, 6)
  for (const s of [-1, 1]) {
    if (!gates.some((g) => Math.abs(g - s * 3.75) < 2.6)) {
      prism(q, s * 3.75, -0.9, 1.2, 10.3, 0.46, 8, ROSE, plain)
      box(q, s * 3.75, 10.6, -0.9, 0.62, 0.3, 0.62, TRIM, FIXED)
      box(q, s * 3.75, 0.9, -0.9, 0.62, 0.3, 0.62, TRIM, FIXED)
    }
    // the door beside it, the oculus over the door
    if (!gates.some((g) => Math.abs(g - s * 6.6) < 3.8)) rectOn(q, '-z', 0, s * 6.6 - 1.3, s * 6.6 + 1.3, 1.2, 6, GLASS, 0.06)
    prism(q, s * 6.6, -0.05, 7.8, 9.8, 1, 8, GLASS, FIXED)
    // the pairs of attached columns on the ground storey and the first
    for (const c of [8.6, 9.8, 14.6]) prism(q, s * c, -0.32, 1.2, 10.6, 0.42, 6, TRIM, plain)
    for (const c of [8.5, 9.8]) prism(q, s * c, -0.32, 12.6, 19.2, 0.42, 6, TRIM, plain)
    prism(q, s * 3, -0.32, 12.6, 19.2, 0.42, 6, TRIM, plain)
    // the windows of the first floor and their rusticated flank
    win(q, s * 5.6, 13.2, 2.1, 5)
    win(q, s * 12, 13.2, 2.1, 4.4)
    pedimentOn(q, '-z', 0, s * 12 - 1.8, s * 12 + 1.8, 18, 0.9, 0.3 + 2 * ZF, TRIM) // (clear of the flank's fin at 0.3 and its grooves at 0.33)
    fin(q, s * hw - s * 1.2 - 1.2 + (s < 0 ? ZF : 0), s * hw - s * 1.2 + 1.2 - (s > 0 ? ZF : 0), 11.6, 23.4, 0.3, BAND) // (its outer end off the cornice's)
    for (let y = 12.5; y < 23; y += 0.75) rectOn(q, '-z', 0, s * hw - s * 1.2 - 1.2, s * hw - s * 1.2 + 1.2, y, y + 0.1, DEEP, 0.33)
    // the second floor's small windows, with their carved panels
    for (const x of [5.6, 12]) { win(q, s * x, 20.5, 1.6, 2, false); rectOn(q, '-z', 0, s * x + 1.15, s * x + 2.2, 20.4, 22.6, TRIM, 0.08) }
    // the figure on the shoulder, and the seated one on the wing's corner
    block(q, s * 14.5 - 0.8, s * 14.5 + 0.8, -0.7, 2, 24.4, 25.2, TRIM)
    fig(q, s * 14.5, 25.2, 0.6, 2.8, TRIM)
    // the volute that leads the wall up to the top storey
    q.quad([[s * 10, 24.5, -0.02], [s * 13, 24.5, -0.02], [s * 10, 28.4, -0.02], [s * 10, 28.4, -0.02]], [0, 0, -1], UV, TRIM, FIXED)
  }
  win(q, 0, 13, 3.1, 4.3)
  archOn(q, '-z', 0, 0, 17.3, 3.1, 1.8, GLASS)
  archRing(q, 0, 0, 17.4, 1.6, 2, 0.12, TRIM, BAND, 6)
  cornice(q, -hw, hw, 11, 12.2, 0.7, TRIM)
  cornice(q, -6.4, 6.4, 19.4, 20, 0.6, TRIM)
  sign(q, { type: 'flat', text: name, h: 0.42, w: 4.8, face: 'roman', colour: [0.82, 0.72, 0.5], tracking: 0.2, lit: 'none' }, { x: 0, y: 19.45, z: -0.63, heading: Math.PI })
  // the clock or a medallion
  if (clock) {
    prism(q, 0, -0.02, 20.2, 23.2, 0.01, 3, TRIM, FIXED)
    clockFace(q, 0, 21.8, -0.14, 0, -1, 1.2, { dial: [0.1, 0.1, 0.11], rim: [0.78, 0.62, 0.28], marks: [0.85, 0.72, 0.4], hands: [0.85, 0.72, 0.4] })
    for (const s of [-1, 1]) fig(q, s * 2.1, 20.2, -0.12, 2.6, TRIM)
  } else fin(q, -1.1, 1.1, 20.6, 22.8, 0.1, TRIM)
  cornice(q, -hw - 0.2, hw + 0.2, 23.4, 24.4, 1, TRIM)
  // ---- the top storey: x ±10, the arched windows, the caryatids
  const T = 1.2
  const F = (x: number, y: number): [number, number, number] => [x, y, T]
  q.quad([F(-10, 24.4), F(10, 24.4), F(10, 31), F(-10, 31)], [0, 0, -1], UV, STONE, FIXED)
  block(q, -10.4, 10.4, T - 0.5, T, 24.4, 25.4, TRIM)
  for (const x of [-5.4, 0, 5.4]) {
    q.quad([F(x - 1.5, 25.6), F(x + 1.5, 25.6), F(x + 1.5, 29), F(x - 1.5, 29)].map((v): [number, number, number] => [v[0], v[1], T - 0.05]) as [[number, number, number], [number, number, number], [number, number, number], [number, number, number]], [0, 0, -1], UV, GLASS, FIXED)
    for (let i = 0; i < 4; i++) {
      const a0 = (i / 4) * Math.PI, a1 = ((i + 1) / 4) * Math.PI
      q.quad([[x, 29, T - 0.05], [x + Math.cos(a0) * 1.5, 29 + Math.sin(a0) * 1.5, T - 0.05], [x + Math.cos(a1) * 1.5, 29 + Math.sin(a1) * 1.5, T - 0.05], [x, 29, T - 0.05]], [0, 0, -1], UV, GLASS, FIXED)
    }
    q.quad([[x - 0.03, 25.6, T - 0.08], [x + 0.03, 25.6, T - 0.08], [x + 0.03, 30.4, T - 0.08], [x - 0.03, 30.4, T - 0.08]], [0, 0, -1], UV, PANE, FIXED)
  }
  // the caryatids: in pairs at the corners and between the windows
  for (const x of [-9.4, -8.2, -2.7, 2.7, 8.2, 9.4]) fig(q, x, 25.4, T - 0.7, 5.2, TRIM)
  block(q, -11, 11, T - 1, T, 30.9, 31.8, TRIM)
  // the pediment, its figure massed
  q.quad([[-10.6, 31.8, T - 0.7], [10.6, 31.8, T - 0.7], [0, 35.4, T - 0.7], [0, 35.4, T - 0.7]], [0, 0, -1], UV, TRIM, FIXED)
  for (const s of [-1, 1]) {
    const a: [number, number, number] = [s * 11.3, 31.6, T - 1.1], b: [number, number, number] = [0, 35.8, T - 1.1]
    q.quad([a, b, [b[0], b[1] + 0.6, b[2]], [a[0], a[1] + 0.6, a[2]]], [0, 0, -1], UV, TRIM, FIXED)
    q.quad([[a[0], a[1] + 0.6, a[2]], [b[0], b[1] + 0.6, b[2]], [b[0], b[1] + 0.6, T + 1], [a[0], a[1] + 0.6, T + 1]], [s * 0.3, 0.95, 0], UV, TRIM, FIXED)
    q.quad([[s * 1.2, 32, T - 0.74], [s * 7, 32, T - 0.74], [s * 1.2, 34, T - 0.74], [s * 1.2, 34, T - 0.74]], [0, 0, -1], UV, BAND, FIXED)
  }
  prism(q, 0, T - 0.76, 32, 34.8, 0.9, 6, BAND, plain, 0.45)
}
/** A pavilion's front wall: `ground` is the wing's, in this frame with x from −hw. */
function groundOf(q: MeshBuilder, hw: number, top: number, gates: { x: number; w: number; crown: number }[], blind: { x: number; w: number; crown: number; depth: number }[]): void {
  const part = new MeshBuilder()
  ground(part, 2 * hw, top, gates.map((g) => ({ ...g, x: g.x + hw })), 16, blind.map((b) => ({ ...b, x: b.x + hw })))
  into(q, part, [-hw, 0], 1, 0)
}

interface PavOpts { hw: number; d: number; name: string; gates?: number[]; clock?: boolean; flag?: boolean; both?: boolean }
/** Sully, Richelieu, Denon: a body to the top of the third storey, a storey of caryatids narrower than it, the square dome. P is the middle of its front, f the way it looks. */
function grand(out: MeshBuilder, P0: P, f: P, o: PavOpts): void {
  const q = new MeshBuilder()
  const { hw, d } = o
  const gates = o.gates ?? []
  grandFront(q, o.name, hw, gates, o.clock ?? false)
  shell(q, hw, d, 24.4)
  // the back: the same front on the far side if it has one, a plain wall if not
  if (o.both) {
    const back = new MeshBuilder()
    grandFront(back, o.name, hw, gates.map((x) => -x), o.clock ?? false)
    into(q, back, [0, d], -1, 0)
  } else {
    const part = new MeshBuilder()
    ground(part, 2 * hw, 24.4, gates.map((x) => ({ x: hw - x, w: 4.4, crown: 8.8 })), 16)
    into(q, part, [hw, d], -1, 0)
  }
  // the top storey's flanks and lid, the square dome on it, in the photograph's lead with its pale ribs at the arrises
  const T = 1.2
  q.quad([[-10, 24.4, d - T], [-10, 24.4, T], [-10, 31.8, T], [-10, 31.8, d - T]], [-1, 0, 0], UV, STONE, FIXED)
  q.quad([[10, 24.4, T], [10, 24.4, d - T], [10, 31.8, d - T], [10, 31.8, T]], [1, 0, 0], UV, STONE, FIXED)
  block(q, -hw + ZF, hw - ZF, ZF, d - ZF, 24.2, 24.4, LEAD)
  const cz = d / 2
  squareDome(q, 0, cz, 31.8, 9.8, DOME_H, SLATE, 8, d / 2 - T - 0.3)
  // the crown
  const top = 31.8 + DOME_H - 0.5
  block(q, -2.8, 2.8, cz - 1.8, cz + 1.8, top, top + 0.7, GILT)
  for (const s of [-1, 1]) prism(q, s * 2.8, cz, top + 0.1, top + 1.7, 0.6, 5, GILT, FIXED, 0.2)
  prism(q, 0, cz, top + 0.7, top + 2.5, 0.8, 6, GILT, FIXED, 0.35)
  // the chimneys either side of the dome, as stone blocks
  for (const s of [-1, 1]) {
    const ch = 31.8 + DOME_H * 0.75
    block(q, s * 8.8 - 0.9, s * 8.8 + 0.9, cz - 1.4, cz + 1.4, 31.8, ch, STONE)
    block(q, s * 8.8 - 1.1, s * 8.8 + 1.1, cz - 1.6, cz + 1.6, ch, ch + 0.5, TRIM)
  }
  if (o.flag) {
    prism(q, 0, cz, 31.8 + DOME_H + 2, 31.8 + DOME_H + 8.6, 0.07, 4, DARK, FIXED)
    const flag: Rgb[] = [hex('#1d3f8c'), hex('#eeeeee'), hex('#c8202f')]
    for (let i = 0; i < 3; i++) {
      q.quad([[0.05 + i * 0.75, 45 + DOME_H - 6.4, cz], [0.8 + i * 0.75, 45.1 + DOME_H - 6.4, cz], [0.8 + i * 0.75, 46.9 + DOME_H - 6.4, cz], [0.05 + i * 0.75, 46.8 + DOME_H - 6.4, cz]], [0, 0, -1], UV, flag[i], FIXED)
      q.quad([[0.8 + i * 0.75, 45.1 + DOME_H - 6.4, cz], [0.05 + i * 0.75, 45 + DOME_H - 6.4, cz], [0.05 + i * 0.75, 46.8 + DOME_H - 6.4, cz], [0.8 + i * 0.75, 46.9 + DOME_H - 6.4, cz]], [0, 0, 1], UV, flag[i], FIXED)
    }
  }
  placePav(out, q, P0, f)
}
function placePav(out: MeshBuilder, q: MeshBuilder, P0: P, f: P): void {
  const l = Math.hypot(f[0], f[1])
  const fx = f[0] / l, fz = f[1] / l
  // local x runs along e, with −z out: e = (−fz, fx)
  into(out, q, P0, -fz, fx)
}

/** Flore, Marsan, and the lesser ones: a storeyed body, a tall truncated roof with its great lucarne and crest. */
function roofPav(out: MeshBuilder, P0: P, f: P, o: { hw: number; d: number; eaves: number; rise: number; order?: boolean }): void {
  const q = new MeshBuilder()
  const { hw, d, eaves, rise } = o
  const side = (p: MeshBuilder, W: number): void => {
    ground(p, 2 * W, eaves, [], 8, [], STONE, [0.6, 8.2])
    const n = Math.max(2, Math.round((2 * W) / 6.2))
    const b = (2 * W) / n
    const tiers = eaves > 27 ? [[2, 6, true], [10.2, 6.4, false], [18.4, 4.8, false]] as const : [[2, 5, true], [10, 6, false]] as const
    for (let i = 0; i < n; i++) {
      const x = (i + 0.5) * b
      for (const [y, h, arched] of tiers) {
        if (arched) archOn(p, '-z', 0, x, y, 2.5, h, GLASS)
        else win(p, x, y, 2.2, h)
      }
      pedimentOn(p, '-z', 0, x - 1.7, x + 1.7, 16.9, 0.9, 0.28, TRIM)
    }
    fin(p, ZF, 1.3, 1, eaves - 1.4, 0.3, BAND)
    fin(p, 2 * W - 1.3, 2 * W - ZF, 1, eaves - 1.4, 0.3, BAND)
    cornice(p, 0, 2 * W, 8.2, 8.9, 0.45, TRIM)
    cornice(p, 0, 2 * W, eaves - 1.4, eaves, 0.9, TRIM)
  }
  for (const [A, c, s, W] of [[[-hw, 0], 1, 0, hw], [[hw, 0], 0, 1, d / 2], [[hw, d], -1, 0, hw], [[-hw, d], 0, -1, d / 2]] as [P, number, number, number][]) {
    const part = new MeshBuilder()
    side(part, W)
    into(q, part, A, c, s)
  }
  // the roof: tall, its top cut flat, a crest of lead round the flat
  const top = Math.min(hw, d / 2) * 0.42
  // the roof's profile convex, as the photographs show the Napoléon III pavilions' (a quarter-ellipse in PAV_BANDS bands to the flat)
  const W = hw + 0.2, Z = d / 2 + 0.2, cz = d / 2
  for (let k = 0; k < PAV_BANDS; k++) {
    const a0 = (k / PAV_BANDS) * Math.PI / 2, a1 = ((k + 1) / PAV_BANDS) * Math.PI / 2
    const f0 = Math.pow(Math.cos(a0), PAV_BULGE), f1 = Math.pow(Math.cos(a1), PAV_BULGE)
    const wx0 = top + (W - top) * f0, wx1 = top + (W - top) * f1
    const wz0 = top + (Z - top) * f0, wz1 = top + (Z - top) * f1
    const y0 = eaves + rise * Math.sin(a0), y1 = eaves + rise * Math.sin(a1)
    roof(q, -wx0, wx0, cz - wz0, cz + wz0, y0, y1 - y0, wx0 - wx1, wz0 - wz1, SLATE)
  }
  for (const [x0, x1, z0, z1] of [[-top, top, d / 2 - top - 0.05, d / 2 - top + 0.05], [-top, top, d / 2 + top - 0.05, d / 2 + top + 0.05], [-top - 0.05, -top + 0.05, d / 2 - top, d / 2 + top], [top - 0.05, top + 0.05, d / 2 - top, d / 2 + top]]) block(q, x0, x1, z0, z1, eaves + rise, eaves + rise + 0.8, DARK)
  // the great lucarne in its front, and one each side
  const y = eaves + 0.2
  block(q, -3, 3, 0.2, 3.4, y, y + 5, TRIM)
  win(q, 0, y + 0.6, 2.4, 3.6)
  q.quad([[-3.5, y + 5, 0.2], [3.5, y + 5, 0.2], [0, y + 7, 0.2], [0, y + 7, 0.2]], [0, 0, -1], UV, TRIM, FIXED)
  for (const s of [-1, 1]) q.quad([[s * 3.5, y + 5, 0.2], [0, y + 7, 0.2], [0, y + 7, 3.4], [s * 3.5, y + 5, 3.4]], [s * 0.5, 0.86, 0], UV, SLATE, FIXED)
  placePav(out, q, P0, f)
}

export function louvrePalace(out: MeshBuilder): void {
  const v0 = out.positions.length / 3, i0 = out.indices.length
  const nap = napoleon(true)
  const car = napoleon(false)
  const cc = courCarree(3.4)
  // (each court face from corner to corner: CC_CORNERS)
  const [ccW, ccN, ccS, ccE] = CC_CORNERS.map(([c0, c1]) => between(cc, c0, c1))

  // ---- the Cour Carrée: W, N, S and E
  wing(out, [73.5, -103], [108.5, 1.5], 19, { left: nap, right: ccW, eaves: 24, roof: 9, set: 4, dormers: 13, gates: [{ x: 56.5, w: 5, crown: 8.6 }] })
  wing(out, [107, 15], [255, -36], 25, { right: ccN, left: perrault, eaves: 27, flat: true, roofY: 27, ends: true, gates: [{ x: 76.2, w: 5, crown: 8.6 }] })
  wing(out, [57.7, -113.5], [213.7, -167.5], 33, { right: perrault, left: ccS, eaves: 27, flat: true, roofY: 27, ends: true, gates: [{ x: 82.2, w: 5, crown: 8.6 }] })
  wing(out, [194.8, -178.4], [251.8, -13.4], 28, { right: colonnade, left: ccE, eaves: 28, flat: true, roofY: 28, ends: true, endIn: 0.25, gates: [{ x: 87, w: 5, crown: 8 }] })

  // ---- the Cour Napoléon: the Richelieu and Denon ranges, their flanks
  wing(out, [-95.7, 96.4], [60.3, 34.4], 18, { right: nap, left: inner, eaves: 20.5, roof: 8, set: 3.6, dormers: 13.6, gates: [{ x: 79.9, w: 4.4, crown: 8.8 }, { x: RICHELIEU_PASSAGE_S, w: 4.4, crown: 8.8 }, { x: 92.9, w: 4.4, crown: 8.8 }] })
  wing(out, [55.7, -115.4], [-142.3, -40.4], 18, { right: nap, left: inner, eaves: 20.5, roof: 8, set: 3.6, dormers: 13.6 })
  wing(out, [-87, 92], [-70, 150], 16, { left: car, right: inner, eaves: 20.5, roof: 8, set: 3.4, dormers: 13.6 })
  wing(out, [-160, -93], [-140, -39], 16, { left: car, right: inner, eaves: 20.5, roof: 8, set: 3.4, dormers: 13.6 })

  // ---- the Rue de Rivoli's range, the Rohan guichets, Marsan
  const rohan: Gate[] = [{ x: 102.9, w: 3.4, crown: 6.5 }, { x: 218, w: 3.4, crown: 6.5 }, { x: 226.4, w: 6.3, crown: 9 }, { x: 234.7, w: 6.3, crown: 9 }, { x: 242.9, w: 6.3, crown: 9 }, { x: 251.5, w: 6.3, crown: 9 }, { x: 259.6, w: 3.4, crown: 6.5 }]
  wing(out, [-310, 272], [-67.3, 153.5], 24, { right: car, left: rivoli, eaves: 20, roof: 7.5, set: 3.8, dormers: 11, gates: rohan })
  // (the Passage Richelieu's way out to the Rivoli: the ride crosses this range's middle at s 82, from 81.1 on the street to 82.9
  //  on the court — at 80 and 4.5 m wide the rider ran into the arch's inner wall, owner 2026-12-08)
  wing(out, [-67.3, 153.5], [108, 68], 24, { right: inner, left: rivoli, eaves: 20, roof: 7.5, set: 3.8, dormers: 11, gates: [{ x: 82, w: 5, crown: 7.5 }] })

  // ---- the Grande Galerie: east of the guichets and west of them
  wing(out, [-187.2, -88.5], [15.8, -164.5], 16, { right: seine, left: inner, eaves: 19.9, roof: 8, set: 3.6, dormers: 15.2 })
  // (the first great arch at 201.1, not 200.2: the Place du Carrousel's road (OSM 202207) enters it 0.4 m past the jamb, owner 2026-12-08)
  const guichets: Gate[] = [{ x: 76.3, w: 3.6, crown: 6.5 }, { x: 186.8, w: 3.6, crown: 7 }, { x: 201.1, w: 7.4, crown: 11 }, { x: 210.7, w: 7.4, crown: 11 }, { x: 221.1, w: 7.4, crown: 11 }, { x: 234.5, w: 3.6, crown: 7 }]
  wing(out, [-413.8, -6.1], [-186.8, -87.1], 19, { right: seine, left: car, eaves: 19.9, roof: 8, set: 3.6, dormers: 15.2, gates: guichets })
  // the Pavillon des Sessions' range to the Carrousel
  wing(out, [-316, -30], [-256, -52], 22, { right: inner, left: car, eaves: 20.5, roof: 7, set: 3.4, ends: true })

  // ---- what stands between the Denon courts, and the mass of the Salon Carré and the Galerie d'Apollon to the river
  wing(out, [-70, -70], [-84, -122], 24, { right: inner, left: inner, eaves: 19, roof: 6, set: 3 })
  wing(out, [18, -93], [-2, -160], 48, { right: inner, left: inner, eaves: 20, roof: 10, set: 6, ends: true })
  // the cross range over the Passage Richelieu, carried on nothing but its glass walls from the first floor up
  const pass = new MeshBuilder()
  // (a slab over the passage, and the glazed walls either side of the way)
  block(pass, 0, 64, -9, 9, 10.5, 12, shade(STONE, 0.8))
  for (const s of [-1, 1]) block(pass, 0, 64, s * 4.4 - 0.05, s * 4.4 + 0.05, 0, 10.5, [0.34, 0.42, 0.44])
  roof(pass, 0, 64, -9, 9, 12, 5, 0.01, 8.8, SLATE)
  {
    const L = Math.hypot(24, 63)
    into(out, pass, [-14, 66], 24 / L, 63 / L)
  }
  wing(out, [62, 25], [84, 88], 10, { right: inner, left: inner, eaves: 20, roof: 5, set: 3 })
  // the range that shuts the Richelieu block on the east, to the Rue de l'Amiral-de-Coligny
  wing(out, [101, 83], [83, 32], 24, { right: inner, left: rivoli, eaves: 20, roof: 7.5, set: 3.8, ends: true })

  // ---- the three glazed courts, off the outline's own courtyards
  glazed(out, [[-74, 100], [-58, 139], [-8, 114], [-21, 80]], 14, 9)
  glazed(out, [[1, 72], [8, 93], [14, 104], [62, 81], [52, 52]], 14, 9)
  glazed(out, [[65, 47], [76, 74], [93, 66], [84, 40]], 14, 7)

  // ---- the pavilions
  const toS: P = [-0.369, -0.929]
  const toN: P = [0.369, 0.929]
  grand(out, [78.5, -47], [-0.948, 0.318], { hw: 18, d: 27, name: 'PAVILLON SULLY', gates: [0], clock: true, flag: true, both: true })
  grand(out, [-16, 54], toS, { hw: 14.5, d: 20, name: 'PAVILLON RICHELIEU', gates: [-9.6, RICHELIEU_PASSAGE_X, 3.9] })
  grand(out, [-61, -63.5], toN, { hw: 14.5, d: 20, name: 'PAVILLON DENON' })
  roofPav(out, [64, 22], toS, { hw: 9.5, d: 18, eaves: 21, rise: 9 })
  roofPav(out, [31, -96], toN, { hw: 9.5, d: 18, eaves: 21, rise: 9 })
  roofPav(out, [-92, 90], toS, { hw: 9, d: 18, eaves: 21, rise: 9 })
  roofPav(out, [-134, -35], toN, { hw: 9, d: 18, eaves: 21, rise: 9 })
  // the Pavillon de la Bibliothèque on the Rivoli, the Rohan over its guichets, Lesdiguières and La Trémoille over the Seine
  roofPav(out, [-3, 135], [0.439, 0.899], { hw: 9, d: 18, eaves: 22, rise: 9 })
  roofPav(out, [-52, 150], [-0.439, -0.899], { hw: 8, d: 18, eaves: 22, rise: 8 })
  roofPav(out, [-254, -66], [-0.336, -0.942], { hw: 10, d: 16, eaves: 22, rise: 8 })
  roofPav(out, [-330, -35], [-0.336, -0.942], { hw: 10, d: 16, eaves: 22, rise: 8 })
  // Flore and Marsan, the palace's two great ends
  roofPav(out, [-434, -16.5], [-0.447, -0.894], { hw: 12.5, d: 29, eaves: 28, rise: 15 })
  roofPav(out, [-311.5, 269.5], [-0.9, 0.433], { hw: 15, d: 28, eaves: 28, rise: 15 })
  stonework(out, v0, i0)
}
