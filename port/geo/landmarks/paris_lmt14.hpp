// lmT14 dispatch: one has/build pair over the long-tail Paris builders agent lmT14 ported (continues lmT6). Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden keys resolve.
#pragma once
#include <string>
#include "paris_lmt14_a.hpp"
#include "paris_lmt14_unesco.hpp"
#include "paris_lmt14_cluny.hpp"
#include "paris_lmt14_civic.hpp"
#include "paris_lmt14_sorbonne.hpp"
#include "paris_lmt14_sorbonne2.hpp"
#include "paris_lmt14_montsouris.hpp"
#include "paris_lmt14_debussy.hpp"
#include "paris_lmt14_philharmonie.hpp"
#include "paris_lmt14_buttes.hpp"
#include "paris_lmt14_halle.hpp"

namespace geo {
namespace lmt14_dispatch {
inline bool has(const std::string& key) { return lmt14::aHas(key) || lmt14::unescoHas(key) || lmt14::clunyHas(key) || lmt14::halleHas(key) || lmt14::buttesHas(key) || lmt14::civicHas(key) || lmt14::chsorbHas(key) || lmt14::sorb2Has(key) || lmt14::montHas(key) || lmt14::debussyHas(key) || lmt14::philhHas(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (lmt14::aBuild(key, out, fit)) return true;
  if (lmt14::unescoBuild(key, out, fit)) return true;
  if (lmt14::clunyBuild(key, out, fit)) return true;
  if (lmt14::halleBuild(key, out, fit)) return true;
  if (lmt14::buttesBuild(key, out, fit)) return true;
  if (lmt14::civicBuild(key, out, fit)) return true;
  if (lmt14::chsorbBuild(key, out, fit)) return true;
  if (lmt14::sorb2Build(key, out, fit)) return true;
  if (lmt14::montBuild(key, out, fit)) return true;
  if (lmt14::debussyBuild(key, out, fit)) return true;
  if (lmt14::philhBuild(key, out, fit)) return true;
  return false;
}
}  // namespace lmt14_dispatch
}  // namespace geo
