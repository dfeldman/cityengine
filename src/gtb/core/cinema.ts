/**
 * GTB cinema (docs/GTB.md): the cutscene camera, the letterbox bars and the "Previously on…" recap lines.
 *
 * The camera is pure maths on plain {x,y,z}: game.ts computes its chase pose as usual and hands it to tick(), which
 * returns a blended cutscene pose — or null once it is fully 'off', so the game owns the camera outright.
 */
import type { XZ } from '../api.ts'

export type CinemaMode = 'off' | 'orbit' | 'two-shot' | 'wide'
type V3 = { x: number; y: number; z: number }

/** blend in/out time (s) */
export const BLEND_S = 0.8
/** orbit: degrees per second, distance (m), eye height above the ground (m) */
export const ORBIT_DEG_S = 15, ORBIT_DIST = 6, ORBIT_EYE = 2.2
/** the rider's chest above the ground (m) */
export const CHEST = 1.3
/** two-shot: eye height, the least distance off the pair's midpoint, and how much of their separation to add */
export const TWO_EYE = 1.7, TWO_MIN = 4.5, TWO_K = 0.9
/** two-shot: past this separation (m) the target is too far to frame — orbit instead */
export const TWO_MAX_SEP = 25
/** two-shot: nearer than this (m) the pair's axis is meaningless (the rider is on the spot), so the shot is a profile
 * along the rider's heading, framing a point TWO_AHEAD in front of them where whoever they talk to stands */
export const TWO_AXIS_MIN = 2, TWO_AHEAD = 2.5
/** two-shot: a slow push in (m/s), up to this much */
export const TWO_PUSH = 0.15, TWO_PUSH_MAX = 1.2
/** wide: height, distance back, drift (deg/s) */
export const WIDE_UP = 35, WIDE_BACK = 30, WIDE_DEG_S = 3
/** the eye is never below the ground by less than this (m) */
const EYE_FLOOR = 0.6
/** how fast a moving shot's own pose is eased (per s), so a new target doesn't pop */
const EASE = 3
/** letterbox bar height and slide time */
const BAR_VH = 9, BAR_S = 0.6

export interface CinemaDeps {
  groundY(p: XZ): number
  /** free distance from (x,z) along (dx,dz), up to want (the game's clearBehind) */
  room?(x: number, z: number, dx: number, dz: number, want: number): number
}

export interface CinemaCamera {
  set(mode: CinemaMode, target?: XZ | null): void
  mode(): CinemaMode
  /** the pose to draw, or null when the chase camera has it all */
  tick(dt: number, chaseEye: V3, chaseLook: V3, rider: XZ, heading: number): { eye: V3; look: V3 } | null
}

const lerp = (a: number, b: number, t: number): number => a + (b - a) * t
const lerp3 = (a: V3, b: V3, t: number): V3 => ({ x: lerp(a.x, b.x, t), y: lerp(a.y, b.y, t), z: lerp(a.z, b.z, t) })

