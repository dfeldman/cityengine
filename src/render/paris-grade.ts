/**
 * Paris colour grade, applied as a building's colours are picked, whatever they came from: the region's palettes, an OSM
 * building:colour, a hand look, or the roof colour the bake took from BD TOPO. Nothing needs to be baked again.
 *
 * From the Panoramax/IGN comparison (docs/PANORAMAX-COMPARISON.md, 2026-12-12), the owner's direction:
 * - generic walls nearer cream, still livelier than the real stone;
 * - zinc and slate roofs lighter (they drew navy from above);
 * - beige flat roofs greyer; tile roofs a little less orange.
 * Brick reds, greys, blues and greens pass untouched. Tune the numbers here.
 */
type Rgb = [number, number, number]

export const GRADE = {
  /** walls of these hues (degrees) are the tan/ochre/yellow family pulled toward cream */
  wallHues: [22, 62] as [number, number],
  /** lightness they are lifted toward, and how far (0 none, 1 all the way) */
  // (the facade shader's warm sun and its 0.8 page exposure turn a #e0d0b2 tint tan on screen: the tint has to sit nearer
  //  cream-white for the wall to READ as cream; probe 2026-12-12, Porte de Clignancourt)
  wallL: 0.9, wallLift: 0.7,
  /** saturation kept: cream with some life in it, not paper */
  wallSat: 0.7, wallSatMax: 0.3,
  /** slate/zinc: blue-grey roofs (these hues, saturation under satMax) lifted toward roofL */
  roofHues: [180, 250] as [number, number], roofSatMax: 0.3, roofL: 0.62, roofLift: 0.6,
  /** pale beige/cream flat-ish roofs (hue range, above this lightness) pulled toward a light warm grey */
  beigeHues: [25, 65] as [number, number], beigeMinL: 0.55, beigeGrey: [0.7, 0.7, 0.68] as Rgb, beigePull: 0.55,
  /** terracotta tile (hues under tileHueMax, saturation over tileMinSat): saturation kept */
  tileHueMax: 25, tileMinSat: 0.35, tileSat: 0.85,
}

function toHsl([r, g, b]: Rgb): [number, number, number] {
  const mx = Math.max(r, g, b), mn = Math.min(r, g, b), l = (mx + mn) / 2, d = mx - mn
  if (d < 1e-6) return [0, 0, l]
  const s = d / (1 - Math.abs(2 * l - 1))
  const h = mx === r ? ((g - b) / d + 6) % 6 : mx === g ? (b - r) / d + 2 : (r - g) / d + 4
  return [h * 60, s, l]
}
function fromHsl(h: number, s: number, l: number): Rgb {
  const c = (1 - Math.abs(2 * l - 1)) * s, x = c * (1 - Math.abs(((h / 60) % 2) - 1)), m = l - c / 2
  const [r, g, b] = h < 60 ? [c, x, 0] : h < 120 ? [x, c, 0] : h < 180 ? [0, c, x] : h < 240 ? [0, x, c] : h < 300 ? [x, 0, c] : [c, 0, x]
  return [r + m, g + m, b + m]
}
const inHue = (h: number, [a, b]: [number, number]) => h >= a && h <= b

export function gradeWall(c: Rgb): Rgb {
  const [h, s, l] = toHsl(c)
  if (s < 0.06 || !inHue(h, GRADE.wallHues)) return c
  const L = l < GRADE.wallL ? l + (GRADE.wallL - l) * GRADE.wallLift : l
  return fromHsl(h, Math.min(GRADE.wallSatMax, s * GRADE.wallSat), L)
}

export function gradeRoof(c: Rgb): Rgb {
  const [h, s, l] = toHsl(c)
  if (inHue(h, GRADE.roofHues) && s <= GRADE.roofSatMax && l < GRADE.roofL) return fromHsl(h, s, l + (GRADE.roofL - l) * GRADE.roofLift)
  if (s < 0.08 && l < GRADE.roofL) return fromHsl(h, s, l + (GRADE.roofL - l) * GRADE.roofLift)  // neutral dark greys too
  if (inHue(h, GRADE.beigeHues) && l >= GRADE.beigeMinL) return c.map((v, i) => v + (GRADE.beigeGrey[i] - v) * GRADE.beigePull) as Rgb
  if ((h <= GRADE.tileHueMax || h >= 345) && s >= GRADE.tileMinSat) return fromHsl(h, s * GRADE.tileSat, l)
  return c
}

const hex = (s: string): Rgb => [1, 3, 5].map((i) => parseInt(s.slice(i, i + 2), 16) / 255) as Rgb
const toHex = (c: Rgb) => '#' + c.map((v) => Math.round(Math.max(0, Math.min(1, v)) * 255).toString(16).padStart(2, '0')).join('')

/** a palette with its wall, ground storey and roof graded (hex colours in, hex out; anything else passes) */
export function gradePalette<P extends { wall: string; roof: string; ground?: string }>(p: P): P {
  const ok = (s?: string) => typeof s === 'string' && /^#[0-9a-f]{6}$/i.test(s)
  return {
    ...p,
    wall: ok(p.wall) ? toHex(gradeWall(hex(p.wall))) : p.wall,
    roof: ok(p.roof) ? toHex(gradeRoof(hex(p.roof))) : p.roof,
    ...(ok(p.ground) ? { ground: toHex(gradeWall(hex(p.ground!))) } : {}),
  }
}
