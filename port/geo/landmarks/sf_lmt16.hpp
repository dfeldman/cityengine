// lmT16 dispatch: SF long-tail builders (sf/ files a..l) agent lmT16 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves. Namespace geo::lmt16 (file helpers in geo::lmt16::*_ts).
#pragma once
#include <string>
#include "sf_lmt16_gardens.hpp"
#include "sf_lmt16_a.hpp"
#include "sf_lmt16_ferry.hpp"
#include "sf_lmt16_hallidie.hpp"
#include "sf_lmt16_555.hpp"
#include "sf_lmt16_lombard.hpp"
#include "sf_lmt16_ica.hpp"
#include "sf_lmt16_b.hpp"
#include "sf_lmt16_emb.hpp"
#include "sf_lmt16_gems.hpp"
#include "sf_lmt16_clarke.hpp"
#include "sf_lmt16_ggp.hpp"
#include "sf_lmt16_hw.hpp"
#include "sf_lmt16_legion.hpp"
#include "sf_lmt16_misc.hpp"
#include "sf_lmt16_esouth.hpp"
#include "sf_lmt16_t4.hpp"

namespace geo {
namespace lmt16_dispatch {

inline bool has(const std::string& key) { return lmt16::hasGardens(key) || lmt16::hasA(key) || lmt16::hasFerry(key) || lmt16::hasHallidie(key) || lmt16::has555(key) || lmt16::hasLombard(key) || lmt16::hasIca(key) || lmt16::hasB(key) || lmt16::hasEmb(key) || lmt16::hasGems(key) || lmt16::hasClarke(key) || lmt16::hasGgp(key) || lmt16::hasHw(key) || lmt16::hasLegion2(key) || lmt16::hasMisc(key) || lmt16::hasEsouth(key) || lmt16::hasT4(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (lmt16::buildGardens(key, out, fit)) return true;
  if (lmt16::buildA(key, out, fit)) return true;
  if (lmt16::buildFerry(key, out, fit)) return true;
  if (lmt16::buildHallidie(key, out, fit)) return true;
  if (lmt16::build555(key, out, fit)) return true;
  if (lmt16::buildLombard(key, out, fit)) return true;
  if (lmt16::buildIca(key, out, fit)) return true;
  if (lmt16::buildB(key, out, fit)) return true;
  if (lmt16::buildEmb(key, out, fit)) return true;
  if (lmt16::buildGems(key, out, fit)) return true;
  if (lmt16::buildClarke(key, out, fit)) return true;
  if (lmt16::buildGgp(key, out, fit)) return true;
  if (lmt16::buildHw(key, out, fit)) return true;
  if (lmt16::buildLegion2(key, out, fit)) return true;
  if (lmt16::buildMisc(key, out, fit)) return true;
  if (lmt16::buildEsouth(key, out, fit)) return true;
  if (lmt16::buildT4(key, out, fit)) return true;
  return false;
}

}  // namespace lmt16_dispatch
}  // namespace geo
