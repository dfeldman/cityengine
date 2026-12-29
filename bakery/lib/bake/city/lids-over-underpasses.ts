/**
 * Makes short covered trenches under a street low bores with a lid, and fills the ground over them.
 *
 * Takes: lidRoadIds, lidDeckIds, proj, river, bandAt, bandAny, streetRegion, kept, groundFine, lidSlabsOut.
 */
import { type PackedEdge, unpackPoints } from '../../../../src/city/package.ts'
import { inRing as inRingTT } from '../../../../src/city/terrain-tweaks.ts'
import type { Given, State } from './state.ts'
import { deckZoneRings } from '../deck-zone-rings.ts'
import { btMatchEdge, btSegs, btSol, edgeIndex, fetchBdTopo, fillNoZ, segIndex } from '../survey-roads.ts'
import { LID_MAX, lidTunnels } from '../underpass-lids.ts'

/** the band (BDTOPO_BAND=1): an untagged OSM road matched to BD TOPO sol −1 over this share of its vertices is an underpass (BAND_BT_UNDERPASS) */
const BAND_BT_UNDER_FRAC = 0.7

export async function pass(s: State, _given: Given): Promise<void> {
  // short covered trenches under a street: ridden through as low bores, the ground filled to the street (lib/bake/tunnels.ts `lidTunnels`)
  const { rings: dzRings, near: nearDz } = deckZoneRings(s.streetRegion.deckZones ?? [], s.bandAt, (q) => s.proj.toLocal(q))
  /*
   * THE BAND'S UNDERPASSES (2026-11-10, owner at 48.8305, 2.3863: the Quai de Bercy under the Avenue des Terroirs de France
   * "no deck, and the lower level has a steep rise and drop"). In the band a lid's mouths were "left to the zone", which has no
   * lids: the 60 m short-underpass rule below opened the road, the zone gave it BD TOPO's −4.6 and its ground (sol 0 only)
   * stayed at the street's +2, and the road was draped up over it. BAND_LIDS (default on): in the band only hand rings skip a
   * lid; the zone's ground is cut back over the lid roads after it is laid (LID_RECUT, below). BAND_BT_UNDERPASS: an OSM road
   * no tunnel tag marks, at most LID_MAX long, matched over BAND_BT_UNDER_FRAC of its vertices to BD TOPO sol −1, is a
   * tunnel for `lidTunnels` (and back to an open road if no lid took it).
   */
  const bandLids = !!s.river
  const lidSkip = bandLids ? (x: number, z: number): boolean => dzRings.filter((r: number[]) => r.length).some((r: number[]) => inRingTT(r, x, z)) : nearDz
  const btTagged: PackedEdge[] = []
  if (bandLids) {
    const [S, W, N, E] = s.river!.band.boxLL
    const fs = (await fetchBdTopo('troncon_de_route', S, W, N, E)).filter((f) => btSol(f) === '-1'); fillNoZ(fs)
    const segs = segIndex(btSegs(fs, (lat, lon) => s.proj.toLocal({ lat, lon }))), others = edgeIndex(s.kept.filter((o) => !o.bridge))
    for (const e of s.kept) {
      if (e.tunnel || e.bridge || e.foot || !e.heights?.length || !/^(motorway|trunk|primary|secondary|tertiary|unclassified|residential)(_link)?$/.test(e.kind ?? '') || !s.bandAny(e)) continue
      const p = unpackPoints(e.points); let L = 0; for (let i = 1; i < p.length; i++) L += Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)
      if (L > LID_MAX) continue
      const m = btMatchEdge(e, segs, undefined, others)
      if (m.filter((v) => v).length < BAND_BT_UNDER_FRAC * m.length) continue
      e.tunnel = true; btTagged.push(e)
    }
    console.log(`  band underpasses: ${btTagged.length} OSM roads BD TOPO has under ground (sol −1) made tunnels for the lids${btTagged.length ? ` (${[...new Set(btTagged.map((e) => e.name ?? e.id))].join(', ')})` : ''}`)
  }
  const drop = lidTunnels({ roads: s.lidRoadIds, decks: s.lidDeckIds }, s.kept, (name, why) => console.log(`  ${name}: ${why}`), lidSkip, s.lidSlabsOut, s.groundFine)
  for (const e of btTagged) if (e.tunnel && !e.bore) delete e.tunnel
  if (drop.size) { const k = s.kept.filter((e) => !drop.has(e.id)); s.kept.length = 0; for (const e of k) s.kept.push(e); console.log(`  ${drop.size} near-miss joins at lid mouths dropped`) }
}
