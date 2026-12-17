// lmT25 dispatch: has/build pair over the Paris long-tail builders agent lmT25 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt25_scpo.hpp"
//@@INCLUDES

namespace geo {
namespace lmt25 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"sciencesPoGuillaume", &geo::lmt25::scpo_ts::sciencesPoGuillaume},
    {"sciencesPoSaintThomas", &geo::lmt25::scpo_ts::sciencesPoSaintThomas},
//@@ROWS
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

}  // namespace lmt25
}  // namespace geo
