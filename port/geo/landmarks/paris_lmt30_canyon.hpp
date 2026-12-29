// lmT30: fountains/canyoneaustrate.ts + fountains/terraced.ts (TerraceGrid, terraced, cap, wall) + the LIDAR table (generated: paris_lmt30_lidar.hpp).
// Line-by-line; `// file.ts:N` tags. out.water (pools, cascades, the moat: terraced.ts pools/cascade and canyoneaustrate.ts water()) is a MeshBuilder
// side channel: water_() and cascade() below fill it (polygon-clipping is geo::pc).
// Field samples are stored as float (the TS Float32Array). Polygon clipping is geo::pc (bit-exact port), earcut is geo::earcut.
#pragma once
#include "paris_citeu_entrance.hpp"  // railing
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "models.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "paris_lmt30_lidar.hpp"
#include "../earcut.hpp"
#include "../polygon_clipping.hpp"
#include "../avatarkit/jsmath.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt30 {
namespace terraced_ts {
using P = std::array<double, 2>;
using TRing = std::vector<P>;
namespace PC = ::geo::pc;
using MultiPoly = PC::MultiPolygon;

// terraced.ts:25
struct Terrace {
  std::function<double(double, double)> field;
  double x0, x1, z0, z1, cell, step, bulge;
  std::function<Rgb(double, double, double, bool)> tint;
  double tag;
  std::vector<TRing> keep;
  double minSeg = 0.3;
};

inline double sub2(double a, double b) { return a - b; }

// terraced.ts:44
struct TerraceGrid {
  int cols, rows;
  std::vector<float> v;
  Terrace t;
  explicit TerraceGrid(const Terrace& tt) : t(tt) {
    cols = (int)jsRound((t.x1 - t.x0) / t.cell) + 1;
    rows = (int)jsRound((t.z1 - t.z0) / t.cell) + 1;
    v.assign((size_t)cols * rows, 0.0f);
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) v[(size_t)r * cols + c] = (float)t.field(t.x0 + c * t.cell, t.z0 + r * t.cell);
  }

  // :59 the closed outlines of {field >= level}
  std::vector<TRing> contours(double level) const {
    auto val = [&](int c, int r) -> double {
      const double x = (c < 0 || r < 0 || c >= cols || r >= rows) ? v[(size_t)std::max(0, std::min(rows - 1, r)) * cols + std::max(0, std::min(cols - 1, c))] : v[(size_t)r * cols + c];
      return x - level;
    };
    const int W = cols + 2;
    auto id = [&](int c, int r, bool vert) -> int { return 2 * ((r + 1) * W + (c + 1)) + (vert ? 1 : 0); };
    std::unordered_map<int, P> pt;
    std::unordered_map<int, std::vector<int>> link;
    std::vector<int> linkOrder;
    auto at = [&](int c, int r, bool vert) -> int {
      const int k = id(c, r, vert);
      if (!pt.count(k)) {
        const double a = val(c, r), b = vert ? val(c, r + 1) : val(c + 1, r);
        const double f = jsMax(0.02, jsMin(0.98, a / (a - b)));
        pt[k] = vert ? P{t.x0 + c * t.cell, t.z0 + (r + f) * t.cell} : P{t.x0 + (c + f) * t.cell, t.z0 + r * t.cell};
      }
      return k;
    };
    auto seg = [&](int a, int b) {
      if (!link.count(a)) { link[a] = {}; linkOrder.push_back(a); }
      if (!link.count(b)) { link[b] = {}; linkOrder.push_back(b); }
      link[a].push_back(b); link[b].push_back(a);
    };
    for (int r = -1; r < rows; r++) {
      for (int c = -1; c < cols; c++) {
        const int a = val(c, r) >= 0 ? 1 : 0, b = val(c + 1, r) >= 0 ? 1 : 0, d = val(c + 1, r + 1) >= 0 ? 1 : 0, e = val(c, r + 1) >= 0 ? 1 : 0;
        const int code = a | (b << 1) | (d << 2) | (e << 3);
        if (code == 0 || code == 15) continue;
        auto S = [&]() -> int { return at(c, r, false); };
        auto E = [&]() -> int { return at(c + 1, r, true); };
        auto N = [&]() -> int { return at(c, r + 1, false); };
        auto Wv = [&]() -> int { return at(c, r, true); };
        switch (code) {
          case 1: case 14: { const int x = S(), y = Wv(); seg(x, y); break; }
          case 2: case 13: { const int x = S(), y = E(); seg(x, y); break; }
          case 4: case 11: { const int x = E(), y = N(); seg(x, y); break; }
          case 8: case 7: { const int x = N(), y = Wv(); seg(x, y); break; }
          case 3: case 12: { const int x = Wv(), y = E(); seg(x, y); break; }
          case 6: case 9: { const int x = S(), y = N(); seg(x, y); break; }
          case 5: case 10: {
            const int mid = (val(c, r) + val(c + 1, r) + val(c + 1, r + 1) + val(c, r + 1)) / 4 >= 0 ? 1 : 0;
            if ((code == 5) == (mid == 1)) { { const int x = S(), y = E(); seg(x, y); } { const int x = N(), y = Wv(); seg(x, y); } }
            else { { const int x = S(), y = Wv(); seg(x, y); } { const int x = E(), y = N(); seg(x, y); } }
            break;
          }
        }
      }
    }
    std::vector<TRing> rings;
    std::unordered_set<int> used;
    for (int start : linkOrder) {
      if (used.count(start)) continue;
      TRing ring;
      int prev = -1, cur = start;
      while (!used.count(cur)) {
        used.insert(cur); ring.push_back(pt[cur]);
        const std::vector<int>& nb = link[cur];
        bool has = true;
        int next = 0;
        if (nb[0] != prev) next = nb[0];
        else if (nb.size() > 1) next = nb[1];
        else has = false;
        prev = cur;
        if (!has) break;
        cur = next;
      }
      if (ring.size() >= 4) rings.push_back(tidy(ring));
    }
    std::vector<TRing> outr;
    for (auto& g : rings) if (g.size() >= 4) outr.push_back(g);
    return outr;
  }

