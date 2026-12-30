// lmSPb dispatch: SF showpieces (src/render/landmarks/sf/showpieces/), agent lmSPb. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves (runtime/golden/showpieces_b.ts). Namespace geo::spb (file helpers in geo::spb::*_ts).
#pragma once
#include <string>
#include "sf_spb_hunter_dulin.hpp"
#include "sf_spb_mills.hpp"
#include "sf_spb_aronson.hpp"
#include "sf_spb_cathedral_apartments.hpp"
#include "sf_spb_de_young.hpp"
#include "sf_spb_mission_dolores.hpp"
#include "sf_spb_custom_house.hpp"
#include "sf_spb_california_465.hpp"
#include "sf_spb_holy_virgin.hpp"

namespace geo {
namespace spb {

inline bool has(const std::string& k) {
  return k == "hunterDulinBuilding" || k == "millsBuilding_3492808" || k == "millsTower" || k == "b2_prewarOffice_112878589"
      || k == "cathedralApartments" || k == "deYoungBuilding" || k == "missionDolores" || k == "usCustomHouse_32859013"
      || k == "californiaBankAndTrust" || k == "holyVirginCathedral";
}
inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "hunterDulinBuilding") hunter_dulin_ts::hunterDulinBuilding(out, f);
  else if (k == "millsBuilding_3492808") mills_ts::millsBuilding(out, f);
  else if (k == "millsTower") mills_ts::millsTower(out, f);
  else if (k == "b2_prewarOffice_112878589") aronson_ts::aronson(out, f);
  else if (k == "cathedralApartments") cathedral_apartments_ts::cathedralApartments(out, f);
  else if (k == "deYoungBuilding") de_young_ts::deYoungBuilding(out, f);
  else if (k == "missionDolores") mission_dolores_ts::missionDolores(out, f);
  else if (k == "usCustomHouse_32859013") custom_house_ts::customHouse(out, f);
  else if (k == "californiaBankAndTrust") california_465_ts::merchantsExchange(out, f);
  else if (k == "holyVirginCathedral") holy_virgin_ts::holyVirgin(out, f);
  else return false;
  return true;
}

}  // namespace spb
}  // namespace geo
