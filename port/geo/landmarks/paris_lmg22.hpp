// lmG22 dispatch: the rest of monuments/gothic.ts (paris_gothic.hpp) and the builders on it: monuments/churches.ts, montmartre.ts,
// saint-severin, saint-vincent-de-paul, sainte-clotilde, synagogue-victoire, saint-augustin, saint-etienne-du-mont, saint-gervais, saint-paul,
// batch5/churches. has(key) / build(key, out, fit).
#pragma once
#include <string>
#include <unordered_map>
#include "paris_monuments_churches_builders.hpp"
#include "paris_monuments_montmartre.hpp"
#include "paris_saint_severin.hpp"
#include "paris_saint_vincent_de_paul.hpp"
#include "paris_sainte_clotilde.hpp"
#include "paris_synagogue_victoire.hpp"
#include "paris_saint_augustin.hpp"
#include "paris_saint_etienne_du_mont.hpp"
#include "paris_saint_gervais.hpp"
#include "paris_saint_paul.hpp"
#include "paris_batch5_churches.hpp"

namespace geo {
namespace lmg22 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"laTrinite", &geo::laTrinite},
    {"saintRoch", &geo::saintRoch},
    {"saintGermainAuxerrois", &geo::saintGermainAuxerrois},
    {"saintGermainDesPres", &geo::saintGermainDesPres},
    {"saintPierreMontmartre", &geo::saintPierreMontmartre},
    {"moulinGalette", &geo::moulinGalette},
    {"moulinRadet", &geo::moulinRadet},
    {"saintSeverin", &geo::saintSeverin},
    {"sainteClotilde", &geo::sainteClotilde},
    {"synagogueVictoire", &geo::synagogueVictoire},
    {"saintAugustin", &geo::saintAugustin},
    {"saintEtienneDuMont", &geo::saintEtienneDuMont},
    {"saintGervais", &geo::saintGervais},
    {"saintPaul", &geo::saintPaul},
    {"saintJulienPauvre", &geo::saintJulienPauvre},
    {"americanCathedral", &geo::americanCathedral},
    // saintVincentDePaul (paris_saint_vincent_de_paul.hpp) is not listed: the key is SF kit-churches' too (sf_kit_churches.hpp)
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

}  // namespace lmg22
}  // namespace geo
