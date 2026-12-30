/**
 * The `simple` building kind (MAP-FORMAT §5.3.1): a lidar-derived building as a few planar roof faces over one
 * shared vertex table, with every wall implied. This file is the whole runtime side of it — the limits, a
 * checker, and the geometry — and knows nothing about Babylon, so a renderer (or a test) gets plain arrays.
 *
 *   roof   each face is a polygon (outer ring CCW, holes CW) on its own plane:
 *          z(k) = f.z + (f.s[0] * v[2k] + f.s[1] * v[2k+1]) / 10000, flat when `s` is absent
 *   walls  read off the edges. An edge two faces share (it is in both, reversed) is a STEP: one quad between
 *          the two roofs, facing the lower one. An edge only one face has is OUTSIDE: a quad from that roof
 *          down to the building's foot, facing out (to the right of a CCW edge).
 *
 * Nothing is inferred from coincident floats: shared vertices are the same index, which is what lets the
 * walls close exactly and what the bake (tools/lidar/simple.py) guarantees by splitting T-junctions.
 *
 * Frames: everything is the map's — x east, y north, z up, centimetres; vertex x,y relative to (s.x, s.y);
 * z above zFloor. Converting to the renderer's metres and axes is the caller's business.
 */

export interface SimpleFace {
  /** outer ring, indices into `v`, counter-clockwise */
  r: number[]
  /** holes, clockwise */
  h?: number[][]
  /** roof height at the origin (s.x, s.y), cm above zFloor */
  z: number
  /** roof slope [dz/dx, dz/dy] in 1/10000; absent = flat */
  s?: [number, number]
  /** index into the look table; absent = 0 */
  l?: number
}

/**
 * How a face looks: facade style (the pattern — windows, bays, cornice, ground floor) and colours. Lidar has no
 * colour, so a look is either generated (tools/lidar/patch.py draws it from the neighbourhood's styles and that
 * style's palettes) or written by a person; the format does not care which. A colour left out comes from the
 * style's own palettes, chosen by the building's seed, exactly as for a generic building.
 */
export interface SimpleLook {
  /** facade style: a dict.styles index in a tile, a style name in a patch (the loader interns it) */
  style: number | string
  wall?: number
  trim?: number
  accent?: number
  roof?: number
}

export interface Simple {
  /** origin of the vertex table: tile-local cm in a tile, city cm in a patch */
  x: number
  y: number
  /** vertex table, stride 2: cm from (x, y) */
  v: number[]
  f: SimpleFace[]
  /**
   * Looks, shared by faces (a face's walls and roof take its look; a step wall takes the higher face's).
   * Absent: the whole building is drawn with its own style/colour/palette fields, like any generic building —
   * which is what an override of an OSM building does.
   */
  l?: SimpleLook[]
}
