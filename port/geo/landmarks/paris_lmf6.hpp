// lmF6 dispatch: has/build pair over the Paris churches/fountains agent lmF6 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmf6_a.hpp"
#include "paris_lmf6_b.hpp"
#include "paris_lmf6_c.hpp"
#include "paris_lmf6_d.hpp"
//@@INCLUDES

namespace geo {
namespace lmf6 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"chapelleDeConflans", &geo::lmf6::chapelleDeConflans},
{"chapelleSaintSauveur", &geo::lmf6::chapelleSaintSauveur},
    {"immaculeeConceptionBoulogne", &geo::lmf6::immaculeeConceptionBoulogne},
    {"maisonEphrem", &geo::lmf6::maisonEphrem},
{"notreDameArcheAlliance", &geo::lmf6::notreDameArcheAlliance},
    {"chapelleSainteJeanneDArc", &geo::lmf6::chapelleSainteJeanneDArc},
    {"notreDameDeLAssomption", &geo::lmf6::notreDameDeLAssomption},
    {"notreDameDeLaCroix", &geo::lmf6::notreDameDeLaCroix},
    {"notreDameDeLaGare", &geo::lmf6::notreDameDeLaGare},
    {"notreDameDeClignancourt", &geo::lmf6::notreDameDeClignancourt},
    {"notreDameDesChamps", &geo::lmf6::notreDameDesChamps},
    {"notreDameDuTravail", &geo::lmf6::notreDameDuTravail},
    {"saintJacquesHautPas", &geo::lmf6::saintJacquesHautPas},
    {"saintJosephDesNations", &geo::lmf6::saintJosephDesNations},
    {"saintAntoineQuinzeVingts", &geo::lmf6::saintAntoineQuinzeVingts},
    {"saintJeanBaptisteBelleville", &geo::lmf6::saintJeanBaptisteBelleville},
    {"saintThomasAquin", &geo::lmf6::saintThomasAquin},
    {"sainteCecileBoulogne", &geo::lmf6::sainteCecileBoulogne},
    {"sainteJeanneDeChantal", &geo::lmf6::sainteJeanneDeChantal},
    {"saintMarieBatignolles", &geo::lmf6::saintMarieBatignolles},
    {"fontaineDuPalmier", &geo::lmf6::fontaineDuPalmier},
    {"fontaineQuatreSaisons", &geo::lmf6::fontaineQuatreSaisons},
    {"fontaineSaintSulpice", &geo::lmf6::fontaineSaintSulpice},
    {"fontaineVarsovie", &geo::lmf6::fontaineVarsovie},
    {"fontaineStravinsky", &geo::lmf6::fontaineStravinsky},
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
