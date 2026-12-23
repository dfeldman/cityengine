// setts.hpp — which kind of setts lies where (the look: shaders/setts.gdshaderinc). The kind travels in the ground mesh's colour, blue = 0.46 + 0.004 k. Kinds: 0 street setts 16 x 10 cm, 1 old street setts, 2 segmental arcs,
// 3 slantwise, 4 the king's courts at Versailles, 5 San Francisco's basalt blocks, 6 brick, 7 fans. Squares laid in setts: setts_data.hpp (OpenStreetMap; the bake only says "paved").
#pragma once
#include "city_state.hpp"
#include "city_helpers.hpp"
#include "setts_data.hpp"

namespace geo {
namespace setts {
TUNE(bool, ON, true);
TUNE(double, QUARTER, 170);      // m: streets this near each other have the same kind
TUNE(double, OLD_SHARE, 0.34);   // the share of Paris quarters with old, bigger setts
TUNE(double, ARC_SHARE, 0.70);   // of the squares guessed to be setts, those in arcs; the rest slantwise
inline double code(int k) { return 0.46 + 0.004 * k; }
inline bool paris(const City& c) { return c.region["viaduct"].type == Json::Str && c.region["viaduct"].s == "paris"; }
/** a street's setts, by the place */
inline int street(const City& c, double x, double z) {
  if (!paris(c)) return 5;
  if (c.proj) {
    const LatLon p = c.proj->toLatLon({x, z});
    if (p.lon < 2.16) return 1;                                                                              // Versailles
    const double mx = (p.lon - 2.3405) * 73250, mz = (p.lat - 48.8868) * 111320; if (mx * mx / (520.0 * 520.0) + mz * mz / (330.0 * 330.0) < 1) return 1;   // the hill of Montmartre
    const double ux = (p.lon - 2.3495) * 73250, uz = (p.lat - 48.8425) * 111320; if (ux * ux + uz * uz < 330.0 * 330.0) return 1;                          // Mouffetard, Contrescarpe
  }
  const double i = std::floor(x / QUARTER), j = std::floor(z / QUARTER), s = std::sin(i * 12.9898 + j * 78.233) * 43758.5453; return s - std::floor(s) < OLD_SHARE ? 1 : 0;
}
/** the colour of a lane on foot: the pavement's, its blue saying which setts where it is cobbled or brick */
inline V3c walk(const City& c, const std::string& surface, const CityPoint& at, V3c pavement) {
  if (ON && surface == "cobblestone") pavement[2] = code(street(c, at.x, at.z)); else if (ON && surface == "brick") pavement[2] = code(6); return pavement;
}
struct Square { int kind = 0; std::vector<XZ> ring; double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9; };   // 1e-6 degrees from 2.3, 48.86
inline const std::vector<Square>& squares() {
  static const std::vector<Square> all = [] {
    std::vector<Square> o; for (const int* p = SQUARES; *p >= 0;) { Square s; s.kind = *p++; const int n = *p++; for (int i = 0; i < n; i++, p += 2) { s.ring.push_back({(double)p[0], (double)p[1]}); s.x0 = std::min(s.x0, (double)p[0]); s.x1 = std::max(s.x1, (double)p[0]); s.z0 = std::min(s.z0, (double)p[1]); s.z1 = std::max(s.z1, (double)p[1]); } o.push_back(std::move(s)); } return o; }();
  return all;
}
/** the setts of a paved piece (city metres), -1 when none are known there: most of its corners, drawn in a little, must lie in a square of the list */
inline int square(const City& c, const Ring& r) {
  if (!ON || !c.proj || !paris(c) || r.size() < 3) return -1;
  double mx = 0, mz = 0; for (const auto& p : r) { mx += p.x / (double)r.size(); mz += p.z / (double)r.size(); }
  std::vector<XZ> q; for (const auto& p : r) { const LatLon l = c.proj->toLatLon({p.x + (mx - p.x) * 0.08, p.z + (mz - p.z) * 0.08}); q.push_back({(l.lon - 2.3) * 1e6, (l.lat - 48.86) * 1e6}); }
  for (const Square& s : squares()) {
    int in = 0; for (const XZ& p : q) if (p.x >= s.x0 && p.x <= s.x1 && p.z >= s.z0 && p.z <= s.z1 && insideEO(s.ring, p.x, p.z)) in++;
    if (in * 2 > (int)q.size()) return s.kind;
  }
  return -1;
}
/** the paving's uvs brought near 0 by whole kilometres: metres from the middle of Paris leave no millimetres at Versailles */
inline void nearUvs(MeshBuilder& out, size_t base) {
  const size_t n = out.positions.size() / 3; if (base >= n) return; for (int a = 0; a < 2; a++) { const double k = 1000 * std::round(out.uvs[base * 2 + a] / 1000); if (k != 0) for (size_t v = base; v < n; v++) out.uvs[v * 2 + a] -= k; }
}
/** does a paved piece shake a bike: laid in setts by the list or by city_ground.hpp's guess (bricks are flat) */
inline bool underWheels(const City& c, const TileArea& a) {
  if (!ON || a.kind != "paved" || a.brick) return false; if (a.surface) return *a.surface == "cobblestone";
  Ring r; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) r.push_back({a.ring[i], a.ring[i + 1]});
  return square(c, r) >= 0 || (!a.parking && plazaType(paris(c), r) == PLAZA_TYPE_setts);
}
}  // namespace setts
}  // namespace geo
