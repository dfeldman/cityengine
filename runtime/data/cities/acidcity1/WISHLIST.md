# AcidCity1: the owner's wishes

Pass mark: no crash, no memory leak; exercise as much of the codebase as possible. Every supported kind at least once (INVENTORY.md; one-off landmarks do not count), and "just MORE".
Rules: data and generator only (tools/acid/), no bake or runtime code changes; bugs and gaps go to CHECKLIST.md. All in the port-traced worktree.

Rounds, in order (one helper each, never two on make.py at once):

1. Town (done, gaps in CHECKLIST.md). Later asked: more Paris courtyards with narrow arches off the street, through and dead-end; try riding them. Owner saw few Haussmann buildings and no Paris civic ones (parisCivic is a builder, not a style; the game log said `parisCivic 0`): add whole Paris streets of Haussmann rows and several parisCivic buildings, and give each of the 35 styles a full row, not one lot. Non-Latin shop signs: try adding acidcity1 to runtime/assets/signs/scripts.json (data).
2. Seine bridges: upper and lower quay, tunnel, footbridge; measure gaps and rider dropped to tunnel level.
3. Park (first pass done, what is left is in CHECKLIST.md): all tree species (only palms show), many more plants, rocks, peacocks, waterfowl, critters (0 shown in an owner's run), ground holes (owner found none), sports courts of all types, playgrounds, waterfall (works in SF), fountains (0 shown), statues, walls and fences of all types.
4. Water and shore: populated beach with beachgoers as in SF, seals, boats, island, Alcatraz-like features, Sausalito houseboats and hill houses, SF-style piers with buildings standing on them (on piles, over water), marinas with rows of moored boats.
5. Levels and transit: all rideable transit including the Salesforce gondola; rooftop rideable parks like Salesforce Park; One Maritime Plaza (grassy plaza on top with a different building standing in it); copies of the Yerba Buena Center and Embarcadero Center pattern (hand-placed rideable deck on another building, reached from street level; both took long, Embarcadero likely does not work yet: record what fails); a steep valley; car-only and train tunnels with visible mouths at both ends; automatic road bores next to hand-styled tunnels (SF tunnels.json, tunnel-styles.json); Marin's generated tunnels. Acid Tunnel's west mouth is near x=165 z=180: the owner could not find an entrance, check.
6. La Defense corner: footbridges through buildings, overlapping each other; odd buildings.
7. Heavy and odd landmarks, rank by triangles first: Louvre, Camera Obscura (observe from inside), Philharmonie, Golden Gate Bridge (longer than the map: out over the sea), SF Japanese Tea Garden pieces. Also custom-built monuments that CONTAIN a statue (many in Paris), as distinct from a statue rendered directly: place several. Sutro Baths ruins on the rocky shore.
   Chinatown block (with round 7 or 9): Chinese signs (blank today: needs scripts.json), paper lanterns strung over the road, a gateway with guardian lions, Chinatown's particular plants (check the SF data for what they are).
8. Stations (Paris Guimard metro entrance among them), plain train stations, buses, heliport (area with many helicopters), stadium on the edge, cobblestones, bridle trail and other odd paths, a hand-added building with our own ID and no OSM ID (the fort under the Golden Gate is the example), far massing.
9. Ads, posters, graffiti, billboards, newsstands (each seen from the street), litter; people in every clothing item, wide variety; scooters, motorcycles, wheelchairs; all traffic lights (one set per city: a limit); crowded sky: planes, balloons, helicopters, blimps, birds.
10. Long hands-off rides over several seeds: crashes, memory growth, frame time (owner's run had long stretches of 50-75 ms frames, mostly in list building).

Seen by the owner, to fix or explain (round 8):
- 44.998063, -33.998369 (2 m up, facing 13): a Guimard Metropolitain entrance stands INSIDE a BART station entrance. Find which data places each; keep both, apart, and note whether the game should have refused the overlap.

Housekeeping (asked by the bake refactor session; it holds the upload of `osm` and `terrain-tiles` until done; do when no helper is baking):
- Move the invented `acidcity1/` entries out of bakery/sources/osm.json and terrain-tiles.json (and their tree files) into a source of their own, if possible without changing bake code. Never commit them into the real sources.
- Keep only the latest osm-area-acidcity1 list in bakery/sources/trees.

Tokyo corner (planned Tokyo elements; data and these plans only, no game or bake changes; put each in the data as OSM would tag it even where unsupported, and record what is drawn instead):
- cycle-only underpasses (Paris has a few, in as ordinary tunnels)
- triple-deck expressways
- sunken areas (holes) with open-air train stations in them
- covered shopping streets (arcades): probably unsupported
- stacked shops (several floors) and vertical signs: unsupported today
- a sunken open-air court after the Forum des Halles (asked by the runtime session): floor about 15 m down, shops round it on several levels, escalators, open sky, streets round the rim; tag floor by floor as OSM does (level=-5..0, indoor=*, steps level=-3;0)

The runtime session ("Port-traced refactor remaining work", local_47d1560a-fb2c-40fb-bd14-c69e47ca4b78) changes the runtime for Tokyo elements. We send it gaps (place, picture, what is missing) and do not change the game ourselves. Left-hand driving: do not judge one-ways, roundabouts, mast arms or van doors until its port-d branch is merged.

No airports are modelled. Sloping rivers are unsupported (flat levels only).

## Tokyo corner: change of aim (2026-12-29, owner via the runtime session)
Be READY for Tokyo; build no new features. The corner tests what exists. The Forum-style sunken court is no longer wanted as a build target.
- Test: three road levels in one place; narrow alleys under 4 m without pavement; streets without names; canal between concrete walls; cycle underpass; left-hand driving.
- Send the runtime session what is BROKEN (crash, wrong height, rider stuck/falling, floating things, wrong road side); list unsupported things separately.
- Its list: todo/RUNTIME-LEFT.md, group 9.

## Cemeteries (owner, 2026-12-29)
- Every cemetery kind: Paris style, US military (Presidio), pet cemetery (Presidio), any others the runtime/bake knows (grep "cemeter").
- Check the log line "[cemeteries] 3 cemeteries in the manifest ... (range 0 m)": are they Acid City's, and does range 0 mean none are drawn?

## Golf course (owner, 2026-12-29)
- A golf course with whatever the bake and runtime support (greens, tees, bunkers, fairways, water hazards, flags, golfers). SF references: Presidio, Lincoln Park.

## Level faults from round 6 (2026-12-30)
- (1011,113), (874,354), (879,402): bakery bridges.ts ramps joining streets up by 5.5 m per layer before listed-walkways lowers the deck. Data work-round: drop bridge/layer on ways that start at the ground (walkways.json sets bridge itself). DONE in round 8 for (874,354) and (879,402): gone from the ride graph.
- Decided with the runtime session: keep (1011,113) as it is; work round only (874,354) and (879,402), after the round 7 helper has finished with make.py.

## Chinese signs (from the runtime session, 2026-12-30)
- Names in other scripts are pre-drawn by runtime/tools/sign-scripts.py into one shared picture; acidcity1 is not in it. Keep the 20 Dragon Street shops as they are (they are the test case). Our sign overlay is removed (round 10).

## Challenge cases (from the runtime session, relaying the owner, 2026-12-30)
"When we see a challenging situation, we should add it to Acid City." Smallest form each; keep a list of case + place (x,z) so the runtime session can photograph all after large merges. No hurry; no Mac build or long ride for it.
1. 3 m foot path low between two walls, higher-side wall 1-2 m thick (SF -6250,39). Path stays paved.
2. Street along a 13 m ground step with no wall in the map (Rue Fresnel 48.86375,2.29467). One straight wall with coping, pavement ends at its foot, no teeth/ragged stone. Once banks.close on + limestone, once SF style.
3. Landmark roadPortal (painted blind mouth) on the mouth of a ridable tunnel (Tuileries). Way open.
4. Large building over an 8 m pit under half of it (Orangerie). Not sunk to its eaves.
5. Two tunnels side by side, one pier, ride each (Broadway). No wall across, no ride line in pier.
6. Bridge underside seen from a street below, road painted on top (Paris -4757,-2864). No black teeth.
Test (not a place): menu change acidcity1 <-> San Francisco (ENGINE_DO "city <id>"): no crash, own lamps and metro entrances.
Correction (owner, via runtime session): build no new tunnels. Case 3: only put a roadPortal landmark on the Acid Tunnel mouth (478,180), other mouth (165,180) left plain. Case 5: the existing Broadway twin at (1110,655) is the case; only check (no wall across either tube, no ride line in pier).

## More challenge cases (runtime session for the owner, 2026-12-30). Same rules; skip mere missing features; if already there, note the place.
7. Raised road forking into two decks at slightly different heights, then two merging (SF 37.768,-122.396; Paris 48.820,2.326). No step, no road through the other, wheels on road.
8. Raised road with parked+moving cars and walkers, seen from the kerb. Wheels/feet on surface, no road flicker at distance.
9. Arcade: covered walk with shops behind (Paris 48.84053,2.31821; SF 37.76895,-122.44960). Fronts behind arches, no blank wall, no thin beams in the air (48.872143,2.301235, open).
10. House on a steep street, ground storey partly below ground, with a shop. Door/window not sunk.
11. Steep street with cross street and kerbs (rue des Martyrs; fails kerb_test). No kerb step across the way.
12. Hole/sunken yard with entertainers' spot, scooter stand, zoo paddock at its edge. Nothing in the air.
13. 200-400 m model across 2-3 tiles on uneven ground, approached from far. Whole, once, not buried.
14. Garden basin in a park (Halles): water with rim, not a pool with lanes.
15. hand-boats.json now works in every city: a houseboat in the river, a boat in the bay, one in the canal.
16. Flat roof on posts by a street (bus station roof (886,928), keep) + one petrol station canopy.
17. City `start` on a street joined from several map edges: ride starts there, not mid edge list.
Tests: same ride twice is the same (fixed seed); ride every tunnel, pictures 10 m before and inside each mouth.

## Purpose (owner, via runtime session, 2026-12-30)
Very small, quick to bake and load, holding most hard cases, to iterate without a whole real city. Smallest form, close together or on existing ground, no scenery. Each round: record full bake time, bake time after changing one case, game load time; say if a round makes them clearly longer. If too large by now, a cut-out with only the hard cases beats another district.

## AcidCity2 (answer RELAYED by the runtime session as the owner's, 2026-12-30; confirm with owner before building)
"We can make AcidCity2 a smaller variant. Maybe AcidCity3 will be a HUGE one... we can wait on that."
- acidcity2: own small city, only hard cases (the 17 first); acidcity1 unchanged; acidcity3 waits.
- Advice: ~600 x 600 m (9-16 tiles), bake+load about a minute; each case on a numbered plot along one street (one ride passes all); places as a list file (number, x, z, camera, what must be seen) for one-command photos; copy tunnel, twin tunnel, bridge fork, arcade from acidcity1.
- No bakes until the runtime session says its builds are done; then one at a time.

## Case 18 (bake session, 2026-12-30): tunnel-room
A bored street tunnel of 100 m or more with a street along it 2-3 m over its road (new pass bakery/lib/bake/tunnel-room.ts lowers it to 5.3 m under; not merged yet). For acidcity2.

## Trees and forests (owner, 2026-12-30)
"The acid test still has very few trees, and no forested regions. Can we add those to acidcity1." Done: round 13 of CHECKLIST.md (eight woods, a grove of each form, street trees).
