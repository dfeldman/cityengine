// lmR21 dispatch: one has/build pair over the builders agent lmR21 ported (venues, rive gauche, ...). Wired once into landmarks_test.cpp and
// landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_venues_racecourses.hpp"
#include "paris_venues_parks.hpp"
#include "paris_venues_roland_garros.hpp"
#include "paris_extras.hpp"
#include "paris_batch12_malletstevens.hpp"
#include "paris_batch3_olympiades.hpp"
#include "paris_rivegauche_rive_gauche.hpp"
#include "paris_rivegauche_zoo.hpp"

namespace geo {
namespace lmr21 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"longchampGrandstand", &geo::longchampGrandstand}, {"auteuilStandA", &geo::auteuilStandA}, {"auteuilStandB", &geo::auteuilStandB},
    {"auteuilStandC", &geo::auteuilStandC}, {"auteuilStandD", &geo::auteuilStandD},
    {"sibylleTemple", &geo::sibylleTemple}, {"chateauBagatelle", &geo::chateauBagatelle}, {"rotondeChartres", &geo::rotondeChartres},
    {"citroenSerreNord", &geo::citroenSerreNord}, {"citroenSerreSud", &geo::citroenSerreSud},
    {"rgChatrier", &geo::rgChatrier}, {"rgLenglen", &geo::rgLenglen}, {"rgSimonneMathieu", &geo::rgSimonneMathieu}, {"rgCourts", &geo::rgCourts},
    {"barriereEnfer", &geo::barriereEnfer}, {"railPortal", &geo::railPortal}, {"roadPortal", &geo::roadPortal},
    {"fontaineGambetta", &geo::fontaineGambetta}, {"ecoleDeDroit", &geo::ecoleDeDroit},
    {"villaAllatini", &geo::villaAllatini}, {"villaDreyfus", &geo::villaDreyfus}, {"hotelMartel", &geo::hotelMartel}, {"villaReifenberg", &geo::villaReifenberg},
    {"hotelMalletStevens", &geo::hotelMalletStevens}, {"olympiadesDalle", &geo::olympiadesDalle}, {"olympiadesTower", &geo::olympiadesTower},
    {"olympiadesPale", &geo::olympiadesPale}, {"olympiadesRust", &geo::olympiadesRust},
    {"mk2Bibliotheque", &geo::mk2Bibliotheque}, {"lesFrigos", &geo::lesFrigos}, {"halleAuxFarines", &geo::halleAuxFarines}, {"ugcBercy", &geo::ugcBercy},
    {"bercyVillageNorth", &geo::bercyVillageNorth}, {"bercyVillageSouth", &geo::bercyVillageSouth},
    {"fauverie", &geo::fauverie}, {"singerie", &geo::singerie}, {"reptiles", &geo::reptiles}, {"vivarium", &geo::vivarium}, {"menagerieHouse", &geo::menagerieHouse},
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

}  // namespace lmr21
}  // namespace geo
