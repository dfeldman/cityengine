// lmT3 dispatch: one has/build pair over the builders agent lmT3 ported (Versailles minor/garden, Vincennes, Cite U). Wired once into landmarks_test.cpp
// and landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_versailles_bassins_saisons.hpp"
#include "paris_versailles_bassin_apollon.hpp"
#include "paris_versailles_cent_marches.hpp"
#include "paris_versailles_garden_structures.hpp"
#include "paris_versailles_trianon_follies.hpp"
#include "paris_versailles_north_axis.hpp"
#include "paris_versailles_bassin_latone.hpp"
#include "paris_versailles_salle_de_bal.hpp"
#include "paris_versailles_chateau.hpp"
#include "paris_vincennes_hippodrome_floral.hpp"
#include "paris_vincennes_enceinte_agronomie.hpp"
#include "paris_vincennes_chapelle.hpp"
#include "paris_vincennes_donjon.hpp"
#include "paris_vincennes_pavillons.hpp"
#include "paris_vincennes_pagode.hpp"

namespace geo {
namespace lmt3_dispatch {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"versaillesBassinBacchus", &geo::versaillesBassinBacchus}, {"versaillesBassinCeres", &geo::versaillesBassinCeres},
    {"versaillesBassinFlore", &geo::versaillesBassinFlore}, {"versaillesBassinSaturne", &geo::versaillesBassinSaturne},
    {"versaillesBassinApollon", &geo::versaillesBassinApollon}, {"versaillesBassinMiroir", &geo::versaillesBassinMiroir},
    {"versaillesCentMarches", &geo::versaillesCentMarches}, {"versaillesCentMarchesEst", &geo::versaillesCentMarchesEst},
    {"versaillesBainsApollon", &geo::versaillesBainsApollon}, {"versaillesEnceladeTreillage", &geo::versaillesEnceladeTreillage}, {"versaillesLanterne", &geo::versaillesLanterne},
    {"versaillesTempleAmour", &geo::versaillesTempleAmour}, {"versaillesBelvedere", &geo::versaillesBelvedere}, {"versaillesGrotteTrianon", &geo::versaillesGrotteTrianon},
    {"versaillesPyramide", &geo::versaillesPyramide}, {"versaillesNymphes", &geo::versaillesNymphes}, {"versaillesAlleeEau", &geo::versaillesAlleeEau}, {"versaillesDragon", &geo::versaillesDragon},
    {"bassinDeLatone", &geo::bassinDeLatone}, {"bassinDesLezards", &geo::bassinDesLezards}, {"versaillesSalleDeBal", &geo::versaillesSalleDeBal},
    {"versaillesChateau", &geo::versaillesChateau}, {"hippodromeVincennes", &geo::hippodromeVincennes}, {"pavillonFloral", &geo::pavillonFloral}, {"espaceDelta", &geo::espaceDelta},
    {"enceinteVincennes", &geo::enceinteVincennes}, {"porteChinoise", &geo::porteChinoise}, {"templeIndochinois", &geo::templeIndochinois}, {"pavillonIndochine", &geo::pavillonIndochine},
    {"chapelleVincennes", &geo::chapelleVincennes}, {"donjonVincennes", &geo::donjonVincennes}, {"pavillonsVincennes", &geo::pavillonsVincennes},
    {"pagodeVincennes", &geo::pagodeVincennes}, {"kagyuDzong", &geo::kagyuDzong},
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

}  // namespace lmt3_dispatch
}  // namespace geo
