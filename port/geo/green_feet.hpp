// green_feet.hpp — PORT-ONLY: where grass ends and where a tree's bed may lie, read off the ground AS DRAWN (a grid over the tile's ground layers in their paint order), not off the map's rings, which
// pavements and roads are laid over. Beds and grilles (marked in city_furniture.hpp "tree pits") keep off lawns, roads and ridden paths; the lawns' borders get their strip of worn turf (furniture_fine2.hpp).
#pragma once
#include <algorithm>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include "city_furniture.hpp"
#include "ride/graph.hpp"

namespace geo {
namespace feet {
TUNE(double, CELL, 0.25); TUNE(double, PIT_HALF, 0.78); TUNE(double, PIT_LEAST, 0.62); TUNE(double, PIT_SHIFT, 0.15); TUNE(double, PATH_HALF, 1.0);   // m; the smallest bed, as a share; how far a bed may leave its trunk; half a ridden path
TUNE(double, TURF_EVERY, 0.85); TUNE(double, TURF_OVER, 0.012); TUNE(int, TURF_MOST, 3000); TUNE(bool, TURF_TRUE, true);   // the strips lie along the true border and with the slope; off: turned by a square window's guess and level, splinters over the asphalt
enum : uint8_t { NONE, HARD, GREEN, ROAD };
struct Ground { double x0 = 0, z0 = 0; int n = 0; std::vector<uint8_t> c, rank; std::vector<float> y;
  int at(double x, double z) const { const int i = (int)std::floor((x - x0) / CELL), j = (int)std::floor((z - z0) / CELL); return i < 0 || j < 0 || i >= n || j >= n ? -1 : j * n + i; } };
inline bool isPit(int k) { return k == fine::TREE_PIT || k == fine::TREE_GUARD || k == fine::BED_STEEL || k == fine::BED_SETTS || k == fine::BED_BRICK; }
inline Ground ground(const TileBuild& T) {
  Ground g; g.x0 = T.tx * City::TILE; g.z0 = T.tz * City::TILE; g.n = (int)std::ceil(City::TILE / CELL); const size_t N = (size_t)g.n * g.n; g.c.assign(N, NONE); g.rank.assign(N, 0); g.y.assign(N, 0);
  const double lo = grassCode(1) - .01, hi = grassCode(4) + .01;
  for (const auto& m : T.meshes) { const auto starts = [&](const char* s) { return m.name.rfind(s, 0) == 0; }; int r = 0; bool road = false;
    if (m.mat == "occluder") continue; if (starts("walks:")) r = 6; else if (starts("flatroad:") || (starts("road:") && m.group != GROUP::base)) { r = 5; road = true; } else if (starts("corridor:") || starts("trail:")) r = 4; else if (starts("areas:")) r = m.mat.rfind("road:", 0) == 0 ? 3 : 2; else if (starts("road:")) r = 1; else continue;
    const auto& P = m.b.positions; const auto& C = m.b.colors; const auto& I = m.b.indices;
    for (size_t k = 0; k + 2 < I.size(); k += 3) { const double *a = &P[I[k] * 3], *b = &P[I[k + 1] * 3], *c = &P[I[k + 2] * 3]; const double d = (b[0] - a[0]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[0] - a[0]); if (std::fabs(d) < 1e-7) continue;
      const double al = C.size() > I[k] * 4 + 3 ? C[I[k] * 4 + 3] : 0; const uint8_t w = road ? ROAD : r == 2 && al > lo && al < hi ? GREEN : HARD;
      const int i0 = std::max(0, (int)std::floor((std::min({a[0], b[0], c[0]}) - g.x0) / CELL)), i1 = std::min(g.n - 1, (int)std::floor((std::max({a[0], b[0], c[0]}) - g.x0) / CELL)), j0 = std::max(0, (int)std::floor((std::min({a[2], b[2], c[2]}) - g.z0) / CELL)), j1 = std::min(g.n - 1, (int)std::floor((std::max({a[2], b[2], c[2]}) - g.z0) / CELL));
      for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const size_t q = (size_t)j * g.n + i; if (g.rank[q] > r) continue; const double x = g.x0 + (i + .5) * CELL, z = g.z0 + (j + .5) * CELL, u = ((x - a[0]) * (c[2] - a[2]) - (z - a[2]) * (c[0] - a[0])) / d, v = ((b[0] - a[0]) * (z - a[2]) - (b[2] - a[2]) * (x - a[0])) / d; if (u < -1e-6 || v < -1e-6 || u + v > 1 + 1e-6) continue;
        const float y = (float)(a[1] + u * (b[1] - a[1]) + v * (c[1] - a[1])); if (g.rank[q] == r && y < g.y[q] && r != 2) continue; g.rank[q] = (uint8_t)r; g.c[q] = w; g.y[q] = y; } } }
  return g;
}
/** the ride graph's lanes in squares of 25 m: some of its edges are in no tile. Only which edges come near each block of 200 m is kept for the city; a block's own lanes are laid out when a tile first asks, the last LANE_BLOCKS stay.
 *  The graph must stay where it is till the next setLanes (ride_port.cpp loads the next city's before any tile of it is built) */
TUNE(int, LANE_BLOCKS, 48);
struct Lanes {
  struct S { float ax, az, bx, bz, half; double id; }; struct Block { std::vector<S> segs; std::vector<uint32_t> in[64]; };
  std::vector<std::pair<long long, uint32_t>> near; const ride::RideGraph* g = nullptr; size_t n = 0;   // (block, edge's place in edgeList), in order
  mutable std::mutex mu; mutable std::vector<std::pair<long long, std::shared_ptr<const Block>>> held;   // the last used one at the end
  static long long key(int q, int r) { return (long long)q * 4000003LL + r; }
  static int down(int v) { return v >= 0 ? v / 8 : -((7 - v) / 8); }
  std::shared_ptr<const Block> block(int Q, int R) const;
  template <class F> void in(int q, int r, F f) const { const auto b = block(down(q), down(r)); for (uint32_t w : b->in[(q & 7) * 8 + (r & 7)]) f(b->segs[w]); }
};
inline std::shared_ptr<const Lanes>& lanes() { static std::shared_ptr<const Lanes> l; return l; }
/** half of what is ridden of a street: without its parking strips */
inline double laneHalf(double w, bool foot) { return foot ? std::min(w / 2, PATH_HALF) : std::max(w / 2 - 2.1, std::min(w / 2, std::min(2.6, w * .24) + .5)); }
template <class F> inline void laneSquares(const Point& a, const Point& b, F f) { for (int q = (int)std::floor((std::min(a.x, b.x) - 9) / 25); q <= (int)std::floor((std::max(a.x, b.x) + 9) / 25); q++) for (int r = (int)std::floor((std::min(a.z, b.z) - 9) / 25); r <= (int)std::floor((std::max(a.z, b.z) + 9) / 25); r++) f(q, r); }
inline std::shared_ptr<const Lanes::Block> Lanes::block(int Q, int R) const {
  const long long k = key(Q, R); std::lock_guard<std::mutex> l(mu); for (size_t i = held.size(); i--;) if (held[i].first == k) { if (i + 1 < held.size()) std::rotate(held.begin() + (long)i, held.begin() + (long)i + 1, held.end()); return held.back().second; }
  auto B = std::make_shared<Block>(); for (auto it = std::lower_bound(near.begin(), near.end(), std::pair<long long, uint32_t>(k, 0)); it != near.end() && it->first == k; ++it) { const auto& e = g->edgeList[it->second]; const float h = (float)laneHalf(e.width, e.foot);
    for (size_t i = 1; i < e.points.size(); i++) { const auto &a = e.points[i - 1], &b = e.points[i]; const uint32_t me = (uint32_t)B->segs.size(); bool any = false; laneSquares(a, b, [&](int q, int r) { if (down(q) == Q && down(r) == R) { B->in[(q & 7) * 8 + (r & 7)].push_back(me); any = true; } }); if (any) B->segs.push_back({(float)a.x, (float)a.z, (float)b.x, (float)b.z, h, (double)e.id}); } }
  if ((int)held.size() >= LANE_BLOCKS) held.erase(held.begin()); held.push_back({k, B}); return B;
}
inline void setLanes(const ride::RideGraph& g) {
  auto L = std::make_shared<Lanes>(); L->g = &g; for (size_t k = 0; k < g.edgeList.size(); k++) { const auto& e = g.edgeList[k]; if (!onSurface(e) || !(laneHalf(e.width, e.foot) > 0)) continue; const size_t was = L->near.size();
    for (size_t i = 1; i < e.points.size(); i++) { L->n++; laneSquares(e.points[i - 1], e.points[i], [&](int q, int r) { const std::pair<long long, uint32_t> p{Lanes::key(Lanes::down(q), Lanes::down(r)), (uint32_t)k}; if (std::find(L->near.begin() + (long)was, L->near.end(), p) == L->near.end()) L->near.push_back(p); }); } }
  std::sort(L->near.begin(), L->near.end()); L->near.shrink_to_fit();
  std::fprintf(stderr, "GREENFEET lanes %zu\n", L->n); lanes() = L;
}
/** the lanes near a tile, but for those the tiles know to run above or below the ground */
inline std::unordered_set<double> notOnGround(City& c, const TileBuild& T) { std::unordered_set<double> o; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const auto* l = c.edgesIn.find(City::key(T.tx + i, T.tz + j))) for (const PackedEdge& e : *l) if (!onSurface(e)) o.insert((double)e.id); return o; }
inline double laneAway(double x, double z, const std::unordered_set<double>& no) {
  const auto& L = lanes(); if (!L) return 1e9; double best = 1e9;
  L->in((int)std::floor(x / 25), (int)std::floor(z / 25), [&](const Lanes::S& s) { const double dx = s.bx - s.ax, dz = s.bz - s.az, l = dx * dx + dz * dz, t = l > 0 ? std::max(0., std::min(1., ((x - s.ax) * dx + (z - s.az) * dz) / l)) : 0, d = std::hypot(x - s.ax - t * dx, z - s.az - t * dz) - s.half; if (d < best && !no.count(s.id)) best = d; });
  return best;
}
inline double ridden(City& c, const TileBuild& T, double x, double z) {   // m from the nearest ridden path's or road's edge (under 0: on it)
  double best = 1e9; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const auto* l = c.edgesIn.find(City::key(T.tx + i, T.tz + j))) for (const PackedEdge& e : *l) { if (!onSurface(e)) continue; const double h = e.foot ? std::min(e.width / 2, PATH_HALF) : e.width / 2; const auto& p = e.points;
    for (size_t k = 0; k + 3 < p.size(); k += 2) { if (std::min(p[k], p[k + 2]) > x + 12 || std::max(p[k], p[k + 2]) < x - 12) continue; const double dx = p[k + 2] - p[k], dz = p[k + 3] - p[k + 1], L = dx * dx + dz * dz, t = L > 0 ? std::max(0., std::min(1., ((x - p[k]) * dx + (z - p[k + 1]) * dz) / L)) : 0; best = std::min(best, std::hypot(x - p[k] - t * dx, z - p[k + 1] - t * dz) - h); } }
  return best;
}
/** beds that lie on a lawn, in a road or on a ridden path go, or shrink and step up to PIT_SHIFT from their trunk; the rest lie on the drawn surface. Then the lawns' borders. Marks: y over Terrain::heightAt */
inline void settle(const TileBuild& T, City& c, std::vector<fine::Mark>& ms) {
  if (plantOld()) return; const Ground g = ground(T); const auto no = notOnGround(c, T); const auto cls = [&](double x, double z) { const int q = g.at(x, z); return q < 0 ? (uint8_t)HARD : g.c[(size_t)q]; };
  const auto fits = [&](double x, double z, double h) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const uint8_t k = cls(x + i * h, z + j * h); if (k == ROAD || (k == GREEN && !i && !j)) return false; } return ridden(c, T, x, z) > h * 1.05 && laneAway(x, z, no) > h * 1.05; };
  std::vector<std::array<double, 5>> gone; std::vector<fine::Mark> out; out.reserve(ms.size()); std::vector<std::array<double, 3>> beds;
  for (fine::Mark m : ms) if (isPit(m.kind)) { const double x = m.x, z = m.z; bool ok = false; for (double w = 1; w >= PIT_LEAST - 1e-6 && !ok; w -= .19) for (int k = 0; k < 9 && !ok; k++) { const double a = k * M_PI / 4, d = k ? PIT_SHIFT : 0; if (fits(x + std::cos(a) * d, z + std::sin(a) * d, PIT_HALF * w)) { ok = true; m.x = x + std::cos(a) * d; m.z = z + std::sin(a) * d; m.wide = w; } }
    double top = 0; if (ok) { const int q = g.at(m.x, m.z); if (q >= 0) top = g.rank[(size_t)q] > 1 ? g.y[(size_t)q] - c.terrain->heightAt(m.x, m.z) : 0; m.y = std::max(PIT_LIFT, std::min(.30, top + PIT_LIFT)); } gone.push_back({x, z, ok ? 1. : 0., m.y, m.x * 0}); if (ok) out.push_back(m); }
  for (const fine::Mark& m : ms) { if (isPit(m.kind)) continue; if (m.kind >= fine::GREEN && m.kind < fine::GREEN + 32) { bool drop = false; for (const auto& q : gone) if (std::fabs(q[0] - m.x) < .56 && std::fabs(q[1] - m.z) < .56 && q[2] == 0) { drop = true; break; } if (drop) continue; } out.push_back(m); }
  int made = 0; std::unordered_map<long long, std::vector<std::array<double, 2>>> had; const auto cell = [](double x, double z) { return (long long)std::floor(x) * 4000003LL + (long long)std::floor(z); };
  for (int j = 0; j < g.n && made < TURF_MOST; j++) for (int i = 0; i < g.n && made < TURF_MOST; i++) { const size_t q = (size_t)j * g.n + i; if (g.c[q] != GREEN) continue; int e = -1; if (i > 0 && g.c[q - 1] != GREEN) e = (int)q - 1; else if (i + 1 < g.n && g.c[q + 1] != GREEN) e = (int)q + 1; else if (j > 0 && g.c[q - g.n] != GREEN) e = (int)q - g.n; else if (j + 1 < g.n && g.c[q + g.n] != GREEN) e = (int)q + g.n; if (e < 0) continue;
    double nx = 0, nz = 0; int in = 0, out1 = 0; for (int b = -4; b <= 4; b++) for (int a = -4; a <= 4; a++) { const int u = i + a, v = j + b; if (TURF_TRUE && a * a + b * b > 20) continue; if (u < 0 || v < 0 || u >= g.n || v >= g.n) continue; if (g.c[(size_t)v * g.n + u] == GREEN) { nx += a; nz += b; in++; } else { nx -= a; nz -= b; out1++; } } const double L = std::hypot(nx, nz); if (L < 20 || in < 12) continue; nx /= L; nz /= L;   // (slivers get none)
    double x = g.x0 + ((i + e % g.n) / 2. + .5) * CELL, z = g.z0 + ((j + e / g.n) / 2. + .5) * CELL; if (TURF_TRUE) { const double s = std::max(-.3, std::min(.3, (in - out1) * CELL / (4 * 4.5))); x = g.x0 + (i + .5) * CELL - nx * s; z = g.z0 + (j + .5) * CELL - nz * s; } bool near = false; for (int b = -1; b <= 1 && !near; b++) for (int a = -1; a <= 1 && !near; a++) { const auto it = had.find(cell(x + a, z + b)); if (it != had.end()) for (const auto& p : it->second) if (std::hypot(p[0] - x, p[1] - z) < TURF_EVERY) { near = true; break; } } if (near) continue;
    had[cell(x, z)].push_back({x, z}); fine::Mark m; m.kind = g.c[(size_t)e] == HARD ? fine::TURF_EDGE_B : fine::TURF_EDGE; made++; fine::EDGING_LOOK = profile::isSanFranciscoLook(*c.profile) ? 2 : 1; m.x = x; m.z = z; m.y = std::max(.03, std::min(.25, std::max(g.y[q], g.y[(size_t)e]) - c.terrain->heightAt(x, z) + TURF_OVER)); m.yaw = std::atan2(nx, nz); if (TURF_TRUE) { const auto up = [&](double a, double b) { return std::max(-.6, std::min(.6, c.terrain->heightAt(x + a * .5, z + b * .5) - c.terrain->heightAt(x - a * .5, z - b * .5))); }; m.upX = up(nz, -nx); m.upZ = up(nx, nz); } out.push_back(m); }
  ms = std::move(out);
}
}  // namespace feet
}  // namespace geo
