import type { MeshBuilder } from '../../buildings.ts'
import { type Rgb } from '../../models.ts'
import { lonScale, latScale } from '../../../city/geo.ts'
import { block } from '../kit.ts'

/**
 * The Louvre's west moat (owner, 2026-12-06: "these gutters are covered by flagstone and drainage grates, the cyclist won't
 * fall in"). The terrain is levelled to the paving (regions.json terrainTweaks, +1.4 m); this lays flagstones over the
 * two levelled rings and sets a dark drainage grate at each lattice point inside them.
 *
 * Entry: procedural `louvreMoat` at MOAT_LAT/MOAT_LON, baseY 1.4 (the levelled ground). The frame is metres from that
 * point, +z north, the same projection the world uses (geo.ts), so the rings stay where the terrain tweak put them.
 */

/** The point the builder is drawn about (the centre of the two rings). Tunable. */
const MOAT_LAT = 48.86084
const MOAT_LON = 2.33107
/** Flagstone cell size, m: the slab is laid as blocks this wide (small enough to follow the ring's edge). */
const CELL = 3
/** The paving's top, m above the levelled ground. */
const SLAB_TOP = 0.06
/** Drainage grates: a lattice this far apart, and each one this wide (across x and z), m. */
const GRATE_PITCH = 12
const GRATE_W = 0.7
/** The grate's lip above the flagstones, m. */
const GRATE_TOP = 0.09
const STONE: Rgb = [0.62, 0.6, 0.56]
const GRATE: Rgb = [0.12, 0.12, 0.13]

/** The two levelled rings, lat/lon (regions.json). */
const RINGS: [number, number][][] = [
  [[48.8606417, 2.3302317], [48.8606417, 2.3318703], [48.8608573, 2.3318703], [48.8608933, 2.331761], [48.861019, 2.3312422],
    [48.861037, 2.3311602], [48.861037, 2.3305048], [48.8609651, 2.3303137], [48.8609292, 2.3302864]],
  [[48.861037, 2.3303683], [48.861037, 2.330696], [48.8611628, 2.330696], [48.8611628, 2.3303683]],
]

/** Each ring in metres from the builder's point, as the world projects it. */
function metres(ring: [number, number][]): [number, number][] {
  const kx = lonScale(MOAT_LAT), kz = latScale()
  return ring.map(([lat, lon]) => [(lon - MOAT_LON) * kx, (lat - MOAT_LAT) * kz])
}

/** Even-odd test: is (x, z) inside the polygon. */
function inside(poly: [number, number][], x: number, z: number): boolean {
  let c = false
  for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
    const [xi, zi] = poly[i], [xj, zj] = poly[j]
    if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c
  }
  return c
}

export function louvreMoat(out: MeshBuilder): void {
  const polys = RINGS.map(metres)
  const all = polys.flat()
  const xs = all.map((p) => p[0]), zs = all.map((p) => p[1])
  const x0 = Math.min(...xs), x1 = Math.max(...xs), z0 = Math.min(...zs), z1 = Math.max(...zs)
  const at = (x: number, z: number) => polys.some((p) => inside(p, x, z))
  for (let x = x0; x < x1; x += CELL) {
    for (let z = z0; z < z1; z += CELL) {
      const cx = x + CELL / 2, cz = z + CELL / 2
      if (!at(cx, cz)) continue
      block(out, x, x + CELL, z, z + CELL, 0, SLAB_TOP, STONE)
    }
  }
  // the grates on a lattice, only where the lattice point is inside a ring
  for (let x = Math.ceil(x0 / GRATE_PITCH) * GRATE_PITCH; x < x1; x += GRATE_PITCH) {
    for (let z = Math.ceil(z0 / GRATE_PITCH) * GRATE_PITCH; z < z1; z += GRATE_PITCH) {
      if (!at(x, z)) continue
      block(out, x - GRATE_W / 2, x + GRATE_W / 2, z - GRATE_W / 2, z + GRATE_W / 2, SLAB_TOP, GRATE_TOP, GRATE)
    }
  }
}