  // :119 bilinear height
  double h(double x, double z) const {
    const double fc = jsMax(0, jsMin(cols - 1.001, (x - t.x0) / t.cell)), fr = jsMax(0, jsMin(rows - 1.001, (z - t.z0) / t.cell));
    const int c = (int)std::floor(fc), r = (int)std::floor(fr);
    const double u = fc - c, w = fr - r;
    const size_t i = (size_t)r * cols + c;
    return (v[i] * (1 - u) + v[i + 1] * u) * (1 - w) + (v[i + cols] * (1 - u) + v[i + cols + 1] * u) * w;
  }
  // :127 the way down
  P down(double x, double z) const {
    const double e = t.cell * 1.5;
    const double gx = h(x + e, z) - h(x - e, z), gz = h(x, z + e) - h(x, z - e);
    const double l = jsOr1(jsHypot({gx, gz}));
    return {-gx / l, -gz / l};
  }

  // :161 one Chaikin pass, then drop points closer than minSeg
  TRing tidy(const TRing& ring) const {
    const size_t n = ring.size();
    TRing sm;
    for (size_t i = 0; i < n; i++) {
      const P& a = ring[i];
      const P& b = ring[(i + 1) % n];
      sm.push_back({a[0] * 0.75 + b[0] * 0.25, a[1] * 0.75 + b[1] * 0.25});
      sm.push_back({a[0] * 0.25 + b[0] * 0.75, a[1] * 0.25 + b[1] * 0.75});
    }
    const double min = t.minSeg;
    TRing out = {sm[0]};
    for (const P& p : sm) { const P q = out.back(); if (jsHypot({p[0] - q[0], p[1] - q[1]}) >= min) out.push_back(p); }
    return out;
  }

  // :171 {field >= level} as a region
  MultiPoly region(double level) const {
    const std::vector<TRing> rings = contours(level);
    const TRing rect = {{t.x0, t.z0}, {t.x1, t.z0}, {t.x1, t.z1}, {t.x0, t.z1}};
    const bool border = v[0] >= level;
    std::vector<MultiPoly> geoms;
    for (const auto& r : rings) geoms.push_back(MultiPoly{PC::Polygon{r}});
    if (geoms.empty()) return border ? MultiPoly{PC::Polygon{rect}} : MultiPoly{};
    if (border) return PC::xor_(MultiPoly{PC::Polygon{rect}}, geoms);
    return PC::xor_(geoms[0], std::vector<MultiPoly>(geoms.begin() + 1, geoms.end()));
  }

