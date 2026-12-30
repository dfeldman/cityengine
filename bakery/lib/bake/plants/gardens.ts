/**
 * Lays the gardens planted by hand: hedges, beds and rows of trees. Leaves the garden.
 *
 * Takes: proj, kept, areas, gardenRows, gardenClears, garden.
 */
import { unpackPoints } from '../../city-model/package.ts'
import { inside } from '../../city-model/plants/park-planting.ts'
import { formCode } from '../../city-model/plants/tree-forms.ts'
import { overpassDetail } from '../osm-fetch.ts'
import type { Given, State } from '../city/state.ts'
import { detailTest } from '../detail-regions.ts'
import { bakeGardens, rowPoints } from '../garden-plans.ts'
import { gardenPartsQuery } from '../osm-queries.ts'
import type { GardenPlan } from '../garden-plan.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less, fixes } = given
  /*
   * THE RIVER CITY'S GARDENS ARE PLANTED BY HAND (owner, 2026-10-30: "hedges, neat rows of shrubs, flowers etc and not a wild landscape of
   * trees"). OSM maps some 1,600 hedges, 1,000 beds and 900 rows of trees in the box; fixes/gardens/plans.json adds what the aerial photographs
   * show of the gardens it does not, and takes those gardens out of the scatter (city/plantings.ts).
   */
  const got = await overpassDetail(gardenPartsQuery, spec).catch((e) => {
    less('osm', e); console.warn(`  garden parts: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
    return null
  })
  const OPEN = new Set(['water', 'grass', 'paved', 'pitch'])
  const g = bakeGardens(got?.ways ?? [], (q) => s.proj.toLocal(q), {
    ways: s.kept.map((e) => ({ points: unpackPoints(e.points), half: e.width / 2, kind: e.kind, bridge: e.bridge, tunnel: e.tunnel })),
    open: s.areas.filter((a) => OPEN.has(a.kind)).map((a) => unpackPoints(a.ring)),
  }, fixes<GardenPlan[]>('gardens/plans') ?? [])
  s.garden = g.garden
  s.gardenClears = g.clearMapped
  // (the hand-traced plans are the river city-wide: only those where the city is modelled, so a test area elsewhere has none)
  const planIn = detailTest(spec)
  const modelled = (p: { x: number; z: number }): boolean => { const q = s.proj.toLatLon(p); return planIn(q.lat, q.lon, 50) }
  s.gardenRows = g.rows.flatMap((r, ri) => rowPoints(r).filter((p) => modelled(p) && (!r.keep || r.keep(p)) && (!r.osm || !g.clearMapped.some((c) => inside(c, p.x, p.z)))).map((p, i) => ({
    ...p, height: r.h ?? 11 + ((ri * 7 + i * 3) % 5), spin: (i * 2.399) % 6.28, park: true, ...(r.form ? { form: formCode(r.form) } : {}),
  })))
  console.log(`  gardens: ${g.counts.hedges} hedges, ${g.counts.beds} beds and ${g.counts.rows} tree rows from OSM, ${g.counts.plans} plans traced; ${s.gardenRows.length} trees in rows`)
}
