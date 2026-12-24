// marin_trees.hpp — PORT-ONLY: Marin's trees the map does not have: oaks, eucalyptus, cypress and pines beside the houses and along the verges of the hill streets, so that from the water roofs
// stand among trees. They join a tile's own plantings as it loads (tile_full.hpp), so near, far and shadow are the trees' own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>
#include "lean.hpp"
#include "projection.hpp"
#include "tile.hpp"
#include "tune.hpp"

namespace geo {
namespace marin {
TUNE(double, MARIN_TREES, 1.0);            // trees a house, about; 0: none
TUNE(double, MARIN_VERGE, 17); TUNE(double, MARIN_VERGE_SHARE, .55);   // m between the places along a street's verge, how many are used
TUNE(double, MARIN_TREE_GAP, 5.0); TUNE(int, MARIN_TREE_MOST, 90);      // m from tree to tree; most a tile
inline double treeDice(double x, double z, int n) { const double q = std::sin(x * 12.9898 + z * 78.233 + n * 37.719) * 43758.5453; return q - std::floor(q); }
inline double toLine(const Flat& p, double x, double z, bool closed) {
  double best = 1e18; const size_t n = p.size() / 2; for (size_t i = 0; i + (closed ? 0 : 1) < n; i++) { const size_t j = (i + 1) % n; const double ax = p[i * 2], az = p[i * 2 + 1], dx = p[j * 2] - ax, dz = p[j * 2 + 1] - az, l = dx * dx + dz * dz, t = l > 0 ? std::min(1., std::max(0., ((x - ax) * dx + (z - az) * dz) / l)) : 0; best = std::min(best, std::hypot(ax + dx * t - x, az + dz * t - z)); } return best;
}
inline bool inFlat(const Flat& p, double x, double z) { bool in = false; const size_t n = p.size() / 2; for (size_t i = 0, j = n - 1; i < n; j = i++) if ((p[i * 2 + 1] > z) != (p[j * 2 + 1] > z) && x < (p[j * 2] - p[i * 2]) * (z - p[i * 2 + 1]) / (p[j * 2 + 1] - p[i * 2 + 1]) + p[i * 2]) in = !in; return in; }
/** how many were added */
inline int trees(TileData& t, const Projection& proj) {
  if (MARIN_TREES <= 0 || t.buildings.empty()) return 0; { const Flat& r = t.buildings[0].ring; if (r.size() < 6) return 0; const LatLon p = proj.toLatLon({r[0], r[1]}); if (p.lat < 37.8440 || p.lon > -122.4440) return 0; }
  static const int OAK = 23, GUM = 15, PINE = 16, CYPRESS = 17, LAUREL = 3; int made = 0; const bool hasY = t.plantingY && t.plantingY->size() * 5 >= t.plantings.size(); std::vector<std::array<double, 2>> had; for (size_t i = 0; i + 4 < t.plantings.size(); i += 5) had.push_back({t.plantings[i], t.plantings[i + 1]});
  const auto put = [&](double x, double z, double wall, bool verge) {
    if (made >= MARIN_TREE_MOST) return; for (const auto& q : had) if (std::hypot(q[0] - x, q[1] - z) < MARIN_TREE_GAP) return;
    for (const PackedEdge& e : t.edges) if (toLine(e.points, x, z, false) < e.width / 2 + (e.foot ? .7 : std::max(1.3, e.walk + .5))) return;
    for (const PackedBuilding& b : t.buildings) if (b.ring.size() >= 6 && (inFlat(b.ring, x, z) || toLine(b.ring, x, z, true) < wall)) return;
    for (const TileArea& a : t.areas) if ((a.kind == "water" || a.kind == "sand" || a.kind == "pitch" || a.parking) && a.ring.size() >= 6 && inFlat(a.ring, x, z)) return;
    const LatLon p = proj.toLatLon({x, z}); if (p.lat > 37.8530 && p.lat < 37.8600 && p.lon > -122.4815) return;   // (Bridgeway's waterfront keeps its view)
    const double k = treeDice(x, z, 1), s = treeDice(x, z, 2); int form = verge ? (k < .55 ? OAK : k < .75 ? CYPRESS : k < .92 ? GUM : LAUREL) : (k < .42 ? OAK : k < .66 ? GUM : k < .82 ? CYPRESS : k < .93 ? PINE : LAUREL); if (lean::marinTreeKinds < 5) form = form == LAUREL || form == OAK ? OAK : CYPRESS;
    const double h = form == OAK ? 6 + 4 * s : form == GUM ? 12 + 8 * s : form == LAUREL ? 5 + 3 * s : 8 + 6 * s;
    t.plantings.insert(t.plantings.end(), {x, z, h, treeDice(x, z, 3) * 6.283, 1.0 + 2 * form}); if (hasY) t.plantingY->push_back(std::numeric_limits<double>::quiet_NaN()); had.push_back({x, z}); made++; };
  for (const PackedBuilding& b : t.buildings) { if (b.ring.size() < 6 || b.minHeight.value_or(0) > .5) continue; const size_t n = b.ring.size() / 2; double cx = 0, cz = 0, R = 0; for (size_t i = 0; i < n; i++) cx += b.ring[i * 2] / n, cz += b.ring[i * 2 + 1] / n; for (size_t i = 0; i < n; i++) R = std::max(R, std::hypot(b.ring[i * 2] - cx, b.ring[i * 2 + 1] - cz));
    for (int i = 0; i < 4; i++) { if (treeDice(cx, cz, 10 + i) > MARIN_TREES * .5) continue; const double a = treeDice(cx, cz, 20 + i) * 6.283, d = R + 1.5 + 4 * treeDice(cx, cz, 30 + i); put(cx + std::cos(a) * d, cz + std::sin(a) * d, 2.2, false); } }
  for (const PackedEdge& e : t.edges) { if (e.foot || e.tunnel || e.bridge || e.points.size() < 4 || e.kind == "motorway" || e.kind == "trunk") continue; double left = MARIN_VERGE * .5;
    for (size_t i = 0; i + 3 < e.points.size(); i += 2) { const double ax = e.points[i], az = e.points[i + 1], dx = e.points[i + 2] - ax, dz = e.points[i + 3] - az, l = std::hypot(dx, dz); if (l < .1) continue; double at = left; for (; at < l; at += MARIN_VERGE) { const double x = ax + dx * at / l, z = az + dz * at / l, o = e.width / 2 + std::max(1.3, e.walk + .5) + .5; for (double s : {-1.0, 1.0}) if (treeDice(x, z, s > 0 ? 5 : 6) < MARIN_VERGE_SHARE) put(x - dz / l * s * o, z + dx / l * s * o, 1.6, true); } left = at - l; } }
  return made;
}
}  // namespace marin
}  // namespace geo
