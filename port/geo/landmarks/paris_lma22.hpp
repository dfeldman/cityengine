// lmA22 dispatch: churches (audit churches-c/d/e, boulogne, montmartre-sites, monuments) ported here. has(key) / build(key, out, fit).
#pragma once
#include <string>
#include <unordered_map>
#include "paris_audit_churches_c.hpp"
#include "paris_audit_churches_d.hpp"
#include "paris_audit_churches_e.hpp"
#include "paris_audit_boulogne.hpp"
#include "paris_audit_montmartre_sites.hpp"
#include "paris_monuments_statues.hpp"
#include "paris_monuments_plaza_statues.hpp"
#include "paris_monuments_la_defense.hpp"
#include "paris_lmt34_cnit_vault.hpp"
#include "paris_lmt34_quatre_temps.hpp"
#include "paris_monument_bicyclette.hpp"

namespace geo {
namespace lma22 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"saintNicolasDuChardonnet", &geo::saintNicolasDuChardonnet}, {"saintMedard", &geo::saintMedard}, {"saintPierreDuGrosCaillou", &geo::saintPierreDuGrosCaillou},
    {"basiliqueSainteJeanneDArc", &geo::basiliqueSainteJeanneDArc},
    {"notreDameDAuteuil", &geo::notreDameDAuteuil},
    {"saintOdile", &geo::saintOdile},
    {"chapelleNotreDameDeCompassion", &geo::chapelleNotreDameDeCompassion},
    {"saintPierreDeMontrouge", &geo::saintPierreDeMontrouge},
    {"saintGermainDeCharonne", &geo::saintGermainDeCharonne},
    {"saintAnneButteAuxCailles", &geo::saintAnneButteAuxCailles},
    {"saintMarguerite", &geo::saintMarguerite},
    {"basiliqueNotreDameDeBoulogne", &geo::basiliqueNotreDameDeBoulogne},
    {"hotelDeVilleBoulogne", &geo::hotelDeVilleBoulogne},
    {"immeubleMolitor", &geo::immeubleMolitor},
    {"closMontmartre", &geo::closMontmartre},
    {"museeDeMontmartre", &geo::museeDeMontmartre},
    {"bateauLavoir", &geo::bateauLavoir},
    {"triompheRepublique", &geo::triompheRepublique},
    {"troneColumnSaintLouis", &geo::troneColumnSaintLouis},
    {"troneColumnPhilippeAuguste", &geo::troneColumnPhilippeAuguste},
    {"lionDeBelfort", &geo::lionDeBelfort},
    {"statueLiberte", &geo::statueLiberte},
    {"monumentMoncey", &geo::monumentMoncey},
    {"monumentPasteur", &geo::monumentPasteur},
    {"washingtonIena", &geo::washingtonIena},
    {"cnitVault", &geo::defense_famous::cnitVault},
    {"quatreTemps", &geo::defense_famous::quatreTemps},
    {"domeImax", &geo::domeImax},
    {"araigneeRouge", &geo::araigneeRouge},
    {"lePouce", &geo::lePouce},
    {"bicycletteSelle", &geo::bicycletteSelle},
    {"bicyclettePedale", &geo::bicyclettePedale},
    {"bicycletteGuidon", &geo::bicycletteGuidon},
    {"bicycletteRoue", &geo::bicycletteRoue},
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

}  // namespace lma22
}  // namespace geo
