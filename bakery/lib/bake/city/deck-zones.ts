/**
 * Lays the ground of deck zones as authored levels, then the pins, level plans and routes on it, a bed under the streets, and the
 * trenches again that the zones filled. Changes the ground, the streets and the rails.
 *
 * Takes: lidRoadIds, proj, streetRegion, kept, rails, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, datumRaw, terrain,
 *   terrainFine, blockTiles, fineTiles, quayDetail, shipped.
 * Leaves: deckZones.
 */
import { StreetGrade } from '../../city-model/ground/grade.ts'
import { TILE } from '../../city-model/tiles/tiles.ts'
import { GroundModel } from '../../city-model/ground/ground.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'
import { bdTopoRails, conformDeckRails } from '../deck-zone-rails.ts'
import { applyDeckZoneRoutes } from '../deck-zone-routes.ts'
import { DZ_BED, DZ_BED_DOWN, DZ_BED_FOOT, DZ_BED_TOL, DZ_DETAIL_SEED, DZ_GROUND_STEP, deckZonesOf, levelGroundGrid } from '../deck-zones.ts'
import { applyLevelPlans } from '../level-plans.ts'
import { applySurveyPins } from '../survey-pins.ts'

/** the band: after the zones lay their ground, it is cut back to the open lids' roads within their corridors, this far under the road (LID_RECUT=0 off) */
const LID_RECUT = true, LID_RECUT_UNDER = 0.05

