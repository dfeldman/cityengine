// shore_land.hpp — PORT-ONLY. Where the land meets the sea, by rule at run time (the baked tiles stay as they are; owner's list A1 and B4, build/live/notes/ground.md).
//  1. Dry land stands LAND_OVER above the sea: the elevation data reads the bay's level or its bed under quays, piers and car parks, and these lay up to 1.2 m under the water.
//     Everything outside the sea's outline and outside every pond is held up; the beach's face is laid on afterwards, so beaches still run down into the water.
//  2. A trail over a beach follows the lowered sand (its baked heights are the old ground's: it stood on a bank up to 3 m high and its walkers in the air).
//  3. A pond over the lowered sand is not there (it hung 1.5 m over the beach).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "tune.hpp"
#include "beach_surf.hpp"
#include "tile.hpp"

namespace geo {
namespace shoreland {
using beachsurf::P; using beachsurf::Ramp;
TUNE(bool, ON, true);
TUNE(double, LAND_OVER, 0.6);   // m over the sea the dry land stands at least
TUNE(double, OUT, 3);           // m past the coastline over which that falls to the bed
TUNE(double, CELL, 32);
TUNE(double, DEEPEST, 8);       // m under the sea: lower than this is a pit or a tunnel, not a shore
TUNE(double, POND_OVER, 0.3);   // m a pond's water may stand over the beach's face

/** car parks and paved yards mapped out over the sea (piers): their ground stands over it too. Filed as each tile is read, before either city takes it; asked only where the ground is low and wet */
struct Yards { std::shared_mutex mu; std::unordered_map<std::string, bool> seen; std::unordered_map<int64_t, std::vector<std::shared_ptr<const std::vector<P>>>> at; static int64_t key(double x, double z) { return ((int64_t)std::floor(x / 32) << 32) ^ (uint32_t)(int)std::floor(z / 32); }
  void add(const TileData& t) { std::unique_lock<std::shared_mutex> l(mu); if (!seen.emplace(t.key, true).second) return; for (const TileArea& a : t.areas) { if ((a.kind != "lot" && a.kind != "paved") || a.top || a.ring.size() < 6) continue; auto q = std::make_shared<std::vector<P>>(); double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { q->push_back({a.ring[i], a.ring[i + 1]}); x0 = std::min(x0, a.ring[i]); x1 = std::max(x1, a.ring[i]); z0 = std::min(z0, a.ring[i + 1]); z1 = std::max(z1, a.ring[i + 1]); }
      for (double x = std::floor((x0 - 1) / 32); x <= std::floor((x1 + 1) / 32); x++) for (double z = std::floor((z0 - 1) / 32); z <= std::floor((z1 + 1) / 32); z++) at[key(x * 32 + 1, z * 32 + 1)].push_back(q); } }
  bool on(double x, double z) { std::shared_lock<std::shared_mutex> l(mu); auto it = at.find(key(x, z)); if (it == at.end()) return false; for (const auto& r : it->second) { if (beachsurf::insideRing(*r, x, z)) return true; for (size_t i = 0, j = r->size() - 1; i < r->size(); j = i++) { const P a = (*r)[j], b = (*r)[i]; const double ex = b.x - a.x, ez = b.z - a.z, L = ex * ex + ez * ez, t = L > 0 ? std::max(0., std::min(1., ((x - a.x) * ex + (z - a.z) * ez) / L)) : 0; if (std::hypot(a.x + ex * t - x, a.z + ez * t - z) < 1) return true; } } return false; } };
inline Yards& yards() { static Yards y; return y; }

struct Shore { bool has = false; double sea = 0; Ramp land, face, all; };   // land: rule 1 alone; face: the beach's face alone; all: what the terrain stands on

inline Ramp landFloor(const std::vector<beachsurf::SeaRing>& seaRings, std::vector<std::vector<P>> ponds, double sea) {
  if (seaRings.empty()) return nullptr;
  double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (const auto& s : seaRings) for (const P& p : s.ring) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
  struct Grid { double cell; int i0, j0, cols, rows; std::vector<uint8_t> mid; std::vector<std::array<double, 4>> seg; std::unordered_map<int, std::vector<int>> segs, pondsIn; std::vector<std::vector<P>> ponds; }; auto G = std::make_shared<Grid>(); Grid& g = *G; const double C = g.cell = CELL;
  g.i0 = (int)std::floor(x0 / C) - 1; g.j0 = (int)std::floor(z0 / C) - 1; g.cols = (int)std::floor(x1 / C) - g.i0 + 2; g.rows = (int)std::floor(z1 / C) - g.j0 + 2; g.mid.assign((size_t)g.cols * g.rows, 0);
  std::vector<std::vector<double>> cross(g.rows);   // where the coast crosses each row's middle line
  const auto each = [&](double ax, double bx, double az, double bz, double m, auto&& f) { const int a = std::max(0, (int)std::floor((std::min(ax, bx) - m) / C) - g.i0), b = std::min(g.cols - 1, (int)std::floor((std::max(ax, bx) + m) / C) - g.i0), c = std::max(0, (int)std::floor((std::min(az, bz) - m) / C) - g.j0), d = std::min(g.rows - 1, (int)std::floor((std::max(az, bz) + m) / C) - g.j0); for (int j = c; j <= d; j++) for (int i = a; i <= b; i++) f(i, j); };
  const auto ring = [&](const std::vector<P>& r) { for (size_t n = 0; n < r.size(); n++) { const P a = r[n], b = r[(n + 1) % r.size()]; if (a.x == b.x && a.z == b.z) continue; const int k = (int)g.seg.size(); g.seg.push_back({a.x, a.z, b.x, b.z});
      const double ex = b.x - a.x, ez = b.z - a.z, L = std::hypot(ex, ez), R = OUT + C * .7072; each(a.x, b.x, a.z, b.z, OUT, [&](int i, int j) { const double mx = (i + g.i0 + .5) * C, mz = (j + g.j0 + .5) * C; if (std::fabs((mx - a.x) * ez - (mz - a.z) * ex) <= R * L) g.segs[j * g.cols + i].push_back(k); });
      const int j0 = std::max(0, (int)std::ceil(std::min(a.z, b.z) / C - .5) - g.j0), j1 = std::min(g.rows - 1, (int)std::floor(std::max(a.z, b.z) / C - .5) - g.j0); for (int j = j0; j <= j1; j++) { const double z = (j + g.j0 + .5) * C; if ((a.z > z) != (b.z > z)) cross[j].push_back(a.x + (z - a.z) / ez * ex); } } };
  for (const auto& s : seaRings) { ring(s.ring); for (const auto& h : s.holes) ring(h); }
  for (int j = 0; j < g.rows; j++) { auto& c = cross[j]; std::sort(c.begin(), c.end()); size_t k = 0; for (int i = 0; i < g.cols; i++) { const double x = (i + g.i0 + .5) * C; while (k < c.size() && c[k] <= x) k++; g.mid[(size_t)j * g.cols + i] = k & 1; } }
  g.ponds = std::move(ponds); for (size_t n = 0; n < g.ponds.size(); n++) { double a = 1e18, b = -1e18, c = 1e18, d = -1e18; for (const P& p : g.ponds[n]) { a = std::min(a, p.x); b = std::max(b, p.x); c = std::min(c, p.z); d = std::max(d, p.z); } if (a <= b) each(a, b, c, d, 0, [&](int i, int j) { g.pondsIn[j * g.cols + i].push_back((int)n); }); }
  return [G, sea](double x, double z, double h) -> double {
    const double low = sea + LAND_OVER; if (!(h < low) || h < sea - DEEPEST) return h; const Grid& g = *G; const double C = g.cell; const int i = (int)std::floor(x / C) - g.i0, j = (int)std::floor(z / C) - g.j0; if (i < 0 || j < 0 || i >= g.cols || j >= g.rows) return h;
    const int k = j * g.cols + i; bool wet = g.mid[k]; double d = OUT; const double mx = (i + g.i0 + .5) * C, mz = (j + g.j0 + .5) * C, rx = x - mx, rz = z - mz;
    if (auto it = g.segs.find(k); it != g.segs.end()) for (int s : it->second) { const auto& q = g.seg[s]; const double ex = q[2] - q[0], ez = q[3] - q[1], t = std::max(0., std::min(1., ((x - q[0]) * ex + (z - q[1]) * ez) / (ex * ex + ez * ez))); d = std::min(d, std::hypot(q[0] + ex * t - x, q[1] + ez * t - z));
      const double den = rx * ez - rz * ex; if (den != 0) { const double u = ((q[0] - mx) * ez - (q[1] - mz) * ex) / den, v = ((q[0] - mx) * rz - (q[1] - mz) * rx) / den; if (u >= 0 && u < 1 && v >= 0 && v < 1) wet = !wet; } }
    if (wet && yards().on(x, z)) return low;
    if (wet) return h + (low - h) * (1 - d / OUT);
    if (auto it = g.pondsIn.find(k); it != g.pondsIn.end()) for (int n : it->second) if (beachsurf::insideRing(g.ponds[n], x, z)) return h;
    return low;
  };
}

inline Shore buildShore(const Json& index) {
  Shore o; const auto s = beachsurf::indexShore(index); if (!s.has) return o; o.sea = s.sea; const auto runs = s.runs("beach"); const Ramp old = beachsurf::seaShore(runs, s.seaRings, s.sea); if (!ON || s.seaRings.empty()) { o.all = old; return o; }
  std::vector<std::vector<P>> ponds; for (const Json& a : index["legacy"]["water"].a) { if (a["sea"].type == Json::Bool && a["sea"].b) continue; std::vector<P> r; const Json& f = a["ring"]; for (size_t i = 0; i + 1 < f.a.size(); i += 2) r.push_back({f.a[i].n, f.a[i + 1].n}); if (r.size() > 2) ponds.push_back(std::move(r)); }
  o.has = true; o.face = beachsurf::shoreRamp(runs, s.sea); o.land = landFloor(s.seaRings, std::move(ponds), s.sea); const Ramp land = o.land; o.all = old ? Ramp([land, old](double x, double z, double h) { return old(x, z, land(x, z, h)); }) : land; return o;
}
/** the city's shore, made once and shared (it only answers questions): the ground, the city's data and the tile workers each asked for their own, 38 MB in San Francisco */
inline Shore fromIndex(const Json& index) {
  static std::mutex& mu = *new std::mutex; static std::string& of = *new std::string; static Shore& last = *new Shore; const std::string key = index["id"].s + "|" + index["baked"].s + "|" + std::to_string(index["legacy"]["water"].a.size()) + "|" + std::to_string(index["tiles"].a.size() + index["tiles"].o.size());
  std::lock_guard<std::mutex> g(mu); if (of != key) { last = buildShore(index); of = key; } return last;
}

/** a street's or a path's baked height at a point: over the sea, and on a beach a trail's lies on the lowered sand */
inline double edgeHeight(const Shore& S, double x, double z, double h, bool trail) { if (h < S.sea + LAND_OVER && h > S.sea - DEEPEST) h = S.sea + LAND_OVER; return trail && S.face ? S.face(x, z, h) : h; }
inline bool isTrail(const PackedEdge& e) { return e.foot && (e.surface == "dirt" || e.surface == "sand" || e.surface == "gravel" || e.surface == "grass"); }

/** a read tile, before either city takes it (TilePrep) */
inline void tile(TileData& t, const Shore& S) {
  if (!S.has) return;
  yards().add(t);
  for (PackedEdge& e : t.edges) { if (!e.heights || e.bridge || e.tunnel || e.bore || e.cut || e.ramp || (e.layer && *e.layer != 0)) continue; const bool trail = isTrail(e); for (size_t i = 0; i < e.heights->size() && i * 2 + 1 < e.points.size(); i++) (*e.heights)[i] = edgeHeight(S, e.points[i * 2], e.points[i * 2 + 1], (*e.heights)[i], trail); }
  for (PackedBuilding& b : t.buildings) if (b.baseY && b.ring.size() >= 6) { double x = 0, z = 0; const double n = (double)(b.ring.size() / 2); for (size_t i = 0; i + 1 < b.ring.size(); i += 2) { x += b.ring[i] / n; z += b.ring[i + 1] / n; } b.baseY = S.land(x, z, *b.baseY); }
  if (t.plantingY) for (size_t i = 0; i < t.plantingY->size() && i * 5 + 1 < t.plantings.size(); i++) (*t.plantingY)[i] = S.land(t.plantings[i * 5], t.plantings[i * 5 + 1], (*t.plantingY)[i]);
  if (S.face) t.areas.erase(std::remove_if(t.areas.begin(), t.areas.end(), [&](const TileArea& a) { if (a.kind != "water" || a.sea || !a.level || *a.level < S.sea + POND_OVER || a.ring.size() < 6) return false; double x = 0, z = 0; const double n = (double)(a.ring.size() / 2); for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { x += a.ring[i] / n; z += a.ring[i + 1] / n; } return S.face(x, z, *a.level) < *a.level - POND_OVER; }), t.areas.end());
}
/** the ride graph's own copy of the same streets and paths, once after it is read: left as baked they lay up to 6 m under the land the tiles got (the piers' promenades, Aquatic Park). @return edges lifted */
template <class Graph> inline int rides(Graph& G, const Shore& S) {
  int n = 0; if (!S.has) return n;
  for (auto& e : G.edgeList) { if (!e.hasHeights || e.heights.size() != e.points.size() || e.bridge || e.tunnel || e.bore || (e.layer && *e.layer != 0)) continue; const bool trail = e.foot && (e.surface == "dirt" || e.surface == "sand" || e.surface == "gravel" || e.surface == "grass"); bool any = false;
    for (size_t i = 0; i < e.heights.size(); i++) { const double h = edgeHeight(S, e.points[i].x, e.points[i].z, e.heights[i], trail); any |= h != e.heights[i]; e.heights[i] = h; } n += any; }
  return n;
}
}  // namespace shoreland
}  // namespace geo
