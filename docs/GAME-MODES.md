# Game modes

One city, several games. The engine (`src/game.ts`: the city, the bike, traffic, the HUD, the GPS, the pause menu)
hosts exactly one **game mode** at a time and asks it — never "which game is this?" — what to do at each seam.

| game | id | asked for by | code |
|---|---|---|---|
| The delivery game (default) | `delivery` | nothing (the last registry entry) | `src/game/delivery-mode.ts`, rules in `src/game/delivery.ts` |
| Tour mode | `tour` | `?tour=<id>` / `?tour=free`, Dandyhorse's tour variant | `src/game/tour-mode.ts`, tours in `src/game/tour.ts` |
| Grand Theft Bicycle | `gtb` | `?gtb=1` | `src/gtb/mode.ts` (dynamic import), the game in `src/gtb/` (docs/GTB.md) |

`?game=<id>` asks for any of them by id (`?game=gtb`, `?game=tour` opens the tour picker, `?game=delivery`).
Not `?mode=` — that is the input mode (couch, trainer).

## The pieces

- **`src/game/mode.ts`** — the interface, documented member by member. Read it first.
  - `GameEntry`: the static part — `id`, `wants(opts)`, `replaces` (what host features it turns off: the landmark
    card, the welcome screen), `testkit`, and `create(host, setup) → GameMode | Promise<GameMode>`.
  - `GameMode`: the hooks, all optional.
  - `ModeHost`: what the engine offers (built once in game.ts, `modeHost()`).
  - `GameSetup`: the game's settings from the URL (city, region, platform, route, speedup, autoAccept, time, tour…).
- **`src/game/games.ts`** — the registry: one line per game, first `wants` wins, last is the default.
- **`src/game/testkit.ts`** — test-only cruise control and ghost traffic for the headless tools.

## The hooks (GameMode)

| hook | when | who uses it |
|---|---|---|
| `start()` | the loading screen is gone | GTB (loads src/gtb, title card), tour (first banner) |
| `tick(dt)` | every frame; dt 0 while paused/big map, NOT while held | GTB runtime |
| `step(dt, f)` | each ridden frame, with `{at, heading, held, loading, aboard, frame}` | delivery (job clock, eat pill, compass, pins), tour (guide, sights) |
| `key(e) → consumed` | keydown, capture phase, after the pause menu's Escape | GTB |
| `held()` | the rider is held still | GTB dialogue, tour picker |
| `modal()` | the mode's own modal is up: Escape is its | GTB phone/menus |
| `waypoint() → {at, sticky}` | GPS ownership: non-null = the route is the mode's, no "You have arrived"; sticky = put back after N / a pin / boarding | GTB, tour (sticky); delivery (not sticky) |
| `plan(rides, from, to)` | the mode's own route planner | tour (`tourEdgeCost`, no tunnels) |
| `gpsLine(line, left)` | the GPS pill: string replaces, null hides, undefined keeps | GTB label, tour "Stop n/N", delivery hides it during a job |
| `menu()` | pause-menu entries | Tour, Deliveries |
| `actions()` / `act(id)` | Dandyhorse phone buttons (`first` = before the engine's) | delivery `eat`, tour `end` / `ride-on` |
| `collided()` | the rider bumped a car or walker | delivery (fragile items) |
| `jumped() → note` | a map jump; the note joins the banner | delivery forfeit |
| `fare(dollars)` | a transit fare | delivery takings |
| `record()` / `clearRecord()` | end screen lines / its Done | delivery jobs, tours |
| `camera(dt, eye, look, at, heading)` | over the ground chase camera | GTB cutscenes |

## What the engine offers (ModeHost)

The rider (pos, heading, speed, travelled, riderY, `time` = the mode's clock, `ridden`), places (toLocal/toLatLon,
groundY, landmarks, places, `city` queries: buildingsNear, streetPoint, junctionNear, builtAt, nameAt, clearBehind),
the GPS (setWaypoint, route, waypointDistance), the ride (setSpeedFactor, halt, teleport, jumpTo, energy,
refillEnergy, paused, frozen), the rider's look (setBikeColour, dressRider), walkers and cars, the HUD (banner, note,
action, setBlips, setPins, beacon, sound, imperial, touch, toGo/far/clock), telemetry, endSession, testkit. Each
member is there because a mode uses it; add one only with its first user.