export function pass(s: State, _given: Given): void {
  /*
   * SURVEY PINS (2026-11-07, Pont National's right bank: Quai de Bercy dives under the bridgehead in three 40 m layer -1 tunnels, the
   * IGN bare earth 31.9–32.4 m all along it, Bd Poniatowski on its embankment at 37–38. The bake's ground there is the embankment, the
   * tunnels were ridden in the open at the min of their end streets — both stood at the junction's 5.6 — and the quay fell 6 m in 30 m.)
   * A region's `surveyPins` names a ring, the ways in it (`ways`: a name regex; `kinds`: a kind regex for unnamed ones) and a few
   * surveyed points [lat, lon, IGN m]: every such way's points in the ring take the points' inverse-distance height less `datum`
   * (bake height = IGN − datum, ≈ 32.8 by Pont National), eased back to its own over `fade` m outside the ring. Last, so no pass undoes
   * it. SURVEY_PINS=0 off.
   */
  // DECK ZONES (lib/bake/deck-zones.ts): a bridgehead's ground as authored flat levels — last over the ground (the quay detail's lidar
  // included), then its routes after the pins and the level plans below. DECK_ZONES=0 off.
  const tDz0 = Date.now()
  s.deckZones = deckZonesOf(s.streetRegion.deckZones, (lat, lon) => s.proj.toLocal({ lat, lon }), s.datumRaw)
  if (s.deckZones.length) {
    for (const zn of s.deckZones) {
      const n = zn.markRiver((x, z) => { const c = Math.round((x - s.fx0) / FINE_STEP), r = Math.round((z - s.fz0) / FINE_STEP); return c >= 0 && r >= 0 && c < s.fcols && r < s.frows ? s.fineGround[r * s.fcols + c] : Infinity })
      console.log(`  deck zone ${zn.spec.name}: ${n} outline segments on the river`)
    }
    const fine0 = DZ_DETAIL_SEED && s.deckZones.some((z) => z.shape) ? Float64Array.from(s.fineGround) : null // (the fine grid before the zones level it: what a zone's own blend starts from)
    const nf = levelGroundGrid(s.deckZones, s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP), nc = levelGroundGrid(s.deckZones, s.ground, s.cols, s.rows, s.tx0, s.tz0, STEP)
    if (s.quayDetail) {
      const at0 = s.quayDetail.at
      // (DZ_DETAIL_SEED, 2026-11-09: where the quay detail has nothing — Quai de Bercy's upper tier, 60 m+ from the water — the zones still
      //  speak, from the fine grid before levelling; before, those 1 m posts were the 4 m levelled grid resampled: a 6 m wall smeared over 6 m)
      s.quayDetail.at = (x, z) => {
        let v = at0(x, z), any = v !== null
        if (v === null) { if (!fine0) return null; v = sampleGridF(fine0, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z) }
        for (const zn of s.deckZones) { const y = zn.groundAt(x, z, v); if (y !== null) { v = y; any = true } }
        if (!any && fine0) for (const zn of s.deckZones) { const y = zn.mntAt(x, z, v); if (y !== null) { v = y; any = true; break } }
        return any ? v : null
      } // (in order, as levelGroundGrid: a hand zone over the band)
      // (the tiles a zone touches ship at DZ_GROUND_STEP: a 4 m grid draws each wall's foot as a 4 m grey wedge in front of it)
      const zt = new Set<string>()
      for (const zn of s.deckZones) {
        const [x0, z0, x1, z1] = zn.box()
        for (let tz = Math.floor(z0 / TILE); tz <= Math.floor(z1 / TILE); tz++) for (let tx = Math.floor(x0 / TILE); tx <= Math.floor(x1 / TILE); tx++) zt.add(`${tx},${tz}`)
      }
      s.quayDetail.stepOf = (tx, tz) => zt.has(`${tx},${tz}`) ? DZ_GROUND_STEP : undefined
      console.log(`  deck zones: ${[...zt].filter((k) => s.quayDetail!.tiles.has(k)).length} of ${zt.size} touched tiles ship ground at ${DZ_GROUND_STEP} m`)
    }
    s.shipped = new GroundModel({
      coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
      fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
      fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
    })
    for (const [k2, b] of s.shipped.blocks) {
      if (s.shipped.fineTiles.has(k2)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
    }
    console.log(`  deck zones: ${s.deckZones.map((z) => z.spec.name).join(', ')}: ${nf} fine and ${nc} coarse posts laid as levels`)
  }
  for (const t of applySurveyPins(s.kept, s.streetRegion.surveyPins ?? [], (lat, lon) => s.proj.toLocal({ lat, lon })).log) console.log(`  ${t}`)
  // LEVEL PLANS (tools/level-plans.ts): authored flat tiers and graded ramps, after the pins. LEVEL_PLANS=0 off.
  for (const t of applyLevelPlans(s.kept, s.streetRegion.levelPlans ?? [], (lat, lon) => s.proj.toLocal({ lat, lon })).log) console.log(`  ${t}`)
  const tDz1 = Date.now()
  for (const t of applyDeckZoneRoutes(s.kept, s.deckZones, (lat, lon) => s.proj.toLocal({ lat, lon }), true).log) console.log(`  ${t}`)
  if (s.deckZones.length) console.log(`  timing: deck zones ground ${((tDz1 - tDz0) / 1000).toFixed(1)} s, routes ${((Date.now() - tDz1) / 1000).toFixed(1)} s`)
  // THE ROAD BED in the band (deck-zones.ts DZ_BED): after the routes, the ground inside a car road's corridor is raised to the way
  if (DZ_BED && s.deckZones.some((z) => z.shape)) {
    const sg = new StreetGrade()
    for (const e of s.kept) if ((DZ_BED_FOOT || !e.foot) && e.heights?.length && s.deckZones.some((z) => z.shape && e.points.some((_, i) => i % 2 === 0 && z.bandW(e.points[i], e.points[i + 1]) > 0))) sg.add(e)
    // (DZ_BED_DOWN, 2026-11-10: and every way's corridor, foot ways too, LOWERED to it where the ground stands over it — a bike path under
    //  the ground by the A4 ramps, the lower-quai ramps; not bridges, tunnels or layer < 0; not on the 20 m grid, too coarse to cut a corridor)
    const sgD = new StreetGrade()
    if (DZ_BED_DOWN !== null) for (const e of s.kept) if (e.heights?.length && (e.layer ?? 0) >= 0 && s.deckZones.some((z) => z.shape && e.points.some((_, i) => i % 2 === 0 && z.bandW(e.points[i], e.points[i + 1]) > 0))) sgD.add(e)
    const bedUp = (x: number, z: number, v: number): number => { const w = sg.at(x, z); return w !== null && v < w - DZ_BED_TOL ? w - DZ_BED_TOL : v }
    const bed = (x: number, z: number, v: number, down = true): number => { const u = bedUp(x, z, v); if (!down || DZ_BED_DOWN === null) return u; const w = sgD.at(x, z); return w !== null && u > w + DZ_BED_DOWN ? w + DZ_BED_DOWN : u }
    let nb = 0
    const grid = (h: ArrayLike<number> & { [i: number]: number }, cols: number, rows: number, x0: number, z0: number, step: number) => {
      for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) { const i = r * cols + c, y = bed(x0 + c * step, z0 + r * step, h[i], step <= FINE_STEP); if (y !== h[i]) { h[i] = y; nb++ } }
    }
    grid(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP); grid(s.ground, s.cols, s.rows, s.tx0, s.tz0, STEP)
    if (s.quayDetail) { const at1 = s.quayDetail.at; s.quayDetail.at = (x, z) => { const v = at1(x, z); return v === null ? null : bed(x, z, v) } }
    s.shipped = new GroundModel({
      coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
      fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
      fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
    })
    for (const [k2, b] of s.shipped.blocks) {
      if (s.shipped.fineTiles.has(k2)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
    }
    console.log(`  road bed: ${nb} grid posts raised to the car roads over them in the band (detail posts on demand)`)
  }
  // LID_RECUT (2026-11-10): the open lids' trenches again, after the zones' ground and the road bed refilled them from BD TOPO's sol-0
  //  blend (the lid's own carve runs before the zones): inside each lid road's corridor the ground goes down to the road
  if (LID_RECUT && s.deckZones.some((z) => z.shape) && s.lidRoadIds.size) {
    const sg = new StreetGrade()
    for (const e of s.kept) if (s.lidRoadIds.has(e.id) && !e.bridge && e.heights?.length) sg.add(e)
    const cut = (x: number, z: number, v: number): number => { const w = sg.at(x, z); return w !== null && v > w - LID_RECUT_UNDER ? w - LID_RECUT_UNDER : v }
    let nr = 0
    const grid = (h: ArrayLike<number> & { [i: number]: number }, cols: number, rows: number, x0: number, z0: number, step: number) => {
      for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) { const i = r * cols + c, y = cut(x0 + c * step, z0 + r * step, h[i]); if (y !== h[i]) { h[i] = y; nr++ } }
    }
    grid(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP); grid(s.ground, s.cols, s.rows, s.tx0, s.tz0, STEP)
    if (s.quayDetail) { const at2 = s.quayDetail.at; s.quayDetail.at = (x, z) => { const v = at2(x, z); return v === null ? null : cut(x, z, v) } }
    s.shipped = new GroundModel({
      coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
      fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
      fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
    })
    for (const [k2, b] of s.shipped.blocks) {
      if (s.shipped.fineTiles.has(k2)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
    }
    console.log(`  lid recut: ${nr} grid posts cut back down to the open lids' roads in the band (detail posts on demand)`)
  }
  if (s.deckZones.length) for (const t of conformDeckRails(s.rails, s.kept, s.deckZones)) console.log(`  ${t}`)
  if (s.deckZones.some((z) => z.rOf)) for (const t of bdTopoRails(s.rails, s.deckZones, (x, z) => s.shipped.heightAt(x, z))) console.log(`  ${t}`)
  // (an open lid's road is in its cut, never a structure: deck-conform and the zones judged it on the lidar before the carve)
  for (const e of s.kept) if (s.lidRoadIds.has(e.id) && e.ramp) delete e.ramp
}
