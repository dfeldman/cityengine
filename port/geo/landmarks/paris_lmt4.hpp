// lmT4 dispatch: one has/build pair over the builders agent lmT4 ported (minor fountains/monuments, carousels, ...). Wired once into
// landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_lmt4_a.hpp"
#include "paris_lmt4_b.hpp"
#include "paris_lmt4_c.hpp"
#include "paris_lmt4_d.hpp"
#include "paris_lmt4_e.hpp"
#include "paris_lmt4_f.hpp"
#include "paris_lmt4_carousels.hpp"

namespace geo {
namespace lmt4 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"fontaineBaleineBleue", &geo::fontaineBaleineBleue}, {"fontaineDiane", &geo::fontaineDiane}, {"colonneDaubenton", &geo::colonneDaubenton},
    {"fontaineEmbacle", &geo::fontaineEmbacle}, {"danseFontaineEmergente", &geo::danseFontaineEmergente}, {"droitsDeLHomme", &geo::droitsDeLHomme},
    {"fontaineArtsMetiers", &geo::fontaineArtsMetiers}, {"fontaineLouvois", &geo::fontaineLouvois},
    {"fontaineAmbassadeurs", &geo::fontaineAmbassadeurs}, {"fontaineAvril", &geo::fontaineAvril}, {"fontaineBaqueIssy", &geo::fontaineBaqueIssy},
    {"fontaineBassinSoufflot", &geo::fontaineBassinSoufflot}, {"bassinRondPalais", &geo::bassinRondPalais}, {"bassinOvalePalais", &geo::bassinOvalePalais},
    {"fontaineChildebert", &geo::fontaineChildebert}, {"fontaineCirque", &geo::fontaineCirque},
    {"fontaineEphresienne", &geo::fontaineEphresienne}, {"fontaineGaillon", &geo::fontaineGaillon}, {"fontaineGrilleCoq", &geo::fontaineGrilleCoq},
    {"fontaineEugeneDelacroix", &geo::fontaineEugeneDelacroix}, {"fontaineMarcheCarmes", &geo::fontaineMarcheCarmes}, {"fontaineMiroirEau", &geo::fontaineMiroirEau},
    {"fontainePastorale", &geo::fontainePastorale}, {"fontainePlaceFrancoisIer", &geo::fontainePlaceFrancoisIer}, {"fontainePolypores", &geo::fontainePolypores},
    {"fontainePuitsButteAuxCailles", &geo::fontainePuitsButteAuxCailles}, {"fontaineSaussure", &geo::fontaineSaussure},
    {"fontaineSquareLamartine", &geo::fontaineSquareLamartine}, {"fontaineSquareTolstoi", &geo::fontaineSquareTolstoi}, {"fontaineLionsNubie", &geo::fontaineLionsNubie},
    {"fontaineDejean", &geo::fontaineDejean}, {"fontaineGavarni", &geo::fontaineGavarni}, {"fontaineGrenelle", &geo::fontaineGrenelle},
    {"parisManege", &geo::parisManege}, {"acclimCarrousel", &geo::acclimCarrousel},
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

}  // namespace lmt4
}  // namespace geo
