/**
 * STREET MOSAICS (owner, 2026-12-04: "more french flag mosaics would be good, even if in the ground ... we want to make it feel
 * like Paris!"): small tiled tricolore and cocarde inlays set flush in the pavement, Paris only. Wall pieces are OFF (the OSM
 * point and the rendered facade did not line up and they floated); tools/street-mosaics.ts can put their rows back, but this layer
 * places GROUND pieces only:
 *  - one before each Paris town hall (public/landmarks/paris-mosaics.json, from OSM amenity=townhall), set out from the
 *    building's walls and turned to read from the street;
 *  - any OSM mosaic described as on the ground (same file);
 *  - on the bigger paved squares (area kind `paved`), a share of them, near the middle.
 * A piece goes only where all of its corners are on a pavement band or paved square, in no carriageway, no building, no water.
 * `?mosaics=0` (or `?without=mosaics`) disables; `?mosaics=N` multiplies the square share (for shots); window.__mosaics.samples.
 * One atlas (street-mosaics-designs.ts, drawn on a canvas, seeded), one mesh a tile, group 3, built within `range` tiles.
 */
import { Constants } from '@babylonjs/core/Engines/constants'
import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'
import { Effect } from '@babylonjs/core/Materials/effect'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import type { Scene } from '@babylonjs/core/scene'
import { MeshBuilder } from './buildings.ts'
import { DAYLIGHT, NIGHT } from './facade-material.ts'
import type { TileLayer } from './city.ts'
import { Carriageways } from '../city/carriageways.ts'
import { Projection } from '../city/geo.ts'
import { inside } from '../city/park-planting.ts'
import type { Terrain } from '../city/terrain.ts'
import type { Near } from '../city/tiles.ts'
import { MOSAIC_DESIGNS } from './street-mosaics-designs.ts'
import DATA from '../../public/landmarks/paris-mosaics.json'

// ---- tunables ----
export const MOSAICS = {
  /** a paved area must be at least this big (m²) to take a piece, and this share of those do (before ?mosaics=) */
  squareMin: 250,
  squareShare: 0.7,
  /** the piece's size on a square, metres (longest side), from..to */
  squareSize: [1.3, 2.0] as [number, number],
  /** the piece's height over the ground, metres (a hair, against z-fighting; the material also takes a depth offset) */
  lift: 0.1,
  /** a town hall piece is tried this far out from a wall, from..to, in these steps, metres */
  hallOut: [1.0, 12] as [number, number],
  hallStep: 0.5,
  /** a town hall piece is tried at these sizes, metres (smallest last) */
  hallSizes: [1.4, 1.1, 0.9],
  /** tiles round the rider that are built */
  range: 1,
  /** a piece within this of a building's wall is skipped on squares (so it is not half under a doorstep), metres */
  wallGap: 0.5,
}
const PARAM = typeof location !== 'undefined' ? new URLSearchParams(location.search).get('mosaics') : null
const MULT = PARAM === null ? 1 : Number(PARAM)
export const MOSAICS_OFF = MULT === 0

const COLS = 8, ROWS = 4, CELL = 128

const VERTEX = `
precision highp float;
attribute vec3 position;
attribute vec2 uv;
uniform mat4 worldViewProjection;
varying vec2 vUV;
varying float vDepth;
void main(void) { gl_Position = worldViewProjection * vec4(position, 1.0); vUV = uv; vDepth = gl_Position.w; }
`
const FRAGMENT = `
precision highp float;
varying vec2 vUV;
varying float vDepth;
uniform sampler2D tiles;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float night;
void main(void) {
  vec4 t = texture2D(tiles, vUV);
  if (t.a < 0.5) discard;
  vec3 c = t.rgb * 0.92 * (1.0 - 0.6 * night);
  float fog = 1.0 - exp(-vDepth * fogDensity);
  gl_FragColor = vec4(mix(c, fogColour, clamp(fog, 0.0, 1.0)), 1.0);
}
`
let registered = false

type UV = { u0: number; v0: number; u1: number; v1: number; aspect: number }

const hash = (a: number, b: number): number => {
  let h = Math.imul(a ^ Math.imul(b, 0x27d4eb2d), 0x9e3779b1)
  h ^= h >>> 15
  h = Math.imul(h, 0x85ebca6b)
  return ((h ^ (h >>> 13)) >>> 0) / 4294967296
}

const area2 = (r: number[]): number => { let s = 0; for (let i = 0, n = r.length / 2; i < n; i++) { const j = (i + 1) % n; s += r[2 * i] * r[2 * j + 1] - r[2 * j] * r[2 * i + 1] } return s / 2 }
const toPts = (r: number[]): { x: number; z: number }[] => { const o = []; for (let i = 0; i < r.length; i += 2) o.push({ x: r[i], z: r[i + 1] }); return o }