## On the bike or on foot (src/game/locomotion.ts)

An engine feature, so every game has it. **Q** (or the menu's *Get off the bike* / *Get on the bike*) brakes the ride to a
stop, the body gets off or on (render/rider.ts `switchTo`, animated: foot down, the leg over the back wheel, a step to
the side), and the controls and the ride model follow: watts on the bike, a belt speed on foot, where ↑/↓ step through
stand, walk, jog, run and sprint (`LocalControls.FOOT_GAITS`). On foot the player keeps to the cycling ride graph. The
hardware never switches: on a platform's trainer or treadmill (`opts.platform`) the request is refused.

- `host.locomotion()`, `host.switchingLocomotion()`, `host.setLocomotion('foot' | 'bike', { bike: 'park' | 'hide', bikeAt })`
- `host.parkedBike()`: where the player's own bike was left standing
- `host.standingBike(spot, look)`: an unoccupied bike in the street, upright, the kit model the player rides
  (render/standing-bikes.ts); `remove()` when done
- `host.swapBike(bikeAt, look)`: get off, walk to the empty bike at `bikeAt` (remove your own standing bike there first),
  get on; resolves with the handle of the bike left behind. No bikejacking: only empty bikes are swapped onto.
- `GameMode.locomotion?(to)`: return a reason to refuse a switch (shown as a note), or null.

`window.__loco` (request, swap, kind) and `window.__rider` are the debug handles; `tools/loco-shot.mjs` photographs it.

## What still lives in game.ts, and why

- **The city queries** (`cityQueries`: named junctions, building door points, built tiles) — they read the street
  graph and the baked tiles, which are the engine's. Marked `// MODE:`.
- **`step` is called inside the life block** (after the traffic update, before collisions) — exactly where the
  delivery game always ran, so `?off=life` stops a mode's step too. Marked `// MODE:`.
- **The scenic preplanned routes** (`?routes=1`, the `tour` variable in game.ts) — a GPS feature of every game, not
  tour mode.
- **The end screen's shape** (`EndRecord.deliveries` is required): the engine passes `deliveries: []` and spreads the
  mode's `record()` over it.
- **`opts.gtb` / `opts.tour`** remain game()'s inputs (main.ts sets them); only `games.ts` reads them.
- The probe hooks: `window.__delivery` (delivery mode), `__tour()` (tour mode), `__gtb`, `__gtbWorld`, `__gtbRuntime`,
  `__gtbCine` (GTB), `__testkit` (`?testkit=1` or a game with `testkit: true`).

## Make a new game: checklist

1. `src/<game>/mode.ts` exporting `create<Game>Mode(host: ModeHost, setup: GameSetup): GameMode`. Import from
   `src/game/mode.ts` for types only; never import game.ts.
2. Keep heavy code behind `import()` in `start()` if the game is optional, as GTB does.
3. One line in `src/game/games.ts`, above the delivery entry:
   `{ id: 'mygame', wants: (o) => o.game === 'mygame', replaces: { welcome: true }, create: (h, s) => import('../mygame/mode.ts').then((m) => m.createMyGameMode(h, s)) }`
4. Own the GPS with `waypoint()` (sticky if the rider must not drop it) and announce your own arrivals.
5. Hold the rider with `held()`, never by pausing the engine.
6. If you need something the host lacks, add it to `ModeHost` with a comment and implement it in game.ts `modeHost()`
   — that is the only change to game.ts a new game should need.
7. Smoke: `node tools/mode-smoke.mjs all` (add a probe for your game there), `npx vitest run --dir tests game-boundary`.
