/**
 * GTB story NPCs as real avatar-kit people (the rider's own kit: MakeHuman bodies, clothes and hair), one look per
 * character from docs/GTB.md. markers.ts shows its primitive figure at once and swaps this in when it is built.
 *
 * A small pool: at most MAX_BODIES kit bodies exist at once, kept per character (and per mode: Zoé standing and Zoé
 * riding are two bodies) and reused — remove() hands a body back hidden, the next npc() for that character takes it
 * again at no cost. A full pool evicts the least recently used idle body; if every body is in use the newcomer just
 * keeps its primitive figure. `?gtbavatars=0` turns the whole thing off, `?gtbavatars=12` raises the cap.
 */
import { Avatar, Bike, GeometryService, normalizeSpec, type AvatarSpec } from 'avatarkit'
import type { AbstractMesh } from '@babylonjs/core/Meshes/abstractMesh'
import type { TransformNode } from '@babylonjs/core/Meshes/transformNode'
import type { Scene } from '@babylonjs/core/scene'
import { initAssets } from '../assets.ts'

// ---- tunables
/** kit bodies alive at once (built, in use or idle in the pool) */
export const MAX_BODIES = 4
/** the kit's level of detail: 'medium' reads in a two-shot; 'low' is the crowd's */
const QUALITY: 'low' | 'medium' = 'medium'
/** the companion's pedalling: rpm per m/s, clamped */
const CADENCE_PER_MS = 9, CADENCE_MIN = 40, CADENCE_MAX = 110
/** the rider's own lift off the road (render/rider.ts) */
const RIDE_LIFT = 0.05

type Look = Partial<Omit<AvatarSpec, 'v' | 'macros' | 'skin'>> & { macros: Partial<AvatarSpec['macros']>; skin: Partial<AvatarSpec['skin']> }
/** MakeHuman Age: 0.5 = 25 years, 1 = 90 */
const age = (y: number): number => 0.5 + Math.max(0, y - 25) / 130
const EU = { African: 0.02, Asian: 0.03, Caucasian: 0.95 }