export class StreetMosaics implements TileLayer {
  readonly name = 'mosaics'
  readonly range = MOSAICS.range
  /** pieces built, [x, z, design, why, size, angle], for tools that photograph them */
  /** why each town hall (OSM id) did or did not get a piece, last build that looked at it: placed | nobuilding | nowall | nospot */
  readonly why: Record<number, string> = {}
  readonly samples: [number, number, string, string, number, number][] = []
  private readonly mat: ShaderMaterial
  private readonly uv = new Map<string, UV>()
  private readonly names = Object.keys(MOSAIC_DESIGNS)
  private readonly given: { x: number; z: number; design: string; size: number; hall: boolean; id: number }[]

  constructor(private readonly scene: Scene, private readonly terrain: Terrain, origin: { lat: number; lon: number }) {
    if (!registered) { Effect.ShadersStore['mosaicTileVertexShader'] = VERTEX; Effect.ShadersStore['mosaicTileFragmentShader'] = FRAGMENT; registered = true }
    const tex = new DynamicTexture('mosaics', { width: COLS * CELL, height: ROWS * CELL }, scene, true)
    tex.hasAlpha = true
    const ctx = tex.getContext() as unknown as CanvasRenderingContext2D
    ctx.clearRect(0, 0, COLS * CELL, ROWS * CELL)
    const W = COLS * CELL, H = ROWS * CELL, inset = 2
    this.names.forEach((n, k) => {
      const d = MOSAIC_DESIGNS[n]
      const w = Math.round((CELL - 2 * inset) * Math.min(1, d.aspect)), h = Math.round((CELL - 2 * inset) * Math.min(1, 1 / d.aspect))
      const x = (k % COLS) * CELL + Math.floor((CELL - w) / 2), y = Math.floor(k / COLS) * CELL + Math.floor((CELL - h) / 2)
      ctx.save(); d.draw(ctx, x, y, w, h); ctx.restore()
      this.uv.set(n, { u0: x / W, v0: y / H, u1: (x + w) / W, v1: (y + h) / H, aspect: d.aspect })
    })
    tex.update(true)
    const mat = new ShaderMaterial('mosaics', scene, 'mosaicTile', { attributes: ['position', 'uv'], uniforms: ['worldViewProjection', 'fogColour', 'fogDensity', 'night'], samplers: ['tiles'] })
    mat.setTexture('tiles', tex)
    mat.setColor3('fogColour', DAYLIGHT.fogColour)
    mat.setFloat('fogDensity', DAYLIGHT.fogDensity)
    mat.setFloat('night', NIGHT)
    mat.backFaceCulling = false
    mat.depthFunction = Constants.LEQUAL
    mat.zOffset = -3
    this.mat = mat
    const proj = new Projection(origin)
    const rows = (DATA as { designs: string[]; rows: number[][] }).rows
    const dn = (DATA as { designs: string[] }).designs
    this.given = rows.filter((r) => r[4] === 1).map((r) => {
      const p = proj.toLocal({ lat: r[0], lon: r[1] })
      return { x: p.x, z: p.z, design: dn[r[2]], size: r[3], hall: r[6] === 1, id: r[5] }
    })
    ;(window as unknown as { __mosaics: StreetMosaics }).__mosaics = this
  }

  release(): void { /* a tile's pieces are rebuilt from its data; nothing is held */ }

