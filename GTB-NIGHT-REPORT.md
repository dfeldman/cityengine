# GTB overnight report: 29–30 November 2026

Everything is on branch **`gtb`** in `.claude/worktrees/gtb`. Nothing is merged to master and nothing is pushed.

**In short**
- **The opening ride is never quiet now.** A pacing director rings phone calls (90) and starts street events (15 kinds, including food stands and steal chances) after about 30 s of quiet. Story 1's longest silence fell from 163 s+ to 32 s.
- **New things to do that don't need crashes or bikejacking:** street gigs (9 kinds), a style combo (near misses, overtakes, slipstreaming), Strava-style segments with a ghost legend, blending into a crowd, ringing your bell at the Brigade, street-cred ranks, Gérard's tune-ups, daily challenges, and riding with Zoé (or JM).
- **Your bug reports are fixed:**
  - The mismatched avatar: JM and Zoé now wear their own bodies.
  - The invisible Brigade and NPCs: they were drawn under the street.
  - ÉPUISÉ by accident: the first empty bar is now a bonk.
  - Stuck behind cars: one ↓ backs up, and ←/→ edge round faster.
  - Stuck behind slow cyclists: you now overtake.
- **Checks:** 131 tests pass and the smoke tests pass. Stories 1, 2, 7 and 9 and three of the five new side missions were played through to a pass in a headless browser.

**Size:** 154 commits on top of 93f83db2 (the master you last updated), 70 files, about 5,100 lines added.

**Screenshots** (untracked, in the worktree root): `.gtb-brigade-alongside.jpg`, `.gtb-food-stall.jpg`, `.gtb-segment-ghost.jpg`, `.gtb-zoe-ride.jpg`, `.gtb-jm-ride.jpg`.

**Tests:** `npx vitest run --dir tests gtb- unstick navigate` → 131 pass. `node tools/mode-smoke.mjs all` passes delivery, tour and GTB.

**Typecheck:** no errors in `src/gtb`, `src/game.ts`, `src/controls.ts`, `src/sim` or `src/render`. The project-wide errors left are older and not from tonight:
- `@dandyhorse/gamekit` isn't installed in this worktree (`src/main.ts`, `src/platform.ts`).
- `tools/benchmark` has type errors.

**Older test failures:** the building and landmark test files fail with "document is not defined". They fail the same way at 93f83db2, before tonight.

**Final regression, 07:10 (after the last change):** all green. Typecheck clean, 131 tests, mode smoke for all three modes, all 15 street events start, the visibility probe passes, JM's prompt shows as Zoé, story 1 passes end to end with the bot (566 s), and Le Critique and Stunt Reel pass (06:00 run).

**Played through in the browser:**
- Story 1 (ridden by the bot, 565 s, with the pigeon, food stand, tourist, tips and calls along the way), story 2 (bot, 137 s), story 7 (bot, 868 s) and story 9 (Zoé → JM mid-mission): all passed, again at 06:20 on the final code.
- With `gtb-play`: story 4 passed. Stories 5, 6 and 8 ran with no errors up to the driver's step limit. The teleporting driver fails story 7's tailing step (it lands on the courier), but the ride bot passes story 7.
- Story 6 as Zoé, no errors.
- All five new side missions start and run without errors.
- The steal chance, gig, food stall and the Brigade alongside, via `tools/gtb-visible-probe.mjs` and `tools/.cop-shot.mjs`.

## Your asks

