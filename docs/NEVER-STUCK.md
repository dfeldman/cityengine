# Never stuck: how the rider keeps moving

The game must run **indefinitely with no input**. Players are on an exercise bike or trainer and may have to get
off the bike to touch the computer (owner, 2026-12-04). So every way something can stop the rider needs a
guaranteed release, and the release must look as natural as possible. Collisions with moving traffic should
also be rare, because a rider cannot dodge them.

This page covers the layers, in the order they act, where each lives, and how to test them. The code comments
next to each mechanism have the history (owner quotes, BUGS.md numbers, measurements).

## The principle

1. **Avoid.** Traffic plans so that it rarely stands in the rider's path or drives into it.
2. **Go round.** The rider weaves round whatever does stand in the way, inside the street.
3. **Wait briefly.** When there is no way round, the rider is held behind it, like a real cyclist.
4. **Pass through.** A hold that lasts too long ends: the obstacle stops being solid to the rider, who creeps
   through it.

Steps 1–3 should handle nearly everything. Step 4 is the backstop, and every obstacle type must reach it.

## Layer 1: traffic stays out of the rider's way (src/sim/traffic.ts)

| Mechanism | Where | What it does |
|---|---|---|
| Junction hold | `mayEnter` → `crossesRider` | A car is not let into a junction if its curve through the junction comes within a body's width of the rider's path while it would still be there. The check uses timing (`clearIn`, `reach`). It never holds a car already committed, and a rider standing at the corner holds nothing. |
| Rider in lane | `drive`, `'rider in lane'` | Cars follow a rider in their lane, and stop for a stopped rider anywhere in their swept path. |
| Pass a stopped rider | `drive`, `passLane` | Where the street has room, the car at the head of a queue pulls out round a standing rider instead of queuing behind them (BUGS.md #323). |
| Descent | `drive`, `DESCENT` | Downhill, a car ahead of the rider speeds up instead of holding them. |
| Car–car valves | `LOOK_PATIENCE`, release valve in `update` | A car standing 10 s stops looking ahead in a junction, and a car standing 35 s out of sight is removed. Rings of queues never seize the city for good. |

The crowd (`src/sim/crowd.ts`) has walkers step aside for an approaching rider, and stop if there is no room.
**Crowd cyclists do not yield to the rider**, which is why they need the rider-side handling below.

## Layer 2: the rider goes round (src/sim/traffic.ts, src/game.ts)

| Mechanism | Where | What it does |
|---|---|---|
| Weave | `Traffic.weave` | Looks along the rider's path and marks the strips across the street that are blocked by standing or crawling vehicles, and by crowd cyclists that are standing, slow, or coming at the rider (passed in by `cyclistBodies` in game.ts). Picks the free strip nearest where the rider would like to be (kept right), and holds that choice so the rider doesn't flip between two. Filtering down the centre line between two stopped lanes counts. |
| Side fence | `Traffic.alongside` | The weave may only move to strips the rider can reach without passing through a vehicle beside them. |
| Sidestep | `Navigator.sidestep` (src/sim/navigate.ts) | At a standstill, the bike edges sideways round what stopped it. |

## Layer 3: the rider waits, briefly

| Mechanism | Where | What it does |
|---|---|---|
| Leader hold | `Traffic.leaderFor` | Caps the rider's speed behind a vehicle in their lane, or anything standing in their path within 25 m. Moving cross traffic is left out on purpose: running a red can still cost you. |
| Cyclist hold | `cyclistAhead` in game.ts | Holds the rider behind a crowd cyclist in their strip, at its pace. |
| Solid step | `Traffic.solidAt`, `cyclistInside` in game.ts | A step that would put the rider inside a standing car, or a crowd cyclist, is undone. Cars and cyclists are solid. |
| Hint | `heldStill` in game.ts | After 8 s held (3 s face to face with a car), the HUD suggests U-turning. A hands-off rider can't act on it, so it is never the release. |

## Layer 4: the hold ends (the valves)

Every hold above has a time limit. These are what make "never stuck" true.

| Valve | Where | When | What happens |
|---|---|---|---|
| Vehicle valve | `leaderFor` (`squeeze`, `squeezeAfter`, `squeezeLate`) | Held by the same **standing** vehicle (under 2 m/s) for `squeezeAfter`: 2.5 s hands-off, 5 s otherwise. On the keyboard (`squeeze` off) it is `squeezeLate`, 15 s. Behind a **moving** vehicle, 20 s. | That vehicle is marked `passed`: it no longer holds the rider and is not solid to them. |
| Cyclist valve | `cyclistAhead` / `heldBy` in game.ts (`CYCLIST_VALVE`, `CYCLIST_PASSED`) | Held by the same crowd cyclist for 4 s, while it stands or comes at the rider within 3 m. | That cyclist is passable for 15 s, in the hold, the solid step and the weave alike. |
| Last resort | `stalled` / `STALL_LIMIT` in game.ts → `Traffic.squeezeAround` | The rider has been pedalling (asking to move) without moving 1 m for `STALL_LIMIT`: 3 s hands-off, 8 s otherwise. It doesn't matter what holds them. | Every standing vehicle (moving, parked or tram) within 10 m, and every crowd cyclist within 10 m, is let through. The rider creeps through at most 1.5 m/s while inside one (`Traffic.creeping`). |

The last resort is the guarantee. If a new kind of obstacle can stop the rider, **it must be released by
the last resort**, or a hands-off rider can be stuck behind it forever. Until 2026-12-04 the last resort only
released vehicles. A crowd cyclist queued behind a car, or one face to face with the rider, held a hands-off
rider for good. That was the most common permanent stall (the trainer soak measured 282–409 s).

## Collisions

A **moving** vehicle that hits the rider (`Traffic.update` returns collisions) knocks them over (`tumble`).
There are 4 s of grace, and the two ignore each other afterwards, so the vehicle drives on. Pedestrians and
dogs knock the rider over too, but only when the rider is riding at some speed. Crowd cyclists never do.
Standing vehicles are never a crash; they are solid instead (layer 3).

## Testing

- **`tools/trainer-soak.ts`**: the real game in Playwright, hands off at 180 W. It lists every stall of 2 s or
  more with what held the rider (`solid=`, `lead=`, `hold=`), and every crash with what caused it
  (`__ride().lastHit`). This is the test that matters. A stall over `--limit` exits with code 1. Use
  `--without=cyclistvalve` (or any `?without=` flag) for a before/after.
  `node --experimental-strip-types tools/trainer-soak.ts --city=paris-centre --at=48.8566,2.3522 --minutes=10`
- **`tools/rider-traffic-soak.ts`**: headless and quick (about 1 min per 15 game-minutes). A rider rides a
  random walk through a real city's traffic and counts hits, standing-vehicle valve firings, last-resort
  firings, seconds held, and the share of traffic standing near them. It has no crowd. Its rider ignores
  lights. **Single seeds are chaotic**: one change sends the whole run down another path. Compare totals over
  8 or more seeds. `WHY=1` prints each valve firing and hit with the vehicle's `why`/`refused`.
- **`tools/traffic-soak.ts`**: traffic only, with the rider fixed in place. It finds car–car jams that never
  clear.
- **`tests/traffic.test.ts`**: crossroads unit tests (run with `npx vitest run --dir tests tests/traffic.test.ts`).

## Tried and dropped (2026-12-04)

Both were measured with `rider-traffic-soak.ts` over 16 seeds (4 hours of riding) and showed no gain, so
neither is in the game:

- **A green light on demand.** As the rider approached, the lights would hold their green or cut the cross
  street's short, once per approach, by shifting the junction's cycle offset. Results: hits 6 → 9, valve
  firings 82 → 87, seconds held 147 → 149, standing traffic unchanged. (That soak's rider ignores lights, so it
  under-tests this rule.)
- **One lane at a time.** An oncoming car would move over to its own kerb and slow down for a rider in its
  strip. It made no difference, and its first version caused a hit, because the car was still pulling over at
  4 m/s when they met.

What the soaks did show: junction stalls are short (2–5 s). They happen behind cars waiting inside the junction
for room on the street beyond (`no room beyond`), and the vehicle valve ends them. The long stalls were all
crowd cyclists.

## Adding a new obstacle type

1. Decide whether it is a crash (moving and fast) or solid (standing or slow). Never both at once.
2. If solid, let the weave see it (`Traffic.weave`'s `others`), so the rider can go round it.
3. Give it a valve keyed to the specific obstacle, and make the last resort release it.
4. Run `trainer-soak.ts` where it is common, with and without your change, and look for stalls over 5 s.
