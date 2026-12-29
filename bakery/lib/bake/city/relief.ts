/**
 * Puts the true relief back where the opening took too much: in zones that ask for the raw survey, and everywhere the lidar
 * measured, without its bridges and buildings.
 *
 * Takes: proj, kept, buildings, fx0, fz0, fcols, frows, inRing, fine, lidarPosts, structMask, fineWet, fineGround.
 */
import { zonesAt } from '../../../../src/map/zones.ts'
import { loadZones } from '../hand-files.ts'
import { bareEarthF, classBlur, deckOff, structureMask } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec, fixes } = given
  // places where the lidar took something with no big footprint for ground: within r metres it goes back to what is round it
  const surveyMistakes = fixes<{ lat: number; lon: number; r: number }[]>('survey-mistakes') ?? []
  /*
   * …except where a zone asks for the RAW relief (`relief: 'raw'`): the 60 m opening is for city blocks, and on a
   * narrow steep island it takes the summit off — Alcatraz, 150 m across, came out 11 m high where the data says
   * 41 (BUGS.md #257, measured 2026-10-02). There the elevation is bare ground already.
   */
  {
    const rawZones = loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon })).filter((zn) => zn.props.relief === 'raw')
    // (the raw relief BLURRED as the opened ground is — a zero-radius opening is the blur alone: the tile's 4 m posts
    //  unsmoothed read as corrugation along a trail; 2026-10-04, Strawberry Hill)
    const rawGround = rawZones.length ? bareEarthF(s.fine, s.fcols, s.frows, 0, s.fineWet) : s.fine
    let n = 0
    for (const zn of rawZones) {
      const [x0, z0, x1, z1] = zn.bbox
      for (let r = Math.max(0, Math.floor((z0 - s.fz0) / FINE_STEP)); r < Math.min(s.frows, Math.ceil((z1 - s.fz0) / FINE_STEP)); r++) {
        for (let c = Math.max(0, Math.floor((x0 - s.fx0) / FINE_STEP)); c < Math.min(s.fcols, Math.ceil((x1 - s.fx0) / FINE_STEP)); c++) {
          if (!zonesAt([zn], s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP).length || s.fineWet[r * s.fcols + c]) continue
          s.fineGround[r * s.fcols + c] = rawGround[r * s.fcols + c]
          n++
        }
      }
    }
    if (n) console.log(`  raw relief kept in ${rawZones.length} zone(s): ${n} fine samples unopened`)
  }
  /*
   * …nor where the ground is IGN's lidar: an MNT is bare earth already, so there are no rooftops for the opening to take,
   * and all it can take is real ground narrower than 120 m. The Buttes-Chaumont's island, a rock 31 m over its lake, came
   * out flat at the water, the Temple de la Sibylle at the foot of its own cliff, and the Pont des Suicidés (on the rock
   * either side of a gorge, 18 m up) a way humped over the lakeside path (owner, 2026-10-30, 48.880332, 2.383315).
   */
  if (s.lidarPosts) {
    /*
     * …and kept SHARP at the structures (owner, 2026-11-06: "for buildings, we mask out the buildings so they don't affect the lidar
     * smoothing. but we don't do this on tunnel entrances, bridge entrances, and overpasses"). The blur took a trench's walls and an
     * approach's bank into the ground round them, and that ground into the cut: a post in a structure's corridor (`structureMask`) is
     * blurred only with the corridor's posts, and the ground round it only with its own.
     */
    /*
     * …and no DECK in it (owner, 2026-11-06: "a very sharp rise in the quai footpath up to bridge level, likely because the bridge is
     * reading as a lidar surface"; "a footbridge with a giant broken hill under it"). Where the survey kept a bridge's deck as ground,
     * every post under the deck — strictly between its ends, not in the water — takes the ground just outside the deck either side,
     * straight across: the quay under the arch, the road under the overpass. Not the abutments' approaches: those are earth.
     */
    {
      const n = deckOff(s.fine, s.kept, s.fx0, s.fz0, s.fcols, s.frows, FINE_STEP, s.fineWet, s.lidarPosts)
      if (n) console.log(`  bridge decks taken out of the survey: ${n} fine posts under them set from the ground either side`)
    }
    const struct = structureMask(s.kept, s.fx0, s.fz0, s.fcols, s.frows, FINE_STEP)
    s.structMask = struct
    const bare = classBlur(s.fine, s.fcols, s.frows, struct)
    {
      const old = bareEarthF(s.fine, s.fcols, s.frows, 0, s.fineWet)
      let n = 0, sOld = 0, sNew = 0
      const worst: [number, number][] = []
      for (let i = 0; i < s.fine.length; i++) {
        if (!struct[i] || !s.lidarPosts[i]) continue
        n++; sOld += Math.abs(old[i] - s.fine[i]); sNew += Math.abs(bare[i] - s.fine[i])
        worst.push([Math.abs(old[i] - bare[i]), i])
      }
      worst.sort((a, b) => b[0] - a[0])
      const at = worst.slice(0, 400).filter((w, k, all) => all.slice(0, k).every((v) => Math.hypot((v[1] % s.fcols) - (w[1] % s.fcols), Math.floor(v[1] / s.fcols) - Math.floor(w[1] / s.fcols)) > 25)).slice(0, 6)
        .map(([d, i]) => { const ll = s.proj.toLatLon({ x: s.fx0 + (i % s.fcols) * FINE_STEP, z: s.fz0 + Math.floor(i / s.fcols) * FINE_STEP }); return `${ll.lat.toFixed(5)},${ll.lon.toFixed(5)} (${d.toFixed(1)} m)` })
      console.log(`  structure mask: ${n} fine posts at bridges, their heads and tunnel mouths; blur off the survey there ${n ? (sOld / n).toFixed(2) : 0} m → ${n ? (sNew / n).toFixed(2) : 0} m; most changed: ${at.join('; ')}`)
    }
    /*
     * …except a sharp bump at a big building: there the survey has taken the building for ground (owner, 2026-10-30, the Fondation
     * Louis Vuitton: 18 m of "hill" over a lawn at 36 m, 40 m across, its slopes through the sails). Within 25 m of a footprint of
     * 800 m² or more, what stands over a 48 m opening of the ground by more than 2-4 m goes back to it. The small buildings on the
     * Buttes-Chaumont's rock are too small to count, and the wider things are real: the esplanade of the Bibliothèque François-
     * Mitterrand is in the survey, 60 m and more across, 22 m over its sunken garden, with its footways on it.
     */
    const narrow = bareEarthF(s.fine, s.fcols, s.frows, Math.round(24 / FINE_STEP), s.fineWet)
    const reach = new Float32Array(s.fineGround.length)
    const REACH = 25
    for (const b of s.buildings) {
      const r = b.ring
      let a2 = 0, x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        a2 += r[j] * r[i + 1] - r[i] * r[j + 1]
        x0 = Math.min(x0, r[i]); x1 = Math.max(x1, r[i]); z0 = Math.min(z0, r[i + 1]); z1 = Math.max(z1, r[i + 1])
      }
      if (Math.abs(a2) / 2 < 800) continue
      for (let rr = Math.max(0, Math.floor((z0 - REACH - s.fz0) / FINE_STEP)); rr <= Math.min(s.frows - 1, Math.ceil((z1 + REACH - s.fz0) / FINE_STEP)); rr++) {
        for (let c = Math.max(0, Math.floor((x0 - REACH - s.fx0) / FINE_STEP)); c <= Math.min(s.fcols - 1, Math.ceil((x1 + REACH - s.fx0) / FINE_STEP)); c++) {
          const i = rr * s.fcols + c
          if (reach[i] >= 1) continue
          const x = s.fx0 + c * FINE_STEP, z = s.fz0 + rr * FINE_STEP
          let w = 0
          if (s.inRing(r, x, z)) w = 1
          else {
            let d = Infinity
            for (let q = 0, j = r.length - 2; q < r.length; j = q, q += 2) {
              const ax = r[j], az = r[j + 1], dx = r[q] - ax, dz = r[q + 1] - az
              const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
              d = Math.min(d, Math.hypot(ax + dx * t - x, az + dz * t - z))
            }
            w = 1 - d / REACH
          }
          if (w > reach[i]) reach[i] = w
        }
      }
    }
    /*
     * …and the few things the survey took for ground with no big footprint to say so (owner, 2026-11-18: "a giant peak in the ground
     * … likely caused by a stray LIDAR reading of the balloon itself" — a moored balloon moored on its pad, 16 m of spike 15 m
     * across). Within `r` of each the same bump test as a big building's, fading out over `SURVEY_FADE` past it.
     */
    const SURVEY_FADE = 10
    for (const sh of surveyMistakes) {
      const c = s.proj.toLocal({ lat: sh.lat, lon: sh.lon }), R = sh.r + SURVEY_FADE
      for (let rr = Math.max(0, Math.floor((c.z - R - s.fz0) / FINE_STEP)); rr <= Math.min(s.frows - 1, Math.ceil((c.z + R - s.fz0) / FINE_STEP)); rr++) {
        for (let cc = Math.max(0, Math.floor((c.x - R - s.fx0) / FINE_STEP)); cc <= Math.min(s.fcols - 1, Math.ceil((c.x + R - s.fx0) / FINE_STEP)); cc++) {
          const d = Math.hypot(s.fx0 + cc * FINE_STEP - c.x, s.fz0 + rr * FINE_STEP - c.z)
          const w = d <= sh.r ? 1 : 1 - (d - sh.r) / SURVEY_FADE, i = rr * s.fcols + cc
          if (w > reach[i]) reach[i] = w
        }
      }
    }
    let n = 0, flattened = 0
    for (let i = 0; i < s.fineGround.length; i++) {
      if (!s.lidarPosts[i] || s.fineWet[i]) continue
      const bump = bare[i] - narrow[i]
      const k = reach[i] > 0 ? reach[i] * Math.max(0, Math.min(1, (bump - 2) / 2)) : 0
      if (k > 0.5) flattened++
      s.fineGround[i] = bare[i] - bump * k
      n++
    }
    console.log(`  lidar's relief kept: ${n} fine samples unopened, ${flattened} of them buildings the survey took for ground`)
  }
}
