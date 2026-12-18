// lmF4 dispatch: has/build pair over the Paris builders agent lmF4 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmf4_a.hpp"
#include "paris_lmf4_b.hpp"
#include "paris_lmf4_c.hpp"
#include "paris_lmf4_d.hpp"
#include "paris_lmf4_e.hpp"
#include "paris_lmf4_j.hpp"
#include "paris_lmf4_i.hpp"
#include "paris_lmf4_h.hpp"
#include "paris_lmf4_g.hpp"
#include "paris_lmf4_f.hpp"
#include "paris_lmf4_k.hpp"
#include "paris_lmf4_l.hpp"
#include "paris_lmf4_n.hpp"
#include "paris_lmf4_o.hpp"
#include "paris_lmf4_p.hpp"
#include "paris_lmf4_m.hpp"
#include "paris_lmf4_q.hpp"
#include "paris_lmf4_r.hpp"
#include "paris_lmf4_s.hpp"
#include "paris_lmf4_t.hpp"
#include "paris_lmf7_a.hpp"
#include "paris_lmf7_b.hpp"
#include "paris_lmf7_c.hpp"
#include "paris_lmf7_d.hpp"
#include "paris_lmf7_e.hpp"
#include "paris_lmf7_f.hpp"
#include "paris_lmf7_g.hpp"
#include "paris_batch3_malls.hpp"
#include "paris_lmf12_tribunal.hpp"
//@@INCLUDES

namespace geo {
namespace lmf4 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"immeubleFulton", &geo::lmf4::fulton_ts::immeubleFulton},
    {"valDeGraceHopital", &geo::lmf4::vdgh_ts::valDeGraceHopital},
    {"hautesHerbes", &geo::lmf4::hh_ts::hautesHerbes},
    {"toursDuo", &geo::lmf4::duo_ts::toursDuo},
    {"faculteMedecine", &geo::lmf4::fmed_ts::faculteMedecine},
    {"facultePharmacie", &geo::lmf4::fpha_ts::facultePharmacie},
    {"bnfRichelieu", &geo::lmf4::bnf_ts::bnfRichelieu},
    {"hotelDieu", &geo::lmf4::hdieu_ts::hotelDieu},
    {"prefecturePolice", &geo::lmf4::prefpol_ts::prefecturePolice},
    {"mobilierNational", &geo::lmf4::mobnat_ts::mobilierNational},
    {"ensam", &geo::lmf4::ensam_ts::ensam},
    {"ecoleMilitairePortico", &geo::lmf4::ecolemil_ts::ecoleMilitairePortico},
    {"assembleePortico", &geo::lmf4::assembleePortico},
    {"stravinskySquare", &geo::lmf4::stravinsky_ts::stravinskySquare},
    {"jeanBouin", &geo::lmf4::jeanbouin_ts::jeanBouin},
    {"parcDesPrinces", &geo::lmf4::parcprinces_ts::parcDesPrinces},
    {"accorArena", &geo::lmf4::accor_ts::accorArena},
    {"artDecoApartments78006277", &geo::lmf4::apt78_ts::artDecoApartments78006277},
    {"fers", &geo::lmf4::fers_ts::fers},
    {"hopitalSaintLouis", &geo::lmf4::hsl_ts::hopitalSaintLouis},
    {"sacreCoeurTerraces", &geo::lmf4::sctr_ts::sacreCoeurTerraces},
    {"auteuilGrounds", &geo::lmf4::auteuil_ts::auteuilGrounds},
    {"arenesLutece", &geo::lmf4::arenes_ts::arenesLutece},
    {"valDeGrace", &geo::lmf4::vdgc_ts::valDeGrace},
    {"montparnasseFull", &geo::lmf4::montpfull_ts::montparnasseFull},
    {"gabrielPalaces", &geo::lmf4::gabriel_ts::gabrielPalaces},
    {"trocaderoParvis", &geo::lmf4::trocparvis_ts::trocaderoParvis},
    {"grandesSerres", &geo::lmf4::serres_ts::grandesSerres},
    {"grandeMosquee", &geo::lmf4::mosquee_ts::grandeMosquee},
    {"bercy2", &geo::batch3_malls::bercy2},
    {"tribunal", &geo::lmf12::tribunal_ts::tribunal},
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

}  // namespace lmf4
}  // namespace geo
