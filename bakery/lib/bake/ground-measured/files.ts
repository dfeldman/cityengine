/**
 * The ground as measured, before the map touches it, as files and back: what `ground-measured` hands to `city`. A step that measures
 * from another source writes the same files.
 *
 *   ground.json       the map, how far it reaches, the place and size of both grids, the ground under each landmark of the skyline,
 *                     and whom to credit
 *   coarse.bin        the coarse grid's heights, m above the sea, row by row: Float64
 *   fine.bin          the fine grid's: Float64
 *   lidar-posts.bin   1 for each post of the fine grid that lidar measured, else 0; empty where the map has no lidar
 *
 * All little-endian. The grids' steps are in ../sizes.ts.
 */
import type { State } from '../city/state.ts'
import { exactText } from '../exact.ts'
import { FINE_STEP } from '../sizes.ts'

const HEAD = ['ext', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'skylineGround', 'terrainCredit'] as const
type Head = Pick<State, (typeof HEAD)[number]> & { map: string }

const bytesOf = (a: Float64Array | Uint8Array): Uint8Array => new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
/** (a copy of its own: a Buffer may be a view of the memory it shares with others, at any place in it) */
const copyOf = (bytes: Uint8Array): ArrayBuffer => new Uint8Array(bytes).buffer

export function* measuredParts(map: string, s: State): Generator<[string, Uint8Array[]]> {
  const head = { map, ...Object.fromEntries(HEAD.map((k) => [k, s[k]])) }
  yield ['ground.json', [new TextEncoder().encode(exactText(head, 'ground'))]]
  yield ['coarse.bin', [bytesOf(Float64Array.from(s.heights))]]
  yield ['fine.bin', [bytesOf(s.fine)]]
  yield ['lidar-posts.bin', [bytesOf(s.lidarPosts ?? new Uint8Array(0))]]
}

export function measuredOf(read: (file: string) => Uint8Array): { map: string; given: Partial<State> } {
  const { map, ...head } = JSON.parse(new TextDecoder().decode(read('ground.json'))) as Head
  const { cols, rows, fx0, fz0, fcols, frows } = head
  const heights = Array.from(new Float64Array(copyOf(read('coarse.bin')))), fine = new Float64Array(copyOf(read('fine.bin')))
  const posts = new Uint8Array(copyOf(read('lidar-posts.bin')))
  if (heights.length !== cols * rows || fine.length !== fcols * frows || (posts.length && posts.length !== fine.length)) throw new Error('the grids are not as long as ground.json says')
  const inFineGrid = (x: number, z: number): boolean => x >= fx0 && z >= fz0 && x <= fx0 + (fcols - 1) * FINE_STEP && z <= fz0 + (frows - 1) * FINE_STEP
  return { map, given: { ...head, heights, fine, lidarPosts: posts.length ? posts : null, inFineGrid } }
}
