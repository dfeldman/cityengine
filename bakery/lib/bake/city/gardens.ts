/**
 * Lays the gardens planted by hand: hedges, beds and rows of trees. Adds the garden to the package.
 *
 * Takes: proj, pkg.
 * Leaves: gardenRows, gardenClears.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { inside } from '../../../../src/city/park-planting.ts'
import { formCode } from '../../../../src/city/tree-forms.ts'
import { detailTest } from '../../../../tools/detail.ts'
import { bakeGardens, rowPoints } from '../../../../tools/gardens/index.ts'
import { gardenPartsQuery } from '../../../../tools/overpass.ts'
import { overpassDetail } from '../osm-fetch.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  /*
   * PARIS'S GARDENS ARE PLANTED BY HAND (owner, 2026-10-30: "hedges, neat rows of shrubs, flowers etc and not a wild landscape of
   * trees"). OSM maps some 1,600 hedges, 1,000 beds and 900 rows of trees in the box; tools/gardens/ adds what the aerial photographs
   * show of the gardens it does not, and takes those gardens out of the scatter (city/plantings.ts).
   */
  s.gardenRows = []
  s.gardenClears = []
  if (spec.region === 'paris') {
    const got = await overpassDetail(gardenPartsQuery, spec).catch((e) => {
      less('osm', e); console.warn(`  garden parts: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
      return null
    })
    const OPEN = new Set(['water', 'grass', 'paved', 'pitch'])
    const g = bakeGardens(got?.ways ?? [], (q) => s.proj.toLocal(q), {
      ways: s.pkg.edges.map((e) => ({ points: unpackPoints(e.points), half: e.width / 2, kind: e.kind, bridge: e.bridge, tunnel: e.tunnel })),
      open: s.pkg.areas.filter((a) => OPEN.has(a.kind)).map((a) => unpackPoints(a.ring)),
    })
    s.pkg.garden = g.garden
    s.gardenClears = g.clearMapped
    // (the hand-traced plans are Paris-wide: only those where the city is modelled, so a test area elsewhere has none)
    const planIn = detailTest(spec)
    const modelled = (p: { x: number; z: number }): boolean => { const q = s.proj.toLatLon(p); return planIn(q.lat, q.lon, 50) }
    s.gardenRows = g.rows.flatMap((r, ri) => rowPoints(r).filter((p) => modelled(p) && (!r.keep || r.keep(p)) && (!r.osm || !g.clearMapped.some((c) => inside(c, p.x, p.z)))).map((p, i) => ({
      ...p, height: r.h ?? 11 + ((ri * 7 + i * 3) % 5), spin: (i * 2.399) % 6.28, park: true, ...(r.form ? { form: formCode(r.form) } : {}),
    })))
    console.log(`  gardens: ${g.counts.hedges} hedges, ${g.counts.beds} beds and ${g.counts.rows} tree rows from OSM, ${g.counts.plans} plans traced; ${s.gardenRows.length} trees in rows`)
  }
}
