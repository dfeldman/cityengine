// step_walls.hpp — unmapped retaining walls (port only). Where a tile's elevation posts (1 m) step down more than STEP along a run and no wall or house is mapped there, the drawn ground was a staircase of
// spikes on the grid's diagonal. A smooth line is laid through the step's middle and given to the path of the mapped quay walls (WallGround, refineAtWalls, quays.hpp): ground above to the wall's top, ground below to its foot.
// A function of the tile's own data alone (nothing stored): the drawing City, and the free rider's world (its lines only: no ride height changes), each work it out as the tile comes in. Counted by tests/step_walls.cpp, tests/spikes.cpp.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <unordered_map>
#include <vector>
#include "json.hpp"
#include "tile.hpp"
#include "tune.hpp"
#include "wall_ground.hpp"
namespace geo {
namespace stepwall {
TUNE(bool, ON, false);            // off: not finished (build/live/notes/ground.md, "Unmapped walls"); the tests turn it on with STEPWALLS=1
inline bool on() { static const bool test = std::getenv("STEPWALLS") != nullptr; return ON || test; }
TUNE(double, STEP, 1.5);        // metres the ground must fall between posts at most 1.5 m apart
TUNE(double, RUN, 8);           // least length of a wall; RUN_CUT: of one that goes on over the tile's border
TUNE(double, RUN_CUT, 2.5);
TUNE(double, FIT, 0.6);         // how far the straight pieces may lie from the step
TUNE(double, PIECE, 7);         // longest piece (each has one top and one foot; the joints slope between them)
TUNE(double, CLEAR_WALL, 2.0);  // no mapped wall within this
TUNE(double, CLEAR_HOUSE, 2.0); // no house
TUNE(double, GAP, 0.6);         // a street or path through the step: open this much wider than it is, each side
TUNE(double, FLAT, 0.45);       // the ground 2 to 4.5 m either side may slope this much (metres a metre), or the piece does not fit
TUNE(double, FLAT_SHARE, 0.65); // share of a run's length that must fit
TUNE(double, LEAST, 1.3);       // a wall lower than this is none
TUNE(double, TALLEST, 14);      // a higher step is a cliff or a fault of the data
TUNE(double, WIGGLE, 1.45);     // the step's own length over its straight pieces' at most
TUNE(double, SHIFT, 0.3);       // the wall's line lies this much to the low side of the step's middle (the ground's own step is WG_THICK / 2 behind the line)
TUNE(double, WATER, 60);        // limestone this near water
/** segments by 16 m cell */
struct Segs { static constexpr double C = 16; struct S { float ax, az, bx, bz; }; std::vector<S> s; std::unordered_map<int64_t, std::vector<uint32_t>> at; static int64_t key(int a, int b) { return ((int64_t)a << 32) ^ (uint32_t)b; }
  void add(double ax, double az, double bx, double bz) { const uint32_t i = (uint32_t)s.size(); s.push_back({(float)ax, (float)az, (float)bx, (float)bz}); const int n = std::max(1, (int)std::ceil(std::hypot(bx - ax, bz - az) / (C / 2))); int64_t last = INT64_MIN; for (int k = 0; k <= n; k++) { const int64_t q = key((int)std::floor((ax + (bx - ax) * k / n) / C), (int)std::floor((az + (bz - az) * k / n) / C)); if (q != last) { auto& v = at[q]; if (v.empty() || v.back() != i) v.push_back(i); last = q; } } }
  double dist(double x, double z, double r) const { double best = r; for (int a = (int)std::floor((x - r) / C) - 1; a <= (int)std::floor((x + r) / C) + 1; a++) for (int b = (int)std::floor((z - r) / C) - 1; b <= (int)std::floor((z + r) / C) + 1; b++) { auto it = at.find(key(a, b)); if (it == at.end()) continue; for (uint32_t i : it->second) { const S& q = s[i]; const double dx = q.bx - q.ax, dz = q.bz - q.az, L = dx * dx + dz * dz, t = L > 0 ? std::clamp(((x - q.ax) * dx + (z - q.az) * dz) / L, 0.0, 1.0) : 0; best = std::min(best, std::hypot(q.ax + dx * t - x, q.az + dz * t - z)); } } return best; } };
/** what a city has mapped: its walls and its water; read once, then only read */
struct Mapped { Segs walls, water; bool paris = false; double tile = 200; };
inline std::shared_ptr<const Mapped>& mappedAt() { static std::shared_ptr<const Mapped> m; return m; }
inline std::shared_ptr<const Mapped> mapped() { return std::atomic_load(&mappedAt()); }
inline void setup(const Json& index) {
  auto m = std::make_shared<Mapped>(); m->tile = index["tile"].n; m->paris = index["region"].type == Json::Str && index["region"].s.find("paris") != std::string::npos;
  for (const Json& w : index["legacy"]["quayWalls"].a) m->walls.add(w["ax"].n, w["az"].n, w["bx"].n, w["bz"].n);
  for (const Json& w : index["legacy"]["walls"].a) { const auto& p = w["points"].a; for (size_t i = 3; i < p.size(); i += 2) m->walls.add(p[i - 3].n, p[i - 2].n, p[i - 1].n, p[i].n); }
  for (const Json& w : index["legacy"]["water"].a) { const auto& p = w["ring"].a; for (size_t i = 3; i < p.size(); i += 2) m->water.add(p[i - 3].n, p[i - 2].n, p[i - 1].n, p[i].n); }
  std::atomic_store(&mappedAt(), std::shared_ptr<const Mapped>(m));
}
struct Stat { double cand = 0, shortRun = 0, wiggle = 0, sloped = 0, blocked = 0, laid = 0; };   // metres of step by what became of it (tests)
inline std::vector<QuayWall> find(const TileData& t, Stat* st = nullptr) {
  std::vector<QuayWall> out; const auto M = mapped(); if (!on() || !M || !t.terrain || t.terrain->step > 1.5 || t.terrain->cols < 8) return out;
  const TileTerrain& B = *t.terrain; const int N = (int)B.cols; if (B.dm.size() != (size_t)N * N) return out; const double S = B.step; double tx = 0, tz = 0; std::sscanf(t.key.c_str(), "%lf,%lf", &tx, &tz); const double X0 = tx * M->tile, Z0 = tz * M->tile;
  const auto h = [&](int c, int r) { return B.dm[(size_t)std::clamp(r, 0, N - 1) * N + std::clamp(c, 0, N - 1)] / 10; };
  const auto at = [&](double x, double z) { const double gx = std::clamp((x - X0) / S, 0.0, N - 1.000001), gz = std::clamp((z - Z0) / S, 0.0, N - 1.000001); const int c = (int)gx, r = (int)gz; const double fx = gx - c, fz = gz - r; return (h(c, r) * (1 - fx) + h(c + 1, r) * fx) * (1 - fz) + (h(c, r + 1) * (1 - fx) + h(c + 1, r + 1) * fx) * fz; };
  // the step's middle, cell by cell: posts over and under the half height of the 5 x 5 posts round them
  std::vector<int> cells; for (int r = 0; r + 1 < N; r++) for (int c = 0; c + 1 < N; c++) { const double a = h(c, r), b = h(c + 1, r), d = h(c, r + 1), e = h(c + 1, r + 1); if (std::max({a, b, d, e}) - std::min({a, b, d, e}) >= STEP * .8) cells.push_back(r * N + c); }
  if (cells.empty()) return out; std::unordered_map<int, float> mids; const auto over = [&](int c, int r) -> double { auto it = mids.find(r * N + c); if (it == mids.end()) { double lo = 1e9, hi = -1e9; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { const double v = h(c + i, r + j); lo = std::min(lo, v); hi = std::max(hi, v); } it = mids.emplace(r * N + c, (float)((lo + hi) / 2)).first; } return h(c, r) - it->second; };
  // a crossing is known by its post edge: 2 * post + (0: along x, 1: along z). Segments run with the high side on the RIGHT of a -> b ((x - ax) uz - (z - az) ux > 0), as WallGround has it
  struct Pt { double x, z; }; std::unordered_map<int, Pt> pts; std::unordered_map<int, int> next, prev;
  const auto cross = [&](int c, int r, bool down) { const int k = 2 * (r * N + c) + down; if (!pts.count(k)) { const double a = std::fabs(over(c, r)), b = std::fabs(over(c + !down, r + down)); const bool rim = down ? c == 0 || c == N - 1 : r == 0 || r == N - 1; const double f = rim ? .5 : std::clamp(a / std::max(1e-6, a + b), .2, .8); pts[k] = {X0 + (c + (down ? 0 : f)) * S, Z0 + (r + (down ? f : 0)) * S}; } return k; };
  for (int q : cells) { const int c = q % N, r = q / N; const bool a = over(c, r) > 0, b = over(c + 1, r) > 0, d = over(c, r + 1) > 0, e = over(c + 1, r + 1) > 0; const int n = a + b + d + e; if (n == 0 || n == 4) continue;
    const int T = a != b ? cross(c, r, false) : -1, Bo = d != e ? cross(c, r + 1, false) : -1, L = a != d ? cross(c, r, true) : -1, R = b != e ? cross(c + 1, r, true) : -1; const auto link = [&](int p, int o, double hx, double hz) { const Pt &P = pts[p], &O = pts[o]; if ((hx - P.x) * (O.z - P.z) - (hz - P.z) * (O.x - P.x) < 0) std::swap(p, o); if (!next.count(p) && !prev.count(o)) { next[p] = o; prev[o] = p; } };
    const double x0 = X0 + c * S, z0 = Z0 + r * S; const Pt co[4] = {{x0, z0}, {x0 + S, z0}, {x0, z0 + S}, {x0 + S, z0 + S}}; const bool hi[4] = {a, b, d, e}; double hx = 0, hz = 0; for (int i = 0; i < 4; i++) if (hi[i]) { hx += co[i].x / n; hz += co[i].z / n; }
    if (T >= 0 && Bo >= 0 && L >= 0 && R >= 0) { if (a) { link(T, L, co[0].x, co[0].z); link(Bo, R, co[3].x, co[3].z); } else { link(T, R, co[1].x, co[1].z); link(Bo, L, co[2].x, co[2].z); } continue; }
    int two[2], m = 0; for (int k : {T, Bo, L, R}) if (k >= 0 && m < 2) two[m++] = k; if (m == 2) link(two[0], two[1], hx, hz); }
  // what may not be crossed or doubled
  Segs house, way; std::vector<double> wide, ya, yb;   // ya, yb: a way's own heights where it has them (bridges, tunnels, ramps): well over or under the step it is no way through it
   for (const auto* l : {&t.buildings, &t.claimedBuildings}) for (const PackedBuilding& b : *l) { const size_t n = b.ring.size() / 2; for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; house.add(b.ring[2 * i], b.ring[2 * i + 1], b.ring[2 * j], b.ring[2 * j + 1]); } }
  for (const PackedEdge& e : t.edges) { const bool hs = e.heights && e.heights->size() == e.points.size() / 2; if ((e.bridge || e.tunnel) && !hs) continue; for (size_t i = 3; i < e.points.size(); i += 2) { way.add(e.points[i - 3], e.points[i - 2], e.points[i - 1], e.points[i]); wide.push_back(e.width / 2 + e.walk + GAP); ya.push_back(hs ? (*e.heights)[i / 2 - 1] : NAN); yb.push_back(hs ? (*e.heights)[i / 2] : NAN); } }
  const auto ccw = [](const Pt& a, const Pt& b, const Pt& c) { return (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x); };
  const auto near = [&](const Pt& p) { return M->walls.dist(p.x, p.z, CLEAR_WALL + .01) < CLEAR_WALL || (!house.s.empty() && house.dist(p.x, p.z, CLEAR_HOUSE + .01) < CLEAR_HOUSE); };
  std::vector<int> heads; for (auto& q : next) if (!prev.count(q.first)) heads.push_back(q.first); std::unordered_map<int, bool> seen; std::sort(heads.begin(), heads.end()); { std::vector<int> all; for (auto& q : next) all.push_back(q.first); std::sort(all.begin(), all.end()); heads.insert(heads.end(), all.begin(), all.end()); }   // (rings last)
  const auto lenOf = [](const std::vector<Pt>& p) { double l = 0; for (size_t i = 1; i < p.size(); i++) l += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); return l; };
  const double T = (N - 1) * S; const auto onRim = [&](const Pt& p) { return p.x - X0 < .01 || p.z - Z0 < .01 || X0 + T - p.x < .01 || Z0 + T - p.z < .01; };
  const auto lay = [&](std::vector<Pt> p) { if (p.size() < 2) return; const double raw = lenOf(p); const bool cut = onRim(p.front()) || onRim(p.back()); if (raw < (cut ? RUN_CUT : RUN)) { if (st) st->shortRun += raw; return; }
    for (int k = 0; k < 3; k++) { auto q = p; for (size_t i = 1; i + 1 < p.size(); i++) q[i] = {(p[i - 1].x + 2 * p[i].x + p[i + 1].x) / 4, (p[i - 1].z + 2 * p[i].z + p[i + 1].z) / 4}; p = q; }
    std::vector<char> keep(p.size(), 0); keep.front() = keep.back() = 1; std::vector<std::pair<size_t, size_t>> todo{{0, p.size() - 1}}; while (!todo.empty()) { auto [a, b] = todo.back(); todo.pop_back(); double w = 0; size_t k = 0; const double dx = p[b].x - p[a].x, dz = p[b].z - p[a].z, L = dx * dx + dz * dz; for (size_t i = a + 1; i < b; i++) { const double u = L > 0 ? std::clamp(((p[i].x - p[a].x) * dx + (p[i].z - p[a].z) * dz) / L, 0.0, 1.0) : 0, d = std::hypot(p[a].x + dx * u - p[i].x, p[a].z + dz * u - p[i].z); if (d > w) { w = d; k = i; } } if (w > FIT) { keep[k] = 1; todo.push_back({a, k}); todo.push_back({k, b}); } }
    std::vector<Pt> f; for (size_t i = 0; i < p.size(); i++) if (keep[i]) f.push_back(p[i]); const double fl = lenOf(f); if (raw > WIGGLE * fl || fl / (f.size() - 1) < 2) { if (st) st->wiggle += raw; return; }
    std::vector<QuayWall> w; double good = 0; for (size_t i = 1; i < f.size(); i++) { const double dx = f[i].x - f[i - 1].x, dz = f[i].z - f[i - 1].z, L = std::hypot(dx, dz); if (L < .2) continue; const int n = std::max(1, (int)std::ceil(L / PIECE)); const double ux = dx / L, uz = dz / L, nx = uz, nz = -ux;   // n: to the high side
      for (int k = 0; k < n; k++) { const double s0 = L * k / n, s1 = L * (k + 1) / n; double hi = 0, lo = 1e9, sh = 0, sl = 0; for (double q : {.2, .5, .8}) { const double x = f[i - 1].x + ux * (s0 + (s1 - s0) * q), z = f[i - 1].z + uz * (s0 + (s1 - s0) * q); const double a = at(x + nx * 1.9, z + nz * 1.9), b = at(x - nx * 1.9, z - nz * 1.9); hi += a / 3; lo = std::min(lo, b); sh += std::fabs(at(x + nx * 4.5, z + nz * 4.5) - a) / 2.6 / 3; sl += std::fabs(at(x - nx * 4.5, z - nz * 4.5) - b) / 2.6 / 3; }
        const bool ok = sh < FLAT && sl < FLAT && hi - lo >= LEAST && hi - lo < TALLEST; if (ok) good += s1 - s0; QuayWall q; q.ax = f[i - 1].x + ux * s0 - nx * SHIFT; q.az = f[i - 1].z + uz * s0 - nz * SHIFT; q.bx = f[i - 1].x + ux * s1 - nx * SHIFT; q.bz = f[i - 1].z + uz * s1 - nz * SHIFT; q.top = hi; q.low = lo; if (hi - lo < LEAST || hi - lo > TALLEST) continue;
        { bool over = false; const Pt A{q.ax, q.az}, D{q.bx, q.bz}; const int m = std::max(1, (int)std::ceil((s1 - s0) / 4)); for (int g = 0; g <= m && !over; g++) { auto it = way.at.find(Segs::key((int)std::floor((A.x + (D.x - A.x) * g / m) / Segs::C), (int)std::floor((A.z + (D.z - A.z) * g / m) / Segs::C))); if (it == way.at.end()) continue; for (uint32_t e : it->second) { const auto& v = way.s[e]; const Pt a{v.ax, v.az}, b{v.bx, v.bz}; const double c0 = ccw(A, D, a), c1 = ccw(A, D, b); if (c0 * c1 > 0 || c0 == c1 || ccw(a, b, A) * ccw(a, b, D) > 0) continue; const double y = ya[e] + (yb[e] - ya[e]) * c0 / (c0 - c1); if (y > hi + 1.8 || y < lo - 2.2) continue; over = true; break; } } if (over) continue; }   // never across a way
        q.found = !M->paris ? 3 : M->water.dist(q.ax, q.az, WATER) < WATER ? 1 : 2; w.push_back(q); } }
    if (good < FLAT_SHARE * fl) { if (st) st->sloped += raw; return; } for (auto& q : w) { if (st) st->laid += std::hypot(q.bx - q.ax, q.bz - q.az); out.push_back(q); } };
  for (int s : heads) { if (seen[s]) continue; std::vector<Pt> p; for (int k = s;;) { if (seen[k]) { if (k == s) p.push_back(pts[k]); break; } seen[k] = true; p.push_back(pts[k]); auto it = next.find(k); if (it == next.end()) break; k = it->second; }
    if (st) st->cand += lenOf(p); std::vector<Pt> run; for (size_t i = 0; i < p.size(); i++) { bool stop = near(p[i]); if (!stop) for (int a = -1; a <= 1 && !stop; a++) for (int b = -1; b <= 1 && !stop; b++) { auto it = way.at.find(Segs::key((int)std::floor(p[i].x / Segs::C) + a, (int)std::floor(p[i].z / Segs::C) + b)); if (it == way.at.end()) continue;
          for (uint32_t e : it->second) { const auto& q = way.s[e]; const double dx = q.bx - q.ax, dz = q.bz - q.az, L = std::max(1e-9, dx * dx + dz * dz), u = std::clamp(((p[i].x - q.ax) * dx + (p[i].z - q.az) * dz) / L, 0.0, 1.0), y = ya[e] + (yb[e] - ya[e]) * u; { const double g1 = at(p[i].x + 1.5, p[i].z + 1.5), g2 = at(p[i].x - 1.5, p[i].z - 1.5), g3 = at(p[i].x + 1.5, p[i].z - 1.5), g4 = at(p[i].x - 1.5, p[i].z + 1.5); if (y > std::max({g1, g2, g3, g4}) + 2 || y < std::min({g1, g2, g3, g4}) - 2.5) continue; } if (std::hypot(q.ax + dx * u - p[i].x, q.az + dz * u - p[i].z) > wide[e]) continue;   // within a way's width: only where the step really crosses it
            const Pt A{q.ax, q.az}, Bq{q.bx, q.bz}; const double R = wide[e] * 1.5 + 1; for (size_t j = i; j-- > 0 && !stop;) { if (std::hypot(p[j].x - p[i].x, p[j].z - p[i].z) > R) break; stop = ccw(A, Bq, p[j]) * ccw(A, Bq, p[j + 1]) <= 0 && ccw(p[j], p[j + 1], A) * ccw(p[j], p[j + 1], Bq) <= 0; } for (size_t j = i; j + 1 < p.size() && !stop; j++) { if (std::hypot(p[j].x - p[i].x, p[j].z - p[i].z) > R) break; stop = ccw(A, Bq, p[j]) * ccw(A, Bq, p[j + 1]) <= 0 && ccw(p[j], p[j + 1], A) * ccw(p[j], p[j + 1], Bq) <= 0; } if (stop) break; } }
      if (stop) { if (st) st->blocked += 1; lay(std::move(run)); run.clear(); } else run.push_back(p[i]); } lay(std::move(run)); }
  return out;
}
}  // namespace stepwall
}  // namespace geo
