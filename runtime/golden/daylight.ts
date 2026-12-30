// DAYLIGHT GOLDEN (render/facade-material.ts setTimeOfDay/setWeather/DAYLIGHT, city-looks.ts applyCityLook, sky.ts dome uniforms):
// every (city, hour, weather) combination, in the game's own order (hour, city look, weather), written as JSON lines.
//   npx vite-node runtime/golden/daylight.ts
import { mkdirSync, writeFileSync } from 'node:fs'
import { DAYLIGHT, NIGHT, OVERCAST, WETNESS, setTimeOfDay, setWeather, type TimeOfDay, type Weather } from '../../src/render/facade-material.ts'
import { applyCityLook } from '../../src/render/city-looks.ts'

const CITIES = ['paris-centre', 'san-francisco', 'cite-mini', 'sf-mini', 'oakland-x', 'sf', 'paris']
const HOURS: TimeOfDay[] = ['dawn', 'day', 'dusk', 'night']
const WEATHERS: Weather[] = ['clear', 'overcast', 'rain']
const v = (c: { x?: number; y?: number; z?: number; r?: number; g?: number; b?: number }) => c.r !== undefined ? [c.r, c.g, c.b] : [c.x, c.y, c.z]
// sky.ts constants (CLOUD_COVER_*) and the dome's per-ride uniforms, as the constructor derives them
const CLOUD_COVER_CLEAR = 0.45, CLOUD_COVER_OVERCAST = 0.85, CLOUD_COVER_NIGHT = 0.25
const out: string[] = []
for (const city of CITIES) for (const h of HOURS) for (const w of WEATHERS) for (const fog of [true, false]) {
  setTimeOfDay(h)
  applyCityLook(city, h)
  setWeather(w)
  if (!fog) DAYLIGHT.fogDensity = 0                    // game.ts:500 settings().fog off
  const cover = OVERCAST > 0 ? CLOUD_COVER_OVERCAST : NIGHT >= 1 ? CLOUD_COVER_NIGHT : CLOUD_COVER_CLEAR
  const s = DAYLIGHT.horizon.scale(OVERCAST > 0 ? 0.62 : 0.86)
  out.push(JSON.stringify({ city, hour: h, weather: w, fog,
    sun: v(DAYLIGHT.sun), sunColour: v(DAYLIGHT.sunColour), skyColour: v(DAYLIGHT.skyColour), groundColour: v(DAYLIGHT.groundColour),
    fogColour: v(DAYLIGHT.fogColour), fogDensity: DAYLIGHT.fogDensity, zenith: v(DAYLIGHT.zenith), horizon: v(DAYLIGHT.horizon),
    night: NIGHT, overcast: OVERCAST, wetness: WETNESS,
    domeNight: DAYLIGHT.fogDensity > 0.004 ? 1 : 0, cover, shade: v(s), pbrFog: DAYLIGHT.fogDensity * 0.25 }))
}
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/daylight.jsonl', out.join('\n') + '\n')
console.log('daylight golden:', out.length, 'rows')
