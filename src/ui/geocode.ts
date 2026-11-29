/**
 * GEOCODES (owner, 2026-11-29): a camera pose — where it stands, which way it looks, roughly how high — as eight
 * characters, `7K3Q-XM2A`, to read off a screenshot or a recording and type back in with G.
 *
 * The characters are Crockford's base 32: digits and capitals without I, L, O and U, so nothing reads as anything
 * else (and an I, L or O typed anyway is taken as 1, 1, 0). Seven carry the pose — position to 2 m, heading to 8°,
 * one of five heights — and the eighth is a check character, which catches every single misread one and most
 * swapped pairs. No pitch (owner: "not sure we really need" it): a view looks at the ground ahead.
 *
 * The frame is the REGION's, not the city's: metres from a fixed origin per region (paris-centre's and
 * san-francisco's centres), so a code taken in a mini city goes to the same spot in the full city and in every other
 * mini that has it. The check is salted by the region, which is how a code says which region it is in.
 *
 * NEVER CHANGE a constant below once codes are in bug reports: every one of them would point somewhere else.
 */

export interface Region { id: string; lat: number; lon: number; salt: number }
/** fixed for good (the region frame), not read from cities.json, which could move a centre */
export const REGIONS: readonly Region[] = [
  { id: 'paris', lat: 48.8605, lon: 2.332, salt: 7 },
  { id: 'sf', lat: 37.793, lon: -122.412, salt: 19 },
]

const ALPHABET = '0123456789ABCDEFGHJKMNPQRSTVWXYZ'
/** position cell, m; the frame is X0..X0+CELL·XS east, Z0..Z0+CELL·ZS north of the region origin (both regions' boxes fit) */
const CELL = 2
const X0 = -20480
const XS = 16384
const Z0 = -8192
const ZS = 9216
/** heading steps (8°) */
const HEADS = 45
/** the heights above the ground a code can say, m (the nearest, by ratio) */
const ALTS = [1.7, 4, 12, 40, 150]
/** per-character check weights: odd, so each is a unit mod 32 */
const WEIGHTS = [1, 3, 5, 7, 9, 11, 13]
const DIGITS = 7   // 45·5·16384·9216 < 32^7

export interface Pose {
  lat: number; lon: number
  /** metres above the ground under the camera */
  alt: number
  /** compass bearing of the view, rad (0 north, π/2 east) */
  heading: number
}

const wrap = (v: number, n: number): number => ((v % n) + n) % n

/** region metres from lat/lon, equirectangular round the region origin (cos of the ORIGIN's latitude, fixed) */
function toRegion(r: Region, lat: number, lon: number): { x: number; z: number } {
  return { x: (lon - r.lon) * 111_320 * Math.cos(r.lat * Math.PI / 180), z: (lat - r.lat) * 110_574 }
}
function fromRegion(r: Region, x: number, z: number): { lat: number; lon: number } {
  return { lat: r.lat + z / 110_574, lon: r.lon + x / (111_320 * Math.cos(r.lat * Math.PI / 180)) }
}

/** the region a point is in (nearest origin within 60 km), or null */
export function regionAt(lat: number, lon: number): Region | null {
  let best: { r: Region; d: number } | null = null
  for (const r of REGIONS) {
    const p = toRegion(r, lat, lon)
    const d = Math.hypot(p.x, p.z)
    if (d < 60_000 && (!best || d < best.d)) best = { r, d }
  }
  return best?.r ?? null
}

function check(digits: number[], salt: number): number {
  let s = salt
  for (let i = 0; i < DIGITS; i++) s += WEIGHTS[i] * digits[i]
  return wrap(s, 32)
}

/** `ABCD-EFGH`, or null outside every region's frame */
export function encodeGeo(p: Pose): string | null {
  const r = regionAt(p.lat, p.lon)
  if (!r) return null
  const { x, z } = toRegion(r, p.lat, p.lon)
  const cx = Math.floor((x - X0) / CELL)
  const cz = Math.floor((z - Z0) / CELL)
  if (cx < 0 || cx >= XS || cz < 0 || cz >= ZS) return null
  const h = wrap(Math.round(p.heading / (2 * Math.PI) * HEADS), HEADS)
  const la = Math.log(Math.max(p.alt, 0.1))
  let ai = 0
  for (let i = 1; i < ALTS.length; i++) if (Math.abs(Math.log(ALTS[i]) - la) < Math.abs(Math.log(ALTS[ai]) - la)) ai = i
  let n = ((cx * ZS + cz) * HEADS + h) * ALTS.length + ai
  const digits: number[] = new Array(DIGITS)
  for (let i = DIGITS - 1; i >= 0; i--) { digits[i] = n % 32; n = Math.floor(n / 32) }
  const s = [...digits, check(digits, r.salt)].map((d) => ALPHABET[d]).join('')
  return `${s.slice(0, 4)}-${s.slice(4)}`
}

/**
 * `ABCD-EFGH` or `ABCD EFGH` (any case), or eight together in capitals with a letter among them, anywhere in the
 * text — so neither a nine-digit number nor an ordinary word is taken for one.
 */
const PATTERN = /(?<![0-9a-z])([0-9a-z]{4})[-\s]([0-9a-z]{4})(?![0-9a-z])|(?<![0-9A-Za-z])([0-9A-Z]{8})(?![0-9A-Za-z])/i
const BARE = /^(?=.*[A-Z])[0-9A-Z]{8}$/

export type Decoded = (Pose & { region: string; code: string }) | { error: string }

/**
 * The pose a code names, or why not; null when the text holds nothing shaped like one. `prefer` breaks the 1-in-32
 * tie of a code whose check is right for both regions (the region the player is in).
 */
export function decodeGeo(text: string, prefer?: string): Decoded | null {
  const m = PATTERN.exec(text)
  if (!m || (m[3] && !BARE.test(m[3]))) return null
  const chars = (m[3] ?? m[1] + m[2]).toUpperCase().replace(/[IL]/g, '1').replace(/O/g, '0')
  const code = `${chars.slice(0, 4)}-${chars.slice(4)}`
  const digits = [...chars].map((c) => ALPHABET.indexOf(c))
  if (digits.includes(-1)) return { error: `${code}: not a geocode (U is never in one)` }
  const fits = REGIONS.filter((r) => check(digits, r.salt) === digits[DIGITS])
  const r = fits.find((f) => f.id === prefer) ?? fits[0]
  if (!r) return { error: `${code}: check character wrong — one misread?` }
  let n = 0
  for (let i = 0; i < DIGITS; i++) n = n * 32 + digits[i]
  const ai = n % ALTS.length; n = Math.floor(n / ALTS.length)
  const h = n % HEADS; n = Math.floor(n / HEADS)
  const cz = n % ZS; n = Math.floor(n / ZS)
  const cx = n
  if (cx >= XS) return { error: `${code}: not a geocode (out of range)` }
  const ll = fromRegion(r, X0 + (cx + 0.5) * CELL, Z0 + (cz + 0.5) * CELL)
  return { ...ll, region: r.id, code, alt: ALTS[ai], heading: h / HEADS * 2 * Math.PI }
}
