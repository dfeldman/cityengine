/**
 * THE TALL PLACES ACROSS THE WATER from San Francisco, each one skyline stand-in (render/landmarks.ts `placeSkyline`):
 * downtown Oakland with uptown and Pill Hill, Emeryville's shore towers, Berkeley's downtown and the Campanile, the
 * Burlingame airport hotels, and the Port of Oakland's container cranes. Footprints, heights and ground from OSM and
 * the terrain tiles (src/city/sf/far/*.json, tools/far-clusters.ts), drawn as plain massing.
 *
 * The ones a San Franciscan picks out get their own look (STARS): the Ordway and Lake Merritt Plaza's dark slabs,
 * Kaiser Center's pale crescent, the Tribune Tower's brick shaft and copper crown, City Hall's white tiers under its
 * cupola, Pacific Park Plaza's pale tower at the toll plaza, and the Campanile's shaft and spire. Everything else is
 * glass (offices, hotels) or a warm render (flats), toned per building. Glass walls carry bay/storey uvs, so a third of
 * their rooms light after dark.
 *
 * Not baked into the index: game.ts adds the entries at load (`FAR_SKYLINE`), so they need no rebake.
 */
import { MeshBuilder } from '../../buildings.ts'
import { buildRoof } from '../../roofs.ts'
import { surfaceTag, type Surface } from '../../cartoon-material.ts'
import { box, type Rgb } from '../../models.ts'
import { cupola } from '../parts.ts'
import { beam, rotated } from '../kit.ts'
import OAKLAND from '../../../city/sf/far/oakland.json'
import EMERYVILLE from '../../../city/sf/far/emeryville.json'
import BERKELEY from '../../../city/sf/far/berkeley.json'
import BURLINGAME from '../../../city/sf/far/burlingame.json'
import CRANES from '../../../city/sf/far/port-cranes.json'

/** tunables, shared by every cluster */
const HEIGHT_X = 1.3        // heights only (not the spread): at true size Oakland is 0.6° tall from the Embarcadero
const BOOST = 1.4           // the whole stand-in, about its anchor (render/landmarks.ts skylineBoost)
const HAZE_MAX = 0.55       // at the stand-ins' usual 0.8 they wash out to the sky's colour across the bay
const LIFT = 0              // a cluster raised, if the stand-in's foot clamp sinks it into the sea
const BAY = 3, STOREY = 3.6 // glass room cells
const TRIBUNE_CROWN = 14    // the Tribune Tower's copper hip, metres, inside its tagged height
const CITY_HALL_CUPOLA = 16 // Oakland City Hall's drum and dome, inside its tagged height
const CAMPANILE_SPIRE = 20  // the Campanile's pyramid, and its open belfry below it, metres, inside its tagged height
const CAMPANILE_BELFRY = 10

type Data = { anchor: { lat: number; lon: number }; groundMsl: number; buildings: { name?: string; kind: string; ring: number[][]; h: number; min?: number; g?: number }[] }
type B = Data['buildings'][number]
interface Look { wall: Rgb; mat: Surface }