/** one look per story character (docs/GTB.md); clothes in wearing order (socks, bottoms, tops, shoes, hats) */
export const LOOKS: Record<string, Look> = {
  // the player in JM's chapters (render/rider.ts `wear`): thirties, back from seven years of Belgian gravel; trousers, not
  // shorts or a coat, so nothing hangs through the saddle
  jm: {
    macros: { Gender: 0.92, Age: age(34), Weight: 0.32, Muscle: 0.6, Height: 0.58, BodyProportions: 0.7, ...EU },
    skin: { color: '#e9b08b', redness: 0.55, beard: 0.4 }, eyes: 'brown', hair: { id: 'short02', color: '#2e1f17' }, eyebrows: 'eyebrow006',
    clothes: [{ id: 'cortu_cargo_pants', color: '#3b4252' }, { id: 'elvs_crude_t-shirt_male', color: '#c8482f' }, { id: 'punkduck_cycling_shoes' }],
  },
  zoe: {
    macros: { Gender: 0.04, Age: age(27), Weight: 0.3, Muscle: 0.52, Height: 0.5, BodyProportions: 0.7, BreastSize: 0.4, African: 0.3, Asian: 0.05, Caucasian: 0.65 },
    skin: { color: '#b06f43', redness: 0.45 }, eyes: 'brown', hair: { id: 'afro01', color: '#16110e' }, eyebrows: 'eyebrow010', eyelashes: 'eyelashes02',
    clothes: [{ id: 'kwnet_at_pantyhose01', color: '#111111' }, { id: 'punkduck_female_short_jeans', color: '#1f2937' },
      { id: 'mindfront_knitted_sweater_02', color: '#e0a526' }, { id: 'toigo_ankle_boots_female', color: '#2a1a14' }],
  },
  gerard: {
    macros: { Gender: 1, Age: age(63), Weight: 0.95, Muscle: 0.35, Height: 0.4, ...EU },
    skin: { color: '#f3c3a2', redness: 0.75, beard: 0.55, texture: 'onlytheghosts_old_eurasian_male' }, eyes: 'brownlight',
    hair: { id: 'short01', color: '#8e8b88' }, eyebrows: 'eyebrow009',
    clothes: [{ id: 'elvs_crude_t-shirt_male', color: '#f2efe6' }, { id: 'male_worksuit01', color: '#c9803a' }, { id: 'shoes02' },
      { id: 'jujube_newsboy_cap', color: '#16161a' }],
  },
  brigitte: {
    macros: { Gender: 0, Age: age(64), Weight: 0.38, Muscle: 0.4, Height: 0.8, BodyProportions: 0.85, BreastSize: 0.45, ...EU },
    skin: { color: '#fdd3bb', redness: 0.35, texture: 'onlytheghosts_old_eurasian_female' }, eyes: 'grey',
    hair: { id: 'bob02', color: '#e9e7e4' }, eyebrows: 'eyebrow004', eyelashes: 'eyelashes02',
    clothes: [{ id: 'mindfront_f_dress_09', color: '#2b1230' }, { id: 'punkduck_female_half-boots', color: '#111111' }],
  },
  lenteur: {
    macros: { Gender: 0.95, Age: age(52), Weight: 0.62, Muscle: 0.45, Height: 0.56, ...EU },
    skin: { color: '#e9b08b', beard: 0.35 }, eyes: 'blue', hair: { id: 'short02', color: '#2e1f17' }, eyebrows: 'eyebrow006',
    clothes: [{ id: 'toigo_male_double-breasted_suit', color: '#1a2a5e' }, { id: 'shoes03' }, { id: 'mindfront_patrol_cap', color: '#14224f' }],
  },
  pax: {
    macros: { Gender: 0.95, Age: age(38), Weight: 0.22, Muscle: 0.45, Height: 0.62, BodyProportions: 0.75, ...EU },
    skin: { color: '#f3c3a2', beard: 0.15 }, eyes: 'lightblue', hair: { id: 'short03', color: '#2a2018' }, eyebrows: 'eyebrow002',
    clothes: [{ id: 'elvs_disco_pants_skinny', color: '#111111' }, { id: 'mindfront_knitted_sweater_01', color: '#0c0c0e' }, { id: 'shoes05' },
      { id: 'spamrakuen_sagerfrogs_glasses_04' }],
  },
  mime: {
    macros: { Gender: 0.85, Age: age(40), Weight: 0.2, Muscle: 0.4, Height: 0.5, ...EU },
    // greasepaint: the whitest skin the kit will take (the clothes cover the rest)
    skin: { color: '#f8f6f4', redness: 0, blotchiness: 0, beard: 0 }, eyes: 'grey', hair: { id: null, color: '#111111' }, eyebrows: 'eyebrow001',
    clothes: [{ id: 'elvs_disco_pants_skinny', color: '#111111' }, { id: 'ews_striped_shirt' }, { id: 'toigo_gloves_short', color: '#ffffff' },
      { id: 'shoes03' }, { id: 'jujube_newsboy_cap', color: '#111111' }],
  },
  josette: {
    macros: { Gender: 0, Age: age(82), Weight: 0.55, Muscle: 0.3, Height: 0.1, BreastSize: 0.55, ...EU },
    skin: { color: '#f3c3a2', redness: 0.5, texture: 'onlytheghosts_old_eurasian_female' }, eyes: 'blue',
    hair: { id: 'bob01', color: '#d0cecb' }, eyebrows: 'eyebrow005', eyelashes: 'eyelashes01',
    clothes: [{ id: 'toigo_long_full_skirt', color: '#4a4048' }, { id: 'janexx_old_female_sweater', color: '#8a5a8c' }, { id: 'toigo_mj_cloth_shoes', color: '#3a2a22' },
      { id: 'spamrakuen_sagerfrogs_glasses_03' }],
  },
  kevin: {
    macros: { Gender: 1, Age: age(35), Weight: 0.8, Muscle: 0.4, Height: 0.6, ...EU },
    skin: { color: '#f2a888', redness: 1, blotchiness: 0.6, texture: 'toigo_light_skin_male_freckles' }, eyes: 'blue',
    hair: { id: 'short04', color: '#d8a346' }, eyebrows: 'eyebrow003',
    clothes: [{ id: 'joepal_crude_high_socks', color: '#ffffff' }, { id: 'elvs_male_swim_shorts1', color: '#c8b878' },
      { id: 'elvs_male_logo_tshirt1', color: '#22c7ee' }, { id: 'shoes05' }, { id: 'mindfront_patrol_cap', color: '#c0202a' }],
  },
  doc: {
    macros: { Gender: 0.9, Age: age(58), Weight: 0.42, Muscle: 0.35, Height: 0.48, ...EU },
    skin: { color: '#e9b08b', beard: 0.3, texture: 'onlytheghosts_old_eurasian_male' }, eyes: 'green', hair: { id: 'short02', color: '#6b6b6b' },
    clothes: [{ id: 'toigo_wool_pants', color: '#3a3a42' }, { id: 'punkduck_winter_coat', color: '#f6f6f2' }, { id: 'shoes04' },
      { id: 'spamrakuen_sagerfrogs_glasses_02' }],
  },
}

