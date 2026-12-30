/**
 * GOLDEN: runtime/geo/quickmarks.hpp <- src/render/quickmarks.ts (quickMarksLayer.build), run on the real source with a deterministic
 * spread of tiles: civic / school / museum / church landmarks (with and without the building's minHeight, levels-only and height-only
 * buildings, duplicate building ids), hotels by name ("HÔTEL X", "Hotel de Ville" (excluded), "Hôtels" (no match), guest flags),
 * a sloped ground, both regions. The sums of the layer's MeshBuilder (positions, normals, uvs, colors, indices) are recorded.
 *
 *   npx vite-node runtime/golden/quickmarks.ts -- [out=runtime/golden/out/quickmarks.jsonl]
 *
 * One JSON object per line: { name, paris, input: { buildings, pois, landmarks }, sums: { n, P, N, U, C, I } }.
 * The layer's Mesh is made on a NullEngine scene; the MeshBuilder is taken from MeshBuilder.prototype.toVertexData.
 */
import { writeFileSync } from 'node:fs'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { quickMarksLayer } from '../../src/render/quickmarks.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/quickmarks.jsonl')

let seed = 424242
const rnd = (): number => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return seed / 4294967296 }
const R = (a: number, b: number): number => a + (b - a) * rnd()

const terrain = { heightAt: (x: number, z: number): number => 0.01 * x - 0.02 * z + 1 }

// the builder the layer fills: record it instead of meshing it
let captured: MeshBuilder | null = null
const realToVertexData = MeshBuilder.prototype.toVertexData
MeshBuilder.prototype.toVertexData = function (this: MeshBuilder) {
  captured = this
  return { applyToMesh: () => {} } as unknown as ReturnType<typeof realToVertexData>
}

const engine = new NullEngine()
const scene = new Scene(engine)

const HOTEL_NAMES = ['HÔTEL DE LA PAIX', 'Hotel Lutetia', 'Hôtel de Ville', 'Hôtels Réunis', 'HOTEL DES VENTES', 'Hôtel particulier', 'Hotel Ibis', 'hotels', 'Hôtel du Nord']
const LM_KINDS = ['civic', 'school', 'museum', 'church', 'library', 'civic']

function rect(cx: number, cz: number, w: number, d: number): number[] {
  return [cx - w / 2, cz - d / 2, cx + w / 2, cz - d / 2, cx + w / 2, cz + d / 2, cx - w / 2, cz + d / 2]
}

function makeInput(paris: boolean): { buildings: unknown[]; pois: unknown[]; landmarks: unknown[] } {
  const buildings: Record<string, unknown>[] = []
  const landmarks: Record<string, unknown>[] = []
  const pois: Record<string, unknown>[] = []
  const nb = 6 + Math.floor(R(0, 8))
  for (let i = 0; i < nb; i++) {
    const b: Record<string, unknown> = { id: 1000 + i, ring: rect(R(-60, 60), R(-60, 60), R(8, 30), R(8, 30)) }
    const kind = i % 4
    if (kind === 0) b.height = R(6, 30)
    else if (kind === 1) b.levels = Math.floor(R(1, 8))
    else if (kind === 2) { b.levels = Math.floor(R(2, 6)); b.minHeight = R(0, 3) }
    if (i === 5) { b.minHeight = 5 }   // a replaced (manifest) building's shape: skipped as a landmark
    buildings.push(b)
  }
  // a duplicate id: the later building wins the Map
  buildings.push({ id: 1000, ring: rect(0, 0, 14, 14), height: 22 })
  for (let i = 0; i < 9; i++) {
    const b = buildings[Math.floor(R(0, buildings.length))] as { id: number; ring: number[] }
    const cx = (b.ring[0] + b.ring[4]) / 2, cz = (b.ring[1] + b.ring[5]) / 2
    const ang = R(0, Math.PI * 2)
    const nx = Math.cos(ang), nz = Math.sin(ang)
    landmarks.push({
      id: b.id,
      kind: LM_KINDS[i % LM_KINDS.length],
      frontage: { x: cx + nx * 7, z: cz + nz * 7, nx, nz, len: R(3, 14) },
    })
  }
  landmarks.push({ id: 99999, kind: 'church', frontage: { x: 0, z: 0, nx: 1, nz: 0, len: 9 } })   // no building: skipped
  if (paris) {
    for (let i = 0; i < HOTEL_NAMES.length; i++) {
      const b = buildings[i % buildings.length] as { ring: number[] }
      pois.push({ x: (b.ring[0] + b.ring[4]) / 2 + R(-3, 3), z: (b.ring[1] + b.ring[5]) / 2 + R(-3, 3), name: HOTEL_NAMES[i], kind: 'service' })
    }
    pois.push({ x: 3.5, z: -2, name: 'Hôtel Ritz', kind: 'shop' })   // not a service: skipped
  }
  return { buildings, pois, landmarks }
}

const lines: string[] = []
const sumsOf = (m: MeshBuilder) => {
  const s = (a: number[]) => a.reduce((acc, v) => acc + v, 0)
  return { n: m.indices.length / 3, P: s(m.positions), N: s(m.normals), U: s(m.uvs), C: s(m.colors), I: s(m.indices) }
}

for (let c = 0; c < 10; c++) {
  const paris = c % 3 !== 2
  const input = makeInput(paris)
  const near = { key: `c${c}`, tile: { buildings: input.buildings, pois: input.pois, landmarks: input.landmarks } }
  captured = null
  const layer = quickMarksLayer(scene, terrain as never, paris ? 'paris' : 'sf')
  layer.build(near as never)
  const m = captured ?? new MeshBuilder()
  lines.push(JSON.stringify({ name: `case${c}`, paris, input, sums: sumsOf(m) }))
}

writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`wrote ${lines.length} cases to ${OUT}`)