const GLASS: Rgb = [0.22, 0.27, 0.32]
const PALE: Rgb = [0.8, 0.78, 0.72]
const STARS: [RegExp, Look][] = [
  [/^Ordway/, { wall: [0.12, 0.13, 0.14], mat: 'glass' }],
  [/^Lake Merritt Plaza/, { wall: [0.16, 0.19, 0.21], mat: 'glass' }],
  [/^Kaiser Center/, { wall: [0.74, 0.73, 0.68], mat: 'concrete' }],
  [/^Oakland Tribune/, { wall: [0.52, 0.24, 0.17], mat: 'brick' }],
  [/^Oakland City Hall/, { wall: [0.84, 0.82, 0.76], mat: 'granite' }],
  [/^Clorox/, { wall: [0.62, 0.62, 0.6], mat: 'concrete' }],
  [/^1111 Broadway/, { wall: [0.3, 0.38, 0.44], mat: 'glass' }],
  [/^(Atlas|1900 Broadway|The Alfred)/, { wall: [0.42, 0.47, 0.5], mat: 'glass' }],
  [/^Pacific Park Plaza/, { wall: PALE, mat: 'concrete' }],
  [/^Watergate/, { wall: [0.76, 0.74, 0.7], mat: 'concrete' }],
  [/^The Campanile/, { wall: [0.86, 0.84, 0.78], mat: 'granite' }],
]
const hash = (s: string) => { let h = 2166136261; for (let i = 0; i < s.length; i++) h = Math.imul(h ^ s.charCodeAt(i), 16777619); return ((h >>> 0) % 1000) / 1000 }
function lookOf(b: B, i: number): Look {
  for (const [re, l] of STARS) if (re.test(b.name ?? '')) return l
  const k = hash(`${b.name ?? ''}${i}`)
  if (b.kind === 'office' || b.kind === 'commercial' || b.kind === 'hotel') return { wall: GLASS.map((c) => c * (0.8 + 0.5 * k)) as Rgb, mat: 'glass' }
  const warm: Rgb[] = [[0.72, 0.66, 0.56], [0.6, 0.56, 0.5], [0.66, 0.6, 0.52], [0.5, 0.48, 0.46]]
  return { wall: warm[Math.floor(k * warm.length)], mat: 'concrete' }
}

/** walls round an anticlockwise ring from y0 to y1, bay/storey uvs */
function walls(out: MeshBuilder, ring: { x: number; z: number }[], y0: number, y1: number, c: Rgb, tag: number): void {
  let run = 0
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length]
    const len = Math.hypot(b.x - a.x, b.z - a.z)
    if (len < 0.3) continue
    const ux = (b.x - a.x) / len, uz = (b.z - a.z) / len
    const u0 = run / BAY, u1 = (run + len) / BAY, v0 = y0 / STOREY, v1 = y1 / STOREY
    out.quad([[a.x, y0, a.z], [b.x, y0, b.z], [b.x, y1, b.z], [a.x, y1, a.z]], [uz, 0, -ux], [[u0, v0], [u1, v0], [u1, v1], [u0, v1]], c, tag)
    run += len
  }
}
const centroid = (r: { x: number; z: number }[]) => r.reduce((s, p) => ({ x: s.x + p.x / r.length, z: s.z + p.z / r.length }), { x: 0, z: 0 })
const halfOf = (r: { x: number; z: number }[]) => {
  const xs = r.map((p) => p.x), zs = r.map((p) => p.z)
  return { hx: (Math.max(...xs) - Math.min(...xs)) / 2, hz: (Math.max(...zs) - Math.min(...zs)) / 2 }
}
const scaled = (r: { x: number; z: number }[], k: number) => { const c = centroid(r); return r.map((p) => ({ x: c.x + (p.x - c.x) * k, z: c.z + (p.z - c.z) * k })) }