export function createCinemaCamera(deps: CinemaDeps): CinemaCamera {
  let mode: CinemaMode = 'off'
  let target: XZ | null = null
  let w = 0            // blend weight 0 chase … 1 cutscene
  let ang = 0          // orbit / wide angle about the rider (rad, 0 = +z)
  let since = 0        // seconds in the current shot
  let fresh = true     // the next tick seeds the shot from the chase camera
  let side = 1         // two-shot: which side of the pair
  let last: { eye: V3; look: V3 } | null = null
  const room = (x: number, z: number, dx: number, dz: number, want: number): number => deps.room ? deps.room(x, z, dx, dz, want) : want

  const floor = (e: V3): V3 => ({ ...e, y: Math.max(e.y, deps.groundY(e) + EYE_FLOOR) })

  function shot(dt: number, chaseEye0: V3, rider: XZ, heading: number): { eye: V3; look: V3 } {
    // a new shot starts from where the camera is: the last shot's eye if one is still showing (lines back to back)
    const chaseEye = last?.eye ?? chaseEye0
    const gy = deps.groundY(rider)
    const chest = { x: rider.x, y: gy + CHEST, z: rider.z }
    if (fresh) ang = Math.atan2(chaseEye.x - rider.x, chaseEye.z - rider.z)
    let tgt = target
    let sep = tgt ? Math.hypot(tgt.x - rider.x, tgt.z - rider.z) : 0
    if (tgt && sep < TWO_AXIS_MIN) {
      tgt = { x: rider.x + Math.sin(heading) * TWO_AHEAD, z: rider.z + Math.cos(heading) * TWO_AHEAD }
      sep = TWO_AHEAD
    }
    const m: CinemaMode = mode === 'two-shot' && (!tgt || sep > TWO_MAX_SEP) ? 'orbit' : mode
    if (m === 'two-shot' && tgt) {
      const target = tgt
      const dx = (target.x - rider.x) / sep, dz = (target.z - rider.z) / sep
      // the perpendicular on the chase camera's side, chosen once per shot
      if (fresh) side = (chaseEye.x - rider.x) * dz - (chaseEye.z - rider.z) * dx >= 0 ? 1 : -1
      const nx = dz * side, nz = -dx * side
      const mid = { x: (rider.x + target.x) / 2, z: (rider.z + target.z) / 2 }
      let want = Math.max(TWO_MIN, sep * TWO_K + 2.5) - Math.min(TWO_PUSH_MAX, since * TWO_PUSH)
      // a wall on this side: try the other, else come in as close as there is room
      let r = room(mid.x, mid.z, nx, nz, want)
      if (r < want * 0.6 && fresh) {
        const r2 = room(mid.x, mid.z, -nx, -nz, want)
        if (r2 > r) { side = -side; r = r2 }
      }
      const sx = dz * side, sz = -dx * side
      want = Math.max(2.5, r)
      const ty = deps.groundY(target)
      return {
        eye: floor({ x: mid.x + sx * want, y: (gy + ty) / 2 + TWO_EYE, z: mid.z + sz * want }),
        look: { x: mid.x, y: (gy + ty) / 2 + CHEST, z: mid.z },
      }
    }
    if (m === 'wide') {
      if (fresh && !last) ang = heading + Math.PI
      ang += (WIDE_DEG_S * Math.PI / 180) * dt
      return {
        eye: { x: rider.x + Math.sin(ang) * WIDE_BACK, y: gy + WIDE_UP, z: rider.z + Math.cos(ang) * WIDE_BACK },
        look: { x: rider.x, y: gy + 2, z: rider.z },
      }
    }
    // orbit
    ang += (ORBIT_DEG_S * Math.PI / 180) * dt
    const ox = Math.sin(ang), oz = Math.cos(ang)
    const d = Math.max(2.5, room(rider.x, rider.z, ox, oz, ORBIT_DIST))
    return { eye: floor({ x: rider.x + ox * d, y: gy + ORBIT_EYE, z: rider.z + oz * d }), look: chest }
  }

  return {
    set(m, t) {
      if (m !== mode || (t && (!target || Math.hypot(t.x - target.x, t.z - target.z) > 1))) { fresh = true; since = 0 }
      mode = m
      target = t ? { x: t.x, z: t.z } : null
      letterbox(m !== 'off')
    },
    mode: () => mode,
    tick(dt, chaseEye, chaseLook, rider, heading) {
      w = Math.max(0, Math.min(1, w + (mode === 'off' ? -dt : dt) / BLEND_S))
      ;(globalThis as Record<string, unknown>).__gtbCine = { mode, w: +w.toFixed(2), t: target }
      if (w === 0 && mode === 'off') { last = null; fresh = true; return null }
      if (mode !== 'off') {
        const s = shot(dt, chaseEye, rider, heading)
        // ease the shot's own pose (a new target, a cut between shots, a wall) — except from nothing, where it starts
        last = !last ? s : { eye: lerp3(last.eye, s.eye, Math.min(1, dt * EASE)), look: lerp3(last.look, s.look, Math.min(1, dt * EASE)) }
        fresh = false
        since += dt
      }
      if (!last) return null
      const k = w * w * (3 - 2 * w)
      return { eye: lerp3(chaseEye, last.eye, k), look: lerp3(chaseLook, last.look, k) }
    },
  }
}

// ---------------------------------------------------------------- letterbox
let bars: HTMLDivElement | null = null
export function letterbox(on: boolean): void {
  if (typeof document === 'undefined') return
  if (!bars) {
    bars = document.createElement('div')
    bars.id = 'gtb-letterbox'
    // under #gtb-ui (z 30), so the dialogue box draws over the bottom bar
    const bar = (top: boolean): string => `position:absolute;left:0;right:0;${top ? 'top' : 'bottom'}:0;height:${BAR_VH}vh;background:#000;`
      + `transform:translateY(${top ? '-' : ''}100%);transition:transform ${BAR_S}s ease`
    bars.style.cssText = 'position:fixed;inset:0;pointer-events:none;z-index:25'
    bars.innerHTML = `<div style="${bar(true)}"></div><div style="${bar(false)}"></div>`
    document.body.appendChild(bars)
  }
  for (const b of bars.children) (b as HTMLElement).style.transform = on ? 'translateY(0)' : `translateY(${b === bars.firstElementChild ? '-' : ''}100%)`
}

// ---------------------------------------------------------------- "Previously on Grand Theft Bicycle…"
export const RECAP_INTRO = 'Previously on Grand Theft Bicycle…'
/** a line per story mission, in the narrator's dry voice */
export const RECAP: Record<string, string> = {
  story1: 'JM came home to Paris. A courier named Zoé took his line, his corner and most of his dignity.',
  story2: 'He stole a bike. It was hers. They outran the Brigade together, bickering the whole way.',
  story3: 'A cheese run made them partners. On a bench by the Seine, they almost had a real conversation.',
  story4: 'JM rode Lenteur\'s bell inspection, poetry and all, to spring her. She was not worried. She said so twice.',
  story5: 'A race, then a night ride along the quays. Somewhere on the way, it stopped being a rivalry.',
  story6: 'PAX hired the duo, then cornered Zoé alone: his loan, her mother\'s shop. She told JM it was nothing.',
  story7: 'The Mime\'s papers proved PAX bribed the council. Line 14 of his payroll: BENALI, Z. JM read it four times.',
  story8: 'The Great Vélib\' Heist went perfectly. Then Zoé rode off with the Golden Vélib\'. To PAX.',
  story9: '"i messed up," she texted. Then every cyclist in Paris rode behind the two of them.',
  story10: 'They beat PAX on her grandmother\'s tandem. The Mime said one word. JM finally rode for someone.',
}

/** the intro plus a line for each of the last `n` completed story missions (in order completed); [] with none */
export function recapLines(done: readonly string[], n = 3): string[] {
  const lines = done.filter(id => RECAP[id]).slice(-n).map(id => RECAP[id])
  return lines.length ? [RECAP_INTRO, ...lines] : []
}