/** a speaker's display name (or id) to a LOOKS key, null for strangers */
export function charId(name: string): string | null {
  const n = name.normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase()
  if (/\bzoe\b/.test(n)) return 'zoe'
  for (const k of ['gerard', 'brigitte', 'lenteur', 'josette', 'kevin']) if (n.includes(k)) return k
  if (/\bpax\b/.test(n)) return 'pax'
  if (/\bmime\b/.test(n)) return 'mime'
  if (/\bdoc/.test(n)) return 'doc'
  if (/^jm$|jean-michel/.test(n)) return 'jm'
  return null
}

export type BodyMode = 'stand' | 'ride'
interface Entry {
  key: string
  mode: BodyMode
  avatar?: Avatar
  bike?: Bike
  /** the standing body's feet-to-root offset, measured once */
  lift: number
  user: object | null
  last: number
  dead: boolean
  ready: Promise<boolean>
  claimed: number
  /** riding: last root position, for the speed */
  px?: number; pz?: number
}

export interface BodyTicket {
  /** settles true once the body is built and attached to `parent`, false when it never will be */
  ready: Promise<boolean>
  release(): void
}

export function createGtbAvatars(scene: Scene) {
  const q = typeof location === 'undefined' ? new URLSearchParams() : new URLSearchParams(location.search)
  const on = q.get('gtbavatars') !== '0'
  /** `?gtbavatars=N` (N > 1) raises the cap, for looking at the whole cast at once */
  const max = Number(q.get('gtbavatars')) > 1 ? Number(q.get('gtbavatars')) : MAX_BODIES
  const pool = new Map<string, Entry>()
  let geo: GeometryService | null = null
  let clock = 0

  const meshesOf = (e: Entry): AbstractMesh[] => {
    const out: AbstractMesh[] = e.avatar ? e.avatar.getMeshes() : []
    return e.bike ? out.concat(e.bike.getMeshes()) : out
  }
  const dispose = (e: Entry): void => {
    e.dead = true
    pool.delete(e.key)
    e.bike?.dispose()
    e.avatar?.dispose()
  }

  async function build(e: Entry, spec: AvatarSpec): Promise<boolean> {
    try {
      await initAssets()
      geo ??= new GeometryService()
      const geometry = await geo.request(spec, QUALITY)
      if (!geometry || e.dead) return false
      const avatar = new Avatar(scene, spec, { geometry, quality: QUALITY, name: `gtb-${e.key}`, expressions: false })
      avatar.root.setEnabled(false)
      e.avatar = avatar
      if (e.mode === 'ride') {
        e.bike = new Bike(scene, avatar.animator.fit, { name: `gtb-${e.key}-bike`, color: '#111114', accent: '#e0a526' })
        e.bike.root.parent = avatar.root
        avatar.setMotion({ mode: 'cycle', speed: 0, cadence: 0, crank: null, effort: 0.3 })
      } else avatar.setMotion({ mode: 'idle', speed: 0 })
      avatar.animator.snap()
      await avatar.whenReady()
      if (e.dead) return false
      // the skin's subsurface pre-pass would paint it over any wall drawn after it (render/rider.ts drawLast); these
      // bodies stand at the kerb and are only seen close in a two-shot, so plain lit skin
      for (const m of avatar.getMeshes()) {
        const ss = (m.material as { subSurface?: { isScatteringEnabled: boolean } } | null)?.subSurface
        if (ss?.isScatteringEnabled) ss.isScatteringEnabled = false
      }
      if (e.mode === 'stand') {
        for (let i = 0; i < 20; i++) avatar.update(1 / 30)
        avatar.root.computeWorldMatrix(true)
        let low = Infinity
        for (const m of avatar.getMeshes()) {
          m.computeWorldMatrix(true)
          m.refreshBoundingInfo({ applySkeleton: true })
          low = Math.min(low, m.getBoundingInfo().boundingBox.minimumWorld.y)
        }
        const y0 = avatar.root.getAbsolutePosition().y
        e.lift = Number.isFinite(low) && Math.abs(low - y0) < 0.5 ? y0 - low : 0
      }
      return true
    } catch (err) {
      console.warn('gtb avatar', e.key, err instanceof Error ? err.message : String(err))
      return false
    }
  }

  /**
   * A body for character `id` under `parent`, or null when there is no look, avatars are off or the pool is busy.
   * The ticket's body appears (enabled, parented) when built; release() hides it back into the pool.
   */
  function acquire(id: string, mode: BodyMode, parent: TransformNode): BodyTicket | null {
    const look = LOOKS[id]
    if (!on || !look) return null
    // the first idle body of this character wins; a second one at once (a lingering scene partner and the home
    // figure) gets its own body under a suffixed key, cap permitting
    const base = `${id}:${mode}`
    let e: Entry | undefined
    for (const x of pool.values()) if (!x.user && (x.key === base || x.key.startsWith(base + ':'))) { e = x; break }
    let key = base
    for (let n = 2; pool.has(key); n++) key = `${base}:${n}`
    if (!e) {
      if (pool.size >= max) {
        let lru: Entry | null = null
        for (const x of pool.values()) if (!x.user && (!lru || x.last < lru.last)) lru = x
        if (!lru) return null
        dispose(lru)
      }
      const spec = normalizeSpec({ ...look, skin: { ...look.skin } })
      const ne: Entry = { key, mode, lift: 0, user: null, last: clock, dead: false, ready: Promise.resolve(false), claimed: -1 }
      ne.ready = build(ne, spec).then((ok) => {
        // a failed build gives its slot back
        if (!ok && !ne.dead) { ne.dead = true; pool.delete(ne.key) }
        return ok
      })
      pool.set(key, ne)
      e = ne
    }
    const entry = e
    const me = {}
    entry.user = me
    let released = false
    const ready = entry.ready.then((ok) => {
      if (!ok || released || entry.dead || entry.user !== me || !entry.avatar) return false
      const root = entry.avatar.root
      root.parent = parent
      root.position.set(0, entry.mode === 'ride' ? RIDE_LIFT : entry.lift, 0)
      root.rotationQuaternion = null
      root.rotation.set(0, 0, 0)
      entry.px = entry.pz = undefined
      entry.claimed = -1
      root.setEnabled(true)
      return true
    })
    return {
      ready,
      release() {
        if (released) return
        released = true
        if (entry.user !== me) return
        entry.user = null
        entry.last = clock
        if (entry.avatar) { entry.avatar.root.setEnabled(false); entry.avatar.root.parent = null }
      },
    }
  }

  /** every frame: idle breathing / pedalling for the bodies in use, and their rendering group */
  function tick(dt: number): void {
    clock += dt
    for (const e of pool.values()) {
      const a = e.avatar
      if (!e.user || !a || !a.root.isEnabled()) continue
      // the city clears depth between rendering groups; the kit's meshes arrive in group 0 (render/rider.ts)
      const ms = meshesOf(e)
      if (ms.length !== e.claimed) { e.claimed = ms.length; for (const m of ms) m.renderingGroupId = 3 }
      if (e.mode === 'ride') {
        const p = a.root.getAbsolutePosition()
        const d = e.px === undefined || dt <= 0 ? 0 : Math.hypot(p.x - e.px, p.z - (e.pz ?? p.z))
        e.px = p.x; e.pz = p.z
        const speed = dt > 0 && d < 30 ? d / dt : 0
        const cadence = speed > 0.3 ? Math.max(CADENCE_MIN, Math.min(CADENCE_MAX, speed * CADENCE_PER_MS)) : 0
        a.setMotion({ mode: 'cycle', speed, cadence, crank: null, effort: 0.3 })
        a.update(dt)
        e.bike?.update(a.animator.crank, speed * dt)
      } else a.update(dt)
    }
  }

  return { acquire, tick, get size() { return pool.size } }
}
export type GtbAvatars = ReturnType<typeof createGtbAvatars>

/** a story lead's whole body for the player (gtb/mode.ts → render/rider.ts `wear`) */
export function castSpec(who: 'jm' | 'zoe'): AvatarSpec {
  const look = LOOKS[who]
  return normalizeSpec({ ...look, skin: { ...look.skin } })
}
