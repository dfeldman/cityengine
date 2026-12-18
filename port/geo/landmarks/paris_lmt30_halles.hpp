// lmT30: paris/venues/halles-garden.ts (+ halles-garden-layout.ts, generated). Line-by-line; `// halles-garden.ts:N` tags.
// out.plants (the accent plants of each bed) fills MeshBuilder.plants.
#pragma once
#include <cmath>
#include <functional>
#include <limits>
#include <algorithm>
#include <vector>
#include "models.hpp"
#include "kit.hpp"
#include "paris_lmt30_halles_layout.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt30 {
namespace halles_ts {
using Gfn = std::function<double(double, double)>;
inline const Rgb CLIPPED = {0.15, 0.26, 0.11};  // :14
inline const Rgb CLIPPED_TOP = {0.2, 0.33, 0.14};
inline const std::vector<Rgb>& MASS() { static const std::vector<Rgb> v = {{0.13, 0.24, 0.1}, {0.17, 0.27, 0.13}, {0.2, 0.25, 0.2}, {0.11, 0.2, 0.12}, {0.28, 0.27, 0.12}, {0.33, 0.2, 0.09}}; return v; }  // :18
inline const std::array<std::array<double, 2>, 4> HUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// :63 A clipped hedge from a to b
inline void hedge(MeshBuilder& out, double ax, double az, double bx, double bz, const Gfn& g) {
  const double L = jsOr1(std::hypot(bx - ax, bz - az));
  const double nx = ((bz - az) / L) * 0.35;
  const double nz = (-(bx - ax) / L) * 0.35;
  const double ya = g(ax, az);
  const double yb = g(bx, bz);
  const double H = 0.85;
  const double FOLIAGE = surfaceTag("foliage");
  for (double s : {-1.0, 1.0}) {
    out.quad({{{ax + nx * s, ya - 0.1, az + nz * s}, {bx + nx * s, yb - 0.1, bz + nz * s}, {bx + nx * s * 0.86, yb + H, bz + nz * s * 0.86}, {ax + nx * s * 0.86, ya + H, az + nz * s * 0.86}}},
      {nx * s, 0.1, nz * s}, UVQ, CLIPPED, FOLIAGE);
  }
  out.quad({{{ax + nx * 0.86, ya + H, az + nz * 0.86}, {bx + nx * 0.86, yb + H, bz + nz * 0.86}, {bx - nx * 0.86, yb + H, bz - nz * 0.86}, {ax - nx * 0.86, ya + H, az - nz * 0.86}}}, {0, 1, 0}, UVQ, CLIPPED_TOP, FOLIAGE);
}

// :39
inline void bed(MeshBuilder& out, const lmt30_halles_layout_ts::Bed& b, int i, const Gfn& g) {
  const double FOLIAGE = surfaceTag("foliage");
  const Rgb mass = MASS()[i % MASS().size()];
  for (size_t k = 0; k < b.fill.size(); k += 6) {
    const double xa0 = b.fill[k], xa1 = b.fill[k + 1], xb0 = b.fill[k + 2], xb1 = b.fill[k + 3], z0 = b.fill[k + 4], z1 = b.fill[k + 5];
    const Rgb c = shade(mass, (k / 6) % 2 ? 1 : 0.94);
    const double y = 0.14;
    out.quad({{{xa0, g(xa0, z0) + y, z0}, {xa1, g(xa1, z0) + y, z0}, {xb1, g(xb1, z1) + y, z1}, {xb0, g(xb0, z1) + y, z1}}}, {0, 1, 0}, UVQ, c, FOLIAGE);
  }
  for (size_t k = 0; k < b.hedge.size(); k += 4) hedge(out, b.hedge[k], b.hedge[k + 1], b.hedge[k + 2], b.hedge[k + 3], g);
  // halles-garden.ts:31 what stands in the beds (the plant library's species)
  struct Acc { const char* species; double h; };
  static const Acc ACCENT[6][2] = {{{"karikomi", 1}, {"lavender", 0.7}}, {{"hydrangea", 1.1}, {"karikomi", 1.3}}, {{"lavender", 0.7}, {"rosemary", 0.9}},
                                   {{"azalea", 1}, {"karikomi", 0.9}}, {{"heather", 0.6}, {"hydrangea", 1}}, {{"rhododendron", 1.5}, {"heather", 0.6}}};
  const Acc* kinds = ACCENT[i % 6];
  for (size_t k = 0; k < b.plants.size(); k += 2) {
    const Acc& a = kinds[((k / 2) * 7 + (k >> 3)) % 3 == 0 ? 1 : 0];
    const double v = 0.85 + 0.3 * std::fmod((double)(k / 2) * 0.618, 1);
    PlantReq q; q.x = b.plants[k]; q.z = b.plants[k + 1]; q.species = a.species; q.h = a.h * v; q.spin = (double)(k / 2) * 2.399;
    out.plants.push_back(q);
  }
}

inline Ring ringOf(const std::vector<double>& a) {  // :85
  Ring r;
  for (size_t i = 0; i < a.size() / 2; i++) r.push_back({a[2 * i], a[2 * i + 1]});
  return r;
}
inline double meanGround(const Ring& r, const Gfn& g) {  // :86
  double t = 0;
  for (const auto& p : r) t += g(p.x, p.z);
  return t / r.size();
}
// the tile lines / bars: where the line x = x crosses the ring (:98, :124)
inline std::vector<double> crossings(const Ring& r, double x) {
  std::vector<double> zs;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i];
    const P2& q = r[(i + 1) % r.size()];
    if ((p.x <= x) != (q.x <= x)) zs.push_back(p.z + ((x - p.x) / (q.x - p.x)) * (q.z - p.z));
  }
  std::sort(zs.begin(), zs.end());
  return zs;
}

