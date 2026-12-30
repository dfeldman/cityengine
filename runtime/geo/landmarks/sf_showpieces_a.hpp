// lmSPa dispatch: SF showpieces (src/render/landmarks/sf/showpieces/*.ts) ported by agent lmSPa; golden list runtime/golden/showpieces_a.ts.
// Wired once into landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key
// resolves. Namespace geo::spa (file helpers in geo::spa::*_ts).
#pragma once
#include <string>
#include "sf_spa_embarcadero.hpp"
#include "sf_spa_bank_of_italy.hpp"
#include "sf_spa_new_montgomery.hpp"
#include "sf_spa_bethlehem.hpp"
#include "sf_spa_101_california.hpp"
#include "sf_spa_palace_hotel.hpp"
#include "sf_spa_mark_hopkins.hpp"  // lmF1
#include "sf_spa_ninth_circuit.hpp"  // lmF1
#include "sf_spa_fairmont.hpp"  // lmF1
#include "sf_spa_sherith.hpp"  // lmF1
#include "sf_spa_grace.hpp"  // lmF1

namespace geo {
namespace spa {

inline bool has(const std::string& key) { return hasEmbarcadero(key) || hasBankOfItaly(key) || hasNewMontgomery(key) || hasBethlehem(key) || has101California(key) || hasPalaceHotel(key) || hasMarkHopkins(key) || hasNinthCircuit(key) || hasFairmont(key) || hasSherith(key) || hasGrace(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (buildEmbarcadero(key, out, fit)) return true;
  if (buildBankOfItaly(key, out, fit)) return true;
  if (buildNewMontgomery(key, out, fit)) return true;
  if (buildBethlehem(key, out, fit)) return true;
  if (build101California(key, out, fit)) return true;
  if (buildPalaceHotel(key, out, fit)) return true;
  if (buildMarkHopkins(key, out, fit)) return true;
  if (buildNinthCircuit(key, out, fit)) return true;
  if (buildFairmont(key, out, fit)) return true;
  if (buildSherith(key, out, fit)) return true;
  if (buildGrace(key, out, fit)) return true;
  return false;
}

}  // namespace spa
}  // namespace geo
