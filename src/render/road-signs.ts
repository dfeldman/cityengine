/**
 * ROAD SIGNS: the regulatory and warning plates on their posts that say which country this is (owner, 2026-11-27:
 * "they are a major visual signifier of a US city or a French city"). What they say barely matters — none of it
 * applies to a bike — so long as it is not wildly wrong for where it stands.
 *
 * The faces are signkit's (assetkit/signkit): a catalogue per country, each face painted by the 2D canvas into one
 * atlas at load, its shape in the alpha. The region names its catalogue (`roadSigns`); this file only finds the
 * situations a catalogue's `use` words name, and puts a post there:
 *
 * - at a JUNCTION the traffic sim stops at (sim/signals.ts: unlit, three streets or more): a stop sign on every approach
 *   of an all-way stop, with its ALL WAY plaque, where the catalogue has one (the US; France's unsigned junctions are
 *   priorité à droite, so it has none); on the minor approaches of a two-way stop, a give-way where the catalogue has
 *   one, else a stop. Skipped where OSM maps a stop sign at the junction already (render/city.ts draws those);
 * - along a ONE-WAY block: the entry sign (France's sens unique) or the ONE WAY arrow along the kerb (the US), and at
 *   its far end the no-entry for the wrong way in (France's often with "sauf vélos");
 * - a STEEP block (HILL_GRADE): the hill warning at the top, for the traffic about to go down;
 * - a DEAD END: its sign at the mouth;
 * - and MIDBLOCK, from the catalogue's weighted pool: at most MID_MAX a block, most blocks one or none (owner: "1-2 per
 *   block, not a huge number"); parking signs only where the region has kerb parking.
 *
 * One mesh a tile, one material, built within `range` tiles of the rider.
 */
import { keepGeometry } from './keep-geometry.ts'
import { Constants } from '@babylonjs/core/Engines/constants'
import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'
import { Effect } from '@babylonjs/core/Materials/effect'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import type { Scene } from '@babylonjs/core/scene'
import { CATALOGUES, facesFor, pickWeighted, paint, type SignCatalogue, type SignFace, type Use } from 'signkit'
import { MeshBuilder } from './buildings.ts'
import { DAYLIGHT, NIGHT } from './facade-material.ts'
import { onSurface, type TileLayer } from './city.ts'
import { Carriageways } from '../city/carriageways.ts'
import { unpackPoints, type PackedEdge } from '../city/package.ts'
import type { Terrain } from '../city/terrain.ts'
import type { CityGraph } from '../city/graph.ts'
import type { Region } from '../city/region.ts'
import type { Near } from '../city/tiles.ts'

// ---- tunables ----
/** a block shorter than this gets no midblock sign; longer than MID_LONG may get MID_MAX */
const MID_MIN = 35
const MID_LONG = 140
const MID_MAX = 2
/** the chance each midblock slot is filled */
const MID_CHANCE = 0.7
/** grade (rise over run, end to end) from which a block gets its hill warning */
const HILL_GRADE = 0.1
/** how far past the junction's box a junction sign stands, metres */
const JUNCTION_BACK = 1.6
/** how far in from the kerb line a post stands, metres */
const KERB_IN = 0.45
/** no two posts closer than this */
const POST_GAP = 6
/** no sign of ours within this of a mapped stop sign's junction */
const MAPPED_STOP_REACH = 14
/** the narrowest carriageway that counts as a street for signs (Paris's rues are 3–4 m between the kerbs) */
const MIN_WIDTH = 2.8
/** the post's foot over the ground (the kerb's lift, as the street furniture's) */
const FOOT = 0.15

export interface JunctionControl {
  kind: 'lights' | 'stop4' | 'stop2' | 'none'
  arms: { edgeId: number; bearing: number; width: number }[]
  major: Set<number>
  radius: number
}

const VERTEX = `
precision highp float;
attribute vec3 position;
attribute vec3 normal;
attribute vec2 uv;
uniform mat4 worldViewProjection;
varying vec2 vUV;
varying vec3 vN;
varying float vDepth;
void main(void) {
  gl_Position = worldViewProjection * vec4(position, 1.0);
  vUV = uv;
  vN = normal;
  vDepth = gl_Position.w;
}
`
const FRAGMENT = `
precision highp float;
varying vec2 vUV;
varying vec3 vN;
varying float vDepth;
uniform sampler2D faces;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float night;
void main(void) {
  vec4 t = texture2D(faces, vUV);
  if (t.a < 0.5) discard;
  // a little shading by which way the plate faces, so a post's sides and a plate's back read as solid
  float lit = 0.78 + 0.22 * (0.5 + 0.5 * dot(normalize(vN), normalize(vec3(0.4, 0.6, -0.5))));
  vec3 c = t.rgb * lit * (1.0 - 0.6 * night);
  float fog = 1.0 - exp(-vDepth * fogDensity);
  gl_FragColor = vec4(mix(c, fogColour, clamp(fog, 0.0, 1.0)), 1.0);
}
`
let registered = false

