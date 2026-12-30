# Pier 14, San Francisco

Railings, lamps, swivel seats, and a deck to ride on from the Embarcadero to the tip and back. Begun 30 December 2026, not finished: the code is on the branch `pier14-walk`
(`geo/landmarks/sf_pier14.hpp`, `tests/pier14_test.cpp`, `tests/pier14_ride.cpp`), cut from master on that day. Not merged, not seen by the owner.

Works: the ride simulation, promenade to tip and back, 2 of 2; pushed against the rail and let go, 12 of 12 came back to a street (10 of them by the game's rescue).

- [ ] Entrance, left side: the apron (x -9.8..-3, z -15.6..2.1) stands as a white slab up to 0.8 m over the paving. Idea: cut it to x > -3.5 for z < -5, with the iron rail along it, and slope the wing from x -9.8 (y 1.64) up to x -5.
- [ ] The tip: the city's old round drum (footway loop, edges 76766 and 76767) still shows through the deck. Cause unknown; look at what else draws round foot loops.
- [ ] A dark diagonal line across the apron towards the gate. Cause unknown.
- [ ] The concrete looks nearly white in the sun; the photographs are grey-beige (`CONC`).
- [ ] Seats: spacing and number are guesses from photographs, as are the lengths of piles and wall.
- [ ] A night picture: do the lamps light?
- [ ] `free_world.hpp`, `fills()`: water does not block where a floor lies underfoot. Shared by all cities: run free_rider_test, ride_run_test, model_walks_test, profile_test, roof_slabs_test and landmarks_test.
- [ ] Add `pier14_test` to `tools/check.sh`; see whether the packs need the new files declared.
- [ ] The levels of the deck (`runtime/data/cities/san-francisco/profile/ground.json`) come into the game with the next bake of San Francisco.