  // :182 the integer levels the field spans
  std::array<int, 2> levels() const {
    double lo = INFINITY, hi = -INFINITY;
    for (float x : v) { lo = jsMin(lo, x); hi = jsMax(hi, x); }
    return {(int)jsRound(lo / t.step), (int)jsRound(hi / t.step)};
  }
};

// :191
inline const double PROFILE[3] = {0, 0.5, 1};

// :230
inline void cap(MeshBuilder& out, const PC::Polygon& poly, double y, const std::function<Rgb(double, double)>& tint, double tag) {
  std::vector<double> flat;
  std::vector<uint32_t> holes;
  for (size_t i = 0; i < poly.size(); i++) {
    const PC::Ring& ring = poly[i];
    const size_t n = ring.size() - ((ring[0][0] == ring.back()[0] && ring[0][1] == ring.back()[1]) ? 1 : 0);
    if (i > 0) holes.push_back((uint32_t)(flat.size() / 2));
    for (size_t j = 0; j < n; j++) { flat.push_back(ring[j][0]); flat.push_back(ring[j][1]); }
  }
  const auto tris = ::geo::earcut(flat, holes);
  if (tris.empty()) return;
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t j = 0; j < flat.size(); j += 2) {
    const Rgb c = tint(flat[j], flat[j + 1]);
    out.positions.insert(out.positions.end(), {flat[j], y, flat[j + 1]}); out.normals.insert(out.normals.end(), {0, 1, 0}); out.uvs.insert(out.uvs.end(), {flat[j], flat[j + 1]}); out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag});
  }
  for (size_t j = 0; j < tris.size(); j += 3) {
    const uint32_t a = tris[j], b = tris[j + 1], c = tris[j + 2];
    const double cross = (flat[2 * b + 1] - flat[2 * a + 1]) * (flat[2 * c] - flat[2 * a]) - (flat[2 * b] - flat[2 * a]) * (flat[2 * c + 1] - flat[2 * a + 1]);
    if (cross > 0) out.indices.insert(out.indices.end(), {base + a, base + c, base + b});
    else out.indices.insert(out.indices.end(), {base + a, base + b, base + c});
  }
}

// :251
inline void wall(MeshBuilder& out, const TerraceGrid& g, const TRing& ring, double y0, double y1, const Terrace& t) {
  const size_t n = ring.size();
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  const uint32_t m = 3;
  const double k = jsRound(y1 / t.step);
  for (size_t i = 0; i < n; i++) {
    const double x = ring[i][0], z = ring[i][1];
    const P& a = ring[(i + n - 1) % n];
    const P& b = ring[(i + 1) % n];
    double nx = -(b[1] - a[1]), nz = b[0] - a[0];
    const double l = jsOr1(jsHypot({nx, nz}));
    nx /= l; nz /= l;
    const P dd = g.down(x, z);
    const double dx = dd[0], dz = dd[1];
    if (nx * dx + nz * dz < 0) { nx = -nx; nz = -nz; }
    const Rgb c = t.tint(k, x, z, false);
    for (double f : PROFILE) {
      const double r = t.bulge * jsSin(M_PI * f);
      const double slope = (t.bulge * M_PI / (y1 - y0)) * jsCos(M_PI * f);
      const double ny = -slope, nl = jsHypot({1, ny});
      out.positions.insert(out.positions.end(), {x + nx * r, y0 + (y1 - y0) * f, z + nz * r});
      out.normals.insert(out.normals.end(), {nx / nl, ny / nl, nz / nl});
      out.uvs.insert(out.uvs.end(), {(double)i * 0.3, y0 + (y1 - y0) * f});
      out.colors.insert(out.colors.end(), {c[0], c[1], c[2], t.tag});
    }
  }
  const std::vector<double>& Pp = out.positions;
  const std::vector<double>& N = out.normals;
  for (size_t i = 0; i < n; i++) {
    const size_t j = (i + 1) % n;
    for (uint32_t q = 0; q < m - 1; q++) {
      const uint32_t a = base + (uint32_t)i * m + q, b = base + (uint32_t)j * m + q, c = base + (uint32_t)j * m + q + 1, d = base + (uint32_t)i * m + q + 1;
      const double ax = Pp[3 * b] - Pp[3 * a], ay = Pp[3 * b + 1] - Pp[3 * a + 1], az = Pp[3 * b + 2] - Pp[3 * a + 2];
      const double bx = Pp[3 * c] - Pp[3 * a], by = Pp[3 * c + 1] - Pp[3 * a + 1], bz = Pp[3 * c + 2] - Pp[3 * a + 2];
      const double facing = (ay * bz - az * by) * N[3 * a] + (az * bx - ax * bz) * N[3 * a + 1] + (ax * by - ay * bx) * N[3 * a + 2];
      if (facing > 0) out.indices.insert(out.indices.end(), {a, c, b, a, d, c});
      else out.indices.insert(out.indices.end(), {a, b, c, a, c, d});
    }
  }
}

