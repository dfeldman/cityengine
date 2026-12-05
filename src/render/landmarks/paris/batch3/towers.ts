/**
 * Batch 3's towers (2026-10-31; docs/landmarks/PARIS-BATCHES.md; owner, 2026-10-30: "may in some cases just be a high-rise or shopping center that is highly visible and unusual even if it is not a conventional destination"). Silhouette and colour first:
 * these are read from two kilometres off, across the roofs. The Orgues de Flandre's stepped pipes, the Tour Totem's bundles on their trunk, the round Super-Italie, the Front de Seine's and the Olympiades's dozen-odd tall boxes each in its own skin
 * (tower.ts's grammar on OSM's own outline), the Y of the Tripode. Every outline is `fit.ring`; every height the manifest's.
 */
import { capPolygon, type MeshBuilder } from '../../../buildings.ts'
import { MeshBuilder as MB } from '../../../buildings.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { boxAlong, edgeAt } from '../../parts.ts'
import type { Fit } from '../../fit.ts'
import { block, hex, placed, prism, shade, type Rgb } from '../../kit.ts'
import { faceBand, insetRing, tower, towerRing, type Face, type TowerSpec } from '../../tower.ts'
import { bandRound, capRound } from '../palaces/showfront.ts'

const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
const hash = (a: number, b: number): number => { const v = Math.sin(a * 12.9898 + b * 78.233) * 43758.5453; return v - Math.floor(v) }

/* ------------------------------------------------------------------------------------------- Les Orgues de Flandre */

/**
 * LES ORGUES DE FLANDRE (Martin Schulz van Treeck, 1974–80; Avenue de Flandre, 2 000 flats: Prélude 123 m, Fugue 108, Cantate 101, Sonate 90 and the long blocks at 48): every flat a bay of raw concrete stood out from the wall, so that the towers
 * are bundles of pipes, each stopping at its own height: an organ, and from the Bassin de la Villette the one skyline of its kind in Paris. Heights from pss-archi's list; the pipes from memory of photographs, as the sources I could read don't describe them; OSM's zigzag outline is the bundle's plan. Pipes the width of a room or two run round
 * every wall, standing out by a metre or two, and stop `steps` floors or fewer under the top; the corners stop soonest, so the crown stairs in. The core is a dark rough stump behind them.
 */