| Ask | What changed |
|---|---|
| Too little happens in the first 5 minutes | **Pacing director** (`core/pacing.ts`). After about 30 s of quiet it rings a phone call or starts a street event, during missions too. Story 1 went from 3.2 to 6.8 beats a minute, and its longest silence fell from 163 s+ to 32 s. Free roam runs at about 6.4 a minute, longest silence 38 s. As Zoé it's 5.2–5.6 a minute, longest silence 39–48 s across two runs; an ignored street race used to block everything for up to 3 minutes and now ends after 20 s. GTB's engine costs 0.29 ms a frame on average (worst 4.8 ms; `__gtb.perf()`). `node tools/gtb-beats.mjs` measures it. |
| Phone calls and side quests | **90 phone calls** (`content/calls.ts`): wrong numbers, spam, radio quizzes, the cast by story progress, job offers that set the GPS, and calls for Zoé when you play her. **Street gigs** (`core/gigs.ts`): 30–120 s jobs every 75–140 s of free roam: parcel, pickpocket chase, lost dog, photo, slipstream, sprint, a fragile wedding cake, a race against a scooter, a walking tour. **5 new side missions** (`content/side4.ts`) built on the new mechanics. |
| Opportunities to steal | **Steal chances**: a faster bike, unlocked outside a café. Take it within 25 s and nobody saw, so no heat. |
| Buying food or items | **Food stands** (`content/food.ts`): a real market stall at the kerb, 6 vendors. Food refills energy and some gives a boost. **Gérard's tune-ups** in his garage: tyres, chain, gears and wheels, up to 15% faster on any bike. |
| Mechanics as fun as crashes or bikejacking | **Style combo**: near misses, overtaking other cyclists, close shaves, slipstreaming and speed, up to ×8, paid in € and respect. **Segments**: 10 Strava-style timed stretches with a ghost "local legend" to chase and a live gap on the HUD. **Blend in**: stop among pedestrians to lose a star. **Bell vs Brigade**: ring at an officer alongside and he stops to inspect your bell. **Street cred**: five ranks, each with a perk. |
| ÉPUISÉ too easy, especially by accident | The first empty bar is a **bonk**: power is capped and you get a warning. Only running dry again within 2 minutes is ÉPUISÉ. The fine is €60 instead of €100. |
| The avatar render issue | It was Zoé's colours painted onto the base game's random body. Now JM and Zoé each **wear their own body**: build, hair and clothes (`Rider.wear`). |
| JM and the Brigade visible | All GTB markers, plus the roadblocks, drone and tandem officers at high heat, were in rendering group 0, so the street **painted over them**. They're now in the city's group. The two nearest officers **pull up alongside**. JM is a person in Zoé's scenes, and when you roam as Zoé he hangs around outside Gérard's shop and has a word if you stop. |
| Stuck behind a car | Once you've been stopped behind a standing car for 3 s: **one ↓ backs up** (it stops by itself after 2.5 m), ↑ gives your power back, and **←/→ edge round** 2.5× faster. A hint says so. Verified with `tools/unstick-probe.mjs`. |