// :195 Build the strata: every wall and every visible ledge
inline TerraceGrid terraced(MeshBuilder& out, const Terrace& t) {
  const TerraceGrid g(t);
  const auto lh = g.levels();
  const int lo = lh[0], hi = lh[1];
  const double S = t.step;
  std::unordered_map<int, MultiPoly> regions;
  auto regionOf = [&](int k) -> const MultiPoly& {
    if (!regions.count(k)) regions[k] = g.region((k - 0.5) * S);
    return regions[k];
  };
  std::vector<MultiPoly> kg;
  for (const auto& r : t.keep) kg.push_back(MultiPoly{PC::Polygon{r}});
  MultiPoly keep;
  const bool hasKeep = !kg.empty();
  if (hasKeep) keep = PC::union_(kg[0], std::vector<MultiPoly>(kg.begin() + 1, kg.end()));
  for (int k = lo; k <= hi; k++) {
    MultiPoly ledge = k == lo ? MultiPoly{PC::Polygon{TRing{{t.x0, t.z0}, {t.x1, t.z0}, {t.x1, t.z1}, {t.x0, t.z1}}}} : regionOf(k);
    if (k < hi) ledge = PC::difference(ledge, {regionOf(k + 1)});
    if (hasKeep) ledge = PC::intersection(ledge, {keep});
    for (const auto& poly : ledge) cap(out, poly, k * S, [&](double x, double z) { return t.tint(k, x, z, true); }, t.tag);
    if (k == lo) continue;
    for (const auto& ring : g.contours((k - 0.5) * S)) wall(out, g, ring, (k - 1) * S, k * S, t);
  }
  return g;
}

// terraced.ts:273 a cascade from (x, z) down the steepest way: a sheet over each lip it crosses, a splash where it lands for good
inline void cascade(MeshBuilder& out, const TerraceGrid& g, double x, double z, double width, double merge = 0.4, double maxRun = 25) {
  const double S = g.t.step;
  auto lvl = [&](double px, double pz) -> double { return jsRound(g.h(px, pz) / S); };
  double px = x, pz = z, k = lvl(px, pz);
  struct Lip { double x, z; P d; double from, to; };
  std::vector<Lip> lips;
  for (double run = 0; run < maxRun; run += 0.08) {
    const P d = g.down(px, pz);
    const double qx = px + d[0] * 0.08, qz = pz + d[1] * 0.08;
    const double kq = lvl(qx, qz);
    if (kq < k) {
      if (!lips.empty() && jsHypot({px - lips.back().x, pz - lips.back().z}) < merge + S * (lips.back().from - lips.back().to)) lips.back().to = kq;
      else lips.push_back({px, pz, d, k, kq});
      k = kq;
    } else if (kq > k) break;
    px = qx; pz = qz;
    if (g.h(px + d[0] * 0.6, pz + d[1] * 0.6) > g.h(px, pz) - 0.02 && !lips.empty() && run > 1) break;
  }
  for (const Lip& l : lips) {
    const double dx = l.d[0], dz = l.d[1], hx = -dz * width / 2, hz = dx * width / 2;
    const double y = l.from * S;
    out.water.push_back(water::sheetF({l.x - hx, y + 0.02, l.z - hz}, {l.x + hx, y + 0.02, l.z + hz}, 0.35, (l.from - l.to) * S + 0.02));
  }
  if (!lips.empty()) {
    const Lip& end = lips.back();
    out.water.push_back(water::splashF({end.x + end.d[0] * 0.3, end.to * S + 0.03, end.z + end.d[1] * 0.3}, 0.5 + 0.1 * (end.from - end.to)));
  }
}
}  // namespace terraced_ts

