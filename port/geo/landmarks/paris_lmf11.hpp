// lmF11 dispatch: has/build pair over the nine Paris churches agent lmF11 ported (paris_lmf11_a/b/c.hpp). Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A row is added below only after its header compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmf11_a.hpp"
#include "paris_lmf11_b.hpp"
#include "paris_lmf11_c.hpp"

namespace geo {
namespace lmf11 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"notreDameDeLorette", &geo::lmf11::notreDameDeLorette},
    {"saintAlexandreNevsky", &geo::lmf11::saintAlexandreNevsky},
    {"saintAmbroise", &geo::lmf11::saintAmbroise},
    {"saintFrancoisXavier", &geo::lmf11::saintFrancoisXavier},
    {"saintJeanMontmartre", &geo::lmf11::saintJeanMontmartre},
    {"saintLaurent", &geo::lmf11::saintLaurent},
    {"saintNicolasDesChamps", &geo::lmf11::saintNicolasDesChamps},
    {"chapelleSalpetriere", &geo::lmf11::chapelleSalpetriere},
    {"saintMerri", &geo::lmf11::saintMerri},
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

}  // namespace lmf11
}  // namespace geo
