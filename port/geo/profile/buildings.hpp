// profile/buildings.hpp — colours of the building styles, what stands on roofs, awnings, and the style of a historic building.
#pragma once
#include <map>
#include "../palette.hpp"
#include "read.hpp"

namespace geo {

// roofs.ts:489
struct Roofscape { bool chimneys = false; bool dormers = false; std::optional<std::string> pots; bool waterTanks = false; };

namespace profile {

struct Buildings {
  std::map<std::string, std::vector<Palette>> palettes;   // by style id
  Roofscape roofscape;
  double awnings = 0.2;                    // share of shop fronts with one
  std::string historic = "classical";      // the style of a building the map only calls historic
};

inline void parse(Buildings& b, const Json& j) {
  for (const auto& [style, list] : j["palettes"].o) b.palettes[style] = palettesFromJson(list);
  const Json& roofs = j["roofscape"];
  take(roofs, "chimneys", b.roofscape.chimneys); take(roofs, "dormers", b.roofscape.dormers);
  take(roofs, "pots", b.roofscape.pots); take(roofs, "waterTanks", b.roofscape.waterTanks);
  take(j, "awnings", b.awnings);
  take(j["facade"], "historic", b.historic);
}

}  // namespace profile
}  // namespace geo
