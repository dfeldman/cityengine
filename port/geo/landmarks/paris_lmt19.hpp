// lmT19 dispatch: has/build pair over the Paris long-tail builders agent lmT19 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt19_etoiles.hpp"
#include "paris_lmt19_tokyo.hpp"
#include "paris_lmt19_parvis.hpp"
#include "paris_lmt19_defense.hpp"
#include "paris_lmt19_pb6.hpp"
#include "paris_lmt19_roseraie.hpp"
#include "paris_lmt19_jardin.hpp"
#include "paris_lmt19_unesco_jardin.hpp"
#include "paris_lmt19_defense2.hpp"
#include "paris_lmt19_small.hpp"
#include "paris_lmt19_small2.hpp"
#include "paris_lmt19_archipel.hpp"
#include "paris_lmt19_shoah.hpp"
//@@INCLUDES

namespace geo {
namespace lmt19 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"ivryJeanneHachette", &geo::lmt19::ivryJeanneHachette},
    {"ivryEtoile", &geo::lmt19::ivryEtoile},
    {"palaisTokyoWest", &geo::lmt19::palaisTokyoWest},
    {"palaisTokyoEast", &geo::lmt19::palaisTokyoEast},
    {"fontaineAgam", &geo::lmt19::fontaineAgam},
    {"bassinTakis", &geo::lmt19::bassinTakis},
    {"parvisPaving", &geo::lmt19::parvisPaving},
    {"parvisSlab", &geo::lmt19::parvisSlab},
    {"alicante", &geo::lmt19::alicante},
    {"chassagne", &geo::lmt19::chassagne},
    {"cbx", &geo::lmt19::cbx},
    {"legende", &geo::lmt19::legende},
    {"bagatelleRoseraie", &geo::lmt19::bagatelleRoseraie},
    {"jardinPerspective", &geo::lmt19::jardinPerspective},
    {"jardinAnnexes", &geo::lmt19::jardinAnnexes},
    {"unescoJardin", &geo::lmt19::unescoJardin},
    {"fraternite", &geo::lmt19::fraternite},
    {"laChancellerie", &geo::lmt19::laChancellerie},
    {"residenceLaSirene", &geo::lmt19::residenceLaSirene},
    {"residenceMinerve", &geo::lmt19::residenceMinerve},
    {"tourNuages1", &geo::lmt19::tourNuages1},
    {"tourNuages2", &geo::lmt19::tourNuages2},
    {"tourNuages3", &geo::lmt19::tourNuages3},
    {"sullyCourt", &geo::lmt19::sullyCourt},
    {"saintDenysPortico", &geo::lmt19::saintDenysPortico},
    {"fountainExpo", &geo::lmt19::fountainExpo},
    {"saintLouisSpire", &geo::lmt19::saintLouisSpire},
    {"templeMarais", &geo::lmt19::templeMarais},
    {"synagogueTournelles", &geo::lmt19::synagogueTournelles},
    {"curialTower", &geo::lmt19::curialTower},
    {"archipel", &geo::lmt19::archipel},
    {"memorialShoah", &geo::lmt19::memorialShoah},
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

}  // namespace lmt19
}  // namespace geo
