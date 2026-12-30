// lmPC dispatch: one has/build pair over the builders agent lmPC ported on top of runtime/geo/polygon_clipping.hpp (the npm
// polygon-clipping port): versaillesOrangerie, the sf/civic/van-ness.ts keys. Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_versailles_orangerie.hpp"
#include "sf_van_ness.hpp"
#include "sf_lmt26.hpp"

namespace geo {
namespace lmpc {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"versaillesOrangerie", &geo::versaillesOrangerie},
    {"sfusdAdministration", &geo::van_ness_ts::sfusd}, {"civicBuilding35176281", &geo::van_ness_ts::grove101},
    {"foxPlaza", &geo::lmt26_ts::foxPlaza}, {"nourseTheater", &geo::lmt26_ts::nourse}, {"orpheumTheatre", &geo::lmt26_ts::orpheum},
  };
  return T;
}
inline bool has(const std::string& key) { return tbl().count(key) != 0; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  auto it = tbl().find(key);
  if (it == tbl().end()) return false;
  it->second(out, fit);
  return true;
}

}  // namespace lmpc
}  // namespace geo
