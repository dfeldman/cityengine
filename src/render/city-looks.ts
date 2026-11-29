import type { Color3 } from '@babylonjs/core/Maths/math.color'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { DAYLIGHT, type TimeOfDay } from './facade-material.ts'

/**
 * Per-city light (visual plan item 2). `facade-material.ts` LOOKS is one table for both cities; this layer is
 * applied on top of it by `applyCityLook`, called from game.ts right after `setTimeOfDay` and BEFORE `setWeather`
 * (so overcast still modifies the result), and before any material or shadow is built — the baked shadows read
 * DAYLIGHT.sun, so they follow the elevation set here.
 *
 * It overrides the DAY look only. Dawn, dusk and night are already low-sun, strongly coloured looks that a
 * latitude change would barely move, so they are left to LOOKS untouched (and overcast composes on any of them).
 * Every field is optional: leave one out and the base look's value stays.
 *
 * Sun direction is given as elevation and azimuth (degrees; azimuth as the base look's own horizontal heading
 * unless `sunAzimuthDeg` is set) so the two cities' light is described by latitude, not by a raw vector.
 */
export interface CityLook {
  sunElevationDeg?: number
  sunAzimuthDeg?: number
  sunColour?: [number, number, number]
  skyColour?: [number, number, number]
  groundColour?: [number, number, number]
  fogColour?: [number, number, number]
  fogDensity?: number
  zenith?: [number, number, number]
  horizon?: [number, number, number]
}

export const CITY_LOOKS: Record<string, CityLook> = {
  // 37.8 N: high, white, hard sun over a deeper, bluer and darker ambient — strong shade contrast, crisp air
  sf: {
    sunElevationDeg: 58,
    sunColour: [1.26, 1.15, 0.98],
    skyColour: [0.39, 0.46, 0.62],
    groundColour: [0.21, 0.20, 0.19],
    fogColour: [0.70, 0.77, 0.86],
    fogDensity: 0.0010,
    zenith: [0.32, 0.50, 0.86],
    horizon: [0.76, 0.84, 0.94],
  },
  // 48.9 N: a lower, slightly warmer and softer sun; a paler, hazier sky and a warm grey haze; a touch less contrast
  paris: {
    sunElevationDeg: 44,
    sunColour: [1.14, 1.02, 0.84],
    skyColour: [0.50, 0.52, 0.58],
    groundColour: [0.23, 0.22, 0.20],
    fogColour: [0.78, 0.77, 0.78],
    fogDensity: 0.0015,
    zenith: [0.46, 0.58, 0.80],
    horizon: [0.86, 0.87, 0.90],
  },
}

/** a game city id ('san-francisco', 'paris-centre', …) to its CITY_LOOKS key, or null for none */
const keyOf = (city: string): string | null => (/^(sf|san-francisco)/.test(city) ? 'sf' : /^paris/.test(city) ? 'paris' : null)

export function applyCityLook(city: string, when: TimeOfDay): void {
  const key = keyOf(city)
  const l = key ? CITY_LOOKS[key] : undefined
  if (!l || when !== 'day') return
  if (l.sunElevationDeg !== undefined || l.sunAzimuthDeg !== undefined) {
    const s = DAYLIGHT.sun
    const az = l.sunAzimuthDeg !== undefined ? (l.sunAzimuthDeg * Math.PI) / 180 : Math.atan2(s.z, s.x)
    const el = ((l.sunElevationDeg ?? (Math.asin(-s.y / s.length()) * 180) / Math.PI) * Math.PI) / 180
    DAYLIGHT.sun.copyFrom(new Vector3(Math.cos(az) * Math.cos(el), -Math.sin(el), Math.sin(az) * Math.cos(el)))
  }
  const c3 = (dst: Color3, v?: [number, number, number]) => { if (v) dst.set(v[0], v[1], v[2]) }
  c3(DAYLIGHT.sunColour, l.sunColour)
  c3(DAYLIGHT.skyColour, l.skyColour)
  c3(DAYLIGHT.groundColour, l.groundColour)
  c3(DAYLIGHT.fogColour, l.fogColour)
  c3(DAYLIGHT.zenith, l.zenith)
  c3(DAYLIGHT.horizon, l.horizon)
  if (l.fogDensity !== undefined) DAYLIGHT.fogDensity = l.fogDensity
}
