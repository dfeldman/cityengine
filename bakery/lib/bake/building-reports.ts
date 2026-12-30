/** What the bake says about storeys and forms of footprints. */
import type { PackedBuilding } from '../city-model/package.ts'
import type { RingForm, thresholds } from '../city-model/buildings/ring-forms.ts'

/** How many heights were guessed, and what the city's skyline came out as. */
export function reportLevels(buildings: PackedBuilding[], inferred: number): void {
  const pct = (n: number): string => `${((100 * n) / Math.max(1, buildings.length)).toFixed(0)}%`
  console.log(`  inferred ${inferred} of ${buildings.length} buildings (${pct(inferred)})`)
  const bins: [string, (l: number) => boolean][] = [
    ['1', (l) => l <= 1], ['2', (l) => l === 2], ['3-4', (l) => l >= 3 && l <= 4],
    ['5-7', (l) => l >= 5 && l <= 7], ['8+', (l) => l >= 8],
  ]
  const lv = (b: PackedBuilding): number => b.levels ?? Math.max(1, Math.round((b.height ?? 4) / 4))
  console.log(`  levels: ${bins.map(([k, f]) => `${k}: ${pct(buildings.filter((b) => f(lv(b))).length)}`).join('  ')}`)
  const styles = new Map<string, number>()
  for (const b of buildings) styles.set(b.style, (styles.get(b.style) ?? 0) + 1)
  console.log(`  styles: ${[...styles].sort((a, b) => b[1] - a[1]).map(([k, n]) => `${k} ${pct(n)}`).join('  ')}`)
}

/**
 * What the footprint-form scan found (lib/city-model/buildings/ring-forms.ts). Printed on every bake of every city, named,
 * because the point of moving this out of a hand-run script is that nobody has to remember to look.
 *
 * Deliberately not a bare count. `arc`, `stair` and `saw` are different findings — a smooth curve, a curve
 * drawn as a staircase, and per-bay depth — and the thresholds are printed with them because they are
 * per-city (`CitySpec.ringForms`) and a new city's mapping conventions will want them checked.
 */
export function reportRingForms(scanned: number, formed: { id: number; name: string; h: number; f: RingForm }[],
  t: ReturnType<typeof thresholds>): void {
  const by = (k: RingForm['fired']): number => formed.filter((x) => x.f.fired === k).length
  console.log(`  ring forms: ${scanned} outlines over ${t.minHeight} m scanned, ${formed.length} the slot kit `
    + `cannot express (arc ${by('arc')}, stair ${by('stair')}, saw ${by('saw')}) `
    + `— route to from-scratch modelling, LADDER §3c treatment 4+`)
  console.log(`    thresholds: curved arc+stair >= ${t.curvedM} m, saw >= ${t.sawM} m, `
    + `stair >= ${t.stairMinRun} steps under ${t.stairMaxMean} m, saw ${t.sawMinMean}-${t.sawMaxMean} m teeth, `
    + `cv < ${t.sawMaxCv} (per-city: CitySpec.ringForms)`)
  const CAP = 40
  for (const x of [...formed].sort((a, b) => b.h - a.h).slice(0, CAP)) {
    console.log(`      way/${String(x.id).padEnd(11)} ${String(Math.round(x.h)).padStart(4)} m  ${x.f.fired.padEnd(5)} `
      + `arc=${x.f.arc}m stair=${x.f.stair}m saw=${x.f.saw}m ortho=${x.f.ortho}%  ${x.name}`)
  }
  if (formed.length > CAP) console.log(`      …and ${formed.length - CAP} more (archetypes.csv, column \`form\`)`)
}
