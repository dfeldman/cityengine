/**
 * THE GAMES REGISTRY (src/game/mode.ts, docs/GAME-MODES.md): every game played in the city, one line each. game.ts
 * takes the first whose `wants` says yes; the last is the default. A new game is a folder of its own (src/<game>/)
 * with a `create` function, and one line here — loaded by dynamic import, so none of its code is fetched unless asked.
 */
import type { GameEntry, GameMode, GameSetup, ModeHost } from './mode.ts'
import { createDeliveryMode } from './delivery-mode.ts'
import { createTourMode } from './tour-mode.ts'

export const GAMES: GameEntry[] = [
  // Grand Theft Bicycle (docs/GTB.md): ?gtb=1 or ?game=gtb
  { id: 'gtb', wants: (o) => o.game === 'gtb' || (!o.game && !!o.gtb), replaces: { landmarkCard: true, welcome: true }, testkit: true,
    create: (host, setup) => import('../gtb/mode.ts').then((m) => m.createGtbMode(host, setup)) },
  // tour mode (src/game/tour.ts): ?tour=<id> or ?tour=free (main.ts picks the tour before the city loads)
  { id: 'tour', wants: (o) => o.game === 'tour' || (!o.game && !!o.tour), replaces: { landmarkCard: true, welcome: true },
    create: (host, setup) => createTourMode(host, setup) },
  // THE DELIVERY GAME (src/game/delivery.ts): the default
  { id: 'delivery', wants: () => true, replaces: {}, create: (host, setup) => createDeliveryMode(host, setup) },
]

/** The game asked for (the last entry when nothing else is). */
export function pickGame(o: { gtb?: boolean; tour?: unknown; game?: string }): GameEntry {
  return GAMES.find((g) => g.wants(o)) ?? GAMES[GAMES.length - 1]
}

/**
 * Make the entry's mode: `got` is called with it at once for a synchronous game, or when a dynamically imported one
 * arrives. The Promise resolves once it has (and rejects if the game failed to load).
 */
export function makeMode(entry: GameEntry, host: ModeHost, setup: GameSetup, got: (m: GameMode) => void): Promise<GameMode> {
  const made = entry.create(host, setup)
  if (made instanceof Promise) return made.then((m) => { got(m); return m })
  got(made)
  return Promise.resolve(made)
}

/** The mode in force before an asynchronous game has loaded: every hook left to the engine. */
export const NO_MODE: GameMode = { id: 'none' }
