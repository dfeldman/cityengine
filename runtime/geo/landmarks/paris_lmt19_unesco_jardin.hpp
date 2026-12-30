// lmT19: paris/batch2/unesco-jardin.ts unescoJardin with the plan from city/paris/unesco-garden-layout.ts. Line-by-line; names in geo::lmt19::unesco_ts.
// `out.plants` (render/plants.ts library plants and rocks) fills MeshBuilder.plants: rock rings, irises, reeds, stream rocks, mondo grass, stepping stones, hero/canopy/fill planting.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt19 {
namespace unesco_ts {
using UV2 = std::array<double, 2>;
// unesco-garden-layout.ts:8
constexpr P2 A = {-22.9, -6.2}, B = {2.8, 23.5}, D = {-2.9, -23.5};
inline P2 at(const UV2& uv) { return {A.x + uv[0] * (B.x - A.x) + uv[1] * (D.x - A.x), A.z + uv[0] * (B.z - A.z) + uv[1] * (D.z - A.z)}; }
// unesco-garden-layout.ts:14 Chaikin's corner cutting
inline std::vector<P2> smooth(const std::vector<P2>& l, int k = 3) {
  std::vector<P2> r = l;
  for (int it = 0; it < k; it++) {
    std::vector<P2> n = {r[0]};
    for (size_t i = 0; i + 1 < r.size(); i++) {
      const P2 a = r[i], b = r[i + 1];
      n.push_back({a.x * 0.75 + b.x * 0.25, a.z * 0.75 + b.z * 0.25});
      n.push_back({a.x * 0.25 + b.x * 0.75, a.z * 0.25 + b.z * 0.75});
    }
    n.push_back(r.back()); r = n;
  }
  return r;
}
// unesco-garden-layout.ts:35
struct PathDef { std::vector<UV2> uv; bool straight; };
inline std::vector<std::vector<P2>> jardinPaths() {
  const UV2 W = {0.02, 0.9}, E = {0.97, 0.58}, J1 = {0.6, 0.72}, J2 = {0.62, 0.14};
  const std::vector<PathDef> PATHS = {
    {{W, {0.2, 0.86}, {0.42, 0.84}, J1}, false}, {{J1, {0.8, 0.64}, E}, false}, {{E, {0.9, 0.2}, J2}, false},
    {{J2, {0.34, 0.2}, {0.12, 0.34}, W}, false}, {{J2, {0.66, 0.36}, J1}, true}};
  std::vector<std::vector<P2>> out;
  for (const PathDef& p : PATHS) {
    std::vector<P2> pts;
    for (const UV2& q : p.uv) pts.push_back(at(q));
    out.push_back(p.straight ? pts : smooth(pts));
  }
  return out;
}

// unesco-jardin.ts:23
struct Pond { UV2 c; double rx, rz, wobble; int n; };
inline const Pond POND = {{0.32, 0.55}, 5.6, 3.8, 0.16, 22};
inline const std::vector<UV2> STREAM = {{0.93, 0.3}, {0.8, 0.42}, {0.66, 0.36}, {0.53, 0.47}, {0.42, 0.52}};
constexpr double STREAM_W = 0.55, PATH_W = 0.7, MOSS_CELL = 2.5;
constexpr int BRIDGE_PATH = 4, BRIDGE_AT = 1;
inline const Rgb MOSS[3] = {{0.16, 0.25, 0.09}, {0.14, 0.22, 0.08}, {0.18, 0.27, 0.1}};
inline const Rgb GRAVEL = {0.5, 0.47, 0.41}, FLAG = {0.3, 0.29, 0.27}, WATER = {0.13, 0.2, 0.22}, SLAB = {0.36, 0.35, 0.32};
constexpr double MONDO_STEP = 1.3, STEP_GAP = 0.8, STREAM_ROCK_STEP = 1.4;
constexpr int IRIS_N = 12, REED_N = 6, POND_ROCKS = 16;
inline const UV2 STEPS[2] = {{0.3, 0.22}, {0.36, 0.84}};
struct Hero { double u, v; const char* species; double h, spin; };
inline const std::vector<Hero> HERO = {
  {0.24, 0.42, "black_pine_grand", 6.5, 40},
  {0.5, 0.62, "red_japanese_maple", 4.2, 10}, {0.7, 0.48, "red_japanese_maple", 3.8, 200}, {0.16, 0.66, "red_japanese_maple", 4.5, 120},
  {0.84, 0.36, "red_japanese_maple", 3.6, 300}, {0.44, 0.3, "red_japanese_maple", 3.4, 80},
  {0.08, 0.6, "weeping_cherry", 5.5, 0}, {0.54, 0.92, "weeping_cherry", 5, 150}, {0.86, 0.82, "weeping_cherry", 5.2, 260},
  {0.4, 0.7, "niwaki", 2.6, 30}, {0.75, 0.25, "niwaki", 2.3, 140}, {0.2, 0.25, "niwaki", 2.8, 220}, {0.92, 0.45, "niwaki", 2.2, 90},
  {0.6, 0.55, "tamazukuri_juniper", 2.2, 0}, {0.12, 0.78, "tamazukuri_juniper", 2, 70},
};
inline const std::vector<Hero> CANOPY = {
  {0.06, 0.12, "tree:black_pine", 17, 0}, {0.5, 0.06, "tree:scots_pine", 19, 0}, {0.97, 0.12, "tree:black_pine", 16, 0},
  {0.98, 0.9, "tree:scots_pine", 18, 0}, {0.68, 0.97, "tree:black_pine", 15, 0}, {0.28, 0.97, "tree:scots_pine", 17, 0},
};
struct Fill { const char* species; int n; double h0, h1; bool hasBand; double b0, b1; };
inline const std::vector<Fill> FILL = {
  {"azalea", 34, 0.6, 1.1, false, 0, 0}, {"karikomi", 16, 0.7, 1.3, false, 0, 0}, {"fern", 45, 0.5, 0.9, false, 0, 0},
  {"mugo_pine", 5, 0.8, 1.3, false, 0, 0}, {"bamboo", 26, 4, 6.5, true, 0, 0.07},
};
inline const char* const ROCK_SPECIES[5] = {"rock:mossy", "rock:mossy", "rock:grey", "rock:lichen", "rock:dark"};
inline double segDist(const P2& p, const P2& a, const P2& b) {  // unesco-jardin.ts:74
  const double dx = b.x - a.x, dz = b.z - a.z, d2 = dx * dx + dz * dz, L2 = d2 != 0 ? d2 : 1;
  const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / L2));
  return jsHypot({p.x - a.x - t * dx, p.z - a.z - t * dz});
}
inline double lineDist(const P2& p, const std::vector<P2>& line) {  // :79
  double d = INFINITY;
  for (size_t i = 0; i + 1 < line.size(); i++) d = jsMin(d, segDist(p, line[i], line[i + 1]));
  return d;
}
// unesco-jardin.ts:73
inline double h1(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }
}  // namespace unesco_ts