namespace canyon_ts {
using terraced_ts::P;
using terraced_ts::TRing;
namespace PC = ::geo::pc;
namespace LD = ::geo::lmt30_lidar_ts;
// canyoneaustrate.ts:22 tunables
constexpr double STEP = 0.7 / 3;
constexpr double CELL = 0.25;
constexpr double BULGE = 0.11;
constexpr double LOBE_AMP = 1.5;
constexpr double LOBE_SPACING = 2.0;
constexpr double LOBE_R = 0.9;
constexpr double FLAT = 0.15;
constexpr double FEATHER = 2;
constexpr double RIM_MARGIN = 4.5;
constexpr double RIM_RADIUS = 6.5;
constexpr double RIM_WOBBLE = 1.6;
constexpr double RIM_LOBES = 7;
constexpr double SKIRT = 0.7;
constexpr double GROUNDS_IN = 2.5;
inline const Rgb CONCRETE = {0.34, 0.35, 0.36};
inline const Rgb WET = {0.22, 0.24, 0.21};
inline const Rgb PAVING = {CONCRETE[0] * 1.05, CONCRETE[1] * 1.05, CONCRETE[2] * 1.05};

// :63 the rim's outline
inline const TRing& RIM() {
  static const TRing ring_ = []() {
    const double PITx[2] = {-12.2, 12.7}, PITz[2] = {-13.2, 10.7};
    const double r = RIM_RADIUS, m = RIM_MARGIN;
    const double ax = jsMin(PITx[0], PITx[1]) - m + r, bx = jsMax(PITx[0], PITx[1]) + m - r, az = jsMin(PITz[0], PITz[1]) - m + r, bz = jsMax(PITz[0], PITz[1]) + m - r;
    TRing ring;
    const double corners[4][3] = {{bx, bz, 0}, {ax, bz, 0.5}, {ax, az, 1}, {bx, az, 1.5}};
    const int N = 14;
    for (const auto& cn : corners) {
      const double cx = cn[0], cz = cn[1], a0 = cn[2];
      for (int i = 0; i <= N; i++) {
        const double a = (a0 + ((double)i / N) * 0.5) * M_PI;
        ring.push_back({cx + r * jsCos(a), cz + r * jsSin(a)});
      }
    }
    const double ox = (ax + bx) / 2, oz = (az + bz) / 2;
    TRing dense;
    for (size_t i = 0; i < ring.size(); i++) {
      const double x0 = ring[i][0], z0 = ring[i][1], x1 = ring[(i + 1) % ring.size()][0], z1 = ring[(i + 1) % ring.size()][1];
      const double n = jsMax(1, std::ceil(jsHypot({x1 - x0, z1 - z0}) / 1.2));
      for (int j = 0; j < n; j++) dense.push_back({x0 + ((x1 - x0) * j) / n, z0 + ((z1 - z0) * j) / n});
    }
    TRing res;
    for (const P& p : dense) {
      const double x = p[0], z = p[1];
      const double t = jsAtan2(z - oz, x - ox), d = jsHypot({x - ox, z - oz});
      const double w = RIM_WOBBLE * (0.5 + 0.3 * jsSin(RIM_LOBES * t + 1.3) + 0.2 * jsSin(2 * RIM_LOBES * t + 4.1));
      res.push_back({x + ((x - ox) / d) * w, z + ((z - oz) / d) * w});
    }
    return res;
  }();
  return ring_;
}

// :87 the lidar, Catmull-Rom between posts, in metres
inline double lidar(double x, double z) {
  const double dx = LD::DX, dz = LD::DZ;
  const int cols = LD::COLS, rows = LD::ROWS;
  const std::vector<int>& dm = LD::DM();
  const double fc = x / dx + (cols - 1) / 2.0, fr = (rows - 1) / 2.0 - z / dz;
  const int c = (int)std::floor(fc), r = (int)std::floor(fr);
  const double u = fc - c, w = fr - r;
  auto post = [&](int cc, int rr) -> double {
    const double v = dm[(size_t)std::max(0, std::min(rows - 1, rr)) * cols + std::max(0, std::min(cols - 1, cc))] / 10.0;
    return v > -FLAT ? 0 : v;
  };
  auto cr = [](double a, double b, double c2, double d, double t) -> double { return b + 0.5 * t * (c2 - a + t * (2 * a - 5 * b + 4 * c2 - d + t * (3 * (b - c2) + d - a))); };
  auto row = [&](int rr) -> double { return cr(post(c - 1, rr), post(c, rr), post(c + 1, rr), post(c + 2, rr), u); };
  const double v = cr(row(r - 1), row(r), row(r + 1), row(r + 2), w);
  const double hx = ((cols - 1) / 2.0) * dx, hz = ((rows - 1) / 2.0) * dz;
  const double edge = jsMin(hx - std::fabs(x), hz - std::fabs(z));
  const double f = jsMax(0, jsMin(1, edge / FEATHER));
  return v * f * f * (3 - 2 * f);
}

inline double h2(double a, double b) { const double s = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return s - std::floor(s); }  // :105

// :108 beehive lobes
inline double lobes(double x, double z) {
  const double e = 0.5;
  const double g = jsHypot({lidar(x + e, z) - lidar(x - e, z), lidar(x, z + e) - lidar(x, z - e)}) / (2 * e);
  const double steep = jsMax(0, jsMin(1, (g - 0.4) / 1.2));
  if (steep <= 0) return 0;
  double s = 0;
  const double i0 = std::floor(x / LOBE_SPACING), j0 = std::floor(z / LOBE_SPACING);
  for (double i = i0 - 1; i <= i0 + 2; i++) {
    for (double j = j0 - 1; j <= j0 + 2; j++) {
      const double cx = (i + 0.2 + 0.6 * h2(i, j)) * LOBE_SPACING, cz = (j + 0.2 + 0.6 * h2(j + 7, i)) * LOBE_SPACING;
      const double r = LOBE_R * (0.75 + 0.5 * h2(i + 3, j + 5));
      const double d = jsHypot({x - cx, z - cz}) / r;
      s = jsMax(s, ::geo::avatarkit::jsExp(-d * d));
    }
  }
  return LOBE_AMP * steep * (s - 0.35);
}

inline double field(double x, double z) {  // :127
  const double v = lidar(x, z);
  return v < -0.05 ? jsMin(-0.05, v + lobes(x, z)) : v;
}

inline Rgb tint(double k, double x, double z, bool top) {  // :132
  const double deep = std::pow(jsMax(0, jsMin(1, (-k * STEP - 0.8) / 3.6)), 1.5);
  const double n = 0.95 + 0.07 * h2(k, std::floor(x * 0.7) + std::floor(z * 0.7) * 13);
  const double lift = top ? 1.05 : 1;
  Rgb r;
  for (int i = 0; i < 3; i++) r[i] = (CONCRETE[i] * (1 - deep * 0.6) + WET[i] * deep * 0.6) * n * lift;
  return r;
}

inline double area(const TRing& r) {  // :230
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const P& p = r[i]; const P& q = r[(i + 1) % r.size()]; s += p[0] * q[1] - q[0] * p[1]; }
  return s / 2;
}

