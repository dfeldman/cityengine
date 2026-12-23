// lmT12 dispatch: has/build pair over the builders agent lmT12 ported (leftover minor monuments, equestrian, place-concorde, fountains, batch12, stations, ...).
// Wired once into landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_lmt12_a.hpp"
#include "paris_lmt12_b.hpp"
#include "paris_lmt12_c.hpp"
#include "paris_lmt12_d.hpp"
#include "paris_lmt12_e.hpp"
#include "paris_lmt12_f.hpp"
#include "paris_lmt12_g.hpp"
#include "paris_saint_michel.hpp"
#include "paris_lmt12_h.hpp"
#include "paris_lmt12_i.hpp"
//@@INCLUDES

namespace geo {
namespace lmt12 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"sculptureArbreDesVoyelles", &geo::sculptureArbreDesVoyelles}, {"sculptureFigureCoucheeMoore", &geo::sculptureFigureCoucheeMoore},
    {"sculptureLArc", &geo::sculptureLArc}, {"sculptureOiseauLunaire", &geo::sculptureOiseauLunaire},
    {"sculptureVenusDesArts", &geo::sculptureVenusDesArts}, {"sculptureHorizontalCalder", &geo::sculptureHorizontalCalder},
    {"tombeAbbeDelille", &geo::tombeAbbeDelille}, {"tombeCenotapheBaudelaire", &geo::tombeCenotapheBaudelaire},
    {"tombeDantan", &geo::tombeDantan}, {"tombeDragon", &geo::tombeDragon}, {"tombeLaFontaineMoliere", &geo::tombeLaFontaineMoliere},
    {"tombeLegruLhenoret", &geo::tombeLegruLhenoret}, {"tombeGaspardMonge", &geo::tombeGaspardMonge}, {"tombeHeloiseAbelard", &geo::tombeHeloiseAbelard},
    {"sculptureIdeeDiPietra", &geo::sculptureIdeeDiPietra},
    {"sculptureBelCostume", &geo::sculptureBelCostume},
    {"sculptureEchiquierRichier", &geo::sculptureEchiquierRichier},
    {"sculptureNaissanceFormes", &geo::sculptureNaissanceFormes},
    {"sculptureFilsProdigue", &geo::sculptureFilsProdigue},
    {"equilibreHogommat", &geo::equilibreHogommat},
    {"murDesFederes", &geo::murDesFederes},
    {"twistedLamppostStar", &geo::twistedLamppostStar},
    {"obelisquePyramideVincennes", &geo::obelisquePyramideVincennes},
    {"regardMaussins", &geo::regardMaussins},
    {"monumentDebussy", &geo::monumentDebussy},
    {"monumentLeclercOrleans", &geo::monumentLeclercOrleans},
    {"pavillonReunion", &geo::pavillonReunion},
    {"pavillonPetiteMairie", &geo::pavillonPetiteMairie},
    {"louisXIV", &geo::louisXIV},
    {"fochTrocadero", &geo::fochTrocadero},
    {"placeConcorde", &geo::placeConcorde},
    {"concordeGatePier", &geo::concordeGatePier},
    {"marlyPedestal", &geo::marlyPedestal},
    {"flammeLiberte", &geo::flammeLiberte},
    {"fontaineInnocents", &geo::fontaineInnocents},
    {"fontaineSaintMichel", &geo::fontaineSaintMichelBuilt},
    {"castelBeranger", &geo::castelBeranger},
    {"hotelMezzara", &geo::hotelMezzara},
    {"eauxMinerales", &geo::eauxMinerales},
    {"sgraffiti", &geo::sgraffiti},
    {"immeubleLavirotte", &geo::immeubleLavirotte},
    {"ceramicHotel", &geo::ceramicHotel},
    {"ceintureStation", &geo::ceintureStation},
    {"ceintureStationBrick", &geo::ceintureStationBrick},
    {"ceintureStationPlain", &geo::ceintureStationPlain},
    {"gareAlmaRiver", &geo::gareAlmaRiver},
    {"gareAlmaStreet", &geo::gareAlmaStreet},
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

}  // namespace lmt12
}  // namespace geo