type UV = { u0: number; v0: number; u1: number; v1: number }

/** an atlas cell's pixels (one face), and on the memory-lean tiers */
export const SIGN_CELL = 256, SIGN_CELL_LEAN = 128

/** Every face of a catalogue, its plain back, and the post's colour, painted once into one texture. */
class FaceAtlas {
  readonly mat: ShaderMaterial
  readonly front = new Map<string, UV>()
  readonly back = new Map<string, UV>()
  readonly pole: UV
  constructor(scene: Scene, cat: SignCatalogue) {
    if (!registered) {
      Effect.ShadersStore['roadSignVertexShader'] = VERTEX
      Effect.ShadersStore['roadSignFragmentShader'] = FRAGMENT
      registered = true
    }
    // (half the cell on the memory-lean tiers — those that drop CPU copies, render/keep-geometry.ts: the US catalogue's atlas
    //  2048² → 1024², 21 → 5 MB of GPU memory; a sign is a few dozen pixels on a phone — docs/MAP-MEMORY.md)
    const CELL = keepGeometry() ? SIGN_CELL : SIGN_CELL_LEAN
    const n = cat.faces.length * 2 + 1
    const cols = Math.ceil(Math.sqrt(n))
    const size = Math.min(4096, 2 ** Math.ceil(Math.log2(cols * CELL)))
    const per = Math.floor(size / CELL)
    const tex = new DynamicTexture(`roadsigns:${cat.id}`, { width: size, height: size }, scene, true)
    tex.hasAlpha = true
    const ctx = tex.getContext() as unknown as CanvasRenderingContext2D
    ctx.clearRect(0, 0, size, size)
    let cell = 0
    const next = (): { x: number; y: number } => { const c = cell++; return { x: (c % per) * CELL, y: Math.floor(c / per) * CELL } }
    const hex = (c: [number, number, number]): string => `rgb(${c.map((v) => Math.round(v * 255)).join(',')})`
    for (const f of cat.faces) {
      const s = (CELL * 0.9) / Math.max(f.w, f.h)
      const w = f.w * s, h = f.h * s
      for (const side of ['front', 'back'] as const) {
        const o = next()
        const x = o.x + (CELL - w) / 2, y = o.y + (CELL - h) / 2
        ctx.save()
        if (side === 'front') f.draw(ctx, x, y, w, h)
        else { paint.outline(ctx, f.shape, x, y, w, h); ctx.fillStyle = hex(cat.back); ctx.fill() }
        ctx.restore()
        ;(side === 'front' ? this.front : this.back).set(f.id, { u0: x / size, v0: y / size, u1: (x + w) / size, v1: (y + h) / size })
      }
    }
    const o = next()
    ctx.fillStyle = hex(cat.pole.colour)
    ctx.fillRect(o.x, o.y, CELL, CELL)
    const m = (o.x + CELL / 2) / size, mv = (o.y + CELL / 2) / size
    this.pole = { u0: m, v0: mv, u1: m, v1: mv }
    tex.update(false)
    const mat = new ShaderMaterial(`roadsigns:${cat.id}`, scene, 'roadSign', {
      attributes: ['position', 'normal', 'uv'],
      uniforms: ['worldViewProjection', 'fogColour', 'fogDensity', 'night'],
      samplers: ['faces'],
    })
    mat.setTexture('faces', tex)
    mat.setColor3('fogColour', DAYLIGHT.fogColour)
    mat.setFloat('fogDensity', DAYLIGHT.fogDensity)
    mat.setFloat('night', NIGHT)
    mat.backFaceCulling = true
    mat.depthFunction = Constants.LEQUAL
    this.mat = mat
  }
}

const quadUV = (c: UV): [number, number][] => [[c.u0, c.v1], [c.u1, c.v1], [c.u1, c.v0], [c.u0, c.v0]]
const NO_TINT: [number, number, number] = [1, 1, 1]

