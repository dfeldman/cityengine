/**
 * Raises the ground to the slab of a district that is built on one, where the national map has its height.
 *
 * Takes: proj, streetRegion, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, datumRaw.
 */
import { fetchBdTopo } from '../../../../tools/bdtopo-zones.ts'
import { dalleHeight, dalleVerts } from '../../../../tools/defense-decks.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { less } = given
  // La Défense's dalle where the lidar smeared its edge down to the roads below: BD TOPO's at-grade walks hold it (tools/defense-decks.ts `dalleHeight`)
  for (const c of s.streetRegion.footBridgeLayers ?? []) {
    const dLat = c.radius / 111200, dLon = c.radius / (111200 * Math.cos(c.lat * Math.PI / 180))
    const fs = await fetchBdTopo('troncon_de_route', c.lat - dLat, c.lon - dLon, c.lat + dLat, c.lon + dLon).catch((e) => less('bdtopo', e, []))
    const cc = s.proj.toLocal({ lat: c.lat, lon: c.lon })
    const verts = dalleVerts(fs, (lat, lon) => s.proj.toLocal({ lat, lon }), s.datumRaw)
    if (!verts.length) continue
    let n = 0
    const lift = (arr: { [i: number]: number }, cols_: number, rows_: number, x0_: number, z0_: number, step: number): void => {
      for (let r = 0; r < rows_; r++) for (let q = 0; q < cols_; q++) {
        const x = x0_ + q * step, z = z0_ + r * step
        if (Math.hypot(x - cc.x, z - cc.z) > c.radius) continue
        const i = r * cols_ + q, h = dalleHeight(verts, x, z, arr[i])
        if (h !== null) { arr[i] = Math.round(h * 100) / 100; n++ }
      }
    }
    lift(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP)
    lift(s.ground, s.cols, s.rows, s.tx0, s.tz0, STEP)
    console.log(`  ${c.name}: ${n} ground posts raised to the dalle BD TOPO has (dalleHeight)`)
  }
}
