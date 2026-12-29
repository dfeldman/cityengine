// traffic/side.hpp — on which side of the street one drives. Everything that lies "to the right" because traffic keeps right asks here.
//
// Lateral places in the simulation are KERB coordinates: metres from the middle of the street towards the kerb one keeps to, + there, - towards the oncoming
// lane. sideSign (+1 keeps right, -1 keeps left) turns them into metres to the RIGHT of the way one looks, and back: the same factor. At +1 nothing changes, to the last bit.
// The sign reaches the simulation as RideGraph::side, set once from the profile (traffic.side); the city's own building steps read profile->traffic.side.
#pragma once
#include <cmath>
#include <string>
#include "tune.hpp"

namespace geo {
namespace side {

TUNE(int, DRIVE_SIDE, 0);   // tests: 0 what the profile says, 1 all keep right, -1 all keep left (TUNE_side_DRIVE_SIDE=-1)

inline double sideSign(const std::string& word) { return DRIVE_SIDE != 0 ? (DRIVE_SIDE < 0 ? -1.0 : 1.0) : word == "left" ? -1.0 : 1.0; }

/** the turn across the oncoming lane (left where one keeps right), and the short one round the near corner. T: ride::Turn */
template <class T> T acrossTurn(double sign) { return sign > 0 ? T::Left : T::Right; }
template <class T> T nearTurn(double sign) { return sign > 0 ? T::Right : T::Left; }

/** `p` moved `kerb` metres towards the kerb of one who looks along `cosH, sinH` (heading 0 = +z, growing to +x) */
template <class P> P towardsKerb(double sign, P p, double cosH, double sinH, double kerb) { const double r = sign * kerb; return {p.x + cosH * r, p.z - sinH * r}; }

/** town::bays' sides (1 the right, 2 the left as the line runs), chosen for traffic that keeps right */
inline int kerbBits(double sign, int bits) { return sign > 0 ? bits : ((bits & 1) << 1) | ((bits & 2) >> 1); }

TUNE(double, HALF_GAP, 1.0);   // metres between the edges of two carriageways that still count as one divided street
TUNE(double, HALF_EDGE, 1.1);  // metres from such a car's middle to the far edge of its carriageway, where that is narrow

/** The half of a divided street whose oncoming half (or a two-way street) lies at its KERB: a map drawn for the other side of driving. Its kerb lane would run into the oncoming one, so its cars
 *  keep to the far edge. Never asked where one keeps right. E: ride::RideEdge; `drives(f)`: cars use it */
template <class E, class List, class Drives> bool oncomingAtKerb(double sign, const E& e, const List& edges, Drives&& drives) {
  if (!e.oneway || e.points.size() < 2) return false;
  int at = 0, off = 0; const size_t n = e.points.size();
  for (const E& f : edges) {
    if (!f.id || f.id == e.id || f.points.size() < 2 || !drives(f)) continue;
    const double reach = (e.width + f.width) / 2 + HALF_GAP;
    for (size_t i = 1; i < n; i++) {
      const auto &a = e.points[i - 1], &b = e.points[i]; const double dx = b.x - a.x, dz = b.z - a.z, l = std::sqrt(dx * dx + dz * dz); if (l < 2) continue;
      const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
      for (size_t j = 1; j < f.points.size(); j++) {
        const auto &p = f.points[j - 1], &q = f.points[j]; const double ex = q.x - p.x, ez = q.z - p.z, m = std::sqrt(ex * ex + ez * ez); if (m < 0.5) continue;
        const double u = ((mx - p.x) * ex + (mz - p.z) * ez) / m; if (u < 0 || u > m) continue;                                  // beside this piece
        const double c = (dx * ex + dz * ez) / (l * m); if (f.oneway ? c > -0.94 : std::fabs(c) < 0.94) continue;                // the other way, within 20 degrees
        const double rx = p.x + ex * u / m - mx, rz = p.z + ez * u / m - mz, kerb = sign * (rx * dz - rz * dx) / l; if (std::fabs(kerb) > reach) continue;
        (kerb > 0 ? at : off)++;
      }
    }
  }
  return at > off;
}

}  // namespace side
}  // namespace geo
