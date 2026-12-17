// lmSPa dispatch: SF showpieces (src/render/landmarks/sf/showpieces/*.ts) ported by agent lmSPa; golden list port/golden/showpieces_a.ts.
// Wired once into landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key
// resolves. Namespace geo::spa (file helpers in geo::spa::*_ts).
#pragma once
#include <string>
#include "sf_spa_embarcadero.hpp"
#include "sf_spa_bank_of_italy.hpp"

namespace geo {
namespace spa {

inline bool has(const std::string& key) { return hasEmbarcadero(key) || hasBankOfItaly(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (buildEmbarcadero(key, out, fit)) return true;
  if (buildBankOfItaly(key, out, fit)) return true;
  return false;
}

}  // namespace spa
}  // namespace geo
