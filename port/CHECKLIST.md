# Traced renderer: what must be there, each seen in a picture under the new light (owner's goal, 2026-12-22)

P = Paris, S = San Francisco. Tick with the picture's place. "code" = exists in port/, never confirmed in a picture.

| Thing | P | S | State |
|---|---|---|---|
| Birds, about 30 kinds, flying and foraging: seen close up | | | in port |
| Animals: critters, dogs on leads | | | in port |
| Feral cats | | - | |
| Deer on the outskirts | | | |
| Zoo animals (two sites P; bison S) | | | code |
| Seals (Pier 39) | - | | |
| Waves on the beach; beach crowd, sunbathers | - | | code |
| Camera Obscura | - | | |
| Jugglers and entertainers; buskers | | | buskers: code |
| Scooter and motorcycle riders, wheelchair users, prams, skaters | | | |
| Biking NPCs | | | |
| People: groups, own speeds, better motion, new outfits; MORE clothing (owner, 2026-12-22: more garments, or recolours per garment) | | | |
| Court players | | | code |
| Landmarks | | | |
| Statues, about 1000 modelled: spot checks in both cities | | | in port |
| The special GLB boats, one by one | - | | in port |
| Tunnels, overpasses, bridges | | | |
| Plants, trees, grass, topiary, ivy | | | |
| Murals (new; the other game's are the standard; our own or openly licensed art, credited) | | | new |
| Graffiti, litter | | | |
| Plastic bags blowing in the wind (new) | | | new |
| Steam from chimneys and street vents (new) | | | new |
| People react when hit | | | |
| Street furniture, bins, bags | | | |
| Restaurants with outdoor tables | | | |
| Airplanes, fixed balloon, travelling balloons | | | |
| Transit: buses, trams, cable cars, metro, ferries | | | |
| Fire engines, police: plenty of them | | | |
| Boats, moving and moored | | | |
| Shops: open doors, coloured frames (P: most cream), mannequins in clothing shops, real names | | | |
| Curtains in flats | | | |
| Louvre, parisCivic, every custom building in real materials | | | |
| Dusk and night: lit windows, lit signs and shopfronts, lamps that light the street | | | |
| Tours, deliveries, free ride; map and search | | | |
| Three views; hands-off riding for hours | | | |
| Credits for every maker | | | |

## Design choices to look at again
- No new sound. The few cues already in port/ (pickup, bump) are left as they are until the owner says.
- Shadows and mirror pictures are worked out without noise, so no frame blending is needed and the edges keep 4x smoothing.

## Traffic that never holds the rider up (owner, 2026-12-22: "in our old one you get stuck all the time")
How bikenyc does it (read from its code; write our own, copy nothing). It simulates real traffic, but in the rider's favour:
- Green wave: about once a second, when the rider moves, the signal ahead on their street (4-75 m) is held green until they are through.
- Calm start: for the first minute after a start or a jump the rider's own street and the next ones get no new cars, and the ones close by are taken away.
- Cars keep to the side away from the rider and leave a gap to filter past; ones behind overtake (change lane, speed up to the rider's speed + 1.2 m/s, harder acceleration).
- Cars yield where the rider's path will cross theirs within about 3.6 s, at crossings too.
- Few cars: at most ~158 within 265 m, one per ~30-150 m of lane by how busy the street is; ~1 in 5 vans, trucks and taxis stop by the kerb.
- A car that has waited 50 s away from a light is removed when nobody sees it.
| Traffic: green wave, calm start, filter gap, overtaking, yielding, stuck cars removed (both cities) | P | |
| Signals: realistic heads. Paris: slim dark poles, near side, small repeater at eye level; SF: mast arms, black backplates, yellow-framed or green heads. Built by the traffic helper (geo/signal_heads.hpp); judge in the new light, by day and night | P | |
| Shop interiors: a much better variety, high quality (owner, 2026-12-22: "looking a bit out of place" next to the new street). Several rooms per trade, real depth, own lamps, goods in the window, the new light's exposure by day, dusk, night | P | next free helper |
| Write-up: how the new rendering works and how its speed compares with the old one, with measured numbers (owner, 2026-12-22) | P | needs old/new frame times, same place, idle machine |
| Switches for every costly part of the new light (mirrors, shadow size/reach, bounced light, scanned walls, rooms behind glass, lamps, leaves), with an iPhone preset (owner, 2026-12-22) | P | quality.h + options menu + engine TraceOptions; each measured on its own |
