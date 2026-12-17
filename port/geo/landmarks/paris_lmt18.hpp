// lmT18 dispatch: has/build pair over the long-tail Paris builders agent lmT18 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt18_bernardins.hpp"
#include "paris_lmt18_esprit.hpp"
#include "paris_lmt18_eugene.hpp"
#include "paris_lmt18_philippe.hpp"
#include "paris_lmt18_chaillot.hpp"
#include "paris_lmt18_bonne_nouvelle.hpp"
#include "paris_lmt18_gobelins.hpp"
#include "paris_lmt18_hotels.hpp"
#include "paris_lmt18_hotels2.hpp"
#include "paris_lmt18_bois.hpp"
#include "paris_lmt18_defense.hpp"
#include "paris_lmt18_defense2.hpp"
//@@INCLUDES

namespace geo {
namespace lmt18 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"collegeDesBernardins", &geo::collegeDesBernardins},
    {"saintEspritDaumesnil", &geo::saintEspritDaumesnil},
    {"saintEugeneSainteCecile", &geo::saintEugeneSainteCecile},
    {"saintPhilippeDuRoule", &geo::saintPhilippeDuRoule},
    {"saintPierreDeChaillot", &geo::saintPierreDeChaillot},
    {"notreDameDeBonneNouvelle", &geo::notreDameDeBonneNouvelle},
    {"galerieGobelins", &geo::galerieGobelins},
    {"hotelSoubise", &geo::hotelSoubise},
    {"hotelMatignon", &geo::hotelMatignon},
    {"grandHotel", &geo::grandHotel},
    {"hotelPaiva", &geo::hotelPaiva},
    {"hotelLambert", &geo::hotelLambert},
    {"ediculeDauphine", &geo::ediculeDauphine},
    {"grilleAuteuil", &geo::grilleAuteuil},
    {"grilleBagatelle", &geo::grilleBagatelle},
    {"pavillonBagatelle", &geo::pavillonBagatelle},
    {"grilleCoq", &geo::grilleCoq},
    {"ariane", &geo::ariane},
    {"egee", &geo::egee},
    {"eqho", &geo::eqho},
    {"hopen", &geo::hopen},
    {"ciel", &geo::ciel},
    {"europlaza", &geo::europlaza},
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

}  // namespace lmt18
}  // namespace geo