function cluster(data: Data): (out: MeshBuilder) => void {
  return (out) => {
    const tallest = (re: RegExp) => Math.max(...data.buildings.filter((b) => re.test(b.name ?? '')).map((b) => b.h))
    const tribuneTop = tallest(/^Oakland Tribune/), hallTop = tallest(/^Oakland City Hall/)
    data.buildings.forEach((b, i) => {
      const ring = b.ring.map(([x, z]) => ({ x, z }))
      const look = lookOf(b, i)
      const tag = surfaceTag(look.mat)
      const g = LIFT + (b.g ?? 0)
      const y0 = g + (b.min ?? 0) * HEIGHT_X
      let y1 = g + b.h * HEIGHT_X
      const tribune = /^Oakland Tribune/.test(b.name ?? '') && b.h === tribuneTop
      const hall = /^Oakland City Hall/.test(b.name ?? '') && b.h === hallTop
      const campanile = /^The Campanile/.test(b.name ?? '')
      if (tribune) y1 -= TRIBUNE_CROWN * HEIGHT_X
      if (hall) y1 -= CITY_HALL_CUPOLA * HEIGHT_X
      if (campanile) y1 -= (CAMPANILE_SPIRE + CAMPANILE_BELFRY) * HEIGHT_X
      walls(out, ring, y0, y1, look.wall, tag)
      const c = centroid(ring), { hx, hz } = halfOf(ring)
      if (tribune) {
        // the chateau crown: a steep copper hip over the shaft, four corner turrets and a lantern
        const copper: Rgb = [0.33, 0.52, 0.44]
        buildRoof(out, ring, { shape: 'hipped', y: y1, height: TRIBUNE_CROWN * 0.8 * HEIGHT_X, colour: copper })
        for (const [sx, sz] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) box(out, c.x + sx * (hx - 1), y1 + 3, c.z + sz * (hz - 1), 1, 3, 1, copper, surfaceTag('copper'))
        box(out, c.x, y1 + TRIBUNE_CROWN * HEIGHT_X - 1.5, c.z, 1.2, 1.5, 1.2, copper, surfaceTag('copper'))
      } else if (campanile) {
        // the open belfry (a darker band set in, with corner piers) and the pyramid over it
        const yb = y1 + CAMPANILE_BELFRY * HEIGHT_X
        walls(out, scaled(ring, 0.8), y1, yb, [0.25, 0.25, 0.24], surfaceTag('granite'))
        for (const [sx, sz] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) box(out, c.x + sx * hx * 0.85, (y1 + yb) / 2, c.z + sz * hz * 0.85, hx * 0.15, (yb - y1) / 2, hz * 0.15, look.wall, tag)
        buildRoof(out, ring, { shape: 'pyramidal', y: yb, height: CAMPANILE_SPIRE * HEIGHT_X, colour: [0.56, 0.6, 0.55] })
      } else buildRoof(out, ring, { shape: 'flat', y: y1, height: 0, colour: look.wall.map((v) => v * (look.mat === 'glass' ? 0.8 : 0.85)) as Rgb })
      if (hall) {
        // the wedding cake's top: a columned drum and a dome, white like the tiers (the real dome is pale, not copper)
        cupola(out, c, y1, Math.min(hx, hz) * 0.7, { drum: CITY_HALL_CUPOLA * 0.55 * HEIGHT_X, dome: CITY_HALL_CUPOLA * 0.45 * HEIGHT_X,
          colour: look.wall, domeColour: [0.8, 0.79, 0.74], material: 'granite', domeMaterial: 'granite' })
      }
    })
  }
}

/*
 * A SHIP-TO-SHORE CONTAINER CRANE, the post-Panamax kind that lines the Oakland estuary and the Outer Harbor: a portal on
 * four legs astride the quay's rails, a girder across the top reaching out over the water and back over the yard, the
 * machinery house at the back, and the A-frame whose stays hold the boom. Idle ones hold their boom up, which is the
 * shape everyone knows them by. Metres; +z is out over the water, +x along the quay.
 */
const CRANE = {
  gauge: 30,        // landside to waterside rail
  span: 17,         // leg to leg along the quay
  portal: 44,       // the legs' height, to the girder
  outreach: 65,     // the boom past the waterside legs
  backreach: 25,    // the girder behind the landside legs
  apex: 82,         // the A-frame's top
  leg: 1.3,         // a leg's half-thickness
  girder: 2,        // the girder's half-depth
  raised: 0.45,     // the share of cranes holding their boom up
  raisedAngle: 78,  // the raised boom's angle off the horizontal, degrees
}
const CRANE_COLOURS: Rgb[] = [[0.86, 0.86, 0.84], [0.86, 0.86, 0.84], [0.72, 0.16, 0.12], [0.2, 0.36, 0.62]]

