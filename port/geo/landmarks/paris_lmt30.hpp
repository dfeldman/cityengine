// lmT30 dispatch: has/build pair over the Paris long-tail builders agent lmT30 ported (centQuatre, hallesGarden, hexagoneBalard, stadeCharlety, canyoneaustrate).
// Wired once into landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt30_centquatre.hpp"
#include "paris_lmt30_halles.hpp"
#include "paris_lmt30_hexagone.hpp"
#include "paris_lmt30_charlety.hpp"
#include "paris_lmt30_canyon.hpp"

namespace geo {
namespace lmt30 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"centQuatre", &geo::lmt30::centQuatre},
    {"hallesGarden", &geo::lmt30::hallesGarden},
    {"hexagoneBalard", &geo::lmt30::hexagoneBalard},
    {"stadeCharlety", &geo::lmt30::stadeCharlety},
    {"canyoneaustrate", &geo::lmt30::canyoneaustrate},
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

}  // namespace lmt30
}  // namespace geo
