// lmT29 dispatch: has/build pair over the Paris long-tail builders agent lmT29 ported (hotels, mairies, misc). Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt29_mairies.hpp"
#include "paris_lmt29_behague.hpp"
#include "paris_lmt29_roquelaure.hpp"
#include "paris_lmt29_vendome.hpp"
#include "paris_lmt29_brienne.hpp"
#include "paris_lmt29_miramion.hpp"
#include "paris_lmt29_soubise_court.hpp"
#include "paris_lmt33_colbert.hpp"
#include "paris_lmt33_gunsburg.hpp"
#include "paris_lmt33_potocki.hpp"
#include "paris_lmt33_florentin.hpp"
#include "paris_lmt33_gaillard.hpp"
#include "paris_lmt33_castries.hpp"
#include "paris_lmt33_carcano.hpp"
#include "paris_lmt33_rohan.hpp"
#include "paris_lmt33_mercy.hpp"
#include "paris_lmt33_misc1.hpp"
#include "paris_lmf2_a.hpp"
#include "paris_lmf2_b.hpp"
#include "paris_lmf2_c.hpp"
#include "paris_lmf2_vosges.hpp"
#include "paris_lmf2_vendome.hpp"
//@@INCLUDES

namespace geo {
namespace lmt29 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"mairie11e", &geo::lmt29::mairie11e},
    {"mairie12e", &geo::lmt29::mairie12e},
    {"mairie13e", &geo::lmt29::mairie13e},
    {"mairie18e", &geo::lmt29::mairie18e},
    {"mairie19e", &geo::lmt29::mairie19e},
    {"mairie20e", &geo::lmt29::mairie20e},
    {"hotelBehague", &geo::lmt29::hotelBehague},
    {"hotelRoquelaure", &geo::lmt29::hotelRoquelaure},
    {"hotelVendome", &geo::lmt29::hotelVendome},
    {"hotelBrienne", &geo::lmt29::hotelBrienne},
    {"hotelMiramion", &geo::lmt29::hotelMiramion},
    {"soubiseCourt", &geo::lmt29::soubiseCourt},
    {"hotelColbertTorcy", &geo::lmt29::hotelColbertTorcy},
    {"hotelGunsburg", &geo::lmt29::hotelGunsburg},
    {"hotelPotocki", &geo::lmt29::hotelPotocki},
    {"hotelSaintFlorentin", &geo::lmt29::hotelSaintFlorentin},
    {"hotelGaillard", &geo::lmt29::hotelGaillard},
    {"hotelCastries", &geo::lmt29::hotelCastries},
    {"hotelLandolfoCarcano", &geo::lmt29::hotelLandolfoCarcano},
    {"hotelRohan", &geo::lmt29::hotelRohan},
    {"hotelMercyArgenteau", &geo::lmt29::hotelMercyArgenteau},
    {"vosgesGarden", &geo::lmt29::vosgesGarden},
    {"synagogueGuimard", &geo::lmt29::synagogueGuimard},
    {"synagogueBoulogne", &geo::lmt29::synagogueBoulogne},
    {"leMonde", &geo::lmt29::leMonde},
    {"hallePajol", &geo::lmf2::hallePajol},
    {"maisonRose", &geo::lmf2::maisonRose},
    {"placeDuTertre", &geo::lmf2::placeDuTertre},
    {"curvedTerraces", &geo::lmf2::curvedTerraces},
    {"cinematheque", &geo::lmf2::cinematheque},
    {"grandeRotonde", &geo::lmf2::grandeRotonde},
    {"placeVosges", &geo::lmf2::placeVosges},
    {"placeVendome", &geo::lmf2::placeVendome},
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

}  // namespace lmt29
}  // namespace geo