const hash = (a: number, b: number): number => {
  let h = Math.imul(a ^ Math.imul(b, 0x27d4eb2d), 0x9e3779b1)
  h ^= h >>> 15
  h = Math.imul(h, 0x85ebca6b)
  return ((h ^ (h >>> 13)) >>> 0) / 4294967296
}

/** A polyline walked by distance: the point `s` metres along and the direction there. */
function walker(pts: { x: number; z: number }[]): { length: number; at(s: number): { x: number; z: number; ux: number; uz: number } } {
  const cum = [0]
  for (let i = 1; i < pts.length; i++) cum.push(cum[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z))
  const length = cum[cum.length - 1]
  return {
    length,
    at(s) {
      let i = 1
      while (i < pts.length - 1 && cum[i] < s) i++
      const seg = cum[i] - cum[i - 1] || 1
      const t = Math.max(0, Math.min(1, (s - cum[i - 1]) / seg))
      const ux = (pts[i].x - pts[i - 1].x) / seg, uz = (pts[i].z - pts[i - 1].z) / seg
      return { x: pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, z: pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t, ux, uz }
    },
  }
}

export class RoadSigns implements TileLayer {
  readonly name = 'roadsigns'
  readonly range = 2
  /** posts standing in the built tiles, by what put them there */
  readonly counts = new Map<string, Record<string, number>>()
  /** the first post built and which way it faces, for tools that photograph one */
  readonly probe: { x?: number; y?: number; z?: number; nx?: number; nz?: number; face?: string } = {}
  /** one post of each face, [x, z, nx, nz], for tools that photograph them */
  readonly samples: Record<string, number[]> = {}
  /** every post built, [x, z, why, face], for tools that look for a misplaced one */
  readonly posts: [number, number, string, string][] = []
  private readonly cat: SignCatalogue
  private readonly atlas: FaceAtlas
  private readonly parking: boolean

  constructor(private readonly scene: Scene, reg: Region, private readonly terrain: Terrain, private readonly graph: CityGraph,
              private readonly control: (nodeId: number) => JunctionControl | null,
              private readonly inPark: (x: number, z: number) => boolean = () => false) {
    const rs = reg.roadSigns
    const cat = rs ? CATALOGUES[rs.catalogue] : undefined
    if (!rs || !cat) throw new Error(`road signs: no catalogue "${rs?.catalogue}"`)
    this.cat = cat
    this.parking = rs.parking
    this.atlas = new FaceAtlas(scene, cat)
  }

  /** the totals over the built tiles */
  get totals(): Record<string, number> {
    const t: Record<string, number> = {}
    for (const c of this.counts.values()) for (const [k, v] of Object.entries(c)) t[k] = (t[k] ?? 0) + v
    return t
  }

  release(k: string): void { this.counts.delete(k) }

