// lmT5 dispatcher: SF long-tail builders under src/render/landmarks/sf/ (strawberry-hill, fountains, gg-commons, pier39-fronts, thirty-otis,
// ybi-light, marina, monuments, sheds, art-institute, ccsf-mission ...). Each file's builders live in their own sf_lmt5_*.hpp.
#pragma once
#include <string>
#include "sf_lmt5_strawberry_hill.hpp"
#include "sf_lmt5_fountains.hpp"
#include "sf_lmt5_gg_commons.hpp"
#include "sf_lmt5_pier39_fronts.hpp"
#include "sf_lmt5_thirty_otis.hpp"
#include "sf_lmt5_ybi_light.hpp"
#include "sf_lmt5_marina.hpp"
#include "sf_lmt5_monuments.hpp"
#include "sf_lmt5_sheds.hpp"
#include "sf_lmt5_art_institute.hpp"
#include "sf_lmt5_ccsf_mission.hpp"
#include "sf_lmt5_small.hpp"
#include "sf_lmt5_small2.hpp"

namespace geo {
namespace lmt5 {

inline bool has(const std::string& k) {
  return sf_lmt5_strawberry_hill_ts::has(k) || sf_lmt5_fountains_ts::has(k) || sf_lmt5_gg_commons_ts::has(k) || sf_lmt5_pier39_fronts_ts::has(k) ||
         sf_lmt5_thirty_otis_ts::has(k) || sf_lmt5_ybi_light_ts::has(k) || sf_lmt5_marina_ts::has(k) || sf_lmt5_monuments_ts::has(k) ||
         sf_lmt5_sheds_ts::has(k) || sf_lmt5_art_institute_ts::has(k) || sf_lmt5_ccsf_mission_ts::has(k) ||
         sf_lmt5_small_ts::has(k) || sf_lmt5_small2_ts::has(k);
}
inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  return sf_lmt5_strawberry_hill_ts::build(k, out, f) || sf_lmt5_fountains_ts::build(k, out, f) || sf_lmt5_gg_commons_ts::build(k, out, f) ||
         sf_lmt5_pier39_fronts_ts::build(k, out, f) || sf_lmt5_thirty_otis_ts::build(k, out, f) || sf_lmt5_ybi_light_ts::build(k, out, f) ||
         sf_lmt5_marina_ts::build(k, out, f) || sf_lmt5_monuments_ts::build(k, out, f) || sf_lmt5_sheds_ts::build(k, out, f) ||
         sf_lmt5_art_institute_ts::build(k, out, f) || sf_lmt5_ccsf_mission_ts::build(k, out, f) ||
         sf_lmt5_small_ts::build(k, out, f) || sf_lmt5_small2_ts::build(k, out, f);
}

}  // namespace lmt5
}  // namespace geo
