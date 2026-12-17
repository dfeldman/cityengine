// lmT28 dispatch: has/build pair over the big Paris venues agent lmT28 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
// A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <string>
#include <unordered_map>
#include "paris_lmt28_museums.hpp"
#include "paris_lmt28_venues.hpp"
#include "paris_lmt28_b.hpp"
#include "paris_lmt28_c.hpp"
//@@INCLUDES

namespace geo {
namespace lmt28 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"fondationLouisVuitton", &geo::lmt28::museums_ts::fondationLouisVuitton},
    {"institutMondeArabe", &geo::lmt28::museums_ts::institutMondeArabe},
    {"quaiBranly", &geo::lmt28::museums_ts::quaiBranly},
    {"seineMusicale", &geo::lmt28::venues_ts::seineMusicale},
    {"palaisCongres", &geo::lmt28::venues_ts::palaisCongres},
    {"citeDeLaMode", &geo::lmt28::b_ts::citeDeLaMode},
    {"plenitudeArena", &geo::lmt28::b_ts::plenitudeArena},
    {"domeParis", &geo::lmt28::b_ts::domeParis},
    {"piscineVallerey", &geo::lmt28::c_ts::piscineVallerey},
    {"piscineMolitor", &geo::lmt28::c_ts::piscineMolitor},
    {"stadeCoubertin", &geo::lmt28::c_ts::stadeCoubertin},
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

}  // namespace lmt28
}  // namespace geo