// :262
inline void flat(MeshBuilder& out, const PC::Polygon& poly, double y, const Rgb& c, double tag) {
  std::vector<double> pts;
  std::vector<uint32_t> holes;
  for (size_t i = 0; i < poly.size(); i++) {
    if (i) holes.push_back((uint32_t)(pts.size() / 2));
    for (size_t j = 0; j + 1 < poly[i].size(); j++) { pts.push_back(poly[i][j][0]); pts.push_back(poly[i][j][1]); }
  }
  const auto tris = ::geo::earcut(pts, holes);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t j = 0; j < pts.size(); j += 2) {
    out.positions.insert(out.positions.end(), {pts[j], y, pts[j + 1]}); out.normals.insert(out.normals.end(), {0, 1, 0}); out.uvs.insert(out.uvs.end(), {pts[j], pts[j + 1]}); out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag});
  }
  for (size_t j = 0; j < tris.size(); j += 3) {
    const uint32_t a = tris[j], b = tris[j + 1], d = tris[j + 2];
    const double cross = (pts[2 * b + 1] - pts[2 * a + 1]) * (pts[2 * d] - pts[2 * a]) - (pts[2 * b] - pts[2 * a]) * (pts[2 * d + 1] - pts[2 * a + 1]);
    if (cross > 0) out.indices.insert(out.indices.end(), {base + a, base + d, base + b});
    else out.indices.insert(out.indices.end(), {base + a, base + b, base + d});
  }
}