// :89 A small tiled pool
inline void pool(MeshBuilder& out, const std::vector<double>& a, const Gfn& g) {
  const Ring r = ringOf(a);
  const double y = meanGround(r, g);
  capPolygonWithHoles(out, {r}, y + 0.16, hex("#245a80"), 0);
  const Rgb stone = hex("#b5b0a2");
  double x0 = std::numeric_limits<double>::infinity(), x1 = -std::numeric_limits<double>::infinity();
  for (const auto& p : r) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); }
  for (double x = x0 + 1.4; x < x1 - 0.4; x += 1.4) {
    const std::vector<double> zs = crossings(r, x);
    for (size_t i = 0; i + 1 < zs.size(); i += 2) {
      out.quad({{{x - 0.03, y + 0.18, zs[i]}, {x + 0.03, y + 0.18, zs[i]}, {x + 0.03, y + 0.18, zs[i + 1]}, {x - 0.03, y + 0.18, zs[i + 1]}}}, {0, 1, 0}, UVQ, hex("#4b86a6"), 0);
    }
  }
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i];
    const P2& q = r[(i + 1) % r.size()];
    strut(out, {p.x, y + 0.2, p.z}, {q.x, y + 0.2, q.z}, 0.42, 0.5, stone, 0, true);
  }
}

// :113 A sunken skylight
inline void skylight(MeshBuilder& out, const std::vector<double>& a, const Gfn& g) {
  const Ring r = ringOf(a);
  const double y = meanGround(r, g);
  const Rgb steel = hex("#8a9190");
  const Rgb white = hex("#c9ccc9");
  capPolygonWithHoles(out, {r}, y + 0.2, hex("#39484f"), 0);
  double x0 = std::numeric_limits<double>::infinity(), x1 = -std::numeric_limits<double>::infinity();
  for (const auto& p : r) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); }
  for (double x = x0 + 1.5; x < x1 - 0.3; x += 1.5) {
    const std::vector<double> zs = crossings(r, x);
    for (size_t i = 0; i + 1 < zs.size(); i += 2) strut(out, {x, y + 0.27, zs[i]}, {x, y + 0.27, zs[i + 1]}, 0.09, 0.09, steel, 0, false);
  }
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i];
    const P2& q = r[(i + 1) % r.size()];
    strut(out, {p.x, y + 0.15, p.z}, {q.x, y + 0.15, q.z}, 0.3, 0.3, hex("#b3afa3"), 0, false);
    strut(out, {p.x, y + 1.05, p.z}, {q.x, y + 1.05, q.z}, 0.05, 0.05, white, 0, false);
    strut(out, {p.x, y, p.z}, {p.x, y + 1.05, p.z}, 0.05, 0.05, white, 0, false);
  }
}
}  // namespace halles_ts

// :35
inline void hallesGarden(MeshBuilder& out, const Fit& fit) {
  using namespace halles_ts;
  const Gfn g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  const auto& beds = lmt30_halles_layout_ts::BEDS();
  for (size_t i = 0; i < beds.size(); i++) bed(out, beds[i], (int)i, g);
  for (const auto& r : lmt30_halles_layout_ts::POOLS()) pool(out, r, g);
  for (const auto& r : lmt30_halles_layout_ts::SKYLIGHTS()) skylight(out, r, g);
}

}  // namespace lmt30
}  // namespace geo
