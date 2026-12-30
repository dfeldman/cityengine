# Game and ideas

Collected from old docs on 30 December 2026, not checked in the game: many items, above all those marked "[status unknown]", are probably done. Look before you start on one.
The source stands after each; its line numbers are those of the archived file.

## Sound

No open item found in these files.

## Game and interface

- Ride cable cars up the hills (hop on) and take the Salesforce gondola. (source: docs/archive/root/SF_PLAN.md, §10)
- Deliveries with choice: several offers with value and tip, hills as part of routing, neighbourhoods. (source: docs/archive/root/DIRECTION.md, §1)
- Goal and map of visited streets: "ride every street of the Marais". (source: docs/INTEGRATION.md, §5)
- Test a real trainer through the real bridge; confirm with the platform team that the on-screen direction pad prompt may stay. [status unknown] (source: docs/INTEGRATION.md, §9)
- No way back to "straight on" after choosing a turn. [status unknown] (source: docs/archive/root/BUGS.md, #83, line 1370)
- Debug key that opens Street View at the camera. [status unknown] (source: docs/archive/root/BUGS.md, #84, line 1393)
- Menu to choose the rider's figure and clothes. [status unknown] (source: docs/archive/HUD.md, line 82)
- A train out of one city into the other (Caltrain to Paris) as the way between them; an idea of the owner's. (source: docs/archive/PROGRESS.md, line 275)
- iOS Safari squish: the likely cause is fixed (a turn or toolbar change during the long load) and tested in emulation only. No Xcode here, so not seen on a real iPhone. Owner to confirm. (source: docs/archive/root/PARIS_BUGS.md, #77, line 299)
- [P3] all transit is free, so we shouldn't SHOW free. we could show distance (source: docs/archive/root/PARIS_BUGS.md, #181, line 533)
- [P3] we should make displayed speeds realistic by adjusting them down greatly, even while keeping the bike going far faster than is realistic to keep the game fun (source: docs/archive/root/PARIS_BUGS.md, #232, line 632)
- [P1] we lost our code for making multi-way decisions at intersecions somehow (source: docs/archive/root/PARIS_BUGS.md, #236, line 640)
- [P1] despite mulitpl efix attempts the rider still misses scheudled turns sometimes (source: docs/archive/root/PARIS_BUGS.md, #237, line 642)
- [P3] we should probably just suppress delivery orders if the player is in a very large park (golden gate, the bois in paris), since even getting to the restaurant will take forever. probably on bridges too (source: docs/archive/root/PARIS_BUGS.md, #238, line 644)
- [P3] if you take transit on a tour it should highlight a station near where you're going next (source: docs/archive/root/PARIS_BUGS.md, #271, line 699)

## Other cities

- Tokyo order of work: a Nihonbashi test area (35.670-35.688, 139.760-139.778), left-hand traffic, terrain and PLATEAU readers, small mixed buildings and vertical signs (judge the look here), temple kit and Asakusa, then the core. (source: docs/TOKYO.md, §10)
- Tokyo, before shipping: read PLATEAU's per-ward licence, GSI and Tokyo Metro terms, trademark rules for towers and shop brands; owner to confirm the eastern core without Shibuya and about 180 landmarks. (source: docs/TOKYO.md, §9-10)
- Chicago is unrecognisable: far more varied buildings, more signals, double-leaf bascule bridges with tender houses, Michigan Avenue most of all. (source: docs/archive/root/PLAN.md, line 31 and item M, line 785)
- New York: pavements too wide, carriageways too narrow, benches scattered; Brooklyn brownstones with stoops, basement storey, bracketed cornice and front-garden railings. (source: docs/archive/root/PLAN.md, line 35 and item N, line 800)
- More and larger cities. (source: docs/archive/root/DIRECTION.md, §2)

## Ideas, not decided

- Dock the bike at Velib' or Bay Wheels stations, get off, walk about, get on again (the owner: not sure it is wanted). (source: docs/archive/runtime/CHECKLIST.md)
- "Finds", small riddles at real places: not now, perhaps never (also a question in RUNTIME-LEFT). (source: docs/archive/runtime/CHECKLIST.md)
- Better collision with small street things: postponed by the owner, do not add. (source: docs/archive/runtime/CHECKLIST.md)
- Free riding on motorways stays allowed for now; a second rented machine: not now. (source: docs/archive/runtime/CHECKLIST.md)
- Ask the owner: boarding by itself after 5 s at a stop; low fences round 30 % of Paris tree beds; old setts and other pavement choices; flower boxes on 5 % of balconies. (source: docs/archive/runtime/CHECKLIST.md)
- A write-up of the new rendering with measured speed against the old one (RENDERER.md exists; the comparison on an idle machine is not confirmed). (source: docs/archive/runtime/CHECKLIST.md)

## Other

- Golden Gate Park: search for missing paths and objects, 33 squares (11 begun, 22 not) [status unknown] (source: docs/ggp-grid.csv)
- 331 Paris buildings with a road passing under or through them and no model: check that one can ride through [status unknown] (source: docs/landmarks/PARIS-OVER-ROADS.md)
- About 90 SF parks, gardens and plazas marked to do (Fort Mason, Marina Green, Alta Plaza, Lafayette Park, Alamo Square, Washington Square, Huntington Park, South Park, Embarcadero Plaza, ...); garden work may have covered some [status unknown] (source: docs/sf-buildings.csv)
- Powell Street and Union Square/Market Street stations: street entrances [status unknown] (source: docs/sf-buildings.csv)
- Bois de Vincennes: gardens never seen in a baked map [status unknown] (source: docs/archive/MODEL-BRIEFS-PARIS.md, MODEL-VINCENNES)
- Junctions found faulty by the junction audit: run it again on the new road code [status unknown] (source: docs/junction-audit.json)
