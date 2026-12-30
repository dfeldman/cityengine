/**
 * Measures the net for riding and running, and picks the street where the ride starts.
 *
 * Takes: proj, streetRegion, kept.
 * Leaves: start.
 */
import { type Edge, lengthOf } from '../../city-model/streets/graph.ts'
import { unpackPoints } from '../../city-model/package.ts'
import { rideGraph, rideStats } from '../../city-model/streets/ridegraph.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // ---- the ride graph, built here only to be measured (the game builds its own at load, IMPROVEMENTS §2.2)
  const asEdges: Edge[] = s.kept.map((e) => {
    const points = unpackPoints(e.points)
    return { ...e, points, length: lengthOf(points) }
  })
  let covered = new Set<number>()
  for (const mode of ['bike', 'run'] as const) {
    // an American grid's junctions are wide: a boulevard with service lanes is one junction, not four (BUGS.md #52)
    /*
     * For the STATS and the coverage set only; the ride files themselves are written from `rideFor` below,
     * which supplies the region's roundabouts. `as never` used to stand where the real type goes, and it hid
     * a missing `roundabouts` from the compiler — every the bay city bake then died inside rideGraph.
     */
    const rg = rideGraph(asEdges, mode, {
      roundabouts: [],
      wideJunctions: s.streetRegion.streetWidth === 'carriageway',
      // only ever called to give a roundabout's new edges their heights, and there are none here
      heightAt: () => 0,
      keep: (s.streetRegion.ferryIslands ?? []).map((k) => ({ ...s.proj.toLocal({ lat: k.lat, lon: k.lon }), r: k.radius })),
    })
    const st = rideStats(rg)
    console.log(`  ride graph (${mode}): ${st.edges} edges over ${st.km.toFixed(1)} km, `
      + `${st.perKm.toFixed(1)} decisions/km, median ${st.medianSpacing.toFixed(0)} m between them, `
      + `${st.nearDuplicates} nodes with exits within 20° (${st.rawNearDuplicates} before dedup)`)
    if (mode === 'bike') covered = new Set([...rg.edges.values()].flatMap((e) => e.over.map((o) => o.id)))
  }

  // ---- where a ride starts: the longest edge nearest the centre, so the first thing seen is a street —
  // and one the bike's ride graph covers, or the navigator would have nowhere to put the rider
  s.start = s.kept
    .map((e) => ({ e, d: Math.hypot(e.points[0], e.points[1]) }))
    .filter((x) => !x.e.foot && covered.has(x.e.id))
    .sort((p, q) => p.d - q.d)[0]
  if (!s.start) throw new Error('no rideable street near the centre')
}
