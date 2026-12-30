/**
 * Narrows the ways in open country, by the rules of the parks. Replaces some streets by changed copies. A pass of two steps: `city`
 * does it to the streets it ships, `furniture` to the streets as they were laid.
 *
 * Takes: reg, kept, areas.
 */
import { cityParkMask, parkEdge, roadFix } from '../../city-model/plants/park-area.ts'
import { PARK_RING_M2 } from '../park-rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * ---- OPEN COUNTRY, AT SOURCE (docs/archive/PARKS.md; BUGS.md #201, #202).
   *
   * The park already has its own rendering path (`lib/city-model/plants/park-area.ts`), applied per tile as it streams
   * in, and it will stay: it is what makes the rule true of a package baked before the rule existed. But a
   * package that ships a sixteen-metre carriageway with 3.8 m of pavement either side through the middle of
   * Golden Gate Park is shipping a wrong answer and asking the renderer to correct it every time, and every
   * other consumer of the package — the ride graph built four lines below, the audits, anything written
   * later — reads the wrong number. So the SAME functions run here, over the whole city, and the bake emits
   * what the place actually is.
   *
   * Why the same functions and not a second implementation of the rule: two copies of "how wide is a park
   * road" drift, and the drift is invisible until somebody stands in a square and cannot say which layer is
   * lying. `parkEdge` is imported, not reimplemented; the photographed corrections in `park-roads.json` are
   * read by it, so a row added to that table corrects the bake and the renderer together.
   *
   * The mask is per RING here rather than per tile (`cityParkMask`), because a bake holds whole parks.
   */
  {
    const style = s.reg.park
    const mask = cityParkMask(s.areas, PARK_RING_M2)
    if (mask) {
      const midIn = (points: number[]): boolean => {
        const i = ((points.length / 2) >> 1) * 2
        return mask(points[i], points[i + 1])
      }
      let touched = 0
      let fixed = 0
      for (let i = 0; i < s.kept.length; i++) {
        if (!midIn(s.kept[i].points)) continue
        if (roadFix(s.kept[i])) fixed++
        // `park` is a per-tile render-time flag by contract (city/package.ts) and is not baked into the file
        const { park: _park, ...e } = parkEdge(s.kept[i], style)
        s.kept[i] = e
        touched++
      }
      console.log(`  open country: ${touched} ways restyled at source (${fixed} from a photographed row in city/park-roads.json)`)
    }
  }
}
