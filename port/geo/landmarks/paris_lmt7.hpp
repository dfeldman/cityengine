// lmT7 dispatch: has/build over the builders agent lmT7 ported (Vincennes grand rocher/zoo, Versailles orangerie parterre, Cite U). Wired once into
// landmarks_test.cpp and landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_vincennes_grand_rocher.hpp"
#include "paris_vincennes_zoo.hpp"
#include "paris_versailles_orangerie_parterre.hpp"
#include "paris_citeu_deutsch.hpp"
#include "paris_citeu_pavillons.hpp"
#include "paris_citeu_tunisie.hpp"
#include "paris_citeu_entrance.hpp"
#include "paris_citeu_a.hpp"
#include "paris_citeu_b.hpp"
#include "paris_citeu_c.hpp"
#include "paris_citeu_d.hpp"
#include "paris_citeu_e.hpp"
#include "paris_citeu_f.hpp"
#include "paris_citeu_g.hpp"
#include "paris_citeu_h.hpp"
#include "paris_citeu_i.hpp"
#include "paris_citeu_j.hpp"
#include "paris_citeu_k.hpp"
#include "paris_citeu_l.hpp"
#include "paris_citeu_m.hpp"
#include "paris_citeu_n.hpp"
#include "paris_citeu_o.hpp"
#include "paris_citeu_p.hpp"
#include "paris_citeu_q.hpp"
#include "paris_citeu_r.hpp"

namespace geo {
namespace lmt7 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"grandRocher", &geo::grandRocher}, {"grandeSerre", &geo::grandeSerre}, {"grandeVoliere", &geo::grandeVoliere}, {"belvedere", &geo::belvedere},
    {"versaillesOrangerieParterre", &geo::versaillesOrangerieParterre},
    {"fondationDeutschMeurthe", &geo::fondationDeutschMeurthe}, {"fondationEmileLouise", &geo::fondationEmileLouise},
    {"pavillonPasteur", &geo::pavillonPasteur}, {"pavillonCurie", &geo::pavillonCurie}, {"pavillonGreard", &geo::pavillonGreard}, {"pavillonLiard", &geo::pavillonLiard},
    {"maisonTunisie", &geo::maisonTunisie}, {"pavillonBourguiba", &geo::pavillonBourguiba}, {"fondationMonaco", &geo::fondationMonaco},
    {"citeUEntrance", &geo::citeUEntrance}, {"pavillonAppell", &geo::pavillonAppell},
    {"collegeEspagne", &geo::collegeEspagne}, {"fondationArgentine", &geo::fondationArgentine},
    {"fondationAvicenne", &geo::fondationAvicenne}, {"fondationDanoise", &geo::fondationDanoise}, {"fondationHellenique", &geo::fondationHellenique}, {"fondationVictorLyon", &geo::fondationVictorLyon},
    {"maisonEgypte", &geo::maisonEgypte}, {"maisonCanada", &geo::maisonCanada}, {"maisonMaroc", &geo::maisonMaroc},
    {"maisonHeine", &geo::maisonHeine}, {"maisonItalie", &geo::maisonItalie}, {"maisonCambodge", &geo::maisonCambodge}, {"maisonCoree", &geo::maisonCoree},
    {"maisonSuede", &geo::maisonSuede}, {"maisonPortugal", &geo::maisonPortugal}, {"maisonJapon", &geo::maisonJapon},
    {"maisonNorvege", &geo::maisonNorvege}, {"maisonMexique", &geo::maisonMexique},
    {"maisonAgroParisTech", &geo::citeu_h_ts::maisonAgroParisTech}, {"maisonIndustriesAgricoles", &geo::citeu_h_ts::maisonIndustriesAgricoles},
    {"maisonArtsMetiers", &geo::citeu_i_ts::maisonArtsMetiers}, {"maisonArtsMetiersNouvelle", &geo::citeu_i_ts::maisonArtsMetiersNouvelle},
    {"maisonInde", &geo::citeu_j_ts::maisonInde}, {"maisonLiban", &geo::citeu_k_ts::maisonLiban}, {"maisonArmeniens", &geo::citeu_l_ts::maisonArmeniens},
    {"maisonInternationale", &geo::citeu_m_ts::maisonInternationale}, {"maisonIleDeFrance", &geo::citeu_n_ts::maisonIleDeFrance},
    {"maisonProvincesFrance", &geo::citeu_o_ts::maisonProvincesFrance}, {"pavillonAdministratif", &geo::citeu_p_ts::pavillonAdministratif},
    {"collegeFrancoBritannique", &geo::citeu_q_ts::collegeFrancoBritannique}, {"fondationBiermansLapotre", &geo::citeu_r_ts::fondationBiermansLapotre},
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

}  // namespace lmt7
}  // namespace geo
