/**
 * Reads what two surveys say of each building: age, use and measured height from the city's plan office, walls, roof and height
 * from the national map. Gives the buildings their records.
 *
 * Takes: recordOf.
 */
import type { Given, State } from './state.ts'
import { nationalMapIndex, nationalMapRecords } from '../national-map.ts'
import { planOfficeIndex, planOfficeRecords } from '../planning-office.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less, params } = given
  s.recordOf = await Promise.all([
    planOfficeRecords(params['footprint-register']).then(planOfficeIndex)
      .catch((e: unknown) => { less('apur', e); console.warn(`  apur: not fetched (${String(e).slice(0, 120)})`); return null }),
    // and every building's wall and roof material, from BD TOPO (lib/bake/national-map.ts), suburbs too
    nationalMapRecords(spec).then(nationalMapIndex)
      .catch((e: unknown) => { less('bdtopo', e); console.warn(`  bdtopo: not fetched (${String(e).slice(0, 120)})`); return null }),
  ]).then(([apur, topo]) => apur || topo
    ? (ring: { lat: number; lon: number }[]) => {
        const a = apur?.(ring) ?? null, t = topo?.(ring) ?? null
        // APUR's surveyed height wins inside the river city; BD TOPO's measures the suburbs
        return a || t ? { ...(a ?? { construction: '99', units: 0, parcels: 1 }), ...(t ?? {}), ...(a?.height ? { height: a.height } : {}) } : null
      }
    : null)
}