// :273
inline void skirt(MeshBuilder& out, const TRing& ring, double y1, double y0, const Rgb& c, double tag) {
  const bool closed = ring[0][0] == ring.back()[0] && ring[0][1] == ring.back()[1];
  const TRing pts = closed ? TRing(ring.begin(), ring.end() - 1) : ring;
  const bool ccw = area(pts) > 0;
  for (size_t i = 0; i < pts.size(); i++) {
    const P& a = pts[i];
    const P& b = pts[(i + 1) % pts.size()];
    const double l = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
    const double nx = ccw ? (b[1] - a[1]) / l : -(b[1] - a[1]) / l, nz = ccw ? -(b[0] - a[0]) / l : (b[0] - a[0]) / l;
    out.quad({{{a[0], y0, a[1]}, {b[0], y0, b[1]}, {b[0], y1, b[1]}, {a[0], y1, a[1]}}}, {nx, 0, nz}, UVQ, c, tag);
  }
}

// canyoneaustrate.ts:58 cascades, the moat's strips and channel
constexpr int FALLS = 8;
constexpr double FALL_WIDTH = 0.55, FALL_SEP = 2.6, WATER_UP = 0.05, MOAT_STRIP = 1.5, MOAT_CHANNEL = 1.6;

// canyoneaustrate.ts:170 the moat, the floor's pool and the cascades over the strata
inline void water_(MeshBuilder& out, const terraced_ts::TerraceGrid& g) {
  const double moatK = -3;
  auto onTerrace = [&](double x, double z) -> bool { return std::fabs(g.h(x, z) - moatK * STEP) < STEP * 0.5; };
  auto nearRim = [&](double x, double z) -> bool {
    for (int a = 0; a < 12; a++) {
      const double px = x + jsCos(a * M_PI / 6) * MOAT_CHANNEL, pz = z + jsSin(a * M_PI / 6) * MOAT_CHANNEL;
      if (g.h(px, pz) > -STEP * 0.5) return true;
    }
    return false;
  };
  terraced_ts::Terrace mt = g.t;
  mt.cell = 0.25;
  mt.field = [&](double x, double z) { return onTerrace(x, z) && nearRim(x, z) ? 1.0 : 0.0; };
  const terraced_ts::TerraceGrid mask(mt);
  const terraced_ts::MultiPoly moat = mask.region(0.5);
  const double x0 = -20, x1 = 20;
  for (double x = x0; x < x1; x += MOAT_STRIP) {
    const TRing strip = {{x, -20}, {x + MOAT_STRIP, -20}, {x + MOAT_STRIP, 20}, {x, 20}};
    for (const auto& poly : PC::intersection(moat, {PC::MultiPolygon{PC::Polygon{strip}}})) {
      const TRing& ring = poly[0];
      if (std::fabs(area(ring)) < 0.5) continue;
      std::vector<P2> rp; for (const P& q : ring) rp.push_back({q[0], q[1]});
      out.water.push_back(water::poolF(rp, moatK * STEP + WATER_UP));
    }
  }
  const auto lv = g.levels(); const int lo = lv[0];
  for (const TRing& ring : g.contours((lo + 1.5) * STEP)) {
    if (std::fabs(area(ring)) < 1.5) continue;
    double cx = 0, cz = 0;
    for (const P& p : ring) { cx = cx + p[0] / ring.size(); cz = cz + p[1] / ring.size(); }
    if (g.h(cx, cz) > (lo + 1.5) * STEP) continue;
    std::vector<P2> rp; for (const P& q : ring) rp.push_back({q[0], q[1]});
    out.water.push_back(water::poolF(rp, (lo + 1) * STEP + WATER_UP));
  }
  struct Cand { double x, z, s; };
  std::vector<Cand> cands;
  for (const double level : {(moatK - 0.5) * STEP, -0.5 * STEP}) {
    for (const TRing& ring : g.contours(level)) {
      for (const P& p : ring) {
        const P d = g.down(p[0], p[1]);
        cands.push_back({p[0], p[1], g.h(p[0], p[1]) - g.h(p[0] + d[0] * 1.5, p[1] + d[1] * 1.5)});
      }
    }
  }
  std::stable_sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.s > b.s; });
  std::vector<Cand> picked;
  for (const Cand& c : cands) {
    if ((int)picked.size() >= FALLS || c.s < 1) break;
    bool every = true;
    for (const Cand& p : picked) if (!(jsHypot({p.x - c.x, p.z - c.z}) > FALL_SEP)) { every = false; break; }
    if (every) picked.push_back(c);
  }
  for (const Cand& p : picked) {
    const P d = g.down(p.x, p.z);
    terraced_ts::cascade(out, g, p.x - d[0] * 0.05, p.z - d[1] * 0.05, FALL_WIDTH);
  }
}
}  // namespace canyon_ts

