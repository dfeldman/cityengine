// lmT23 dispatch: has/build over the SF long-tail builders agent lmT23 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "sf_lmt23_tea_pagoda.hpp"
#include "sf_lmt23_tea_main_gate.hpp"
#include "sf_lmt23_tea_temple_gate.hpp"
#include "sf_lmt23_tea_south_gate.hpp"
#include "sf_lmt23_tea_landscape.hpp"
#include "sf_lmt23_tea_garden.hpp"
#include "sf_lmt23_oddities.hpp"
#include "sf_lmt23_cca.hpp"
#include "sf_lmt23_moscone.hpp"
#include "sf_lmt23_wharf.hpp"

namespace geo {
namespace lmt23 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"teaGardenPagoda", &lmt23_tea_pagoda_ts::teaGardenPagoda},
    {"teaGardenMainGate", &lmt23_tea_main_gate_ts::teaGardenMainGate},
    {"teaGardenTempleGate", &lmt23_tea_temple_gate_ts::teaGardenTempleGate},
    {"teaGardenSouthGate", &lmt23_tea_south_gate_ts::teaGardenSouthGate},
    {"teaGardenLandscape", &lmt23_tea_landscape_ts::teaGardenLandscape},
    {"teaGardenTeaHouse", &lmt23_tea_garden_ts::teaGardenTeaHouse},
    {"teaGardenGiftShop", &lmt23_tea_garden_ts::teaGardenGiftShop},
    {"teaGardenGrounds", &lmt23_tea_garden_ts::teaGardenGrounds},
    {"octagonHouse_243512313", &lmt23_oddities_ts::octagonHouse_243512313},
    {"feusierOctagonHouse_256993234", &lmt23_oddities_ts::feusierOctagonHouse_256993234},
    {"cameraObscura_168942987", &lmt23_oddities_ts::cameraObscura_168942987},
    {"ccaMain", &lmt23_cca_ts::ccaMain},
    {"ccaExpanded", &lmt23_cca_ts::ccaExpanded},
    {"mosconeHallHoward", &lmt23_moscone_ts::mosconeHallHoward},
    {"yerbaBuenaIceRink", &lmt23_moscone_ts::yerbaBuenaIceRink},
    {"pier39Footbridge", &lmt23_wharf_ts::pier39Footbridge},
    {"wharfMarinaPier39", &lmt23_wharf_ts::wharfMarinaPier39},
    {"wharfMarinaWest", &lmt23_wharf_ts::wharfMarinaWest},
    {"wharfLagoon", &lmt23_wharf_ts::wharfLagoon},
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

}  // namespace lmt23
}  // namespace geo
