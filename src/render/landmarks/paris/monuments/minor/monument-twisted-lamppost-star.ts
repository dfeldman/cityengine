import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { lathe } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { G } from '../plaza-common.ts'
import { sweptTube } from './monument-kit.ts'

/*
 * TWISTED LAMPPOST STAR (Mark Handforth, for the tram T3b, place de la Porte de Bagnolet; Wikidata Q3542568, OSM
 * node/8200131075): a street lamp painted magenta whose post rises from the roundabout's lawn and is bent into a
 * five-pointed star standing upright, one point carrying on as the lamp's arm with its head. Procedural only (modern
 * work; a bent tube is a builder). Frame: the star in the x–y plane, z across, y up from the lawn (G). Read off two
 * Commons photos (F7934 rwk; "Place de la Porte de Bagnolet, 4 May 2013") against cars and the six-storey fronts:
 * post ~6.5 m, star ~6.5 m across, top ~14 m, all estimated.
 */

type V3 = [number, number, number]
const MAGENTA: Rgb = hex('#cf2f78')
const POST_H = 6.0        // the straight post up to the star's lowest point
const STAR_R = 3.3        // star's outer radius (tip to centre)
const STAR_TILT = -14     // degrees the star is turned in its plane (+ = anticlockwise seen from −z)
const TUBE = 0.11         // radius of the bent tube
const ARM: [number, number][] = [[0, 0], [-0.3, 0.8], [-0.1, 1.5], [0.4, 1.9], [1.0, 2.0]] // lamp arm out of the top-left tip, offsets
export const HX = 4.4
export const HZ = 1.2

function draw(q: MeshBuilder): void {
  lathe(q, 0, 0, [[0.3, G - 0.3], [0.3, G + 0.6], [0.16, G + 0.9]], 12, shade(MAGENTA, 0.85), FIXED, { capTop: true })
  // the pentagram, drawn as one continuous line starting from the tip that the post meets
  const tilt = (STAR_TILT * Math.PI) / 180
  const tip = (k: number): [number, number] => {
    const a = -Math.PI / 2 + tilt + (k * 2 * Math.PI) / 5 // k = 0 the bottom-ish tip
    return [STAR_R * Math.cos(a), STAR_R * Math.sin(a)]
  }
  const [bx, by] = tip(0)
  const cx = -bx, cy = G + POST_H - by // star centre so the k=0 tip sits on the post's top
  const path: V3[] = [[0, G + 0.6, 0], [0, G + POST_H * 0.5, 0]]
  for (let i = 0; i <= 5; i++) {
    const [x, y] = tip((i * 2) % 5)
    path.push([cx + x, cy + y, 0])
  }
  sweptTube(q, path.slice(0, 3), { r: TUBE + 0.03, sides: 10, c: MAGENTA })
  // each edge its own straight tube: one swept line round the sharp tips pinches flat
  for (let i = 2; i + 1 < path.length; i++) sweptTube(q, [path[i], path[i + 1]], { r: TUBE, sides: 10, c: MAGENTA })
  // the lamp arm from the highest tip on the left, and its head
  let best = 0
  for (let k = 1; k < 5; k++) if (tip(k)[1] - 0.3 * tip(k)[0] > tip(best)[1] - 0.3 * tip(best)[0]) best = k
  const [ax, ay] = tip(best)
  const arm: V3[] = ARM.map(([dx, dy]) => [cx + ax + dx, cy + ay + dy, 0])
  sweptTube(q, arm, { r: TUBE * 0.85, sides: 8, c: MAGENTA })
  const [hx, hy] = [arm[arm.length - 1][0], arm[arm.length - 1][1]]
  block(q, hx - 0.15, hx + 0.85, -0.2, 0.2, hy - 0.2, hy + 0.05, MAGENTA)
  block(q, hx, hx + 0.75, -0.16, 0.16, hy - 0.24, hy - 0.2, hex('#f2efe2'))
}

export function twistedLamppostStar(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
