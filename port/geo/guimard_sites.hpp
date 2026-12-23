// guimard_sites.hpp -- port of src/render/paris/guimard-sites.ts: the 86 Guimard entrances still standing (monuments historiques) and the one édicule,
// and guimardTest, the square-then-circle proximity test game.ts:646 hands to City.guimardAt / ediculeAt. Every other Paris entrance is the plain parisEntrance.
// Line-by-line, `// guimard-sites.ts:<line>`.
#pragma once
#include <cmath>
#include <functional>
#include <utility>
#include <vector>
#include "projection.hpp"

namespace geo {
namespace guimard {

// guimard-sites.ts:8 GUIMARD_SITES (lat, lon)
inline const std::vector<std::pair<double, double>>& GUIMARD_SITES() {
  static const std::vector<std::pair<double, double>> v = {
  {48.859194, 2.346222}, {48.863694, 2.348944}, {48.860694, 2.340889}, {48.862392, 2.33665}, {48.862747, 2.33632},
  {48.862498, 2.335609}, {48.864295, 2.330077}, {48.864238, 2.330252}, {48.8695554, 2.336803}, {48.866599, 2.350522},
  {48.86656, 2.350686}, {48.866477, 2.352161}, {48.866572, 2.352217}, {48.8667084, 2.3504533}, {48.866615, 2.36155},
  {48.855625, 2.347397}, {48.855215, 2.347142}, {48.853511, 2.344521}, {48.85325, 2.344194}, {48.85315, 2.34295},
  {48.87887, 2.32274}, {48.87476, 2.32471}, {48.876, 2.344027778}, {48.87158333, 2.330666667}, {48.872537, 2.355919},
  {48.872447, 2.355873}, {48.8775, 2.370806}, {48.879772, 2.35445}, {48.878736, 2.354261}, {48.879725, 2.354825},
  {48.881389, 2.365333}, {48.868333, 2.363056}, {48.856606, 2.370499}, {48.85565, 2.37007}, {48.869057, 2.38041},
  {48.866674, 2.383242}, {48.865436, 2.374562}, {48.862682, 2.387488}, {48.863197, 2.385922}, {48.864402, 2.37859},
  {48.864444, 2.378611}, {48.853056, 2.369167}, {48.839722, 2.395833}, {48.845556, 2.372778}, {48.848056, 2.395},
  {48.847778, 2.395139}, {48.845278, 2.400556}, {48.835556, 2.358333}, {48.830833, 2.355278}, {48.830833, 2.354722},
  {48.838333, 2.360833}, {48.834175, 2.331982}, {48.831577, 2.329931}, {48.831145, 2.329569}, {48.838965, 2.33055},
  {48.842667, 2.31275}, {48.86691667, 2.290222222}, {48.845009, 2.266485}, {48.847387, 2.268594}, {48.871695, 2.293387},
  {48.871625, 2.293616}, {48.84738889, 2.273305556}, {48.848094, 2.260053}, {48.872149, 2.277051}, {48.871426, 2.276758},
  {48.869946, 2.285647}, {48.880278, 2.310278}, {48.8825, 2.321944}, {48.878056, 2.298611}, {48.881111, 2.315}, {48.884167, 2.303611},
  {48.884444, 2.338889}, {48.88283333, 2.343777778}, {48.88369444, 2.332888889}, {48.88227778, 2.337916667}, {48.884286, 2.329062},
  {48.883605, 2.327852}, {48.880502, 2.3749217}, {48.879722, 2.389167}, {48.891389, 2.3775}, {48.881667, 2.370278},
  {48.88, 2.398889}, {48.855833, 2.394722}, {48.851944, 2.397778}, {48.865, 2.398333}, {48.858056, 2.390833},
  };
  return v;
}
// (port) the open glass canopies: Abbesses (from the Hôtel de Ville, 1974) and the place Sainte-Opportune (Châtelet, built in 2000 to the 1900 drawings)
inline const std::vector<std::pair<double, double>>& GUIMARD_CANOPIES() { static const std::vector<std::pair<double, double>> v = {{48.884616, 2.338645}, {48.860375, 2.34645}}; return v; }   // (where OpenStreetMap has the stairs: the listed site of Abbesses is 26 m off)
// guimard-sites.ts:104 GUIMARD_EDICULES: Porte Dauphine's
inline const std::vector<std::pair<double, double>>& GUIMARD_EDICULES() {
  static const std::vector<std::pair<double, double>> v = {{48.872145, 2.27704}};
  return v;
}

// guimard-sites.ts:106 guimardTest(toLocal, r = 20, sites)
inline std::function<bool(double, double)> guimardTest(const Projection& proj, double r = 20, const std::vector<std::pair<double, double>>& sites = GUIMARD_SITES()) {
  std::vector<Point> at;
  for (const auto& s : sites) at.push_back(proj.toLocal({s.first, s.second}));
  return [at, r](double x, double z) {
    for (const Point& p : at) if (std::fabs(p.x - x) < r && std::fabs(p.z - z) < r && std::hypot(p.x - x, p.z - z) < r) return true;
    return false;
  };
}

}  // namespace guimard
}  // namespace geo
