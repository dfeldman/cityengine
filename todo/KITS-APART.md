# The kits stay apart

The owner, 30 December 2026: critters, avatars, plants, rocks and cars once came from libraries of their own. Their code is in this repository now, but it stays logically separate
within the runtime. The rule: `runtime/README.md`. What follows was read off file names and includes, not from the code itself.

- **carkit** reaches out: `geo/carkit` includes `../parking.hpp` and `../words/thing_words.hpp`.
- **dogkit** reaches out: `geo/dogkit` includes `../dogs.hpp`; `dog_presets.hpp` and `dogs_spec.hpp` lie outside the folder.
- **critters and birds** have no folder: `critters.hpp`, `critters_presets.hpp`, `birds.hpp`, `birds_presets.hpp`, `bird_skin.hpp`, `waterfowl.hpp`, `zoo_species.hpp`.
- **rocks** have no folder: `rocks.hpp`, `boulders.hpp`, `cliffs.hpp`; where they lie is the city's business (`rock_places.hpp`).
- **plants**: `geo/treekit` (makes trees), `geo/veg` (places them, knows tiles and carriageways) and single files (`roses.hpp`, `topiary_cone.hpp`, `greens.hpp`, `grass_*.hpp`). Decide which is kit and which is city.
- **people**: `geo/avatarkit` is the kit; `cast*.hpp` and `people.hpp` lie beside it: our own bodies, or the city's crowd? Same question.
- **vehicles**: `moto.hpp`, `scooters.hpp`, `two_wheelers.hpp`, `work_vans.hpp` lie beside `geo/carkit`.
- The game still reads files from `~/assetkit` (trees, plants, their species files) and `~/avatarkit` (`public/mh`, `src/body/mhbase.json`): keys `kits/...` in `runtime/data/files`. Today they are found by a path to the home folder. Either they join the assets, or a script makes explicit symlinks to the two repositories (the owner: no submodules).
- A check would keep it so: no file of a kit's folder includes anything but the small shared helpers.