// canyoneaustrate.ts:~120; the TS builder takes only `out` (the fit is ignored)
inline void canyoneaustrate(MeshBuilder& out, const Fit&) {
  using namespace canyon_ts;
  namespace TT = terraced_ts;
  const double ROCK = surfaceTag("rock");
  const double hx = ((LD::COLS - 1) / 2.0) * LD::DX, hz = ((LD::ROWS - 1) / 2.0) * LD::DZ;
  const TRing& rim = RIM();
  TT::Terrace t;
  t.field = [](double x, double z) { return field(x, z); };
  t.x0 = -hx; t.x1 = hx; t.z0 = -hz; t.z1 = hz; t.cell = CELL; t.step = STEP; t.bulge = BULGE;
  t.tint = [](double k, double x, double z, bool top) { return tint(k, x, z, top); };
  t.tag = ROCK;
  t.keep = {rim};
  t.minSeg = 0.28;
  const TT::TerraceGrid g = TT::terraced(out, t);
  const TRing rect = {{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}};
  const PC::MultiPolygon keep = {PC::Polygon{rim}};
  for (const auto& poly : PC::difference(keep, {PC::MultiPolygon{PC::Polygon{rect}}})) flat(out, poly, 0, PAVING, ROCK);
  for (const auto& poly : keep) skirt(out, poly[0], 0, -SKIRT, PAVING, ROCK);
  double ox = 0, oz = 0;
  for (const P& p : rim) { ox += p[0]; oz += p[1]; }
  ox = ox / rim.size(); oz = oz / rim.size();
  // (reduce((a, p) => a + p[0], 0) / length: summed left to right as above)
  std::vector<P2> gr;
  for (const P& p : rim) { const double d = jsOr1(jsHypot({p[0] - ox, p[1] - oz})); gr.push_back({p[0] - ((p[0] - ox) / d) * GROUNDS_IN, p[1] - ((p[1] - oz) / d) * GROUNDS_IN}); }
  out.grounds.push_back(gr);
  water_(out, g);  // canyoneaustrate.ts:166
  // a plain railing on the ring of the hole (data/.../holes.json, bercy-canyoneaustrate: the pit's rectangle), where a rider is held back
  constexpr double OUT = 0.06, W = -12.2 - OUT, E = 12.7 + OUT, S = -13.2 - OUT, N = 10.7 + OUT;
  citeu_entrance_ts::RailOpts rail;
  rail.height = 1.2; rail.spacing = 0.16;  // the foot sunk 0.1, as the ground there lies that far under the paving
  citeu_entrance_ts::railing(out, {{W, S}, {E, S}, {E, N}, {W, N}, {W, S}}, -0.1, rail);
}

}  // namespace lmt30
}  // namespace geo