  build(near: Near, rect: { x0: number; z0: number; x1: number; z1: number }): Mesh[] {
    const inTile = (x: number, z: number): boolean => x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1
    const roads = new Carriageways(near.around.edges.filter((e) => !e.foot))
    const blds = [...near.around.buildings, ...(near.around.claimedBuildings ?? [])].map((b) => toPts(b.ring))
    const water = near.around.areas.filter((a) => a.kind === 'water').map((a) => toPts(a.ring))
    const paved = near.around.areas.filter((a) => a.kind === 'paved')
    const pavedPts = paved.map((a) => toPts(a.ring))
    const inBuilding = (x: number, z: number): boolean => blds.some((r) => inside(r, x, z))
    const inPaved = (x: number, z: number): boolean => pavedPts.some((r) => inside(r, x, z))
    const okPoint = (x: number, z: number): boolean =>
      !roads.inside(x, z, 0.35) && (roads.onPaving(x, z, 0.4) || inPaved(x, z)) && !inBuilding(x, z) && !water.some((r) => inside(r, x, z))
    /** all of a size-s square turned by `a` sits on paved ground */
    const okSpot = (x: number, z: number, s: number, a: number): boolean => {
      const c = Math.cos(a), si = Math.sin(a), h = s / 2
      for (const [u, v] of [[0, 0], [h, h], [-h, h], [-h, -h], [h, -h], [h, 0], [-h, 0], [0, h], [0, -h]]) if (!okPoint(x + u * c - v * si, z + u * si + v * c)) return false
      return true
    }
    type Spot = { x: number; z: number; design: string; size: number; angle: number; why: string }
    const spots: Spot[] = []

    // town halls and mapped ground mosaics
    for (const g of this.given) {
      // a piece is owned by the tile it lands in; the tile's neighbours' town halls are considered too (their pieces may land here)
      if (g.x < rect.x0 - 40 || g.x > rect.x1 + 40 || g.z < rect.z0 - 40 || g.z > rect.z1 + 40) continue
      let best: Spot | null = null
      // the building holding the point (or the nearest wall within 25 m), its walls longest first
      const ring = blds.find((r) => inside(r, g.x, g.z))
      if (g.hall) {
        const cand = ring ? [ring] : blds
        const walls: { mx: number; mz: number; nx: number; nz: number; len: number }[] = []
        for (const r of cand) for (let i = 0; i < r.length; i++) {
          const a = r[i], b = r[(i + 1) % r.length], len = Math.hypot(b.x - a.x, b.z - a.z)
          if (len < 2.5) continue
          const mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2
          if (!ring && Math.hypot(mx - g.x, mz - g.z) > 40) continue
          walls.push({ mx, mz, nx: (b.z - a.z) / len, nz: -(b.x - a.x) / len, len })
        }
        walls.sort((p, q) => q.len - p.len)
        this.why[g.id] = !cand.length ? 'nobuilding' : !walls.length ? 'nowall' : 'nospot'
        outer: for (const s of MOSAICS.hallSizes) for (const w of walls.slice(0, 10)) {
          for (let d = MOSAICS.hallOut[0]; d <= MOSAICS.hallOut[1]; d += MOSAICS.hallStep) {
            const x = w.mx + w.nx * d, z = w.mz + w.nz * d, a = Math.atan2(w.nz, w.nx)
            if (okSpot(x, z, s, a)) { best = { x, z, design: g.design, size: s, angle: a, why: 'hall' }; this.why[g.id] = 'placed'; break outer }
          }
        }
      } else {
        for (const [dx, dz] of [[0, 0], [1, 0], [-1, 0], [0, 1], [0, -1]]) if (okSpot(g.x + dx, g.z + dz, g.size, 0)) { best = { x: g.x + dx, z: g.z + dz, design: g.design, size: g.size, angle: 0, why: 'osm' }; break }
      }
      if (best && inTile(best.x, best.z)) spots.push(best)
    }

    // squares
    const FLAG_DESIGNS = ['flag32', 'cocarde', 'heartTri', 'flag21', 'flagSquare']
    paved.forEach((a, k) => {
      const ring = pavedPts[k]
      if (Math.abs(area2(a.ring)) < MOSAICS.squareMin) return
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const p of ring) { x0 = Math.min(x0, p.x); x1 = Math.max(x1, p.x); z0 = Math.min(z0, p.z); z1 = Math.max(z1, p.z) }
      const key = Math.round((x0 + x1) / 2) * 7919 + Math.round((z0 + z1) / 2)
      if (hash(key, 11) >= MOSAICS.squareShare * (MULT || 1)) return
      const cx = (x0 + x1) / 2, cz = (z0 + z1) / 2
      const tries: [number, number][] = []
      for (let i = -2; i <= 2; i++) for (let j = -2; j <= 2; j++) tries.push([cx + i * (x1 - x0) / 5, cz + j * (z1 - z0) / 5])
      tries.sort((p, q) => Math.hypot(p[0] - cx, p[1] - cz) - Math.hypot(q[0] - cx, q[1] - cz))
      const size = MOSAICS.squareSize[0] + (MOSAICS.squareSize[1] - MOSAICS.squareSize[0]) * hash(key, 13)
      const angle = hash(key, 17) * Math.PI
      for (const [x, z] of tries) {
        if (!inside(ring, x, z) || !inTile(x, z)) continue
        if (!okSpot(x, z, size + MOSAICS.wallGap, angle)) continue
        spots.push({ x, z, design: FLAG_DESIGNS[Math.floor(hash(key, 19) * FLAG_DESIGNS.length)], size, angle, why: 'square' })
        break
      }
    })

    if (!spots.length) return []
    const out = new MeshBuilder()
    for (const s of spots) {
      const uv = this.uv.get(s.design)!
      const long = uv.aspect >= 1
      const w = long ? s.size : s.size * uv.aspect, h = long ? s.size / uv.aspect : s.size
      const c = Math.cos(s.angle), si = Math.sin(s.angle)
      const P = (u: number, v: number): [number, number, number] => {
        const x = s.x + u * c - v * si, z = s.z + u * si + v * c
        return [x, this.terrain.heightAt(x, z) + MOSAICS.lift, z]
      }
      out.quad([P(-w / 2, -h / 2), P(w / 2, -h / 2), P(w / 2, h / 2), P(-w / 2, h / 2)], [0, 1, 0],
        [[uv.u0, uv.v1], [uv.u1, uv.v1], [uv.u1, uv.v0], [uv.u0, uv.v0]], [1, 1, 1], 0)
      if (this.samples.length < 300 && !this.samples.some((q) => Math.hypot(q[0] - s.x, q[1] - s.z) < 0.5)) this.samples.push([Math.round(s.x * 10) / 10, Math.round(s.z * 10) / 10, s.design, s.why, Math.round(s.size * 10) / 10, Math.round(s.angle * 100) / 100])
    }
    const m = new Mesh(`mosaics:${near.key}`, this.scene)
    out.toVertexData().applyToMesh(m)
    m.material = this.mat
    m.renderingGroupId = 3
    m.isPickable = false
    m.alwaysSelectAsActiveMesh = false
    return [m]
  }
}
