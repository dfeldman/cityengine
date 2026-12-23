// lmT12b dispatch: has/build over the builders agent lmT12b ported (burenColumns, carnavaletCourt, carrouselMontmartre, fontaineAlfredStevens, d3GlassCrest, couleeViaduct1..8).
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt12b_a.hpp"
#include "paris_lmt12b_b.hpp"
#include "paris_lmt12b_c.hpp"
#include "paris_lmt12b_d.hpp"
#include "paris_lmt12b_e.hpp"
#include "paris_lmt12b_f.hpp"
#include "paris_lmt12b_g.hpp"
#include "paris_lmt12b_h.hpp"
#include "paris_lmt34_fontaine_alfred_stevens.hpp"
//@@INCLUDES

namespace geo {
namespace lmt12b {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"burenColumns", &geo::burenColumns}, {"carnavaletCourt", &geo::carnavaletCourt},
    {"carrouselMontmartre", &geo::carrouselMontmartre}, {"fontaineAlfredStevens", &geo::monuments_minor::fontaineAlfredStevens},
    {"d3GlassCrest", &geo::d3GlassCrest},
    {"couleeViaduct1", &geo::couleeViaduct1}, {"couleeViaduct2", &geo::couleeViaduct2}, {"couleeViaduct3", &geo::couleeViaduct3}, {"couleeViaduct4", &geo::couleeViaduct4},
    {"couleeViaduct5", &geo::couleeViaduct5}, {"couleeViaduct6", &geo::couleeViaduct6}, {"couleeViaduct7", &geo::couleeViaduct7}, {"couleeViaduct8", &geo::couleeViaduct8},
    {"cirqueHiver", &geo::cirqueHiver}, {"monumentRepublique", &geo::monumentRepublique}, {"courCarreeFountain", &geo::courCarreeFountain},
    {"louvreInverted", &geo::louvreInverted}, {"louvreMoat", &geo::louvreMoat},
    {"louvrePyramidBasins", &geo::louvrePyramidBasins}, {"dalidaBust", &geo::dalidaBust}, {"maisonLoo", &geo::maisonLoo}, {"leBisEnsci", &geo::leBisEnsci},
    {"hotelDeSens", &geo::hotelDeSens},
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

}  // namespace lmt12b
}  // namespace geo
