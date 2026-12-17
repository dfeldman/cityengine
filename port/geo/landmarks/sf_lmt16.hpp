// lmT16 dispatch: SF long-tail builders (sf/ files a..l) agent lmT16 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves. Namespace geo::lmt16 (file helpers in geo::lmt16::*_ts).
#pragma once
#include <string>
#include "sf_lmt16_gardens.hpp"
#include "sf_lmt16_a.hpp"
#include "sf_lmt16_ferry.hpp"
#include "sf_lmt16_hallidie.hpp"

namespace geo {
namespace lmt16_dispatch {

inline bool has(const std::string& key) { return lmt16::hasGardens(key) || lmt16::hasA(key) || lmt16::hasFerry(key) || lmt16::hasHallidie(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (lmt16::buildGardens(key, out, fit)) return true;
  if (lmt16::buildA(key, out, fit)) return true;
  if (lmt16::buildFerry(key, out, fit)) return true;
  if (lmt16::buildHallidie(key, out, fit)) return true;
  return false;
}

}  // namespace lmt16_dispatch
}  // namespace geo
