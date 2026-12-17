// lmF6 dispatch: has/build pair over the Paris churches/fountains agent lmF6 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmf6_a.hpp"
//@@INCLUDES

namespace geo {
namespace lmf6 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"chapelleDeConflans", &geo::lmf6::chapelleDeConflans},
{"chapelleSaintSauveur", &geo::lmf6::chapelleSaintSauveur},
    {"chapelleSainteJeanneDArc", &geo::lmf6::chapelleSainteJeanneDArc},
    {"immaculeeConceptionBoulogne", &geo::lmf6::immaculeeConceptionBoulogne},
    {"maisonEphrem", &geo::lmf6::maisonEphrem},
{"notreDameArcheAlliance", &geo::lmf6::notreDameArcheAlliance},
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

}  // namespace lmf6
}  // namespace geo
