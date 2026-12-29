/**
 * Makes both grids relative to the ground at the start point; from here on 0 is that height. Then raises the slab of the business
 * district, and gives the sea its bed.
 *
 * Takes: ways, relations, proj, streetRegion, buildings, areas, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, inFineGrid, ground,
 *   fineGround, shoreRaw.
 * Leaves: datumRaw.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { zoneTouchesRect } from '../../../../src/map/zones.ts'
import { waterLookup } from '../../../../src/render/watermask.ts'
import { fetchBdTopo } from '../../../../tools/bdtopo-zones.ts'
import { DALLE_BT, dalleHeight, dalleVerts } from '../../../../tools/defense-decks.ts'
import { outerRings } from '../../../../tools/overpass.ts'
import { type Guard, SEABED_BAKE_BRIDGE_HALF, SEABED_BAKE_PIER_HALF, carveSeabed, rasterGuards } from '../../../../tools/seabed.ts'
import { landmarkSpots, loadZones } from '../hand-files.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  /*
   * ONE datum for both grids, taken from the FINE one (BUGS.md #161: local 0 is the origin's ground, about
   * 82 m above sea level here, not sea level). If the coarse grid and the tiles were normalised against
   * different datums the city would STEP at the edge of every loaded tile — and by the height of a house,
   * because the two grids disagree about the ground at the origin by whatever the fine detail there is.
   */
  // a test area may borrow its parent city's datum (CitySpec `datum`), so its heights read the same as the parent's
  const datum = spec.datum ?? sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, 0, 0)
  s.datumRaw = datum
  for (let i = 0; i < s.ground.length; i++) s.ground[i] = Math.round((s.ground[i] - datum) * 100) / 100
  for (let i = 0; i < s.fineGround.length; i++) s.fineGround[i] = Math.round((s.fineGround[i] - datum) * 100) / 100
  // La Défense's dalle where the lidar smeared its edge down to the roads below: BD TOPO's at-grade walks hold it (tools/defense-decks.ts `dalleHeight`)
  if (spec.region === 'paris' && DALLE_BT) {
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
  /*
   * THE SEA'S BED under the open sea (tools/seabed.ts): in the DATUM frame, so the sea is `-datumRaw` (as `seaLevel` below).
   * Before the decks, which then still lay their piers, and before the decimation, so the coarse grid follows the fine one;
   * the coarse posts the fine grid does not reach take the same rule themselves. SEABED_BAKE=0 skips it (A/B).
   */
  if (s.shoreRaw !== null) {
    const seaAreas = s.areas.filter((a) => a.kind === 'water' && a.sea)
    const inSea = waterLookup(seaAreas.map((a) => {
      const ring = unpackPoints(a.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: 0 }
    }))
    const guards: Guard[] = []
    for (const b of s.buildings) guards.push({ ring: unpackPoints(b.ring) })
    const halfOf = (t: Record<string, string>, d: number): number => { const w = parseFloat(t.width ?? ''); return Number.isFinite(w) && w > 0 ? w / 2 : d }
    let structures = 0
    /*
     * A MARINA'S SLIPS AND BOATS (2026-12-18): a `waterOnly` landmark on the water's level (render/sf/marina.ts, the wharf's boat
     * fleets) draws its docks and hulls from the sea's surface, never from the ground, so neither its spot nor the bare
     * `man_made=pier` lines OSM maps its finger slips with (no other tag; every point inside its rectangle) hold the bed up.
     * Their discs (r 311 m at the Marina) held up 3,071 of the Marina's 3,133 dry sea posts.
     */
    const spots = landmarkSpots(spec.region ?? spec.id)
    const slipRects = spots.filter((s) => s.waterOnly).map((sh) => ({ ...s.proj.toLocal({ lat: sh.lat, lon: sh.lon }), ...sh.waterOnly! }))
    const inSlipRect = (p: { x: number; z: number }): boolean => slipRects.some((q) => {
      const dx = p.x - q.x, dz = p.z - q.z, c = Math.cos(q.rot), s = Math.sin(q.rot)
      // (render/landmarks.ts: world = centre + (px·cos + pz·sin, −px·sin + pz·cos))
      return Math.abs(dx * c - dz * s) <= q.hx && Math.abs(dx * s + dz * c) <= q.hz
    })
    let slips = 0
    for (const w of s.ways) {
      if (!w.geometry || w.geometry.length < 2) continue
      const t = w.tags, mm = /^(pier|breakwater|groyne|bridge)$/.test(t.man_made ?? '')
      const bridgeWay = !!t.bridge && t.bridge !== 'no' && (!!t.highway || !!t.railway)
      if (!mm && !bridgeWay) continue
      if (t.floating === 'yes') continue   // (a float rides the water: the bed under it is the sea's)
      const pts = w.geometry.map((g) => s.proj.toLocal(g))
      if (t.man_made === 'pier' && Object.keys(t).length === 1 && pts.every(inSlipRect)) { slips++; continue }
      const a = w.geometry[0], b = w.geometry[w.geometry.length - 1]
      const closed = w.geometry.length >= 4 && Math.abs(a.lat - b.lat) < 1e-9 && Math.abs(a.lon - b.lon) < 1e-9
      guards.push(mm && closed ? { ring: pts.slice(0, -1) } : { line: pts, half: halfOf(t, mm ? SEABED_BAKE_PIER_HALF : SEABED_BAKE_BRIDGE_HALF) })
      structures++
    }
    for (const r of s.relations) {
      if (!/^(pier|breakwater|groyne|bridge)$/.test(r.tags.man_made ?? '') || r.tags.floating === 'yes') continue
      for (const ring of outerRings(r)) { guards.push({ ring: ring.slice(0, -1).map((g) => s.proj.toLocal(g)) }); structures++ }
    }
    for (const sh of spots) if (!sh.waterOnly) guards.push({ ...s.proj.toLocal({ lat: sh.lat, lon: sh.lon }), r: sh.r })
    console.log(`  sea bed: ${slipRects.length} marinas' and fleets' spots and ${slips} of their slips' bare pier lines left unguarded`)
    const sea = -s.datumRaw
    // the fine grid
    const fg = { h: s.fineGround, cols: s.fcols, rows: s.frows, x0: s.fx0, z0: s.fz0, step: FINE_STEP }
    const fSea = new Uint8Array(s.fcols * s.frows)
    for (let r = 0; r < s.frows; r++) for (let c = 0; c < s.fcols; c++) fSea[r * s.fcols + c] = inSea(s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP) === null ? 0 : 1
    const fGuard = rasterGuards(fg, fSea, guards)
    // which tiles will ship the fine grid (as the terrain model decides below, by `terrain: 'fine'` zones); every other
    // post is read through the coarse grid, and keeps its data near the shore (SEABED_BAKE_COARSE_KEEP)
    const fineZ = loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon })).filter((zn) => zn.props.terrain === 'fine')
    const tileFine = new Map<string, boolean>()
    const fCoarse = new Uint8Array(s.fcols * s.frows)
    for (let r = 0; r < s.frows; r++) {
      for (let c = 0; c < s.fcols; c++) {
        if (!fSea[r * s.fcols + c]) continue
        const tx = Math.floor((s.fx0 + c * FINE_STEP) / TILE), tz = Math.floor((s.fz0 + r * FINE_STEP) / TILE), key = `${tx},${tz}`
        let f = tileFine.get(key)
        if (f === undefined) { f = fineZ.some((zn) => zoneTouchesRect(zn, tx * TILE, tz * TILE, (tx + 1) * TILE, (tz + 1) * TILE)); tileFine.set(key, f) }
        if (!f) fCoarse[r * s.fcols + c] = 1
      }
    }
    const fine_ = carveSeabed(fg, sea, fSea, fGuard, undefined, fCoarse)
    // the coarse posts outside the fine grid
    const cg = { h: s.ground, cols: s.cols, rows: s.rows, x0: s.tx0, z0: s.tz0, step: STEP }
    const cSea = new Uint8Array(s.cols * s.rows), cSkip = new Uint8Array(s.cols * s.rows)
    for (let r = 0; r < s.rows; r++) {
      for (let c = 0; c < s.cols; c++) {
        const x = s.tx0 + c * STEP, z = s.tz0 + r * STEP
        cSea[r * s.cols + c] = inSea(x, z) === null ? 0 : 1
        cSkip[r * s.cols + c] = s.inFineGrid(x, z) ? 1 : 0
      }
    }
    const coarse_ = carveSeabed(cg, sea, cSea, rasterGuards(cg, cSea, guards), cSkip, cSea)
    let guarded = 0
    for (let i = 0; i < fGuard.length; i++) guarded += fGuard[i]
    console.log(`  sea bed: ${fine_.lowered} fine posts (max ${fine_.maxDrop.toFixed(1)} m) and ${coarse_.lowered} coarse posts outside it lowered under the open sea; `
      + `${guarded} sea posts guarded (${s.buildings.length} buildings, ${structures} piers/breakwaters/bridges, ${spots.length} landmark spots)`)
  }
}
