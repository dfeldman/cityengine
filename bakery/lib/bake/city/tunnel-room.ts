/**
 * Lowers the open streets that lead into a tunnel to the floor of their trench, then the street tunnels where a street over them, or
 * ground that was made after them, leaves too little room. After all passes that set the heights of streets and ground.
 *
 * Takes: kept, bandAt, streetRegion, proj, shipped.
 */
import { inRing } from '../../city-model/ground/terrain-tweaks.ts'
import { deckZoneRings } from '../deck-zone-rings.ts'
import { roomUnderStreets, streetsOnTrenchFloor } from '../tunnel-room.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  const { rings } = deckZoneRings(s.streetRegion.deckZones ?? [], s.bandAt, (q) => s.proj.toLocal(q))
  // (the ground as the tiles carry it: where they carry the coarse one, `fineGround` is not what the game stands on)
  const ground = (x: number, z: number): number => s.shipped.heightAt(x, z)
  const say = (name: string, why: string): void => console.log(`  ${name}: ${why}`)
  streetsOnTrenchFloor(s.kept, ground, say)
  roomUnderStreets(s.kept, ground, (x, z) => s.bandAt(x, z) || rings.some((r: number[]) => r.length > 0 && inRing(r, x, z)), say)
}
