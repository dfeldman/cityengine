/** The questions the bake asks OpenStreetMap, in the language of Overpass. A letter changed here is another file in the source `osm`: its name is the hash of the question. */
import type { Bbox } from './osm-answers.ts'

/**
 * Streets, buildings and the green bits, in one query.
 *
 * `highway` is filtered to what a person can actually ride or run on — no motorways, no slip roads, no
 * driveways — because a city you can steer through is made of streets, and offering a left turn onto a
 * motorway slip road would be both wrong and unrideable.
 *
 * `track` and `bridleway` joined the list for the hills's parks (user, 2026-09-22: "the stairs down to
 * the Presidio (and trail) are also huge for runners"): the Presidio's unpaved fire roads are `highway=track`
 * (five in the Presidio/Golden Gate Park box, mostly `tracktype=grade4/5`, one explicitly `bicycle=no`) and
 * without them here they were never fetched at all, regardless of what the ride graph would have done with
 * them. `bridleway` is added for the same reason though none actually exist tagged that way inside this box
 * today (Golden Gate Park's bridle trails are mapped as plain `footway`/`path`, not `highway=bridleway`) — it
 * costs nothing to ask for and stops a future edit from silently dropping one.
 */
/**
 * The WIDE query: what a city needs far beyond the blocks it models in detail — the roads, the railways, the
 * water and the coast (SF_PLAN.md: the box reaches the Bay Bridge and the Golden Gate so they can be ridden,
 * but nobody wants Oakland's buildings). Motorways come in only where they are a BRIDGE: the two bridges'
 * decks, not the freeway network, which a rider does not want and which clutters everything it touches.
 */
export function wideQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:240];
(
  way["highway"~"^(residential|living_street|unclassified|tertiary|secondary|primary|pedestrian|footway|path|track|bridleway|cycleway|service)$"]["area"!~"yes"](${box});
  way["highway"~"^(motorway|trunk|motorway_link|trunk_link)$"]["bridge"](${box});
  way["railway"~"^(rail|light_rail|tram|subway)$"](${box});
  way["natural"~"^(water|wood|coastline)$"](${box});
  way["waterway"="riverbank"](${box});
  way["man_made"="bridge"](${box});
  relation["natural"="water"](${box});
);
out geom qt;`
}

/**
 * The city in detail. WIDENED 2026-09-25 (owner: "we need motorways. as well as anything else form osm you
 * can think of that could possibly be useful").
 *
 * Motorways were excluded because a freeway is useless on a bike — true of RIDING one, every one is
 * `bicycle=no`, and false of DRAWING one. Their absence cost real work: the Golden Gate's walkways sit 18 m
 * below its deck and the fix (follow the carriageway you are bolted to) had nothing to follow, because along
 * the whole corridor we had 32 cycleways, 4 footways and NO roadway (BUGS.md #217, #218a). The Bay Bridge
 * works precisely BECAUSE its approaches are elevated motorways, which the wide query already carried.
 *
 * Also added, from the tag audit (#216) and the week's bugs: the sports enclosures the court kit needs
 * (#214a), sand/beach/shingle/bare_rock/reef/cliff for the beaches and the coast (#200, #206i), streams and
 * ditches for the culverts phantom overpasses cross (#189), retaining walls for the rip-rap (#200b), piers
 * and breakwaters, forts and batteries, and the 1,161 mapped street lamps we had been ignoring while
 * generating our own off the pavement width (#202).
 *
 * NOTHING IN THE QUERY STRING MAY BE A COMMENT. `lib/bake/osm-local.ts` parses this text to answer from the
 * local extract, and its parser does not know block comments — a commented query silently falls through to
 * PUBLIC OVERPASS, which on the first attempt meant 108 chunks of a 5.7 KB query against a 429ing server.
 * explanation lives here, above the string, for exactly that reason.
 */
export function cityQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:240];
(
  way["highway"~"^(motorway|motorway_link|trunk|trunk_link|residential|living_street|unclassified|tertiary|secondary|primary|primary_link|secondary_link|tertiary_link|pedestrian|footway|path|steps|track|bridleway|cycleway|service|busway)$"]["area"!~"yes"](${box});
  way["railway"~"^(rail|light_rail|tram|subway|funicular|narrow_gauge|disused)$"](${box});
  way["building"](${box});
  way["building:part"](${box});
  way["leisure"~"^(park|garden|pitch|nature_reserve|sports_centre|stadium|track|swimming_pool|playground|dog_park|marina|bandstand)$"](${box});
  way["landuse"~"^(grass|forest|meadow|cemetery|orchard|vineyard|recreation_ground|village_green|railway)$"](${box});
  way["natural"~"^(water|wood|scrub|sand|beach|shingle|bare_rock|reef|cliff|heath|grassland|wetland)$"](${box});
  way["waterway"~"^(riverbank|stream|ditch|canal|dam|weir)$"](${box});
  way["barrier"~"^(retaining_wall|city_wall|hedge)$"](${box});
  way["man_made"~"^(pier|breakwater|bridge|lighthouse|water_tower|storage_tank|chimney|windmill|obelisk)$"](${box});
  way["historic"~"^(fort|battery|ruins|memorial|monument|naval|castle)$"](${box});
  node["natural"~"^(tree|rock|spring)$"](${box});
  node["highway"~"^(street_lamp|traffic_signals|crossing|elevator|motorway_junction)$"](${box});
  node["amenity"~"^(waste_basket|bench|drinking_water|toilets|bicycle_parking|fountain|clock|shelter)$"](${box});
  node["man_made"~"^(lighthouse|water_tower|flagpole|obelisk|cross)$"](${box});
  node["historic"~"^(memorial|monument|fort|battery|ruins|wayside_cross|boundary_stone)$"](${box});
  node["railway"="level_crossing"](${box});
  node["tourism"~"^(artwork|viewpoint|information)$"](${box});
  node["name"]["shop"](${box});
  node["name"]["amenity"~"^(cafe|restaurant|bar|pub|pharmacy|bank|bakery|theatre|cinema|library|museum|post_office|hotel)$"](${box});
  node["name"]["tourism"~"^(museum|gallery|hotel|attraction)$"](${box});
  relation["natural"="water"](${box});
  relation["waterway"="riverbank"](${box});
  relation["leisure"~"^(park|garden|nature_reserve)$"](${box});
  relation["landuse"~"^(grass|forest|meadow|railway)$"](${box});
  relation["natural"~"^(wood|scrub|sand|beach|heath|grassland|wetland|bare_rock)$"](${box});
  relation["building"](${box});
  relation["leisure"~"^(pitch|sports_centre|stadium|track|swimming_pool|playground)$"](${box});
  relation["historic"~"^(fort|battery|ruins|castle)$"](${box});
  relation["man_made"~"^(pier|breakwater|bridge)$"](${box});
);
out geom qt;`
}

