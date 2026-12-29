import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import { box } from '../../../../models.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'

/*
 * MÉMORIAL NATIONAL DE LA GUERRE D'ALGÉRIE ET DES COMBATS DU MAROC ET DE LA TUNISIE (quai Branly, Paris 7e; Wikidata
 * Q3333171; Gérard Collin-Thiébaut, 2002): three slim pale concrete columns 5.85 m high in a row, standing in a long
 * screen of thin free-standing vertical bars painted red, white and blue: a see-through French flag. Frame: the row
 * along x (the OSM way's long axis, parallel to the quai), y up from the ground (G). Column height is written (5.85 m);
 * everything else is read off the owner's street photo from the quai (2026-12-04): columns 0.8 m wide and 2.75 m apart,
 * bars ~6.6 m high at ~0.3 m pitch, the screen ~31 m long (longer than the OSM plaza), red at the west end.
 */
export const HX = 9.15
export const HZ = 5.35

// tunables (metres)
const COL_H = 5.85, COL_W = 0.8, COL_D = 0.42            // each column: width across the screen, depth
const SPACING = 2.75                                     // column centre to centre
const SCREEN_L = 31, BAR_H = 6.6, BAR_PITCH = 0.3        // the bar screen
const BAR_W = 0.08, BAR_D = 0.06                         // bar section
const BAR_SINK = 0.3                                     // bars run down into the ground
const RED_END = -1                                       // -1: red at -x, 1: red at +x
const PAVE_HX = 9.15, PAVE_HZ = 4.5, PAVE_H = 0.04       // pale paved plaza
const STONE: Rgb = hex('#c9c6bd')
const FLAG: Rgb[] = [hex('#d8262c'), hex('#eeeeea'), hex('#1f3fb8')] // red, white, blue

// pale untagged faces are drawn as ashlar courses: the columns are smooth concrete, the bars painted metal
const tblock = (q: MeshBuilder, x0: number, x1: number, z0: number, z1: number, y0: number, y1: number, c: Rgb, tag: number): void =>
  box(q, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag)

function draw(q: MeshBuilder): void {
  const CONCRETE = surfaceTag('stucco'), METAL = surfaceTag('metal')
  const y = (v: number): number => G + v
  block(q, -PAVE_HX, PAVE_HX, -PAVE_HZ, PAVE_HZ, y(0), y(PAVE_H), hex('#cfcbc0'))
  const cols: number[] = []
  for (let i = 0; i < 3; i++) {
    const cx = (i - 1) * SPACING
    cols.push(cx)
    tblock(q, cx - COL_W / 2, cx + COL_W / 2, -COL_D / 2, COL_D / 2, y(0), y(COL_H), STONE, CONCRETE)
    tblock(q, cx - COL_W / 2 - 0.004, cx + COL_W / 2 + 0.004, -COL_D / 2 - 0.004, COL_D / 2 + 0.004, y(COL_H - 0.05), y(COL_H), shade(STONE, 0.9), CONCRETE)
  }
  const n = Math.round(SCREEN_L / BAR_PITCH)
  for (let k = 0; k <= n; k++) {
    const x = -SCREEN_L / 2 + k * BAR_PITCH
    if (cols.some(c => Math.abs(x - c) < COL_W / 2 + BAR_W)) continue // the columns stand in the screen
    const third = Math.min(2, Math.floor((RED_END < 0 ? k : n - k) / (n + 1) * 3))
    tblock(q, x - BAR_W / 2, x + BAR_W / 2, -BAR_D / 2, BAR_D / 2, y(-BAR_SINK), y(BAR_H), FLAG[third], METAL)
  }
}

export function monumentMemorialAlgerie(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
