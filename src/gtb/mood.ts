/**
 * GTB mission moods: change the hour at RUNTIME, blended over a few seconds (story5's dusk on the quays, the heist at
 * night, the finale at dawn). Loaded with src/gtb only (game.ts's GTB block).
 *
 * Why this works without rebuilding anything: the hand-written shaders (facades, cartoon landmarks, sky dome, signs,
 * far massing) and Babylon's own fog hold REFERENCES to DAYLIGHT's Color3s, so writing new colours into those same
 * objects retints the whole city live. What is held by value is walked here: every material's `night` (lit windows,
 * lamp glow) and `fogDensity` floats, scene.fogDensity/clearColor, and the PBR lights (vegetation.ts copies colours).
 *
 * Limits, accepted: the sun DIRECTION never moves (shadows are baked into the tiles), so only its colour changes; lamp
 * glow meshes exist only on tiles built while NIGHT > 0 (setTimeOfDay below leaves NIGHT at the target, so tiles
 * streamed in during a dusk mission get them); clouds keep their load-time cover.
 */
import { Color3, Color4, type Scene, type Observer, type Light, HemisphericLight } from '@babylonjs/core'
import { DAYLIGHT, NIGHT, setTimeOfDay, setWeather, type TimeOfDay, type Weather } from '../render/facade-material.ts'

/** default blend, seconds */
export const MOOD_FADE_S = 4
/** the sky dome's stars come on above this blended night */
const STARS_AT = 0.9
/** a light channel's ratio is skipped (kept at 1) when the base channel is below this */
const RATIO_EPS = 0.02

const KEYS = ['sunColour', 'skyColour', 'groundColour', 'fogColour', 'zenith', 'horizon'] as const
type Key = typeof KEYS[number]
interface Look { c: Record<Key, Color3>; fog: number; night: number }

const snap = (night: number): Look => ({
  c: Object.fromEntries(KEYS.map(k => [k, DAYLIGHT[k].clone()])) as Record<Key, Color3>, fog: DAYLIGHT.fogDensity, night,
})
const write = (l: Look): void => { for (const k of KEYS) DAYLIGHT[k].copyFrom(l.c[k]); DAYLIGHT.fogDensity = l.fog }

type Floats = { _floats?: Record<string, number>; setFloat?(n: string, v: number): unknown; name: string }

export interface Mood { set(t: TimeOfDay | null, fadeS?: number): void }

export function createMood(scene: Scene, baseTime: TimeOfDay, weather: Weather): Mood {
  const base = snap(NIGHT)
  const sun = DAYLIGHT.sun.clone()
  const fogOn = base.fog > 0
  let cur = snap(NIGHT)          // what is drawn now
  let from = cur, to = cur, t0 = 0, dur = 0
  let obs: Observer<Scene> | null = null
  let target: TimeOfDay | null = null
  const lights = new Map<Light, { d: Color3; g?: Color3 }>()

  /** the look of hour t with the load-time weather and fog setting; leaves NIGHT at t's value, DAYLIGHT untouched */
  function lookOf(t: TimeOfDay | null): Look {
    if (t === null) { setTimeOfDay(baseTime); write(cur); DAYLIGHT.sun.copyFrom(sun); return base }
    setTimeOfDay(t); setWeather(weather)
    if (!fogOn) DAYLIGHT.fogDensity = 0
    const l = snap(NIGHT)
    write(cur); DAYLIGHT.sun.copyFrom(sun)   // the baked shadows' sun never moves
    return l
  }

  function apply(l: Look): void {
    const prevFog = DAYLIGHT.fogDensity
    write(l)
    scene.clearColor = new Color4(l.c.fogColour.r, l.c.fogColour.g, l.c.fogColour.b, 1)
    const ratio = fogOn && prevFog > 0 ? l.fog / prevFog : 1
    if (fogOn) scene.fogDensity *= ratio
    for (const m of scene.materials as unknown as Floats[]) {
      const f = m._floats
      if (!f || !m.setFloat) continue
      if (f.night !== undefined) m.setFloat('night', m.name === 'skyDome' ? (l.night >= STARS_AT ? 1 : 0) : l.night)
      if (ratio !== 1 && f.fogDensity !== undefined && f.fogDensity > 0) m.setFloat('fogDensity', f.fogDensity * ratio)
    }
    for (const L of scene.lights) {
      const hemi = L instanceof HemisphericLight
      let s = lights.get(L)
      if (!s) lights.set(L, s = { d: L.diffuse.clone(), g: hemi ? (L as HemisphericLight).groundColor.clone() : undefined })
      const scale = (out: Color3, orig: Color3, now: Color3, was: Color3): void => {
        out.r = orig.r * (was.r > RATIO_EPS ? now.r / was.r : 1)
        out.g = orig.g * (was.g > RATIO_EPS ? now.g / was.g : 1)
        out.b = orig.b * (was.b > RATIO_EPS ? now.b / was.b : 1)
      }
      scale(L.diffuse, s.d, hemi ? l.c.skyColour : l.c.sunColour, hemi ? base.c.skyColour : base.c.sunColour)
      if (hemi && s.g) scale((L as HemisphericLight).groundColor, s.g, l.c.groundColour, base.c.groundColour)
    }
  }

  const lerp = (a: Look, b: Look, k: number): Look => ({
    c: Object.fromEntries(KEYS.map(key => [key, Color3.Lerp(a.c[key], b.c[key], k)])) as Record<Key, Color3>,
    fog: a.fog + (b.fog - a.fog) * k, night: a.night + (b.night - a.night) * k,
  })

  return {
    set(t, fadeS = MOOD_FADE_S) {
      if (t === target) return
      target = t
      from = cur
      to = lookOf(t)
      t0 = performance.now(); dur = Math.max(0, fadeS) * 1000
      if (obs) scene.onBeforeRenderObservable.remove(obs)
      const step = (): void => {
        const x = dur > 0 ? Math.min(1, (performance.now() - t0) / dur) : 1
        const k = x * x * (3 - 2 * x)
        cur = x >= 1 ? to : lerp(from, to, k)
        apply(cur)
        if (x >= 1 && obs) { scene.onBeforeRenderObservable.remove(obs); obs = null }
      }
      obs = scene.onBeforeRenderObservable.add(step)
      step()
    },
  }
}
