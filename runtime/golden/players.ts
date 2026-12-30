// GOLDEN: runtime/geo/sim/players.hpp <- src/sim/players.ts CourtPlayers: every sport at several places, 90 s at 1/30 s, one row a second.
//   npx vite-node runtime/golden/players.ts   -> runtime/golden/out/players.json
import { mkdirSync, writeFileSync } from 'node:fs'
import { CourtPlayers } from '../../src/sim/players.ts'

const SPORTS: [string, number, number, boolean?][] = [['tennis', 23.77, 10.97], ['tennis', 18, 8], ['pickleball', 13.41, 6.1], ['padel', 20, 10], ['basketball', 28, 15], ['basketball', 14, 15, true], ['basketball', 15, 7.5, true],
  ['volleyball', 18, 9], ['four_square', 5, 5], ['playground', 20, 14], ['american_football', 100, 48]]
const courts: any[] = []
SPORTS.forEach(([sport, len, wid, half], i) => { for (let k = 0; k < 4; k++) courts.push({ sport, x: 13.37 * i - 50 + k * 7.1, z: -40 + 21.9 * k + i * 1.7, heading: (i * 0.7 + k * 1.9) % 6.28, len, wid, half: !!half }) })
const cp = new CourtPlayers(), rows: any[] = []
for (let f = 0; f < 90 * 30; f++) {
  const ws = cp.update(f % 200 === 199 ? 0.21 : 1 / 30, { x: 0, z: 0 }, courts)
  if (f % 30 === 0) rows.push({ w: ws.flatMap((w) => [w.id, w.at.x, w.at.z, w.heading, w.speed, w.phase]), b: cp.balls.flatMap((b) => [b.x, b.z, b.y, b.d, ...b.colour]), ...(f ? {} : { looks: ws.map((w) => [w.height, w.look.skin, w.look.hair, w.look.top, w.look.bottom]) }) })
}
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/players.json', JSON.stringify({ courts, rows }))
console.log('players golden:', courts.length, 'courts', rows[0].w.length / 6, 'players', rows.length, 'rows')
