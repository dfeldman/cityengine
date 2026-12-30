// lmT10 dispatch: SF long-tail builders agent lmT10 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves. Namespace geo::lmt10 (helpers in geo::lmt10::*_ts).
#pragma once
#include <string>
#include "sf_lmt10_scratch3.hpp"
#include "sf_lmt10_s1.hpp"
#include "sf_lmt10_scratch1.hpp"
#include "sf_lmt10_ms_edges.hpp"
#include "sf_lmt10_ms_west.hpp"
#include "sf_lmt10_atria.hpp"
#include "sf_lmt10_venues.hpp"
#include "sf_lmt10_model_tall.hpp"

namespace geo {
namespace lmt10_dispatch {

inline bool has(const std::string& key) { return lmt10::hasScratch3(key) || lmt10::hasS1(key) || lmt10::hasScratch1(key) || lmt10::hasMsEdges(key) || lmt10::hasMsWest(key) || lmt10::hasAtria(key) || lmt10::hasVenues(key) || lmt10::hasModelTall(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (lmt10::buildScratch3(key, out, fit)) return true;
  if (lmt10::buildS1(key, out, fit)) return true;
  if (lmt10::buildScratch1(key, out, fit)) return true;
  if (lmt10::buildMsEdges(key, out, fit)) return true;
  if (lmt10::buildMsWest(key, out, fit)) return true;
  if (lmt10::buildAtria(key, out, fit)) return true;
  if (lmt10::buildVenues(key, out, fit)) return true;
  if (lmt10::buildModelTall(key, out, fit)) return true;
  return false;
}

}  // namespace lmt10_dispatch
}  // namespace geo