// tunables (Commons photo 27199297528, 2026-12-04): the towers are pale cream tile, the pipes ~2 rooms wide, windows in vertical strips
export const ORGUES_TOWER_COLOUR = '#e6e0d2', ORGUES_BLOC_COLOUR = '#d6cfbf', ORGUES_PIPE_W = 3.6
export const ORGUES_BEIGE = '#cdb898', ORGUES_BEIGE_SHARE = 0.25
export function organ(out: MeshBuilder, fit: Fit, o: { steps: number; floor?: number; low?: boolean; colour?: string }): void {
  const ring = towerRing(fit), H = fit.height, floor = o.floor ?? 3.05
  const C = hex(o.colour ?? ORGUES_BLOC_COLOUR), GLASS: Rgb = hex('#232a30'), DK = shade(C, 0.72)
  const core = insetRing(ring, 1.2)
  const coreTop = H - (o.low ? 1.5 : 3) * floor
  faceBand(out, core, 0, coreTop, { kind: 'blank', wall: DK, material: 'concrete' })
  capPolygon(out, core, coreTop, shade(C, 0.62), 0)
  let cx = 0, cz = 0
  for (const p of ring) { cx += p.x / ring.length; cz += p.z / ring.length }
  const R = Math.max(...ring.map((p) => Math.hypot(p.x - cx, p.z - cz)))
  for (let i = 0; i < ring.length; i++) {
    const e = edgeAt(ring, i)
    if (e.L < 1.2) continue
    const n = Math.max(1, Math.round(e.L / ORGUES_PIPE_W))
    const w = e.L / n
    for (let k = 0; k < n; k++) {
      const u = (k + 0.5) * w
      const x = e.a.x + e.tx * u, z = e.a.z + e.tz * u
      // (far from the middle stops soonest: the crown stairs in; and a little at random, as the flats do)
      const far = Math.hypot(x - cx, z - cz) / R
      const drop = Math.round(hash(x, z) * (o.steps * 0.5) + far * far * o.steps * 0.75)
      const top = H - drop * floor
      const d = 0.8 + hash(z, x) * 1.3
      const tone = 0.9 + hash(x + 3, z) * 0.2
      const beige = hash(x + 7, z + 5) < ORGUES_BEIGE_SHARE
      const hx = w / 2 - 0.12, hy = top / 2, hz = (d + 1.2) / 2
      boxAlong(out, x + e.nx * (d - 1.2) / 2, hy, z + e.nz * (d - 1.2) / 2, hx, hy, hz, e.heading, shade(beige ? hex(ORGUES_BEIGE) : C, tone))
      // a window to a floor on the pipe's face, and a slit on its side every other: what makes a pipe a pipe at riding distance
      const P = (t: number, y: number, dd: number): [number, number, number] => [x + e.tx * t + e.nx * dd, y, z + e.tz * t + e.nz * dd]
      const nn: [number, number, number] = [e.nx, 0, e.nz]
      for (let y = 3.2; y < top - 1.8; y += floor) {
        const ww = Math.min(hx - 0.25, 1.15 + hash(k, y) * 0.35)
        out.quad([P(-ww, y, d + 0.05), P(ww, y, d + 0.05), P(ww, y + 1.9, d + 0.05), P(-ww, y + 1.9, d + 0.05)], nn, UV, GLASS, 0)
      }
    }
  }
}
export const orguesBloc = (out: MeshBuilder, fit: Fit): void => organ(out, fit, { steps: 7, low: true, floor: 3 })

/* --------------------------------------------------------------------------------------------------- La Tour Totem */

/**
 * LA TOUR TOTEM (Andrault and Parat, 1976–79; quai de Grenelle, 100 m, 31 floors): the Front de Seine's one odd tower. Four raw concrete columns and their beams stand as a tree, and the flats hang in bundles off 14 m cantilevers: glazed boxes, in clusters,
 * each cluster turned and shifted on the one below, so the outline is lumps on a trunk (fr.wikipedia; OSM's relation/6066445 is the pinwheel of the bundles). Six storeys of bundle, pale frame and bronze glass; the four columns plain below and above them.
 */
