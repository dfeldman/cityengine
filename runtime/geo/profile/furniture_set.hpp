// profile/furniture_set.hpp — which kind of each street thing stands there ("furnitureSet" in runtime/data/regions). Every thing is picked
// by itself, by a key that tells its look: a region may take one place's hydrants and another's benches. The keys and the models behind
// them: geo/furniture_catalog.hpp. How rows are spaced, and whether there are any, is in furniture.hpp.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct FurnitureSet {
  // single things of the map; "" = not drawn
  std::string metro = "plain";             // plain, guimard, sunken-stair, globe-lamps, station-house
  std::string busStop;                     // plain-pole, banded-pole, glass-shelter
  std::string tramStop;                    // glass-shelter, ad-shelter
  std::string fountain = "tap";            // tap, wallace
  std::string kiosk = "plain";             // plain, green-dome, green-round
  std::string column = "morris";           // morris, green-round
  std::string postbox;                     // blue-legs, yellow-post
  std::string billboard;                   // on-posts, landscape-panel
  std::string callBox;                     // gamewell-box, torch-post
  std::string bikeShare = "docks";         // docks, bollard-row
  std::string bikeColour = "#3f464d";      // of the shared bicycles
  std::string street;                      // "boulevard": litter hoops, toilets, crepe stands, painters, statues
  std::string market = "tents";            // tents, trestles
  double callBoxFill = 0;                  // share of corners given a box the map does not know
  bool stopSigns = false;
  bool bikeParking = false, motoParking = false;
  bool kioskByMetro = false;               // a newsstand by every station
  // things along a street or a front
  std::string bench = "slats";             // slats, twin-seat
  double benchEvery = 14;                  // places for lamps or benches, one of so many is a bench
  bool squareBenches = false;              // benches laid out in squares and gardens
  std::string cornerBarrier;               // "cross-rail": along the kerb at a junction
  std::string paradeStreet;                // the one street with tall three-headed lamps
  std::string wallLamp = "lantern";        // lantern, swan-neck
  std::string treePit = "open-bed";        // open-bed, cast-grille (some of them open)
  std::string cabinet = "single";          // single, double: the grey boxes of the street's wires
  double cabinetKerb = .62;                // m from the kerb to its middle
  std::string props = "new-world";         // or "old-world": pots, figures, taps and crates (geo/props.hpp)
  std::string plants = "mediterranean";    // or "classic": what grows in pots and window boxes (geo/pots.hpp)
  std::string works = "trestles";          // or "crowd-rails": what stands round a hole in the street (geo/works.hpp)
  bool wayfinding = false;                 // boards that point to the stations of the glyph file (geo/signs.hpp)
  double wildPosters = 0;                  // pasted on blank walls: 1 = as in an old quarter
};

inline void parse(FurnitureSet& f, const Json& j) {
  const Json& o = j["furnitureSet"];
  take(o, "metro", f.metro); take(o, "busStop", f.busStop); take(o, "tramStop", f.tramStop); take(o, "fountain", f.fountain);
  take(o, "kiosk", f.kiosk); take(o, "column", f.column); take(o, "postbox", f.postbox); take(o, "billboard", f.billboard);
  take(o, "callBox", f.callBox); take(o, "bikeShare", f.bikeShare); take(o, "bikeColour", f.bikeColour); take(o, "street", f.street);
  take(o, "market", f.market); take(o, "callBoxFill", f.callBoxFill); take(o, "stopSigns", f.stopSigns);
  take(o, "bikeParking", f.bikeParking); take(o, "motoParking", f.motoParking); take(o, "kioskByMetro", f.kioskByMetro);
  take(o, "bench", f.bench); take(o, "benchEvery", f.benchEvery); take(o, "squareBenches", f.squareBenches);
  take(o, "cornerBarrier", f.cornerBarrier); take(o, "paradeStreet", f.paradeStreet); take(o, "wallLamp", f.wallLamp);
  take(o, "treePit", f.treePit); take(o, "cabinet", f.cabinet); take(o, "cabinetKerb", f.cabinetKerb); take(o, "wildPosters", f.wildPosters);
  take(o, "props", f.props); take(o, "plants", f.plants);
  take(o, "works", f.works); take(o, "wayfinding", f.wayfinding);
}

}  // namespace profile
}  // namespace geo