function crane(out: MeshBuilder, x: number, z: number, bearing: number, seed: number): void {
  const k = CRANE
  const part = new MeshBuilder()
  const c = CRANE_COLOURS[Math.floor(seed * CRANE_COLOURS.length)]
  const up = seed * 7 % 1 < k.raised
  const w = k.span / 2, zl = -k.gauge / 2, zw = k.gauge / 2, y = k.portal
  // the legs and the sill beams joining them along the quay
  for (const sx of [-w, w]) for (const sz of [zl, zw]) beam(part, [sx, 0, sz], [sx, y, sz], k.leg, c)
  for (const sz of [zl, zw]) beam(part, [-w, 9, sz], [w, 9, sz], 0.8, c)
  for (const sx of [-w, w]) beam(part, [sx, y - 6, zl], [sx, y - 6, zw], 0.9, c)
  // the girder pair, landside: back over the yard to the machinery house
  for (const sx of [-w, w]) beam(part, [sx, y, zl - k.backreach], [sx, y, zw], k.girder, c)
  box(part, 0, y + 4, zl - k.backreach + 6, w, 4, 6, c, 0)
  // the boom: out over the water, or held up
  const a = up ? (k.raisedAngle * Math.PI) / 180 : 0
  const tip: [number, number] = [zw + Math.cos(a) * k.outreach, y + Math.sin(a) * k.outreach]
  for (const sx of [-w * 0.8, w * 0.8]) beam(part, [sx, y, zw], [sx, tip[1], tip[0]], k.girder * 0.8, c)
  // the A-frame over the landside and waterside legs, and the stays from its apex to the boom and the back
  for (const sx of [-w, w]) { beam(part, [sx, y, zl], [sx * 0.6, k.apex, 0], 0.9, c); beam(part, [sx, y, zw], [sx * 0.6, k.apex, 0], 0.9, c) }
  beam(part, [-w * 0.6, k.apex, 0], [w * 0.6, k.apex, 0], 0.9, c)
  for (const sx of [-w * 0.6, w * 0.6]) {
    beam(part, [sx, k.apex, 0], [sx, (y + tip[1]) / 2, (zw + tip[0]) / 2], 0.35, c)
    beam(part, [sx, k.apex, 0], [sx, y, zl - k.backreach], 0.35, c)
  }
  // painted steel: tagged, or pale faces are read as stone (render/landmarks: untagged pale faces go ashlar)
  const metal = surfaceTag('metal')
  for (let i = 3; i < part.colors.length; i += 4) part.colors[i] = metal
  for (let i = 1; i < part.positions.length; i += 3) part.positions[i] *= HEIGHT_X
  const at = new MeshBuilder()
  rotated(at, part, (bearing * Math.PI) / 180)
  for (let i = 0; i < at.positions.length; i += 3) { at.positions[i] += x; at.positions[i + 1] += LIFT; at.positions[i + 2] += z }
  rotated(out, at, 0)
}

export function portOfOaklandCranes(out: MeshBuilder): void {
  CRANES.cranes.forEach((q, i) => crane(out, q.x, q.z, q.bearing, hash(`crane${i}`)))
}

export const oaklandDowntown = cluster(OAKLAND)
export const emeryvilleTowers = cluster(EMERYVILLE)
export const berkeleyDowntown = cluster(BERKELEY)
export const burlingameShore = cluster(BURLINGAME)

/** the skyline entries game.ts adds at load: anchor, ground over the sea (metres), haze cap */
export const FAR_SKYLINE = ([
  ['Downtown Oakland', 'oaklandDowntown', OAKLAND],
  ['Emeryville', 'emeryvilleTowers', EMERYVILLE],
  ['Berkeley', 'berkeleyDowntown', BERKELEY],
  ['Burlingame', 'burlingameShore', BURLINGAME],
] as [string, string, Data][]).map(([name, procedural, d]) => ({
  name, procedural, lat: d.anchor.lat, lon: d.anchor.lon, ground: d.groundMsl, heightM: Math.max(...d.buildings.map((b) => b.h)), boost: BOOST, hazeMax: HAZE_MAX,
})).concat([{ name: 'Port of Oakland cranes', procedural: 'portOfOaklandCranes', lat: CRANES.anchor.lat, lon: CRANES.anchor.lon, ground: CRANES.groundMsl,
  heightM: CRANE.apex, boost: BOOST, hazeMax: HAZE_MAX }])