export function tourTotem(out: MeshBuilder, fit: Fit): void {
  const H = Math.min(fit.height || 96, 100)
  const C = hex('#a29a8a'), CD = shade(C, 0.78), G = hex('#544f46'), F = hex('#b7b0a0')
  const y0 = 9
  // the trunk: four columns and the core between them, to the top and past it
  for (const [x, z] of [[-4.2, -4.2], [4.2, -4.2], [4.2, 4.2], [-4.2, 4.2]] as const) block(out, x - 1.3, x + 1.3, z - 1.3, z + 1.3, 0, H + 3, C)
  block(out, -3, 3, -3, 3, 0, H - 2, CD)
  // the bundles, stack by stack; quadrants rise out of step, so no two heights meet and the top is broken
  const tiers = 6
  const tierH = (H - y0) / tiers
  for (let q = 0; q < 4; q++) {
    const a = (q * Math.PI) / 2
    const local = new MB()
    for (let t = 0; t < tiers; t++) {
      const base = y0 + t * tierH + (q % 2) * tierH * 0.42 + (q === 3 ? tierH * 0.2 : 0)
      const top = Math.min(base + tierH - 0.5, H + (q % 2 ? 1.5 : 0))
      if (top - base < 6) continue
      // alternately a box square to the trunk and pushed out along one arm or the other
      const far = t % 2 === 0
      const x0 = far ? 2 : 6, x1 = far ? 19.5 : 15
      const z0 = far ? 3.5 : 1, z1 = far ? 13 : 19.5
      block(local, x0, x1, z0, z1, base, top, G)
      // the concrete tray under it and the beam back to the trunk
      block(local, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, base - 0.9, base, F)
      block(local, 2, x1, (z0 + z1) / 2 - 0.8, (z0 + z1) / 2 + 0.8, base - 1.4, base - 0.1, C)
      block(local, x0 - 0.2, x1 + 0.2, z0 - 0.2, z1 + 0.2, top, top + 0.45, F)
      // floors and mullions in pale on its outer faces
      const floors = Math.round((top - base) / 3.05)
      for (let f = 1; f < floors; f++) {
        const y = base + ((top - base) * f) / floors
        for (const [nx, nz, a0, b0, a1, b1] of [[1, 0, x1, z0, x1, z1], [0, 1, x1, z1, x0, z1], [-1, 0, x0, z1, x0, z0], [0, -1, x0, z0, x1, z0]] as const) {
          local.quad([[a0 + nx * 0.05, y - 0.16, b0 + nz * 0.05], [a1 + nx * 0.05, y - 0.16, b1 + nz * 0.05], [a1 + nx * 0.05, y + 0.16, b1 + nz * 0.05], [a0 + nx * 0.05, y + 0.16, b0 + nz * 0.05]], [nx, 0, nz], UV, F, 0)
        }
      }
      for (let k = 1; k <= 3; k++) {
        const x = x0 + ((x1 - x0) * k) / 4, z = z0 + ((z1 - z0) * k) / 4
        for (const [p, nn] of [[[x, z1 + 0.06], [0, 1]], [[x, z0 - 0.06], [0, -1]], [[x1 + 0.06, z], [1, 0]], [[x0 - 0.06, z], [-1, 0]]] as const) {
          const sx = nn[1] !== 0 ? 0.13 : 0, sz = nn[0] !== 0 ? 0.13 : 0
          local.quad([[p[0] - sx, base, p[1] - sz], [p[0] + sx, base, p[1] + sz], [p[0] + sx, top, p[1] + sz], [p[0] - sx, top, p[1] - sz]], [nn[0], 0, nn[1]], UV, F, 0)
        }
      }
    }
    placed(out, local, a, 0, 0)
  }
}

/* ------------------------------------------------------------------------------------------- La Tour Super-Italie */

/**
 * LA TOUR SUPER-ITALIE (Maurice Novarina, 1974; Avenue d'Italie, 112 m, 38 floors): "the round tower", the only one in a district of boxes. Aerial 48.8219 2.3594: an oval, 29 × 33 m, its balconies a pale ribbon round every floor, and the flat box of the lifts on its roof.
 */
export function superItalie(out: MeshBuilder, fit: Fit): void {
  const H = fit.height > 80 ? fit.height : 112
  const rx = Math.max(10, fit.hx), rz = Math.max(10, fit.hz)
  const SP = hex('#a59a86'), DK = hex('#3a3a39'), a0 = -Math.PI, a1 = Math.PI, segs = 28
  bandRound(out, 0, 0, rx - 0.8, rz - 0.8, a0, a1, 0, H, DK, { segs })
  const floor = H / 38
  for (let k = 0; k < 38; k++) {
    const y = k * floor
    bandRound(out, 0, 0, rx, rz, a0, a1, y + floor - 1.05, y + floor, SP, { segs })
    capRound(out, 0, 0, rx, rz, a0, a1, y + floor, SP, true, 2 + (k === 37 ? segs : 0))
  }
  // the ground floor glazed behind its columns
  bandRound(out, 0, 0, rx - 0.5, rz - 0.5, a0, a1, 0, 5.2, hex('#505b60'), { segs })
  capRound(out, 0, 0, rx, rz, a0, a1, H, SP, true, segs)
  // the roof's lift house and its parapet
  block(out, -rx * 0.55, rx * 0.55, -rz * 0.45, rz * 0.45, H, H + 4.5, hex('#8d8676'))
  block(out, -rx * 0.2, rx * 0.2, -rz * 0.2, rz * 0.2, H + 4.5, H + 7, hex('#8d8676'))
  bandRound(out, 0, 0, rx + 0.1, rz + 0.1, a0, a1, H, H + 1.2, shade(SP, 1.1), { segs })
}

