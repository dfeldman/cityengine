// lmT8 dispatch: has/build pair over the builders agent lmT8 ported (minor monuments, equestrian, place-concorde, fountains, ...).
// Wired once into landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_lmt8_a.hpp"
#include "paris_lmt8_m.hpp"
#include "paris_lmt8_l.hpp"
#include "paris_lmt8_k.hpp"
#include "paris_lmt8_j.hpp"
#include "paris_lmt8_i.hpp"
#include "paris_lmt8_h.hpp"
#include "paris_lmt8_g.hpp"
#include "paris_lmt8_f.hpp"
#include "paris_lmt8_e.hpp"
#include "paris_lmt8_d.hpp"
#include "paris_lmt8_c.hpp"
#include "paris_lmt8_b.hpp"

namespace geo {
namespace lmt8 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"arcDeplace", &geo::arcDeplace}, {"busteLucienGuitry", &geo::busteLucienGuitry}, {"fontaineDuCoq", &geo::fontaineDuCoq},
    {"fontaineJardinVillemin", &geo::fontaineJardinVillemin}, {"fontaineJarente", &geo::fontaineJarente},
    {"fontaineJoyeuse", &geo::fontaineJoyeuse},
    {"fontaineLabyrinthe", &geo::fontaineLabyrinthe},
    {"fontaineLionsJardinPlantes", &geo::fontaineLionsJardinPlantes},
    {"fontaineMoliere", &geo::fontaineMoliere},
    {"fontaineOctaveGreard", &geo::fontaineOctaveGreard},
    {"fontainePaix", &geo::fontainePaix},
    {"fontaineParadis", &geo::fontaineParadis},
    {"fontainePetiteHalle", &geo::fontainePetiteHalle},
    {"fontainePorteDoree", &geo::fontainePorteDoree},
    {"fontainePreSaintGervais", &geo::fontainePreSaintGervais},
    {"fontaineReine", &geo::fontaineReine},
    {"fontaineReservoirMontmartre", &geo::fontaineReservoirMontmartre},
    {"fontaineRoseauxArgent", &geo::fontaineRoseauxArgent},
    {"fontaineSainteGenevieve", &geo::fontaineSainteGenevieve},
    {"fontaineTheatreFrancaisMarine", &geo::fontaineTheatreFrancaisMarine},
    {"fontaineTheatreFrancaisFluviale", &geo::fontaineTheatreFrancaisFluviale},
    {"fontaineTrevise", &geo::fontaineTrevise},
    {"fontaineVertBois", &geo::fontaineVertBois},
    {"fusillesCascade", &geo::fusillesCascade},
    {"kiosqueNoctambules", &geo::kiosqueNoctambules},
    {"memorialAf447", &geo::memorialAf447},
    {"memorialCharmElCheikh", &geo::memorialCharmElCheikh},
    {"monument1870Fontenoy", &geo::monument1870Fontenoy},
    {"monumentAlphand", &geo::monumentAlphand},
    {"monumentAssistancePublique", &geo::monumentAssistancePublique},
    {"jardinMemorialVelDHiv", &geo::jardinMemorialVelDHiv},
    {"monumentVelDHiv", &geo::monumentVelDHiv},
    {"monumentBancsPyramideNoire", &geo::monumentBancsPyramideNoire},
    {"monumentBarye", &geo::monumentBarye},
    {"monumentBazarCharite", &geo::monumentBazarCharite},
    {"monumentCampagneTunisie", &geo::monumentCampagneTunisie},
    {"monumentCorpsExpeditionnaireRusse", &geo::monumentCorpsExpeditionnaireRusse},
    {"monumentDefenseursBelfort", &geo::monumentDefenseursBelfort},
    {"monumentExpansionColoniale", &geo::monumentExpansionColoniale},
    {"foretCandelabres", &geo::foretCandelabres},
    {"monumentGrandAssistant", &geo::monumentGrandAssistant},
    {"monumentHenrionBertier", &geo::monumentHenrionBertier},
    {"monumentJeanneArcSaintAugustin", &geo::monumentJeanneArcSaintAugustin},
    {"monumentJeanneArcSaintMarcel", &geo::monumentJeanneArcSaintMarcel},
    {"monumentJeunesResistants", &geo::monumentJeunesResistants},
    {"monumentKomitas", &geo::monumentKomitas},
    {"monumentLamarck", &geo::monumentLamarck},
    {"monumentLeclercBoulogne", &geo::monumentLeclercBoulogne},
    {"monumentMemorialAlgerie", &geo::monumentMemorialAlgerie},
    {"monumentMissionMarchand", &geo::monumentMissionMarchand},
    {"monumentMortsAfriqueDuNord", &geo::monumentMortsAfriqueDuNord},
    {"monumentMortsParisiensWw1", &geo::monumentMortsParisiensWw1},
    {"monumentMortsPereLachaise", &geo::monumentMortsPereLachaise},
    {"monumentOpex", &geo::monumentOpex},
    {"monumentPhysichromieCruzDiez", &geo::monumentPhysichromieCruzDiez},
    {"monumentPortVendresMaillol", &geo::monumentPortVendresMaillol},
    {"monumentSiegeParis1870", &geo::monumentSiegeParis1870},
    {"monumentSoldatsNoirs", &geo::monumentSoldatsNoirs},
    {"monumentSoldatsTchecoslovaques", &geo::monumentSoldatsTchecoslovaques},
    {"monumentSolidarnosc", &geo::monumentSolidarnosc},
    {"monumentTravailleursMunicipaux", &geo::monumentTravailleursMunicipaux},
    {"monumentVentDesBatailles", &geo::monumentVentDesBatailles},
    {"monumentVictimesJuin", &geo::monumentVictimesJuin},
    {"monumentVictimesOperaComique", &geo::monumentVictimesOperaComique},
    {"monumentVolontairesAmericains", &geo::monumentVolontairesAmericains},
    {"obelisqueAguesseau", &geo::obelisqueAguesseau},
    {"steleGenocideTutsi", &geo::steleGenocideTutsi},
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

}  // namespace lmt8
}  // namespace geo
