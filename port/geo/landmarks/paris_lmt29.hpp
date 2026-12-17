// lmT29 dispatch: has/build pair over the Paris long-tail builders agent lmT29 ported (hotels, mairies, misc). Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt29_mairies.hpp"
#include "paris_lmt29_behague.hpp"
#include "paris_lmt29_roquelaure.hpp"
#include "paris_lmt29_vendome.hpp"
#include "paris_lmt29_brienne.hpp"
#include "paris_lmt29_miramion.hpp"
#include "paris_lmt29_soubise_court.hpp"
//@@INCLUDES

namespace geo {
namespace lmt29 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"mairie11e", &geo::lmt29::mairie11e},
    {"mairie12e", &geo::lmt29::mairie12e},
    {"mairie13e", &geo::lmt29::mairie13e},
    {"mairie18e", &geo::lmt29::mairie18e},
    {"mairie19e", &geo::lmt29::mairie19e},
    {"mairie20e", &geo::lmt29::mairie20e},
    {"hotelBehague", &geo::lmt29::hotelBehague},
    {"hotelRoquelaure", &geo::lmt29::hotelRoquelaure},
    {"hotelVendome", &geo::lmt29::hotelVendome},
    {"hotelBrienne", &geo::lmt29::hotelBrienne},
    {"hotelMiramion", &geo::lmt29::hotelMiramion},
    {"soubiseCourt", &geo::lmt29::soubiseCourt},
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

}  // namespace lmt29
}  // namespace geo