/* ---------------------------------------------------------------------------- the rest: tower.ts on OSM's own outline */

const band = (wall: string, glass: string, solid = 0.5, floor = 3.05): Face => ({ kind: 'bands', wall: hex(wall), glass: hex(glass), solid, floor, material: 'concrete' })
const fins = (wall: string, glass: string, pitch = 2.7, solid = 0.42, depth = 0.45, floor = 2.9): Face => ({ kind: 'fins', wall: hex(wall), glass: hex(glass), pitch, solid, depth, floor, material: 'concrete' })
const raised = (spec: TowerSpec) => (out: MeshBuilder, fit: Fit): void => tower(out, fit, spec)

/**
 * THE FRONT DE SEINE (Pottier, Proux, Marty and Lopez, 1967–90; "Beaugrenelle"): twenty towers of about 98 m on a 2-level slab, the one piece of the Plan d'urbanisme of the 1960s that went up. From the Pont de Grenelle or the Eiffel Tower, a palisade of flat tops, each its own
 * skin: pale ribbed concrete and bronze glass; dark curtain; white balconies. Tones are from the aerial's roofs and memory of photographs; which tower has which skin is the part most worth a street-view check. Tour Cristal's mirror is the exception: lit up pale, with its frame, so it doesn't read as a dark box.
 */
/* Tones from Commons photos (2026-12-04, P1040960 and Beaugrenelle @ Paris 25530225466): pale grey concrete grids with mid
 * blue-grey glass, a few blue curtain-wall towers, one brick-red; nothing near black. Tune here. */
const FDS_WALL = '#c4c0b6', FDS_GLASS = '#7a868e', FDS_PALE = '#d6d3cb', FDS_BLUE = '#7d93a3', FDS_RED = '#8e4636'
const FDS: TowerSpec = {
  height: 98, roof: hex('#9a978e'),
  base: { height: 7, face: { kind: 'curtain', wall: hex('#6b6c6c'), glass: hex('#46525a'), pitch: 2.4, floor: 3.5 } },
  tiers: [{ to: 1, face: band(FDS_WALL, FDS_GLASS, 0.62) }],
  crown: { kind: 'parapet', height: 1.1, colour: hex('#cfcbc0') },
  penthouse: 2,
}
export const fdsRibbed = raised({ ...FDS, tiers: [{ to: 1, face: fins(FDS_WALL, FDS_GLASS, 2.5, 0.6, 0.5) }] })
export const fdsBanded = raised(FDS)
export const fdsBalcon = raised({ ...FDS, tiers: [{ to: 1, face: band(FDS_PALE, '#7d878e', 0.55) }], crown: { kind: 'parapet', height: 1.4, colour: hex('#dedbd3') } })
export const fdsBronze = raised({ ...FDS, tiers: [{ to: 1, face: band(FDS_RED, '#3e3a38', 0.55) }], roof: hex('#6e5148') })
export const fdsCristal = raised({ ...FDS, roof: hex('#7c8a91'), tiers: [{ to: 1, face: { kind: 'curtain', wall: hex('#b9c4ca'), glass: hex(FDS_BLUE), pitch: 2.4, floor: 3.4 } }], crown: { kind: 'parapet', height: 2, colour: hex('#b3bec2') } })
/** the Tour Mirabeau's offices, a fat stepped block (way/53447028, 50 m on a square of 73 m) and Le Village beside: a brown curtain over its ring */
export const fdsMirabeau = raised({ ...FDS, height: 50, roof: hex('#6d675a'), tiers: [{ to: 0.7, face: { kind: 'bands', wall: hex('#8a7c69'), glass: hex('#45413c'), solid: 0.4, floor: 3.2 } }, { to: 1, inset: 5, face: { kind: 'bands', wall: hex('#8a7c69'), glass: hex('#45413c'), solid: 0.4, floor: 3.2 } }] })

