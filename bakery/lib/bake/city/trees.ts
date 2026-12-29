/**
 * Decides every tree of the city: the city's register, zones, parks, streets, rows and those planted by hand. Writes trees and
 * plantings into the package.
 *
 * Takes: proj, zones, gardenRows, gardenClears, pkg.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { inside } from '../../../../src/city/park-planting.ts'
import { MIN_SPACING, type PlantReport, TREES_PER_KM2, TREE_CAP, newPlantReport, packPlantings, plantCity } from '../../../../src/city/plantings.ts'
import { PlantZones } from '../../../../src/city/zone-planting.ts'
import { detailBboxOf, extentOf } from '../../../../tools/cities.ts'
import { detailKm2, regionsOf } from '../../../../tools/detail.ts'
import { handTreesOf } from '../hand-files.ts'
import type { Given, State } from './state.ts'

/** One line for the planting, and a second for what it turned away. */
function logPlanting(n: number, r: PlantReport, zoneCount: number, cap: number, km2: number): void {
  if (!r.zoned) {
    console.log(`  ${n} trees planted by the old rules (no planting zones for this city); `
      + `${r.tooClose} turned away within ${MIN_SPACING} m of a tree already planted`)
    return
  }
  console.log(`  ${n} trees planted by ${zoneCount} planting zone(s): ${r.register} from the city's register, ${r.mapped} mapped, `
    + `${r.streetRows} invented along streets, ${r.parks} in parks`)
  console.log(`    turned away: ${r.tooClose} within ${MIN_SPACING} m of a tree already planted, `
    + `${r.crownInBuilding} whose crown would have reached into a building`
    + (r.capped ? `, ${r.capped} by the old city-wide ceiling of ${cap} (${km2.toFixed(1)} km²) — a zone's density is being overruled` : ''))
}

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  // every tree, decided here so a streamed tile always grows the same ones (city/plantings.ts)
  // a ceiling by AREA, not per city: 1,900 over the Marais's box is ~680 a square kilometre, and a city-wide
  // 1,900 would have left twenty square kilometres of central Paris almost bare
  const ex = extentOf(spec)
  // (the area MODELLED where there are detail regions: Paris's box grew by the empty country on the way to Versailles)
  const km2 = regionsOf(spec).length ? detailKm2(spec) : ((ex.west + ex.east) * (ex.south + ex.north)) / 1e6
  // (Paris twice over: OSM maps 166 000 of its trees — the city's own register — before the Bois's forest is planted)
  const cap = Math.max(TREE_CAP, Math.round(TREES_PER_KM2 * km2 * (spec.region === 'paris' ? 2 : 1)))
  // the city's own record of its street trees, where the region has one (SF: tools/sf-trees.ts), in place of the
  // mapped and the guessed ones
  const street = spec.streetTrees === 'datasf'
    ? await Promise.all([import('../../../../tools/sf-trees.ts'), import('../../../../src/city/sf/trees.ts')])
      .then(async ([t, f]) => f.sfPlantings(await t.fetchStreetTrees(detailBboxOf(spec)), (g) => s.proj.toLocal(g), () => true))
      .catch((e: unknown) => { less('sf-street-trees', e); console.warn(`  sf-trees: not fetched (${String(e).slice(0, 120)})`); return undefined })
    : undefined
  // everything else by ZONE (src/city/zone-planting.ts): the parks' planting, and invented street rows wherever a
  // zone says the register does not reach. A city with no planting zones keeps the old rules.
  const plantZones = new PlantZones(s.zones)
  const planted = newPlantReport()
  // the gardens' rows are planted by hand, ahead of the rest. A planned garden's rows replace the trees mapped in it; anywhere else
  // the register's own tree stands where it stands, and a row only fills what it has not got
  if (s.gardenClears.length) {
    const kept: number[] = []
    for (let i = 0; i < s.pkg.trees.length; i += 2) if (!s.gardenClears.some((r) => inside(r, s.pkg.trees[i], s.pkg.trees[i + 1]))) kept.push(s.pkg.trees[i], s.pkg.trees[i + 1])
    s.pkg.trees = kept
  }
  let underDeck: (x: number, z: number) => boolean = () => false
  // no tree grows through a bridge (owner, 2026-11-07: "a stray tree going right through the bridge", Pont National 48.828518, 2.387919):
  // none within a deck way's half-width + TREE_DECK_PAD (a crown's reach) of it, filed by 20 m cell
  {
    const TREE_DECK_PAD = 4, C = 20, segs = new Map<string, [number, number, number, number, number][]>()
    for (const e of s.pkg.edges) {
      if (!e.bridge) continue
      const r = (e.width ?? 6) / 2 + TREE_DECK_PAD
      for (let i = 2; i < e.points.length; i += 2) {
        const ax = e.points[i - 2], az = e.points[i - 1], bx = e.points[i], bz = e.points[i + 1]
        for (let cx = Math.floor((Math.min(ax, bx) - r) / C); cx <= Math.floor((Math.max(ax, bx) + r) / C); cx++)
          for (let cz = Math.floor((Math.min(az, bz) - r) / C); cz <= Math.floor((Math.max(az, bz) + r) / C); cz++) {
            const k = `${cx},${cz}`; (segs.get(k) ?? segs.set(k, []).get(k)!).push([ax, az, bx, bz, r])
          }
      }
    }
    underDeck = (x: number, z: number): boolean => (segs.get(`${Math.floor(x / C)},${Math.floor(z / C)}`) ?? []).some(([ax, az, bx, bz, r]) => {
      const dx = bx - ax, dz = bz - az, t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
      return Math.hypot(ax + dx * t - x, az + dz * t - z) < r
    })
    const kept: number[] = []
    for (let i = 0; i < s.pkg.trees.length; i += 2) if (!underDeck(s.pkg.trees[i], s.pkg.trees[i + 1])) kept.push(s.pkg.trees[i], s.pkg.trees[i + 1])
    if (kept.length < s.pkg.trees.length) console.log(`  trees: ${(s.pkg.trees.length - kept.length) / 2} mapped under bridge decks taken out`)
    s.pkg.trees = kept
  }
  const mappedNear = new Set<string>()
  for (let i = 0; i < s.pkg.trees.length; i += 2) mappedNear.add(`${Math.floor(s.pkg.trees[i] / 5)},${Math.floor(s.pkg.trees[i + 1] / 5)}`)
  // …and no row tree stands in the water or within GARDEN_TREE_WATER_MARGIN of it (the Grand Canal's allées are drawn on a straight
  // axis, the water is OSM's: where the two part, the tree goes — Versailles, owner 2026-11-05)
  const GARDEN_TREE_WATER_MARGIN = 2.5
  const treeWater = s.pkg.areas.filter((a) => a.kind === 'water').map((a) => {
    const ring = unpackPoints(a.ring)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    return { ring, holes: (a.holes ?? []).map((h) => unpackPoints(h)), x0, x1, z0, z1 }
  })
  const inWater = (x: number, z: number): boolean => treeWater.some((w) => {
    const m = GARDEN_TREE_WATER_MARGIN
    if (x < w.x0 - m || x > w.x1 + m || z < w.z0 - m || z > w.z1 + m) return false
    const near = (r: { x: number; z: number }[]): boolean => {
      for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
        const a = r[j], b = r[i], dx = b.x - a.x, dz = b.z - a.z
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
        if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < m) return true
      }
      return false
    }
    if (near(w.ring)) return true
    return inside(w.ring, x, z) && !w.holes.some((h) => inside(h, x, z))
  })
  const rowed = s.gardenRows.filter((p) => {
    if (inWater(p.x, p.z)) return false
    const gx = Math.floor(p.x / 5), gz = Math.floor(p.z / 5)
    for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) if (mappedNear.has(`${gx + dx},${gz + dz}`)) return false
    return true
  })
  s.pkg.plantings = packPlantings(plantCity(s.pkg, cap, street, plantZones, planted, [...rowed, ...handTreesOf(spec.id, (lat, lon) => s.proj.toLocal({ lat, lon }))]))
  logPlanting(s.pkg.plantings.length / 5, planted, plantZones.count, cap, km2)
  { const n0 = s.pkg.plantings.length, kept: number[] = []
    for (let i = 0; i < n0; i += 5) if (!underDeck(s.pkg.plantings[i], s.pkg.plantings[i + 1])) kept.push(...s.pkg.plantings.slice(i, i + 5))
    s.pkg.plantings = kept
    if (kept.length < n0) console.log(`  plantings: ${(n0 - kept.length) / 5} under bridge decks taken out`) }
}
