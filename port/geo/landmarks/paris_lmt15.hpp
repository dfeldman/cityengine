// lmT15 dispatch: has/build pair over the builders agent lmT15 ported (the Paris termini, paris/stations/** on paris_stations_kit.hpp,
// and paris/minor/stations.ts). Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_lmt15_stations.hpp"
#include "paris_lmt15_minor.hpp"

namespace geo {
namespace lmt15 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"gareDeBercy", &geo::stations_ts::gareDeBercy},
    {"gareDuNordShed", &geo::stations_ts::gareDuNordShed},
    {"gareDuNord", &geo::stations_ts::gareDuNord},
    {"gareDeLyon", &geo::stations_ts::gareDeLyon},
    {"gareDAusterlitz", &geo::stations_ts::gareDAusterlitz},
    {"gareDeLest", &geo::stations_ts::gareDeLest},
    {"gareSaintLazare", &geo::stations_ts::gareSaintLazare},
    {"gareMontparnasse", &geo::stations_ts::gareMontparnasse},
    {"nanterreUniversite", &geo::minor_stations_ts::nanterreUniversite},
    {"pontCardinet", &geo::minor_stations_ts::pontCardinet},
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

}  // namespace lmt15
}  // namespace geo
