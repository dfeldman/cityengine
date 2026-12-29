/**
 * OPENINGS IN THE PARK RAILINGS AND WALLS the city draws (render/city.ts, PARIS'S PARK RAILINGS), where a landmark gate stands
 * in a park's enclosure but OSM maps no way through it, so the railing would otherwise run straight across the gate. Each is
 * [lat, lon, half-width (m)]: a railing piece (up to 3 m) whose middle falls within the half-width is left out. Set on the
 * city by game.ts.
 */
export const RAIL_GAPS: [number, number, number][] = [
  // Bagatelle's east gate, the pair of the Grille d'Honneur across the Pavillon Louis XV (landmarks/paris/bois-gates.json; photos 2026-12-12)
  [48.8690557, 2.2482867, 3.2],
]

export function railGapTest(toLocal: (lat: number, lon: number) => { x: number; z: number }, gaps = RAIL_GAPS): ((x: number, z: number) => boolean) | null {
  if (!gaps.length) return null
  const at = gaps.map(([lat, lon, r]) => ({ ...toLocal(lat, lon), r }))
  return (x, z) => at.some((p) => Math.abs(p.x - x) < p.r && Math.abs(p.z - z) < p.r && Math.hypot(p.x - x, p.z - z) < p.r)
}
