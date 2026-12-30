# Life census, 2026-11-28

Are the creatures, vehicles and wall dressing actually appearing, and at the designed rates? Measured with
`tools/life-census.ts` at the **phone tier (Settings → Quality: Medium, the owner's Chrome)**, default settings, no forcing
flags. It jumps the rider every 300 m along tours, waits for tiles and 6 s of crowd/traffic refill, and counts what is
drawn near the rider. Then it visits every herd. Raw samples: `docs/shots/census/<city>-phone.json`.

Runs: SF waterfront, mission-castro-haight, golden-gate-park, twin-peaks (40 km, 135 stops) plus a re-run of 17 km.
Paris right-bank, canal, bois, versailles (39 km, 129 stops) plus canal and latin (6 km).

| System | Designed | Gate at Medium | Measured | Verdict |
|---|---|---|---|---|
| **Litter** (leaves, junk, gum, prints, mud) | `LITTER_PLACES` amounts, 34 m draw | **OFF**: Auto is High only (game.ts:459) | n/a | **Not seen at Medium** unless Settings → Litter = On |
| **Graffiti** (litter shader `tags`) | heaviest in Mission, Canal St-Martin, Barbès, Tenderloin | **OFF**, same gate | n/a | **Not seen at Medium** |
| Wild posting (bill rows, flyers) | 3.5% of street walls (12% with no shops), SF ×2.5 | on | a wall within 60 m at **7%** of Paris stops, **23%** of SF stops | Lower than the raw rate suggests; which filter (`WILD_STYLES`, `facesStreet`, `minWall`) cuts it most not checked |
| Ground birds (birdkit) | street 0.28 / park 0.45 / wood 0.9 per 160 m cell | on | drawn at **63%** of stops in both cities; 16 species in each | OK: ~2 cells inside the 95 m draw at street 0.28 predicts ~50%, more in parks |
| Critters | squirrels near trees, rabbits, foxes, coyotes | on | drawn at **59–69%** of stops; ~80% squirrels; foxes and coyotes 3–5 sightings per 40 km | OK (foxes/coyotes rare by design) |
| Cemetery cats | Montmartre, Père-Lachaise colonies | on | 5 groups at Père-Lachaise, 3 at Montmartre (all `catTabby`) | OK; not on any tour |
| Dogs on leads | `DOG_SHARE` 8% SF, 5% Paris; within 70 m; max 20 | on | **0.1–0.4 dogs on screen** on average; at 7–14% of stops | Share is right (6–7% of nearby walkers have one, all drawn). The census's 6 s settle undercounts walkers, but after 60 s still only **1–8 walkers are within 70 m** (Mission, Haight, Chinatown), so dogs are rare because the pavements near the rider are thin. Levers: `RANGE` 70 m, `DOG_SHARE`, crowd density |
| Two-wheelers | kick, vespa, moto, cruiser ≈ 8% of cars (Paris vespa-heavy) | on | **~7% of cars**; 3–6 drawn near the rider | OK |
| Helicopters | 2 per city, loiter within 1.3 km, 110–260 m up | on | median **0.9–1.2 km** away; in view 3–30% of samples (rough: post-jump camera, no occlusion) | Present, but ~12 m at 1 km is a **speck** (~15 px at 1080p) |
| Airliners | 35–80 s apart; SF 500–1400 m up, Paris 1500–2600 m | on | median **5–7 km** away, nearest 1–1.8 km; in view 6–38% | Present but **specks** |
| SF float planes | Richardson Bay loop | on | median **9–10 km** away; came within 1.5 km 5 times in 17 km | Only seen near Sausalito |
| SF hot-air balloons | 3, 240–560 m up, 3.2 km wrap box | on | median **4–6 km**, nearest ~370 m; in view 46% | Mostly specks |
| Zoo: giraffes, elephants, lions, flamingos (Paris) | load within 1.2 km, draw within 700 m | on | all ready, all enabled, camera 9–34 m off | OK |
| Peacocks (Bagatelle, Acclimatation, Parc Floral, Jardin des Plantes) | | on | all 8 clusters ready, 2–8 birds each | OK |
| Swans (Lac Inférieur, Daumesnil, Buttes-Chaumont, Grand Canal) | water patches | on | all 6 ready | OK |
| Geese (8 lakes, incl. Suisses) | | on | all 8 ready | OK |
| Rabbits (Invalides, Boulogne, Vincennes, St-Cloud) | | on | all ready; St-Cloud-1 sits 116 m off its path | OK |
| Deer, does, fawns (St-Cloud, Fausses-Reposes ×2) | 8 m from a path | on | all ready | OK |
| **Meudon deer, does, fawns, rabbits** | | on | load, but the **nearest rideable way is 620–780 m away** (the zoo draws to 700 m, through woods) | **Effectively never seen**: move the patches to a path |
| GGP bison | JFK Drive paddock | on | 9 ready, 105 m from JFK Drive | OK |
| SF Zoo lions, grizzlies | | on | the zoo is **outside the SF box** (the ride graph stops at lat 37.7356, north of Sloat); nearest way is the Great Highway at 600 m (lions) and 770 m (grizzlies) | Out of the playable area, as expected; they load uselessly (lions just inside the 700 m draw) |
| Sea lions (Pier 39 K-Dock/J-Dock) | static landmark | on | built (29.7k vertices), enabled, with rail and signs | OK |
| **Ducks** | none | — | **not in the code anywhere** | Missing |
| SF floating birds (swans, ducks, geese) | none | — | SF has no `zoo.ts` water birds at all (Stow Lake, Spreckels Lake, Lake Merced) | Missing |

## Why things feel rare
1. **Litter and graffiti are off at Medium on Auto.** If you've seen them, your Quality is High or Litter is set to On; then they need a visual check (not done).
2. **Aircraft are real but tiny.** Their median distance is 1 km (helicopters) to 6 km (airliners), so they cover a few pixels,
   and they're usually outside the 58° view. Bringing them closer or making them bigger is a matter of tuning
   `HELI_RANGE`, `JET_LATERAL`, `jetAlt`, `JET_SCALE` and `BALLOON_SPAN`.
3. **Dogs are limited by the 70 m `RANGE`** and by how few walkers are that close, not by `DOG_SHARE`.
4. **Herd placement.** Meudon (4 herds) and the SF Zoo are out of reach of the ride graph.

Not checked here: boats (river traffic, moored, SF ships), the beach crowd, cable-car riders, the Paris tethered balloons
and the Ferris wheels.
