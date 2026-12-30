// lmT25 dispatch: has/build pair over the Paris long-tail builders agent lmT25 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt25_scpo.hpp"
#include "paris_lmt25_expo.hpp"
#include "paris_lmt25_damiers.hpp"
#include "paris_lmt25_orleans.hpp"
#include "paris_lmt25_misc.hpp"
#include "paris_lmt25_shapes.hpp"
#include "paris_venues_gardens.hpp"
//@@INCLUDES

namespace geo {
namespace lmt25 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"sciencesPoGuillaume", &geo::lmt25::scpo_ts::sciencesPoGuillaume},
    {"sciencesPoSaintThomas", &geo::lmt25::scpo_ts::sciencesPoSaintThomas},
    {"tuileriesPomone", &geo::venues_gardens::tuileriesKiosk},
    {"tuileriesPlisson", &geo::venues_gardens::tuileriesKiosk},
    {"tuileriesMarronniers", &geo::venues_gardens::tuileriesKiosk},
    {"tuileriesCafeNord", &geo::venues_gardens::tuileriesKiosk},
    {"pavilion1", &geo::lmt25::expo_ts::pavilion1},
    {"pavilion4", &geo::lmt25::expo_ts::pavilion4},
    {"pavilion5", &geo::lmt25::expo_ts::pavilion5},
    {"pavilion6", &geo::lmt25::expo_ts::pavilion6},
    {"pavilion7", &geo::lmt25::expo_ts::pavilion7},
    {"damiersBretagne", &geo::lmt25::damiers_ts::damiersBretagne},
    {"damiersChampagne", &geo::lmt25::damiers_ts::damiersChampagne},
    {"damiersDauphine", &geo::lmt25::damiers_ts::damiersDauphine},
    {"damiersAnjou", &geo::lmt25::damiers_ts::damiersAnjou},
    {"tourVista", &geo::lmt25::damiers_ts::tourVista},
    {"orleansCurvedSlab", &geo::lmt25::orleans_ts::orleansCurvedSlab},
    {"orleansJourdanSlab", &geo::lmt25::orleans_ts::orleansJourdanSlab},
    {"orleansSlabHead", &geo::lmt25::orleans_ts::orleansSlabHead},
    {"piscineBrule", &geo::lmt25::orleans_ts::piscineBrule},
    {"acclimatationEntrance", &geo::lmt25::misc_ts::acclimatationEntrance},
    {"enclosSaintLazare", &geo::lmt25::misc_ts::enclosSaintLazare},
    {"jeanSansPeur", &geo::lmt25::misc_ts::jeanSansPeur},
    {"europeanBusinessSchool", &geo::lmt25::shapes_ts::europeanBusinessSchool},
    {"halleCarpentier", &geo::lmt25::shapes_ts::halleCarpentier},
    {"bnfTower", &geo::lmt25::shapes_ts::bnfTower},
    {"zenith", &geo::lmt25::shapes_ts::zenith},
    {"pagode", &geo::lmt25::shapes_ts::pagode},
//@@ROWS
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

}  // namespace lmt25
}  // namespace geo
