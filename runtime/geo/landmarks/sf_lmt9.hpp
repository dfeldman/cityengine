// lmT9 dispatch: one has/build pair over the SF civic builders agent lmT9 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include "sf_lmt9_sixth_street.hpp"
#include "sf_lmt9_un_plaza.hpp"
#include "sf_lmt9_war_memorial.hpp"
#include "sf_lmt9_venues.hpp"
#include "sf_lmt9_state.hpp"
#include "sf_lmt9_auditorium.hpp"
#include "sf_lmt9_libraries.hpp"

namespace geo {
namespace lmt9_dispatch {

inline bool has(const std::string& key) { return lmt9::hasSixth(key) || lmt9::hasUnPlaza(key) || lmt9::hasWar(key) || lmt9::hasVenues9(key) || lmt9::hasState(key) || lmt9::hasAud(key) || lmt9::hasLib(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (lmt9::buildSixth(key, out, fit)) return true;
  if (lmt9::buildUnPlaza(key, out, fit)) return true;
  if (lmt9::buildWar(key, out, fit)) return true;
  if (lmt9::buildVenues9(key, out, fit)) return true;
  if (lmt9::buildState(key, out, fit)) return true;
  if (lmt9::buildAud(key, out, fit)) return true;
  if (lmt9::buildLib(key, out, fit)) return true;
  return false;
}

}  // namespace lmt9_dispatch
}  // namespace geo