// unesco-jardin.ts:87
inline void unescoJardin(MeshBuilder& out, const Fit& fit) {
  using namespace unesco_ts;
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : (fit.grade ? *fit.grade : 0.0); };
  const double ROCK = surfaceTag("rock");
  // unesco-jardin.ts:88 rock / plant: the library's rocks and plants (MeshBuilder.plants)
  auto rock = [&](double x, double z, double h, double seed, bool hasY = false, double y = 0) {
    PlantReq q; q.x = x; q.z = z; q.species = ROCK_SPECIES[(int)std::floor(h1(seed, 5) * 5)]; q.h = h; q.spin = h1(seed, 6) * 6.28;
    if (hasY) { q.hasDy = true; q.dy = y - g(x, z); }
    out.plants.push_back(q);
  };
  auto plant = [&](const P2& p, const char* species, double h, double spin) { PlantReq q; q.x = p.x; q.z = p.z; q.species = species; q.h = h; q.spin = spin; out.plants.push_back(q); };
  // flat: a fan from the first point, as quads whose last two corners meet
  auto flat = [&](const std::vector<P2>& pts, const std::function<double(const P2&)>& y, const Rgb& c, double tag) {
    for (size_t i = 1; i + 1 < pts.size(); i++) {
      auto v = [&](const P2& q) -> V3 { return {q.x, y(q), q.z}; };
      out.quad({{v(pts[0]), v(pts[i]), v(pts[i + 1]), v(pts[i + 1])}}, {0, 1, 0}, UVQ, c, tag);
    }
  };
  {
    const double nu = std::ceil(jsHypot({B.x - A.x, B.z - A.z}) / MOSS_CELL), nv = std::ceil(jsHypot({D.x - A.x, D.z - A.z}) / MOSS_CELL);
    auto pt = [&](double i, double j) -> V3 { const P2 q = at({i / nu, j / nv}); return {q.x, g(q.x, q.z) + 0.015, q.z}; };
    for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) out.quad({{pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1)}}, {0, 1, 0}, UVQ, MOSS[(int)std::floor(h1(i, j) * 3)], 0);
  }
  const P2 pc = at(POND.c);
  std::vector<P2> ring;
  for (int i = 0; i < POND.n; i++) {
    const double a = ((double)i / POND.n) * M_PI * 2, k = 1 + (h1(i, 3) - 0.5) * 2 * POND.wobble;
    ring.push_back({pc.x + jsCos(a) * POND.rx * k, pc.z + jsSin(a) * POND.rz * k});
  }
  double mx = g(pc.x, pc.z);
  for (const P2& p : ring) mx = jsMax(mx, g(p.x, p.z));
  const double level = mx + 0.06;
  {
    std::vector<P2> fan = {pc};
    for (const P2& p : ring) fan.push_back(p);
    fan.push_back(ring[0]);
    flat(fan, [&](const P2&) { return level; }, WATER, 0);
  }
  const auto inPond = [&](const P2& p) -> bool { return std::pow((p.x - pc.x) / (POND.rx * 1.2), 2) + std::pow((p.z - pc.z) / (POND.rz * 1.2), 2) < 1; };
  for (int i = 0; i < POND_ROCKS; i++) {  // unesco-jardin.ts:108
    const P2 p = ring[(size_t)std::floor(((double)i / POND_ROCKS) * POND.n)];
    rock(p.x, p.z, 0.4 + h1(i, 9) * 0.6, 100 + i);
  }
  for (int i = 0; i < IRIS_N; i++) {
    const P2 p = ring[(size_t)std::floor(h1(i, 21) * POND.n)], q = {pc.x + (p.x - pc.x) * 1.08, pc.z + (p.z - pc.z) * 1.08};
    plant(q, "japanese_iris", 0.7 + h1(i, 22) * 0.3, h1(i, 23) * 6.28);
  }
  for (int i = 0; i < REED_N; i++) {
    const P2 p = ring[((size_t)std::floor(POND.n * 0.6) + i) % POND.n];
    plant({pc.x + (p.x - pc.x) * 0.93, pc.z + (p.z - pc.z) * 0.93}, "reeds", 1 + h1(i, 31) * 0.4, h1(i, 32) * 6.28);
  }
  std::vector<P2> stream;
  { std::vector<P2> sp; for (const UV2& u : STREAM) sp.push_back(at(u)); stream = smooth(sp, 2); }
  for (size_t i = 0; i + 1 < stream.size(); i++) {
    const P2 a = stream[i], b = stream[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z}), nx = -(b.z - a.z) / L, nz = (b.x - a.x) / L;
    const double n = jsMax(1, jsRound(L / 1.5));
    for (int k = 0; k < n; k++) {
      const P2 p0 = {a.x + (b.x - a.x) * (k / n), a.z + (b.z - a.z) * (k / n)}, p1 = {a.x + (b.x - a.x) * ((k + 1) / n), a.z + (b.z - a.z) * ((k + 1) / n)};
      const double y0 = jsMax(g(p0.x, p0.z), level) + 0.05, y1 = jsMax(g(p1.x, p1.z), level) + 0.05;
      out.quad({{{p0.x - nx * STREAM_W, y0, p0.z - nz * STREAM_W}, {p1.x - nx * STREAM_W, y1, p1.z - nz * STREAM_W}, {p1.x + nx * STREAM_W, y1, p1.z + nz * STREAM_W}, {p0.x + nx * STREAM_W, y0, p0.z + nz * STREAM_W}}}, {0, 1, 0}, UVQ, WATER, 0);
    }
    { int j = 0;  // unesco-jardin.ts:137
      for (double s2 = 0; s2 < L; s2 += STREAM_ROCK_STEP, j++) {
        const double side = j % 2 ? 1 : -1, off = STREAM_W + 0.25 + h1(i, j) * 0.3;
        rock(a.x + (b.x - a.x) * (s2 / L) + nx * off * side, a.z + (b.z - a.z) * (s2 / L) + nz * off * side, 0.3 + h1(j, i) * 0.45, 200 + i * 40 + j);
      }
    }
  }
  { const P2 head = stream[0]; const double hd[4][3] = {{0, 0, 1.3}, {1.1, 0.5, 0.7}, {-0.8, 0.9, 0.55}, {0.4, -0.9, 0.4}};  // :143 a rock group at the stream's head
    for (int i = 0; i < 4; i++) rock(head.x + hd[i][0], head.z + hd[i][1], hd[i][2], 300 + i); }
  const std::vector<std::vector<P2>> paths = jardinPaths();
  for (size_t li = 0; li < paths.size(); li++) {
    const std::vector<P2>& line = paths[li];
    for (size_t i = 0; i + 1 < line.size(); i++) {
      const P2 a = line[i], b = line[i + 1];
      const double L = jsHypot({b.x - a.x, b.z - a.z}), tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = -tz, nz = tx;
      const double n = jsMax(1, jsRound(L / 1.2));
      for (int k = 0; k < n; k++) {
        const double s0 = (k / n) * L, s1 = ((k + 1) / n) * L;
        auto p = [&](double s, double d) -> V3 { const double x = a.x + tx * s + nx * d, z = a.z + tz * s + nz * d; return {x, g(x, z) + 0.03, z}; };
        out.quad({{p(s0, -PATH_W), p(s1, -PATH_W), p(s1, PATH_W), p(s0, PATH_W)}}, {0, 1, 0}, UVQ, GRAVEL, 0);
      }
      int j = 0;
      for (double s = 0.5; s < L; s += 1.05, j++) {
        const double w = 0.32 + h1(li * 50 + i, j) * 0.12, l = 0.28 + h1(j, li * 50 + i) * 0.1, d = (h1(i, j + 7) - 0.5) * 0.25;
        auto c = [&](double ds, double dd) -> P2 { return {a.x + tx * (s + ds) + nx * (d + dd), a.z + tz * (s + ds) + nz * (d + dd)}; };
        flat({c(-l, -w), c(l, -w), c(l, w), c(-l, w)}, [&](const P2& q) { return g(q.x, q.z) + 0.06; }, FLAG, ROCK);
      }
      { int jm = 0;  // unesco-jardin.ts:158 mondo grass at the paths' edges
        for (double s3 = 0; s3 < L; s3 += MONDO_STEP, jm++) {
          for (const double side : {-1.0, 1.0}) {
            const P2 q = {a.x + tx * s3 + nx * (PATH_W + 0.25) * side, a.z + tz * s3 + nz * (PATH_W + 0.25) * side};
            if (!inPond(q) && lineDist(q, stream) > STREAM_W + 0.3) plant(q, "mondo_grass", 0.25, h1(jm, side + (double)li) * 6.28);
          }
        }
      }
    }
  }
  {
    const std::vector<P2>& cross = paths[BRIDGE_PATH];
    const P2 m = cross[BRIDGE_AT];
    const P2 a = cross[BRIDGE_AT - 1];
    const double tx0 = m.x - a.x, tz0 = m.z - a.z, L0 = jsHypot({tx0, tz0}), tx = tx0 / L0, tz = tz0 / L0, nx = -tz, nz = tx;
    const double half = STREAM_W + 1, w = 0.6, y = jsMax(g(m.x, m.z), level) + 0.28;
    auto c = [&](double s, double d, double yy) -> V3 { return {m.x + tx * s + nx * d, yy, m.z + tz * s + nz * d}; };
    out.quad({{c(-half, -w, y), c(half, -w, y), c(half, w, y), c(-half, w, y)}}, {0, 1, 0}, UVQ, SLAB, ROCK);
    for (double sd : {-1.0, 1.0}) out.quad({{c(-half, sd * w, y - 0.3), c(half, sd * w, y - 0.3), c(half, sd * w, y), c(-half, sd * w, y)}}, {nx * sd, 0, nz * sd}, UVQ, SLAB, ROCK);
  }
  { const P2 a = at(STEPS[0]), b = at(STEPS[1]);  // :175 the stepping stones across the pond
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    int j = 0;
    for (double s = 0; s <= L; s += STEP_GAP, j++) {
      const P2 p = {a.x + (b.x - a.x) * (s / L) + (j % 2 ? 0.25 : -0.25), a.z + (b.z - a.z) * (s / L)};
      if (inPond(p)) rock(p.x, p.z, 0.32, 400 + j, true, level - 0.12);
    }
  }
  // :183 the plants: the hero ones by hand, the canopy, then the scatter kept off paths and water
  for (const Hero& e : HERO) plant(at({e.u, e.v}), e.species, e.h, (e.spin * M_PI) / 180);
  for (const Hero& e : CANOPY) plant(at({e.u, e.v}), e.species, e.h, h1(e.u, e.v) * 6.28);
  const auto clear = [&](const P2& p, double r) -> bool {
    if (inPond(p) || !(lineDist(p, stream) > STREAM_W + r)) return false;
    for (const auto& l : paths) if (!(lineDist(p, l) > PATH_W + r)) return false;
    return true;
  };
  for (size_t fi = 0; fi < FILL.size(); fi++) {
    const Fill& f = FILL[fi];
    int placed = 0;
    for (int t = 0; placed < f.n && t < f.n * 30; t++) {
      const double u = 0.03 + h1((double)fi * 97 + t, 1) * 0.94, v = f.hasBand ? f.b0 + h1((double)fi * 97 + t, 2) * (f.b1 - f.b0) : 0.03 + h1((double)fi * 97 + t, 2) * 0.94;
      const P2 p = at({u, v});
      if (!clear(p, 0.6)) continue;
      plant(p, f.species, f.h0 + h1(t, (double)fi) * (f.h1 - f.h0), h1((double)fi, t) * 6.28);
      placed++;
    }
  }
}
}  // namespace lmt19
}  // namespace geo