/**
 * LES OLYMPIADES (Michel Holley, 1969–77, on the Gare des Gobelins's goods yard): towers named for Olympic cities standing on a dalle over the lorries. Sandblasted precast panels on a 6 m module, ribbed in a hyperbolic section: from far off they're vertical stripes (fr.wikipedia). The bars are grids.
 */
const OLY: TowerSpec = {
  height: 104, roof: hex('#7f7a6f'),
  tiers: [{ to: 1, face: fins('#726d60', '#2b2e30', 3, 0.5, 0.55, 2.9) }],
  crown: { kind: 'parapet', height: 1.2, colour: hex('#a09a8a') },
  penthouse: 2,
}
export const olympiadesTower = raised(OLY)
export const olympiadesPale = raised({ ...OLY, tiers: [{ to: 1, face: fins('#8a8474', '#2f3233', 3, 0.5, 0.55, 2.9) }] })
export const olympiadesRust = raised({ ...OLY, tiers: [{ to: 1, face: fins('#6a5a4c', '#2c2a28', 3, 0.5, 0.55, 2.9) }] })
/** the bars (Rome, Grenoble, Olympie, Squaw Valley): long slabs of pale balcony bands, a rust-orange panel in about one bay in RUST_SHARE (owner's street views, Dec 2022) */
const BAR: TowerSpec = { ...OLY, height: 52, tiers: [{ to: 1, face: band('#b3ab9c', '#3a3d3e', 0.42, 2.9) }], crown: { kind: 'parapet', height: 1.2, colour: hex('#bdb6a8') }, penthouse: 0 }
const RUST = hex('#b4643c'), RUST_SHARE = 0.22, BAR_BAY = 3, BAR_FLOOR = 2.9
export function olympiadesBar(out: MeshBuilder, fit: Fit): void {
  tower(out, fit, BAR)
  const ring = towerRing(fit), H = fit.height || 52
  for (let i = 0; i < ring.length; i++) {
    const e = edgeAt(ring, i)
    if (e.L < 8) continue
    const n = Math.floor(e.L / BAR_BAY)
    for (let k = 0; k < n; k++) for (let f = 1; f * BAR_FLOOR < H - 3; f++) {
      if (hash(i * 131 + k, f) > RUST_SHARE) continue
      const t0 = (k + 0.1) * BAR_BAY, t1 = (k + 0.9) * BAR_BAY, y0 = f * BAR_FLOOR + 0.1, y1 = y0 + BAR_FLOOR * 0.55
      const p = (t: number, y: number): [number, number, number] => [e.a.x + e.tx * t + e.nx * 0.08, y, e.a.z + e.tz * t + e.nz * 0.08]
      out.quad([p(t0, y0), p(t1, y0), p(t1, y1), p(t0, y1)], [e.nx, 0, e.nz], UV, shade(RUST, 0.9 + hash(k, f) * 0.2), surfaceTag('panel'))
    }
  }
}

/** LE TRIPODE (Ivry's edge; way/149277208; aerial 48.8224 2.3991): a Y of three identical arms, 60 m off its shadow, ribbon windows in cream panels: one of the odd shapes on the Périphérique. The Y is OSM's outline. */
export const tripode = raised({ height: 60, roof: hex('#6b6456'), tiers: [{ to: 1, face: { kind: 'bands', wall: hex('#9a8d72'), glass: hex('#3a3734'), solid: 0.5, floor: 3 } }], crown: { kind: 'parapet', height: 1.1, colour: hex('#a89b80') }, penthouse: 1 })

/**
 * THE MAINE-MONTPARNASSE's BASE (Beaudouin, Cassan, de Marien, Saubot, 1973; way/23936267): what the Tour stands on, a low long block in the tower's dark bronze curtain with a broad concrete fascia at each floor and a canopy over the shops along the Rue de l'Arrivée. OSM's massing is right, if tan, and it reads with the tower only if it's the tower's colour.
 */
