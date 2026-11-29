/**
 * TWO-WHEELERS IN THE TRAFFIC (owner, 2026-11-27: "people on standing scooters, on sit-down electric scooters/vespas,
 * and people on motorcycles"): a small share of the street's cars are kick scooters, vespa-style step-throughs and
 * motorcycles instead. They are ordinary `car` vehicles to the sim (lanes, lights, junctions), only short and narrow
 * (`Vehicle.size`, so following gaps and the rider's boxes fit them), and a kick scooter is slower.
 *
 * Which one a vehicle is comes from its id, as street-fleet picks a car's shape. render/two-wheelers.ts draws them.
 * `?without=twowheelers` leaves the street to cars.
 */
/** `moto` is a light naked bike (125–300 cc), `cruiser` a heavy cruiser or tourer */
export type TwoWheel = 'kick' | 'vespa' | 'moto' | 'cruiser'
export const TWO_WHEELS: readonly TwoWheel[] = ['kick', 'vespa', 'moto', 'cruiser']

/** per 100 cars (not buses, not taxis) */
export type TwoWheelShares = Record<TwoWheel, number>
export const SHARES_SF: TwoWheelShares = { kick: 3, vespa: 2, moto: 1.5, cruiser: 1.5 }
export const SHARES_PARIS: TwoWheelShares = { kick: 3, vespa: 6, moto: 2.2, cruiser: 0.8 }
export const SHARES_NONE: TwoWheelShares = { kick: 0, vespa: 0, moto: 0, cruiser: 0 }

/** the footprint the sim uses for each, metres */
export const TWO_SIZE: Record<TwoWheel, { len: number; wid: number }> = {
  kick: { len: 1.2, wid: 0.6 },
  vespa: { len: 1.9, wid: 0.75 },
  moto: { len: 2.1, wid: 0.8 },
  cruiser: { len: 2.6, wid: 1.0 },
}
/** cruising speed, m/s: [base, random extra] (a car's is 5 + 0–2.5) */
export const TWO_CRUISE: Record<TwoWheel, [number, number]> = {
  kick: [3.6, 1.2],      // 13–17 km/h: the e-scooter limiter is 20–25
  vespa: [5, 2.5],
  moto: [5.5, 2.5],
  cruiser: [5, 2.5],
}

/** the two-wheeler (or none) vehicle `id` is, from a hash of it that no other choice uses */
export function twoWheelOf(id: number, shares: TwoWheelShares): TwoWheel | null {
  let h = Math.imul(id ^ 0x5bd1e995, 0x27d4eb2d) >>> 0
  h = Math.imul(h ^ (h >>> 15), 0x165667b1) >>> 0
  let x = ((h ^ (h >>> 13)) >>> 0) % 1000 / 10
  for (const w of TWO_WHEELS) { x -= shares[w]; if (x < 0) return w }
  return null
}