/**
 * The buildings beyond the city's box, for the fringe of plain massing round it — buildings only, and only
 * their outlines (parts would double them). Its own query, cached like the others.
 */
export function fringeQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:300];
(
  way["building"](${box});
);
out geom qt;`
}

/**
 * The `building:part`s mapped as RELATIONS (multipolygons) rather than ways. The main query asks for building
 * relations only, so every part relation was missing from every city: five of Golden Gateway Commons' 14 m houses
 * left holes in their block (2026-10-03). Its own query, so adding it did not change the main query's hash.
 */
export function partRelationsQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:180];
(
  relation["building:part"](${box});
);
out geom qt;`
}

/**
 * The small things that stand in a street and say where it is: a Guimard Métro entrance, a Wallace
 * fountain, a Morris column, a news kiosk, a bike-share dock — and the traffic signals, which are far denser
 * in some cities than any rule would guess. Its own query, so adding it did not change the main query's
 * hash and force every city to be fetched again.
 */
export function furnitureQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:120];
(
  node["railway"="subway_entrance"](${box});
  node["amenity"="drinking_water"](${box});
  node["advertising"="column"](${box});
  node["shop"="kiosk"](${box});
  node["amenity"="kiosk"](${box});
  node["amenity"="bicycle_rental"](${box});
  node["highway"="traffic_signals"](${box});
  node["railway"="tram_stop"](${box});
  node["advertising"="billboard"](${box});
  node["highway"="stop"](${box});
  node["highway"="bus_stop"](${box});
  node["amenity"="post_box"](${box});
  node["emergency"="fire_hydrant"](${box});
  node["emergency"="fire_alarm_box"](${box});
  node["amenity"="clock"](${box});
  node["amenity"="bicycle_parking"](${box});
  node["amenity"="motorcycle_parking"](${box});
  node["amenity"="waste_basket"](${box});
  node["amenity"="recycling"]["recycling_type"="container"](${box});
  node["amenity"="toilets"](${box});
  node["amenity"="marketplace"](${box});
  node["tourism"="artwork"]["artwork_type"~"^(statue|bust|sculpture)$"](${box});
  node["historic"="memorial"]["memorial"~"^(statue|bust|sculpture)$"](${box});
);
out qt;`
}

/**
 * The bridges' own outlines (`man_made=bridge`): the structure a River bridge is drawn from, one per bridge,
 * where its carriageways, cycle tracks and pavements are each a way of their own (render/bridges.ts). Its own
 * query, like the furniture's, so no city's main query changed and nothing else was fetched again.
 */
export function bridgesQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:120];
(
  way["man_made"="bridge"](${box});
  relation["man_made"="bridge"](${box});
);
out geom qt;`
}

/**
 * The paved squares (BUGS.md #22): pedestrian areas, `area:highway` and `place=square` — the Concorde, the
 * République, the parvis. The main query leaves `area=yes` highways out (they are not streets to ride), so
 * without these a square with no mapped ground came out as the city's default grass. Its own query.
 */
