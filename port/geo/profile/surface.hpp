// profile/surface.hpp — how the ground between the houses is made: squares, paths, banks, bridges, fences.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Surface {
  // "surface": the ground of squares and parks
  bool setts = false;                      // squares and old streets in granite setts (geo/setts.hpp)
  bool stoneSquares = false;               // a paved square without a surface in the map is pale stone
  bool stabilisedPaths = false;            // garden paths of rolled sand, whatever the map calls them
  bool cliffFaces = false;            // steep ground beside streets is drawn as rock (city_roads.hpp)
  int bedEdge = 1;                         // the edging of beds and lawns (fine::EDGING_LOOK)
  std::string fences = "iron";             // "iron" or "timber" round greens (geo/fences.hpp)
  // the stones and lawns the shaders draw (godot/src/ground_port.h GroundMats)
  std::string pavement = "concrete";       // or "granite"
  std::string kerb = "concrete";           // or "granite"
  std::string grass = "dry";               // or "lush": the ground of lawns, banks and playing fields
  // "banks": where a road stands above or below the land beside it
  bool mendBanks = true, closeBanks = true, edgeBanks = true;
  std::string bankStone = "concrete";      // or "limestone"
  std::optional<double> wildCoast;         // m from the city's origin: west of it cliffs stay wild ground
  // "bridges"
  bool oneDeck = false;                    // the ways of one bridge share its deck
  bool footStyles = true;                  // footbridges by kind (foot_bridges.hpp); else the outline of the map
  bool longDecks = false;                  // people and cars on a deck kilometres long (the Golden Gate)
};

inline void parse(Surface& s, const Json& j) {
  const Json &g = j["surface"], &b = j["banks"], &d = j["bridges"];
  take(g, "setts", s.setts); take(g, "stoneSquares", s.stoneSquares); take(g, "stabilisedPaths", s.stabilisedPaths);
  take(g, "cliffFaces", s.cliffFaces); take(g, "fences", s.fences);
  take(g, "pavement", s.pavement); take(g, "kerb", s.kerb); take(g, "grass", s.grass);
  double edge = s.bedEdge; take(g, "bedEdge", edge); s.bedEdge = (int)edge;
  take(b, "mend", s.mendBanks); take(b, "close", s.closeBanks); take(b, "edge", s.edgeBanks); take(b, "stone", s.bankStone);
  if (const Json& x = b["wildCoast"]; x.type == Json::Num) s.wildCoast = x.n;
  take(d, "oneDeck", s.oneDeck); take(d, "footStyles", s.footStyles); take(d, "longDecks", s.longDecks);
}

}  // namespace profile
}  // namespace geo
