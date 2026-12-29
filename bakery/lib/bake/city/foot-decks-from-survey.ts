/**
 * Lays foot bridges at the heights the national map has, in the districts where all of them take one layer.
 *
 * Takes: proj, streetRegion, kept, groundAt, walkDatum.
 */
import { btSegs, fetchBdTopo, fillNoZ, segIndex } from '../../../../tools/bdtopo-zones.ts'
import { btFootDecks, btOffset } from '../../../../tools/defense-decks.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { less } = given
  for (const c of s.streetRegion.footBridgeLayers ?? []) {
    const dLat = c.radius / 111200, dLon = c.radius / (111200 * Math.cos(c.lat * Math.PI / 180))
    const fs = await fetchBdTopo('troncon_de_route', c.lat - dLat, c.lon - dLon, c.lat + dLat, c.lon + dLon).catch((e) => less('bdtopo', e, []))
    if (!fs.length) { console.log(`  ${c.name}: no BD TOPO, decks left at the layer cap`); continue }
    fillNoZ(fs)
    const segs = segIndex(btSegs(fs, (lat, lon) => s.proj.toLocal({ lat, lon })))
    const cap = [{ ...s.proj.toLocal({ lat: c.lat, lon: c.lon }), radius: c.radius }]
    const zone = s.kept.filter((e) => !e.authored)
    const off = btOffset(zone, segs, cap)
    if (off === null) { console.log(`  ${c.name}: too few BD TOPO matches for an offset, decks left at the layer cap`); continue }
    s.walkDatum ??= off
    const ids = btFootDecks(zone, segs, cap, off, s.groundAt)
    console.log(`  ${c.name}: ${ids.length} foot decks at BD TOPO's heights (NGF − ${off.toFixed(2)})`)
  }
}