/**
 * The BARE ground: sand and dirt (BUGS.md #200).
 *
 * The owner: *"the beach should also have sand"*, and Ocean Beach, Baker Beach and China Beach have been
 * rendering as bright mown lawn — the single most obviously wrong thing at the west end of the park. The
 * bake painted `park`, `grass`, `wood`, `pitch`, `paved` and `water` and had no `sand` kind at all.
 *
 * ITS OWN QUERY, AND THAT IS THE WHOLE POINT OF THE FILE IT IS IN. These tags could have gone into
 * `cityQuery` in one line, and doing so would change that query's text, which is its cache key — so every
 * Overpass chunk of every city already on disk would be refetched, over a tiled query that takes the best
 * part of an hour for the hills. A new query caches on its own and leaves the street query's cache
 * untouched, exactly as `squaresQuery` and `stepsQuery` were added.
 *
 * `natural=beach` and `natural=sand` are the beaches and the dunes; `shingle` is a pebble beach and reads
 * the same at rider height; `scree` and `bare_rock` are the coastal bluffs. `mud` is the bay's tidal flats.
 */
/**
 * The TRAFFIC ISLANDS: the kerbed medians and refuges OSM maps as areas in the road (`area:highway=traffic_island`),
 * where the lights and lamps in the middle of a junction stand (owner, 2026-12-11, the Pont d'Iéna's ends on Google's
 * aerial: "two traffic lights and a lamppost in the center of the road, but in a median of course"). Drawn as a raised
 * slab by render/traffic-islands.ts. Its own query, so no other query's cache key changes.
 */
export function islandsQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:120];
(
  way["area:highway"="traffic_island"](${box});
);
out geom qt;`
}

export function sandQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:180];
(
  way["natural"~"^(beach|sand|shingle|dune|scree|bare_rock|mud)$"](${box});
  way["surface"~"^(sand)$"]["area"="yes"](${box});
  relation["natural"~"^(beach|sand|shingle|dune|scree|bare_rock|mud)$"](${box});
);
out geom qt;`
}

/**
 * THE SEAWALL, for the beach's first band (docs/archive/PARKS.md "Beaches are BANDS", BUGS.md #200).
 *
 * The rip-rap at the top of Ocean Beach is not natural ground and OSM does not tag it as any: counted in the
 * Ocean Beach strip (37.758-37.780, -122.516 to -122.506) there is NO `natural=shingle` and NO
 * `natural=bare_rock` anywhere along it — but there are **33 `barrier=retaining_wall` ways**, which is the
 * seawall itself and is exactly where the revetment belongs. That is the usual split: the man-made edge is
 * mapped because somebody built it, and the natural gradient below it is not mapped because nobody drew it,
 * so band 1 comes from data and bands 2-4 are generated from the coastline.
 *
 * Its own query for the same reason as `sandQuery`: adding a line to `cityQuery` changes that query's text,
 * which is its cache key, and would refetch every chunk of every city on disk. `barrier` is already in
 * `osm-local.ts`'s `KEPT_KEYS`, so this answers from the local extract and never touches the network.
 */
/** Fences and walls (the old city's parks are railed: the bake keeps those along a park's edge). */
/** the planting of a formal garden: hedges, flower beds, shrubberies and rows of trees (tools/gardens/) */
export function gardenPartsQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:180];
(
  way["barrier"="hedge"](${box});
  way["natural"="tree_row"](${box});
  way["landuse"="flowerbed"](${box});
  way["natural"="shrubbery"](${box});
);
out geom qt;`
}

export function fencesQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:180];
(
  way["barrier"~"^(fence|wall|retaining_wall)$"](${box});
);
out geom qt;`
}

export function wallsQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:180];
(
  way["barrier"~"^(retaining_wall|seawall)$"](${box});
);
out geom qt;`
}

export function squaresQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:120];
(
  way["highway"="pedestrian"]["area"="yes"](${box});
  way["area:highway"~"^(pedestrian|footway|living_street)$"](${box});
  way["place"="square"](${box});
  way["amenity"="parking"](${box});
  relation["highway"="pedestrian"](${box});
  relation["place"="square"](${box});
);
out geom qt;`
}

/**
 * The hospital, university and college CAMPUSES: the grounds, not the buildings. A ward block or a lab on a
 * campus is usually tagged plain `building=yes`, so it took the neighbourhood's style — Saint Mary's 2250 Hayes
 * and Mount Zion's towers came out as walk-ups with shopfronts and bay stacks (hospital audit, 2026-10-04). The
 * bake dresses a building inside one of these as the campus's own (the bake `campusAmenity`). Its own query,
 * so the others' caches stand. School grounds too (2026-10-04: 103 school buildings were walk-ups — Mission High,
 * Washington High).
 */
export function campusQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:120];
(
  way["amenity"~"^(hospital|university|college|school)$"](${box});
  relation["amenity"~"^(hospital|university|college|school)$"](${box});
);
out geom qt;`
}

/**
 * The public stairways (SF_PLAN.md §10: "there are SO MANY public stairs… we need to have a way to insert
 * stairs"). `highway=steps` was never in the street query, so the city had none: its own query, so adding it
 * does not change the street query's cache. Merged into the ways before the ride graph is built; the run graph
 * takes them, the bike graph does not (you carry a bike up the Filbert Steps).
 */
export function stepsQuery(b: Bbox): string {
  const box = `${b.south},${b.west},${b.north},${b.east}`
  return `[out:json][timeout:120];
(
  way["highway"="steps"](${box});
);
out geom qt;`
}
