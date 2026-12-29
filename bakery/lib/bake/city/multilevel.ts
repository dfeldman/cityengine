/**
 * Solves the heights of all ways in the river's band together and makes the ground there from the lidar and the ways at grade.
 * Bike ramps are laid before it. Changes the ground, the streets, the rails, and the holes of the river. Needs river-band.
 *
 * Takes: proj, river, kept, boatWays, areas, rails, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, datumRaw,
 *   terrain, terrainFine, blockTiles, fineTiles, quayDetail, shipped, lidSlabsOut, stepSkipRings, earlyRamps.
 */
import { layBikeRamps } from '../../../../src/city/bike-ramps.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { GroundModel } from '../../../../src/map/ground.ts'
import { btSol, fetchBdTopo } from '../../../../tools/bdtopo-zones.ts'
import { bridgesQuery, outerRings } from '../../../../tools/overpass.ts'
import { alignWallLine } from '../../../../tools/wall-align.ts'
import { overpassBox } from '../osm-fetch.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  if (!s.river) throw new Error('multilevel needs the pass river-band')
  // THE MULTI-LEVEL PASS (tools/multilevel.ts, docs/RIVER-MULTILEVEL.md, 2026-11-15): the band's way heights solved once and its
  //  ground rebuilt from the 1 m lidar and the at-grade ways, after every other writer. MULTILEVEL=0 off.
  // (the declared bike ramps go in BEFORE the pass when it runs, so its solve and its ground see them: laid after, straight from top to
  //  bottom, Pont National's stood 2.9 m under the ground it crossed)
  s.earlyRamps = true
  { const r = layBikeRamps(s.kept, spec.region ?? spec.id, (lat, lon) => s.proj.toLocal({ lat, lon })); for (const t of r.log) console.log(`  bike ramp: ${t}`) }
  {
    const tMl = Date.now()
    const [s0, w0, n0, e0] = s.river!.band.boxLL
    const lid1 = await (await import('../../../../tools/ign-lidar.ts')).ignLidar({ south: s0 - 0.001, west: w0 - 0.0015, north: n0 + 0.001, east: e0 + 0.0015 }, 1024)
    const mntL = (x: number, z: number): number | null => { const q = s.proj.toLatLon({ x, z }), v = lid1.at(q.lat, q.lon); return v === null ? null : v - s.datumRaw }
    const gotB = await overpassBox(bridgesQuery, spec).catch((e) => less('osm', e, null))
    const bridgeRings = [
      ...(gotB?.ways ?? []).filter((w) => w.geometry && w.geometry.length >= 4).map((w) => w.geometry!.map((q) => s.proj.toLocal(q))),
      ...(gotB?.relations ?? []).flatMap((rl) => outerRings(rl).map((g) => g.map((q) => s.proj.toLocal(q)))),
    ]
    s.stepSkipRings.push(...bridgeRings)
    // BD TOPO's quay and retaining wall lines (cached pages): the ground steps at them
    const wallLines = (await fetchBdTopo('construction_lineaire', s0, w0, n0, e0).catch((e) => less('bdtopo', e, []) as Awaited<ReturnType<typeof fetchBdTopo>>))
      .filter((f) => /^(Quai|Mur de soutènement)$/.test(String(f.props.nature)) && btSol(f) !== '-1')
      .flatMap((f) => f.coords.map((line) => line.map(([lo, la]) => s.proj.toLocal({ lat: la, lon: lo }))))
      // (moved onto the lidar's step: tools/wall-align.ts)
      .map((line) => alignWallLine(line, mntL).line)
    // RIVER HOLES (2026-11-15, owner: "ground still peeks out over the river"): OSM cuts moored barges and pontoons out of the river as
    //  holes, and no water is drawn in a hole — the riverbed showed as a green patch on the river. A hole the lidar reads as water
    //  (most of its samples under the river's level + 0.8 m) is dropped; an island's (land) stays.
    {
      let dropped = 0, kept = 0
      for (const a of s.areas) {
        if (a.kind !== 'water' || !a.river || !a.holes?.length || a.level === undefined) continue
        const lv = a.level
        a.holes = a.holes.filter((h) => {
          const n = h.length / 2; let cx = 0, cz = 0
          for (let i = 0; i < n; i++) { cx += h[2 * i]; cz += h[2 * i + 1] }
          cx /= n; cz /= n
          const pts = [[cx, cz], ...[...Array(Math.min(n, 12)).keys()].map((k) => { const i = Math.floor(k * n / Math.min(n, 12)); return [(h[2 * i] + cx) / 2, (h[2 * i + 1] + cz) / 2] })]
          let wet = 0, seen = 0
          for (const [x, z] of pts) { const m = mntL(x, z); if (m === null) continue; seen++; if (m < lv + 0.8) wet++ }
          const water = seen > 0 && wet / seen > 0.6
          if (water) dropped++; else kept++
          return !water
        })
      }
      console.log(`  river holes: ${dropped} dropped (the lidar reads water in them: moored boats, pontoons), ${kept} kept (land)`)
    }
    const ml = (await import('../../../../tools/multilevel.ts')).multiLevel({
      edges: s.kept, rails: s.rails, areas: s.areas, bridgeRings, bandOut: (x, z) => s.river!.band.out(x, z), box: s.river!.band.box, mnt: mntL, walls: wallLines, lids: s.lidSlabsOut.map((l) => l.ring),
      boats: s.boatWays.map((w) => w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))), log: (t) => console.log(`  ${t}`),
    })
    let nml = 0
    const grid = (h: ArrayLike<number> & { [i: number]: number }, cols: number, rows: number, x0: number, z0: number, step: number) => {
      for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
        const x = x0 + c * step, z = z0 + r * step; if (ml.weight(x, z) <= 0) continue
        const i = r * cols + c, y = ml.groundAt(x, z, h[i]); if (y !== h[i]) { h[i] = y; nml++ }
      }
    }
    grid(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP); grid(s.ground, s.cols, s.rows, s.tx0, s.tz0, STEP)
    if (s.quayDetail) { const at3 = s.quayDetail.at; s.quayDetail.at = (x, z) => { const v = at3(x, z); if (ml.weight(x, z) <= 0) return v; const p = v ?? sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z); return ml.groundAt(x, z, p) } }
    s.shipped = new GroundModel({
      coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
      fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
      fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
    })
    for (const [k2, b] of s.shipped.blocks) {
      if (s.shipped.fineTiles.has(k2)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
    }
    console.log(`  multi-level: ${nml} grid posts relaid; ${((Date.now() - tMl) / 1000).toFixed(1)} s`)
  }
}