export const maineMontparnasse = raised({
  height: 24, roof: hex('#5d5a52'),
  base: { height: 5.5, face: { kind: 'curtain', wall: hex('#45433e'), glass: hex('#3e4a50'), pitch: 3, floor: 5.5 }, canopy: { depth: 2.4, colour: hex('#2d2c2a') } },
  tiers: [{ to: 1, face: { kind: 'bands', wall: hex('#55524a'), glass: hex('#2a2926'), solid: 0.42, floor: 4.5 } }],
  crown: { kind: 'parapet', height: 1, colour: hex('#68655c') },
})

/** The Front de Seine's heating-plant chimney (way/245189975, `man_made=chimney`, 130 m, 9 m across): the thin pale stick that stands over the towers from the Pont Mirabeau. A taper of concrete and its gallery. */
export function fdsChimney(out: MeshBuilder, fit: Fit): void {
  const H = Math.max(fit.height || 130, 100), C = hex('#94907f'), r = 4.2
  prism(out, 0, 0, 0, H * 0.9, r, 12, C, 0, 2.6, false)
  prism(out, 0, 0, H * 0.9, H, 2.6, 12, shade(C, 0.7), 0, 2.3, false)
  for (const y of [H * 0.45, H * 0.72, H * 0.97]) prism(out, 0, 0, y, y + 1, r - ((y / H) * 1.6) + 0.7, 12, shade(C, 1.08), 0)
  prism(out, 0, 0, H - 0.1, H, 2.3, 12, hex('#26282a'), 0)
}

/* ---------------------------------------------------------------- Front de Seine leftovers (fds2, 2026-12-04, claude-opus-5-5) */
/* Commons: "Front-de-Seine @ Grenelle @ Paris 15 (31358917826).jpg" (Hachette, curved glass on pilotis) and
 * "Rue Nélaton - Paris XV (FR75) - 2021-08-08 - 1.jpg" (Le Parisien/Les Echos: white with dark ribbon windows). Tune here. */
const FDS2_HACHETTE_WALL = '#9c8a70', FDS2_HACHETTE_GLASS = '#5d7286', FDS2_PILOTIS = 8
const FDS2_PARISIEN_WALL = '#dcdad3', FDS2_PARISIEN_GLASS = '#3f474d'
/** HACHETTE LIVRE (way/115878593, Pottier & Proux 1970): a bowed slab of glass on a tan mullion grid, lifted on dark pilotis over a glazed ground floor. */
export const fdsHachette = raised({
  height: 44, roof: hex('#8a8478'),
  base: { height: FDS2_PILOTIS, face: { kind: 'curtain', wall: hex('#3c3b39'), glass: hex('#2f3a40'), pitch: 3, floor: FDS2_PILOTIS / 2 } },
  tiers: [{ to: 1, face: { kind: 'curtain', wall: hex(FDS2_HACHETTE_WALL), glass: hex(FDS2_HACHETTE_GLASS), pitch: 2.7, floor: 3.1 } }],
  cornices: [{ at: FDS2_PILOTIS, depth: 0.6, height: 0.8, colour: hex('#cfcabe') }],
  crown: { kind: 'parapet', height: 1.2, colour: hex('#cfcabe') },
})
/** GROUPE LE PARISIEN / LES ECHOS (relation/540848, 10 bd de Grenelle): a pale office block, continuous dark ribbon windows. */
export const fdsParisien = raised({
  height: 56, roof: hex('#94918a'),
  base: { height: 5, face: { kind: 'curtain', wall: hex('#55585a'), glass: hex('#3a4448'), pitch: 3, floor: 5 } },
  tiers: [{ to: 1, face: band(FDS2_PARISIEN_WALL, FDS2_PARISIEN_GLASS, 0.5, 3.2) }],
  crown: { kind: 'parapet', height: 1.2, colour: hex('#e0ded8') },
  penthouse: 1,
})
/** TOUR MERCURE (way/53482344, 1973, 14 floors on the slab): a short member of the family, banded like fdsBanded (no photo found: tone guessed). */
