// lmT22 dispatch: SF builders agent lmT22 ported (salesforceTransitCenter, ...). Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves. Namespace geo::lmt22 (file helpers in geo::lmt22::*_ts).
#pragma once
#include <string>
#include "sf_lmt22_transbay.hpp"
#include "sf_lmt22_russ.hpp"
#include "sf_lmt22_phelan.hpp"

namespace geo {
namespace lmt22 {

inline bool has(const std::string& key) { return hasTransbay(key) || hasRuss(key) || hasPhelan(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (buildTransbay(key, out, fit)) return true;
  if (buildRuss(key, out, fit)) return true;
  if (buildPhelan(key, out, fit)) return true;
  return false;
}

}  // namespace lmt22
}  // namespace geo
