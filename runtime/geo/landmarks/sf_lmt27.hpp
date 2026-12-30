// lmT27 dispatch: has/build over the SF long-tail builders agent lmT27 ported (ybca.ts, ms-gardens.ts). Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <string>
#include <unordered_map>
#include "sf_lmt27_ybca.hpp"
#include "sf_lmt27_gardens.hpp"

namespace geo {
namespace lmt27 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"ybcaGalleries_24563073", &lmt27_ybca_ts::ybcaGalleries_24563073},
    {"ybcaTheatre_24563077", &lmt27_ybca_ts::ybcaTheatre_24563077},
    {"msGardens", &lmt27_gardens_ts::msGardens},
  };
  return T;
}
inline bool has(const std::string& key) { return tbl().count(key) != 0; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  auto it = tbl().find(key);
  if (it == tbl().end()) return false;
  it->second(out, fit);
  return true;
}

}  // namespace lmt27
}  // namespace geo
