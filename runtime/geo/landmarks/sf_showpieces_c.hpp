// lmT32 dispatch: SF showpieces (src/render/landmarks/sf/showpieces/), agent lmT32. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves (runtime/golden/showpieces_c.ts). Namespace geo::spc (file helpers in geo::spc::*_ts).
#pragma once
#include <string>
#include "sf_spc_haas.hpp"

namespace geo {
namespace spc {

inline bool has(const std::string& k) {
  return k == "haasLilienthalHouse";
}
inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "haasLilienthalHouse") haas_ts::haas(out, f);
  else return false;
  return true;
}

}  // namespace spc
}  // namespace geo