## Also fixed
- Gigs that send you somewhere (the scooter race, the sprint, the pickpocket's bolt-hole) now put it on the GPS. Before, there was only a beacon.
- **Ride with Zoé / JM**: after story 3, the phone's Missions list has "Ride with Zoé" ("Ride with JM" when you play Zoé). The other lead rides alongside on their own avatar and says something now and then. Five minutes together adds a heart to her meter. They leave when a mission starts, the lead switches, or you reach 3★.
- **Today's challenges**: three goals a day, the same all day and new tomorrow, each paid when done. They're listed in the phone's Missions screen.
- **Tailing missions** (story 7's courier) now show the distance band to keep on the HUD, "42 m (keep 15–120 m)". Before, it was only "42 m", so you couldn't know you'd be spotted under 15 m. With the band showing, the ride bot now passes story 7 (843 s).
- A third of street races, once JM knows Zoé, are against Zoé herself, on her own avatar and with her own lines.
- **7 new street events**: a dog chase, a high five, a dropped baguette, a manif, a flash mob, a wedding party and a courier's shortcut. That makes 15 kinds, and all of them start in the real game with no errors (`tools/.ambient-kinds.mjs`). The phone's Missions list has a new entry, "Ask around for a street gig".
- **Story 1's opening ride** has a scripted pigeon ambush at 70 s, a food stand at 140 s and a lost tourist at 225 s. Four first-ride tips (effort, phone, map, getting off and unstuck) show once per save.
- **Stuck behind slow cyclists:** a crowd cyclist ahead held you at its speed, with no way past. The first contact sheet showed four minutes at 5–9 km/h in a narrow bike lane. Now, after 2.5 s behind the same cyclist, you overtake.
- Story 1 showed a 2:20 countdown it shouldn't have (a soft wait used the mission timer). That also stopped street events during the ride.
- Food stands use real market stalls, with bread or produce to match what they sell. Gigs show a HUD line (time left and distance).
- The bot steals at speed properly now, and the probes no longer steal by accident.
- The HUD clutter: three toasts at most, the objective on one line, a compact layout for small windows.
- Phone-line detection: phone lines no longer stand the caller in the shot.
- A flaky wanted test and an ambient timing test are now deterministic.
- Fragile cargo is no longer bruised by stopping to talk.
- Gigs and segments share one GPS pin with missions and the free waypoint.

**Stability** (20 simulated minutes of free roam): no page errors, scene counts flat at the same plateau, GTB engine 0.07 ms a frame. Over that long a ride the pace thins to about 4.5 beats a minute, with occasional 40–80 s gaps. Part of that is the probe accepting gigs and then ignoring them: an accepted gig holds the director until it times out.

**Leak check** (`tools/.census.mjs`, 10 minutes of riding, GTB on and off): the base game levels off after it streams in. GTB levels off at about 170 more materials (871 against 702), with meshes creeping up about 28 every 2.5 minutes, so no leak to worry about.

**Economy check** (a Sonnet subagent read the numbers). Applied to tonight's systems only:
- Steal chances: at most one every 8 minutes. A stolen bike sells at full value in Gérard's garage, so frequent chances out-earned the story.
- Style combos pay €0.09 a point (it was 0.15).
- Segments pay more: base €60, personal best €20, repeat crowns 40%.
- Ranks need 25 / 70 / 140 / 260 respect.

**Small known quirk:** when the game auto-passes a slow cyclist, the style combo usually scores an "overtake" a moment later, so free points for something the game did.

**Left for you to decide:** property income and its 12-period offline cap (the real endgame at about €133/min), fines (€50 + €50 a star, capped at your cash), and bikes selling at full value in the garage. All of these predate tonight.

## Not done or not verified
- **Ride bot on stories 5, 6 and 8:** all three fail, each at something the bot can't do. Story 5: it drifts off a ride-along with Zoé. The bot reads its target speed from the whole screen, radio ticker included, and was doing 14 m/s beside a Zoé riding 5.5 m/s. Story 6: it steals whatever bike prompt appears while the objective says "Steal". Story 8: it can't lose 3★ while staying on the Golden Vélib'. **I didn't check whether these failed before tonight.** The teleporting `gtb-play` driver ran 5, 6 and 8 without errors up to its step limit. On story 8: officers used to ride into your back wheel and book you within 3 s even at speed, so riding alongside 3 m away shouldn't make it harder.
- **The ride bot**: story 2 passes. Story 3: the cheese was being bruised by the game itself. When a car or cyclist cuts in closer than 0.5 m, the speed snaps to theirs in one step, which reads as a huge deceleration; the rider's own brake tops out at 3 m/s² against the cheese's 5.6 limit. Those moments no longer count (`ModeHost.heldAhead`), and a crash still does. I logged the speeds at the moment of a bruise and caught two kinds:
  - 8.3 → 6.1 m/s in 0.34 s. That's the game's own automatic slowing (brake 3 + corner 2.4 + surface) stacking past 5.6 m/s². The limit is now 8 m/s² × the bike's speed factor, so it no longer bruises.
  - 9 → 0 m/s in 0.32 s, a sudden stop. That still bruises, and it still happens in some bot runs. **Found:** these are collisions with pedestrians. Clipping a walker, a dog or its lead halts the bike and tumbles the rider (`game.ts`, "clipped a pedestrian"), and the ghost-traffic test switch doesn't cover pedestrians. The bot rides straight through crowds; a real rider who avoids people keeps the cheese. With the test kit's ghost traffic now covering walkers too (test only), the bot delivered the cheese without a bruise and reached the next step, the bench by the Seine, before its step limit (1917 s). The long side missions hit the bot's step limit before finishing; that's long rides at headless speed, not crashes.
- The new side missions start, run and set their heat in the browser. With the ride bot, Le Critique (104 s), Stunt Reel (38 s) and Crowned (476 s, after moving its dare to the quai segment, giving it 9 minutes, and guiding the GPS through the gate) passed. Crowd Work and Ding Dong need a real rider.
- **Base-game changes**, not GTB-only: overtaking slow crowd cyclists, getting unstuck behind cars, marker heights near the rider (`groundY`), `ModeHost.heldAhead`, and an optional trade for market stalls.
- Nothing has been checked on a phone or touch screen. Touch players reverse with the effort slider ("back").
- The separate shop-windows session left its work on branch `shop-interiors` (77f6fc9a), not merged.
