import type { MeshBuilder } from '../../../buildings.ts'
import type { Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { archedPane, block, hex, pediment, prism, rotated, shade } from '../../kit.ts'
import { MeshBuilder as Builder } from '../../../buildings.ts'
import { clockFace } from '../../parts.ts'
import type { Face } from '../../tower.ts'
import { clipBox, engraved, frontOr, frustum, range } from './front.ts'
import { mansard } from './gare-de-lyon.ts'
import { trainShed } from './shed.ts'
import { LAZARE_PARTS, LAZARE_SHED } from './data.ts'

type P2 = { x: number; z: number }
const FIXED = 0
const toP = (r: [number, number][]): P2[] => r.map(([x, z]) => ({ x, z }))
const part = (id: string): [number, number][] => LAZARE_PARTS.p.find((q) => q.id === id)!.ring

// OSM's parts of the outline (727994377): the halls over the tracks, the front building (with a thin west wing along
// the Rue de Rome) and the east wing along the Rue d'Amsterdam. The sheds stay on the halls: over the whole outline
// their rectangular spans overhung the tapering sides onto the neighbours (owner, 2026-12-10).
const HALLS = 'w67825345'
const HALL_WEST: [number, number] = [0, 6]   // the halls' west side (Rue de Rome) by vertex: north end, south end
const FRONT = 'w402381719'
const EAST_WING = 'w67825343'
const Z_BACK = -76          // the head building's back: OSM's halls begin at z ≈ −75
const SPANS = 12            // gabled halls across the tracks (the satellite shows about a dozen); narrow, they step finely along the slanted east side
const WING_EAVES = 17       // the west wing's flat roof, along the Rue de Rome
const DECK = 6              // the east strip: the Cour Paul Ricard, a garden deck over the tracks, not a range
const DECK_GREEN: Rgb = [0.36, 0.45, 0.3]
const EAST_SHED: [number, number] = [110, 60]   // the halls also roof the east part's tracks up to the Cour Paul
                            // Ricard (the satellite), south of z 60 and west of x 110 (the green corner and the pavilion stay out)
const HEAD_TUCK = 8         // the sheds start this far inside the head building, so their stepped ends hide in it
const WEST_X = -92          // the front part's west wing: west of this x
const EAST_X = 100          // its small wedge on the east: east of this x

/**
 * The Gare Saint-Lazare (Lisch, 1885–89), its front on the Rue Saint-Lazare between the Cour de Rome (west) and the
 * Cour du Havre (east) (reference: Wikimedia Commons "Paris, Gare Saint Lazare, 3 June 2019"). The gist:
 *
 * - the long stone front: the ground floor's great round arches, two storeys of arched windows paired over it, the
 *   cornice, and the steep slate mansard with its oculi;
 * - the tall square domes of the two end pavilions, each with its oculus, over the two courts;
 * - the clock in the stone pediment of the dormer over the middle;
 * - behind, the sheds over the fan of tracks Monet painted: a row of gabled iron-and-glass halls, kept to OSM's halls
 *   part, and the low side wings along the Rue de Rome and the Rue d'Amsterdam.
 *
 * One model at its own point: OSM's outline (way 727994377) and the platforms, in this entry's frame
 * (stations/data.ts), front −z to the Rue Saint-Lazare (bearing 169°).
 */
export function gareSaintLazare(out: MeshBuilder): void {
  const stone = hex('#d8ccb4')
  const deep = shade(stone, 0.85)
  const slate = hex('#4e5560')
  const glass: Rgb = [0.2, 0.24, 0.27]
  const face: Face = { kind: 'punched', wall: stone, glass, floor: 5.2, pitch: 4.4, solid: 0.55, arched: true, material: 'ashlar' }
  const ring = toP(LAZARE_PARTS.outline[0].ring)
  const zBack = Z_BACK
  const head = clipBox(ring, -200, 200, -200, zBack)
  const frontEdges = head.map((_, i) => i).filter((i) => {
    const a = head[i], b = head[(i + 1) % head.length], L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    return (b.x - a.x) / L > 0.9 && a.z < zBack - 8
  })
  mansard(out, head, 22, 30.5, face, slate, 3.4, frontEdges)
  const zAt = frontOr(head, -120)
  const xs = head.map((p) => p.x)
  const x0 = Math.min(...xs) + 6, x1 = Math.max(...xs) - 6
  const pav = 22
  range(out, x0 + pav, x1 - pav, zAt, { stone, glass, eaves: 22, arcade: 9, dormers: true, pitch: 9.4 })
  engraved(out, 'GARE  SAINT-LAZARE', (x0 + x1) / 2, 9.5, zAt(0) - 0.96, 1.0, 40)
  // ---- the clock: a stone dormer-pediment over the middle of the range
  {
    const z = zAt(0) + 0.6
    block(out, -5, 5, z - 0.6, z + 3, 22, 28.5, stone)
    pediment(out, -5.6, 5.6, z - 0.7, 28.5, 3.4, 3.6, stone)
    clockFace(out, 0, 25.6, z - 0.62, 0, -1, 2.2)
  }
  // ---- the end pavilions over the two courts: a little proud, their tall square domes and oculi
  for (const [a, b] of [[x0, x0 + pav], [x1 - pav, x1]]) {
    const cx = (a + b) / 2
    const z = zAt(cx) - 1
    block(out, a, b, z, zBack, 0, 23.5, stone)
    range(out, a, b, () => z, { stone, glass, eaves: 23.5, arcade: 9, pitch: 11, paired: false })
    block(out, a - 0.5, b + 0.5, z - 1, zBack + 0.5, 22.2, 23.5, deep)
    const hw = (b - a) / 2 - 0.6, hd = Math.min(hw, (zBack - z) / 2 - 0.6)
    const cz = (z + zBack) / 2
    for (let k = 0; k < 4; k++) {
      const t0 = k / 4, t1 = (k + 1) / 4
      const s0 = 1 - 0.5 * t0 ** 1.5, s1 = 1 - 0.5 * t1 ** 1.5
      frustum(out, cx, cz, 23.5 + 13 * t0, 23.5 + 13 * t1, hw * s0, hw * s1, slate, surfaceTag('metal'), hd * s0, hd * s1)
    }
    // the oculus in the dome's front, in its stone frame, and the crest
    block(out, cx - 2.6, cx + 2.6, cz - hd * 0.86 - 0.8, cz - hd * 0.8, 27, 31.6, stone)
    archedPane(out, cz - hd * 0.86 - 0.83, cx, 28, 2.4, 2.6, glass)
    frustum(out, cx, cz, 36.5, 37.2, hw * 0.52, hw * 0.5, deep, FIXED, hd * 0.52, hd * 0.5)
    prism(out, cx, cz, 37.2, 40.5, 0.12, 4, [0.2, 0.2, 0.2], FIXED, 0.04)
  }
  // ---- the side wings: the stone range along the Rue de Rome; the Cour Paul Ricard's garden deck on the east
  const front = toP(part(FRONT))
  for (const w of [clipBox(front, -400, WEST_X, zBack, 400), clipBox(front, EAST_X, 400, zBack, 400)]) {
    if (w.length >= 3) mansard(out, w, WING_EAVES, WING_EAVES, face, slate)
  }
  mansard(out, toP(part(EAST_WING)), DECK, DECK, { kind: 'blank', wall: deep, material: 'ashlar' }, DECK_GREEN)
  // ---- the sheds: gabled halls over the tracks, their ridges along the tracks (parallel to the halls' west side, the
  // Rue de Rome edge), from the concourse to the throat, each kept inside the halls' plan. Built in a frame turned
  // onto the tracks, then turned back.
  const hallRing = part(HALLS)
  const [wa, wb] = [hallRing[HALL_WEST[0]], hallRing[HALL_WEST[1]]]
  const turn = Math.atan2(wa[0] - wb[0], wa[1] - wb[1])   // +z of the shed frame → along the tracks
  const c = Math.cos(turn), sn = Math.sin(turn)
  const inShed = (r: [number, number][]): [number, number][] => r.map(([x, z]) => [x * c - z * sn, x * sn + z * c])
  const tuck = clipBox(toP(LAZARE_PARTS.outline[0].ring), -400, 400, zBack - HEAD_TUCK, zBack + 1).map((p) => [p.x, p.z] as [number, number])
  const eastTracks = clipBox(toP(part(EAST_WING)), -400, EAST_SHED[0], -400, EAST_SHED[1]).map((p) => [p.x, p.z] as [number, number])
  const halls = { ...LAZARE_SHED, sheds: [inShed(hallRing), inShed(tuck), inShed(eastTracks)], platforms: LAZARE_SHED.platforms.map(inShed) }
  out.grounds.push(toP(hallRing))
  // (from the west side's straight line, not its bulge: from the bulge the westmost hall fitted only round it)
  const sx = inShed(hallRing).map(([x]) => x)
  const sa = inShed([wa])[0][0], sb = Math.max(...sx)
  const w = (sb - sa) / SPANS, mid = Math.floor(SPANS / 2) - 1
  const sheds = new Builder()
  trainShed(sheds, halls, {
    fit: true,
    spans: Array.from({ length: SPANS }, (_, i) => ({ a: sa + w * i, b: sa + w * (i + 1), kind: 'gable' as const, eaves: i === mid ? 16 : 14, rise: i === mid ? 9 : 6 })),
    roof: hex('#555b5f'),
    glass: [0.5, 0.58, 0.62],
    iron: [0.24, 0.27, 0.27],
    bay: 11,
    ends: { head: true, throat: true },
  })
  rotated(out, sheds, turn)
}
