/**
 * The ground of a city as files, and back.
 *
 *   terrain.json   the coarse grid (its place, step, size, source) and the list of blocks: tile, step, size, source
 *   coarse.bin     the coarse grid's heights, m, as the bake holds them: Float64
 *   blocks.bin     the heights of all blocks one after the other, dm: Int16
 *
 * All little-endian. The blocks are what the tiles get; `heightOver` asks them, and the coarse grid as the game gets it (whole dm)
 * where there is no block, as GroundModel.heightAt of the bake does: the same class over the same numbers.
 */
import { Terrain, type PackedTerrain, type TileTerrain } from '../city-model/ground/terrain.ts'
import type { GroundModel } from '../city-model/ground/ground.ts'
import { exactText } from './exact.ts'

export interface Ground { coarse: PackedTerrain; blocks: Map<string, TileTerrain>; tile: number }
/** terrain.json; a block is a TileTerrain without its heights */
interface Head { tile: number; coarse: PackedTerrain; blocks: (Omit<TileTerrain, 'dm'> & { key: string })[] }

const bytesOf = (a: Float64Array | Int16Array): Uint8Array => new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
/** (not slice(): of a Buffer that is a view of the memory it shares with others) */
const copyOf = (bytes: Uint8Array): ArrayBuffer => new Uint8Array(bytes).buffer
/** whole decimetres, as the game gets the coarse grid */
const decimetres = (h: ArrayLike<number>): Float32Array => Float32Array.from(h, (v) => Math.max(-32768, Math.min(32767, Math.round(v * 10))) / 10)

export function* groundParts(coarse: PackedTerrain, ground: GroundModel): Generator<[string, Uint8Array[]]> {
  const heights = Float64Array.from(coarse.heights), q = decimetres(heights)
  if (heights.some(Number.isNaN)) throw new Error('the coarse ground has a height that is no number')
  if (q.length !== ground.coarse.heights.length || q.some((v, i) => v !== ground.coarse.heights[i])) throw new Error('the package and the ground model have different coarse ground')
  const blocks: Head['blocks'] = []
  let n = 0
  for (const [key, { dm, ...head }] of ground.blocks) { blocks.push({ key, ...head }); n += dm.length }
  const all = new Int16Array(n)
  n = 0
  for (const [key, { dm }] of ground.blocks) for (const v of dm) {
    all[n] = v
    if (all[n++] !== v) throw new Error(`the ground of tile ${key} has the height ${v}`)
  }
  // (heights stays among the keys: their order is part of index.json)
  yield ['terrain.json', [new TextEncoder().encode(exactText({ tile: ground.tile, coarse: { ...coarse, heights: [] }, blocks } satisfies Head, 'terrain'))]]
  yield ['coarse.bin', [bytesOf(heights)]]
  yield ['blocks.bin', [bytesOf(all)]]
}

const headOf = (json: Uint8Array): Head => JSON.parse(new TextDecoder().decode(json)) as Head

/** The coarse grid with the bake's own heights. */
export function coarseOf(json: Uint8Array, bin: Uint8Array): PackedTerrain {
  const c = headOf(json).coarse
  c.heights = Array.from(new Float64Array(copyOf(bin)))
  if (c.heights.length !== c.cols * c.rows) throw new Error('coarse.bin is not as long as terrain.json says')
  return c
}

export function groundOf(json: Uint8Array, coarseBin: Uint8Array, blocksBin: Uint8Array): Ground {
  const { tile, blocks: heads } = headOf(json), all = new Int16Array(copyOf(blocksBin))
  const blocks = new Map<string, TileTerrain>()
  let at = 0
  for (const { key, ...b } of heads) {
    const { step, cols, ...source } = b
    blocks.set(key, { step, cols, dm: Array.from(all.subarray(at, at += cols * cols)), ...source })
  }
  if (at !== all.length) throw new Error('blocks.bin is not as long as terrain.json says')
  return { coarse: coarseOf(json, coarseBin), blocks, tile }
}

/** The ground as the game will draw it, m. */
export function heightOver(g: Ground): (x: number, z: number) => number {
  const t = new Terrain({ ...g.coarse, heights: decimetres(g.coarse.heights) }, g.tile)
  for (const [key, b] of g.blocks) { const [tx, tz] = key.split(',').map(Number); t.addTile(tx, tz, { step: b.step, cols: b.cols, dm: b.dm }) }
  return (x, z) => t.rawHeightAt(x, z)
}