  build(near: Near, rect: { x0: number; z0: number; x1: number; z1: number }): Mesh[] {
    const cat = this.cat
    const out = new MeshBuilder()
    const count: Record<string, number> = {}
    const roads = new Carriageways(near.around.edges.filter((e) => onSurface(e) && !e.foot))
    const inTile = (x: number, z: number): boolean => x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1
    const posts: { x: number; z: number }[] = []
    const mappedStops = near.around.furniture.filter((f) => f.kind === 'stop')
    const byId = new Map<number, PackedEdge>(near.around.edges.map((e) => [e.id, e]))
    const streets = (nodeId: number): number => (this.graph.nodes.get(nodeId)?.edges ?? [])
      .filter((id) => { const e = this.graph.edges.get(id); return !!e && !e.foot && e.width >= MIN_WIDTH && e.a !== e.b }).length

    /**
     * One post at (x, z), its faces (top to bottom) facing (nx, nz). `parallel`: the plate runs along the kerb, and
     * `travel` (the street's one-way direction) picks between a face and its mirror so the arrow points the right way.
     */
    const post = (why: string, x: number, z: number, nx: number, nz: number, stack: SignFace[], travel?: { x: number; z: number }): boolean => {
      if (!inTile(x, z) || stack.length === 0) return false
      const no = roads.whyNoFurniture(x, z) ?? (this.inPark(x, z) ? 'park' : posts.some((p) => Math.hypot(p.x - x, p.z - z) < POST_GAP) ? 'gap' : null)
      if (no) { count[`x:${no}`] = (count[`x:${no}`] ?? 0) + 1; return false }
      posts.push({ x, z })
      const g = this.terrain.heightAt(x, z) + FOOT
      const r = cat.pole.radius
      // the viewer's right, looking at the face (from +n)
      const ax = -nz, az = nx
      let top = g + cat.bottom + stack.reduce((t, f, i) => t + f.h + (i ? cat.gap : 0), 0)
      const poleTop = top - stack[0].h * 0.2
      for (const f of stack) {
        const y0 = top - f.h
        const hw = f.w / 2
        let front = f, back: SignFace | null = null
        if (f.mount === 'parallel' && f.mirror && travel) {
          // a plate along the kerb shows its arrow on both sides: the face whose arrow points the way traffic goes
          const m = cat.faces.find((q) => q.id === f.mirror) ?? f
          const right = travel.x * ax + travel.z * az > 0
          const fPointsRight = f.id.endsWith('-r')
          front = right === fPointsRight ? f : m
          back = front === f ? m : f
        }
        const cx = x + nx * (r + 0.012), cz = z + nz * (r + 0.012)
        out.quad([[cx - ax * hw, y0, cz - az * hw], [cx + ax * hw, y0, cz + az * hw], [cx + ax * hw, top, cz + az * hw], [cx - ax * hw, top, cz - az * hw]],
          [nx, 0, nz], quadUV(this.atlas.front.get(front.id)!), NO_TINT, 0)
        const bx = cx - nx * 0.008, bz = cz - nz * 0.008
        // the back: the other arrow of a plate along the kerb, else the plain plate
        const buv = back ? this.atlas.front.get(back.id)! : this.atlas.back.get(f.id)!
        out.quad([[bx + ax * hw, y0, bz + az * hw], [bx - ax * hw, y0, bz - az * hw], [bx - ax * hw, top, bz - az * hw], [bx + ax * hw, top, bz + az * hw]],
          [-nx, 0, -nz], quadUV(buv), NO_TINT, 0)
        top = y0 - cat.gap
      }
      // the post: four sides
      const puv = quadUV(this.atlas.pole)
      for (const [sx, sz] of [[1, 0], [0, 1], [-1, 0], [0, -1]] as const) {
        const tx = -sz * r, tz = sx * r
        const ox = x + sx * r, oz = z + sz * r
        out.quad([[ox - tx, g - 0.1, oz - tz], [ox + tx, g - 0.1, oz + tz], [ox + tx, poleTop, oz + tz], [ox - tx, poleTop, oz - tz]], [sx, 0, sz], puv, NO_TINT, 0)
      }
      count[why] = (count[why] ?? 0) + 1
      this.posts.push([Math.round(x * 10) / 10, Math.round(z * 10) / 10, why, stack[0].id])
      if (this.probe.x === undefined) Object.assign(this.probe, { x, y: g + cat.bottom, z, nx, nz, face: stack[0].id })
      this.samples[stack[0].id] ??= [Math.round(x * 10) / 10, Math.round(z * 10) / 10, Math.round(nx * 100) / 100, Math.round(nz * 100) / 100]
      return true
    }
    const withPlaque = (f: SignFace | undefined, h: number): SignFace[] => {
      if (!f) return []
      const pl = f.plaque && h < f.plaque.chance ? cat.faces.find((q) => q.id === f.plaque!.id) : undefined
      return pl ? [f, pl] : [f]
    }
    const first = (use: Use): SignFace | undefined => facesFor(cat, use, this.parking)[0]

    // ---- junctions the traffic stops at ----
    const stop = first('stop'), allWay = first('all-way'), giveWay = first('give-way')
    const nodeIds = new Set(near.tile.edges.flatMap((e) => [e.a, e.b]))
    for (const id of nodeIds) {
      const node = this.graph.nodes.get(id)
      if (!node || !inTile(node.at.x, node.at.z)) continue
      const c = this.control(node.id)
      if (!c || (c.kind !== 'stop4' && c.kind !== 'stop2')) continue
      if (c.kind === 'stop4' && !allWay) continue
      if (mappedStops.some((f) => Math.hypot(f.x - node.at.x, f.z - node.at.z) < c.radius + MAPPED_STOP_REACH)) continue
      for (const arm of c.arms) {
        if (c.kind === 'stop2' && c.major.has(arm.edgeId)) continue
        const e = this.graph.edges.get(arm.edgeId)
        // no traffic arrives along a one-way street that leaves here
        const pe = byId.get(arm.edgeId)
        if (pe?.oneway && e && e.a === node.id) continue
        if (e && e.length < c.radius + 4) continue
        const face = c.kind === 'stop4' ? stop : giveWay ?? stop
        const stack = c.kind === 'stop4' && face === stop ? [stop!, allWay!] : face ? [face] : []
        const ux = Math.sin(arm.bearing), uz = Math.cos(arm.bearing)
        // arriving traffic moves along −u; its right is (−uz, ux)
        const s = c.radius + JUNCTION_BACK, off = arm.width / 2 + KERB_IN
        post(c.kind, node.at.x + ux * s - uz * off, node.at.z + uz * s + ux * off, ux, uz, stack)
      }
    }

    // ---- along the blocks ----
    const oneEntry = first('oneway-entry'), oneAlong = first('oneway-along'), oneExit = first('oneway-exit')
    const hill = first('hill'), deadEnd = first('dead-end')
    const pool = facesFor(cat, 'midblock', this.parking)
    for (const e of near.tile.edges) {
      const skip = e.foot ? 'foot' : e.crossing ? 'crossing' : e.park ? 'park' : e.service ? 'service' : e.width < MIN_WIDTH ? 'narrow' : !onSurface(e) ? 'surface' : e.kind === 'cycleway' ? 'cycleway' : null
      if (skip) { count[`e:${skip}`] = (count[`e:${skip}`] ?? 0) + 1; continue }
      const pts = unpackPoints(e.points)
      const w = walker(pts)
      const L = w.length
      if (L < 20) { count['e:short'] = (count['e:short'] ?? 0) + 1; continue }
      count['e:ok'] = (count['e:ok'] ?? 0) + 1
      if (e.oneway) count['e:oneway'] = (count['e:oneway'] ?? 0) + 1
      const off = e.width / 2 + KERB_IN
      const endA = Math.max(6, e.width / 2 + 4) + 3
      const endB = L - endA
      if (endB <= endA) continue
      /** a post `s` along, on the right of traffic going `dir` (+1 a→b, −1 b→a), facing that traffic */
      const facing = (why: string, s: number, dir: 1 | -1, stack: SignFace[]): boolean => {
        const p = w.at(s)
        const tx = p.ux * dir, tz = p.uz * dir
        return post(why, p.x + tz * off, p.z - tx * off, -tx, -tz, stack)
      }
      const degA = streets(e.a), degB = streets(e.b)
      if (e.oneway) {
        if (oneEntry && degA >= 3) facing('oneway', endA, 1, withPlaque(oneEntry, hash(e.id, 3)))
        else if (oneAlong && degA >= 3) {
          // along the kerb on the right, its face to the road
          const p = w.at(endA)
          post('oneway', p.x + p.uz * off, p.z - p.ux * off, -p.uz, p.ux, [oneAlong], { x: p.ux, z: p.uz })
        }
        if (oneExit && degB >= 3) facing('noentry', endB, -1, withPlaque(oneExit, hash(e.id, 5)))
      }
      if (deadEnd && L > 40) {
        if (degB === 1 && degA >= 3) facing('deadend', endA, 1, [deadEnd])
        else if (degA === 1 && degB >= 3 && !e.oneway) facing('deadend', endB, -1, [deadEnd])
      }
      if (hill && e.heights && e.heights.length >= 2 && L > 30) {
        const dh = e.heights[e.heights.length - 1] - e.heights[0]
        if (Math.abs(dh) / L >= HILL_GRADE) {
          // at the top, for the traffic about to go down
          if (dh < 0) facing('hill', endA + 4, 1, [hill])
          else if (!e.oneway) facing('hill', endB - 4, -1, [hill])
        }
      }
      if (pool.length && L >= MID_MIN) {
        const n = L >= MID_LONG ? MID_MAX : 1
        for (let k = 0; k < n; k++) {
          if (hash(e.id, 11 + k) >= MID_CHANCE) continue
          const s = endA + ((endB - endA) * (k + 0.3 + 0.4 * hash(e.id, 17 + k))) / n
          const dir: 1 | -1 = e.oneway || hash(e.id, 23 + k) < 0.5 ? 1 : -1
          facing('midblock', s, dir, withPlaque(pickWeighted(pool, hash(e.id, 29 + k)), hash(e.id, 31 + k)))
        }
      }
    }

    this.counts.set(near.key, count)
    if (out.triangles === 0) return []
    const m = new Mesh(`roadsigns:${near.key}`, this.scene)
    out.toVertexData().applyToMesh(m)
    m.material = this.atlas.mat
    // the city's solid things are drawn in group 3 (as render/signs.ts's boards): in 0 every building drew over them
    m.renderingGroupId = 3
    m.isPickable = false
    m.alwaysSelectAsActiveMesh = false
    return [m]
  }
}
