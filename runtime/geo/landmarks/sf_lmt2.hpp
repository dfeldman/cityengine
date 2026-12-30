// lmT2 dispatch: one has/build pair over the SF churches/venues/civic builders agent lmT2 ported. Wired once into landmarks_test.cpp and
// landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include "sf_churches_misc.hpp"
#include "sf_lmt2_venues.hpp"
#include "sf_lmt2_nema.hpp"
#include "sf_lmt2_palazzos.hpp"
#include "sf_lmt2_mcallister.hpp"
#include "sf_lmt2_market_deco.hpp"

namespace geo {
namespace lmt2_dispatch {

inline bool has(const std::string& key) { return sf_churches_misc_ts::has(key) || lmt2::hasVenues(key) || lmt2::hasNema(key) || lmt2::hasPalazzos(key) || lmt2::hasMcallister(key) || lmt2::hasMarketDeco(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (sf_churches_misc_ts::build(key, out, fit)) return true;
  if (lmt2::buildVenues(key, out, fit)) return true;
  if (lmt2::buildNema(key, out, fit)) return true;
  if (lmt2::buildPalazzos(key, out, fit)) return true;
  if (lmt2::buildMcallister(key, out, fit)) return true;
  if (lmt2::buildMarketDeco(key, out, fit)) return true;
  return false;
}

}  // namespace lmt2_dispatch
}  // namespace geo
