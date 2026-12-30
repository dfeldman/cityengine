// lmT32 dispatch: Paris long tail, agent lmT32. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves (runtime/golden/lmt32.ts). Namespace geo::lmt32.
#pragma once
#include <string>
#include "paris_lmt32_temple_boulogne.hpp"

namespace geo {
namespace lmt32 {

inline bool has(const std::string& k) {
  return k == "templeBoulogne";
}
inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "templeBoulogne") temple_boulogne_ts::templeBoulogne(out, f);
  else return false;
  return true;
}

}  // namespace lmt32
}  // namespace geo
