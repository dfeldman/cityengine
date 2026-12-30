// lmT31 dispatch: has/build pair over the Paris churches and monuments agent lmT31 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt31_a.hpp"
#include "paris_lmt31_b.hpp"
#include "paris_lmt31_c.hpp"
#include "paris_lmt31_d.hpp"
#include "paris_lmt31_e.hpp"
//@@INCLUDES

namespace geo {
namespace lmt31 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"chapelleExpiatoire", &geo::lmt31::a_ts::chapelleExpiatoire},
    {"memorialDeportation", &geo::lmt31::a_ts::memorialDeportation},
    {"sainteTrinite", &geo::lmt31::a_ts::sainteTrinite},
    {"fontaineChateauEau", &geo::lmt31::b_ts::fontaineChateauEau},
    {"creditMunicipal", &geo::lmt31::b_ts::creditMunicipal},
    {"sainteRosalie", &geo::lmt31::c_ts::sainteRosalie},
    {"saintJacquesNeuilly", &geo::lmt31::d_ts::saintJacquesNeuilly},
    {"saintJeanDeuxMoulins", &geo::lmt31::d_ts::saintJeanDeuxMoulins},
    {"saintHonoreEylauNouvelle", &geo::lmt31::e_ts::saintHonoreEylauNouvelle},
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

}  // namespace lmt31
}  // namespace geo
