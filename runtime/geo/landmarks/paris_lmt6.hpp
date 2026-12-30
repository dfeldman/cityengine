// lmT6 dispatch: one has/build pair over the long-tail Paris builders agent lmT6 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden keys resolve.
#pragma once
#include <string>
#include "paris_lmt6_issy.hpp"
#include "paris_lmt6_museums1.hpp"
#include "paris_lmt6_museums2.hpp"
#include "paris_lmt6_museums3.hpp"
#include "paris_lmt6_museums4.hpp"
#include "paris_lmt6_misc1.hpp"
#include "paris_lmt6_pere.hpp"
#include "paris_lmt6_champs.hpp"
#include "paris_lmt6_justice.hpp"
#include "paris_lmt6_cite.hpp"

namespace geo {
namespace lmt6_dispatch {
inline bool has(const std::string& key) { return lmt6::issyHas(key) || lmt6::museums1Has(key) || lmt6::museums2Has(key) || lmt6::museums3Has(key) || lmt6::museums4Has(key) || lmt6::misc1Has(key) || lmt6::pereHas(key) || lmt6::champsHas(key) || lmt6::justiceHas(key) || lmt6::citeHas(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (lmt6::issyBuild(key, out, fit)) return true;
  if (lmt6::museums1Build(key, out, fit)) return true;
  if (lmt6::museums2Build(key, out, fit)) return true;
  if (lmt6::museums3Build(key, out, fit)) return true;
  if (lmt6::museums4Build(key, out, fit)) return true;
  if (lmt6::misc1Build(key, out, fit)) return true;
  if (lmt6::pereBuild(key, out, fit)) return true;
  if (lmt6::champsBuild(key, out, fit)) return true;
  if (lmt6::justiceBuild(key, out, fit)) return true;
  if (lmt6::citeBuild(key, out, fit)) return true;
  return false;
}
}  // namespace lmt6_dispatch
}  // namespace geo
