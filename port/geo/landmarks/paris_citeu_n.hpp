// landmarks/paris/citeu/maison-ile-de-france.ts. `// file.ts:N` tags. Names live in geo::citeu_n_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {
namespace citeu_n_ts {

using V = V3;
using P = P2;

namespace idf {
// maison-ile-de-france.ts:17-35
inline const Rgb PANEL_A = hex("#bab3a2"), PANEL_B = hex("#989080"), GLASS = hex("#2c3338");
inline const Rgb FRAME = hex("#6d6658"), ROOF = hex("#8e8f8b"), PV = hex("#28303c"), SOFFIT = hex("#7d776a");
inline const double metal = surfaceTag("metal"), glass = surfaceTag("glass"), conc = surfaceTag("concrete");
constexpr double BEARING = 79;
constexpr double GF = 4.5, FLOOR = 2.9, LEVELS = 8, PARAPET = 0.9;
constexpr double PANEL_W = 2.6, FOLD = 0.22, CREASE = 0.35;
constexpr double WIN_W = 1.1, WIN_H = 1.4, WIN_EVERY = 3;
constexpr double PV_ROWS = 9, PV_TILT = 0.5, PV_INSET = 2.2;
inline const std::array<std::array<double, 2>, 9> EN = {{{-0.9, 25.1}, {7.7, 22.8}, {8.4, 19.5}, {5.2, 2.9}, {10.2, -23.5}, {3.3, -24.7},
  {-12.0, -23.6}, {-18.5, -21.1}, {-3.3, 22.7}}};
constexpr double CENTRE[2] = {-4.15, 0.2};

// maison-ile-de-france.ts:34
inline std::vector<P> local() {
  const double b = BEARING * M_PI / 180;
  const double F[2] = {jsSin(b), jsCos(b)}, R[2] = {jsCos(b), -jsSin(b)};
  std::vector<P> out;
  for (const auto& en : EN) out.push_back({(en[0] - CENTRE[0]) * R[0] + (en[1] - CENTRE[1]) * R[1], -((en[0] - CENTRE[0]) * F[0] + (en[1] - CENTRE[1]) * F[1])});
  double a = 0;
  for (size_t i = 0; i < out.size(); i++) { const P p = out[i], q = out[(i + 1) % out.size()]; a += p.x * q.z - q.x * p.z; }
  if (a < 0) std::reverse(out.begin(), out.end());
  return out;
}

// maison-ile-de-france.ts:42
inline void face(MeshBuilder& out, const std::array<V, 4>& p, const Rgb& c, double tag) {
  const V u = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, v = {p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2]};
  const V n = {v[1] * u[2] - v[2] * u[1], v[2] * u[0] - v[0] * u[2], v[0] * u[1] - v[1] * u[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  out.quad(p, {n[0] / l, n[1] / l, n[2] / l}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, tag);
}

// maison-ile-de-france.ts:48 a cheap deterministic hash in [0, 1)
inline double hash(double i, double j, double k) { const double s = jsSin(i * 127.1 + j * 311.7 + k * 74.7) * 43758.5; return s - std::floor(s); }
}  // namespace idf

// maison-ile-de-france.ts:51
inline void maisonIleDeFrance(MeshBuilder& out, const Fit& fit) {
  using namespace idf;
  const double g = fit.grade.value_or(0);
  const std::vector<P> ring = local();
  const double top = g + GF + LEVELS * FLOOR;
  // the glazed ground floor, its mullions, and the soffit under the skin
  const std::vector<P> gf = offsetRing(ring, -0.4);
  for (size_t i = 0; i < gf.size(); i++) {
    const P a = gf[i], q = gf[(i + 1) % gf.size()];
    const double L = jsHypot({q.x - a.x, q.z - a.z});
    if (L < 0.05) continue;
    face(out, {{{a.x, g - 0.3, a.z}, {q.x, g - 0.3, q.z}, {q.x, g + GF, q.z}, {a.x, g + GF, a.z}}}, GLASS, glass);
    const double tx = (q.x - a.x) / L, tz = (q.z - a.z) / L, n = std::max(1.0, jsRound(L / 1.8));
    for (int k = 0; k <= (int)n; k++) {
      const P m = {a.x + (q.x - a.x) * k / n + tz * 0.05, a.z + (q.z - a.z) * k / n - tx * 0.05};
      face(out, {{{m.x - tx * 0.06, g, m.z - tz * 0.06}, {m.x + tx * 0.06, g, m.z + tz * 0.06},
        {m.x + tx * 0.06, g + GF, m.z + tz * 0.06}, {m.x - tx * 0.06, g + GF, m.z - tz * 0.06}}}, FRAME, FIXED);
    }
  }
  capPolygon(out, gf, g + GF - 0.01, SOFFIT, FIXED);
  // the folded skin: per edge, per storey, panels creased on a slant, the crease standing out by FOLD
  for (size_t i = 0; i < ring.size(); i++) {
    const P a = ring[i], q = ring[(i + 1) % ring.size()];
    const double L = jsHypot({q.x - a.x, q.z - a.z});
    if (L < 0.05) continue;
    const double tx = (q.x - a.x) / L, tz = (q.z - a.z) / L, nx = tz, nz = -tx, n = std::max(1.0, jsRound(L / PANEL_W)), w = L / n;
    auto at = [&](double s, double d, double y) -> V { return {a.x + tx * s + nx * d, y, a.z + tz * s + nz * d}; };
    for (int f = 0; f < (int)LEVELS; f++) {
      const double y0 = g + GF + f * FLOOR, y1 = y0 + FLOOR;
      for (int k = 0; k < (int)n; k++) {
        const double s0 = k * w, s1 = s0 + w, h = hash((double)i, f, k);
        const bool flip = h < 0.5;
        const double cb = s0 + w * (flip ? 0.5 - CREASE / 2 : 0.5 + CREASE / 2), ct = s0 + w * (flip ? 0.5 + CREASE / 2 : 0.5 - CREASE / 2);
        const double d = FOLD * (0.6 + 0.8 * hash(k, (double)i, f));
        const Rgb& c1 = flip ? PANEL_A : PANEL_B;
        const Rgb& c2 = flip ? PANEL_B : PANEL_A;
        face(out, {{at(s0, 0, y0), at(cb, d, y0), at(ct, d, y1), at(s0, 0, y1)}}, c1, metal);
        face(out, {{at(cb, d, y0), at(s1, 0, y0), at(s1, 0, y1), at(ct, d, y1)}}, c2, metal);
        // a scattered square window, sat just proud of the fold
        if (w > WIN_W + 0.6 && hash(f, k, (double)i + 9) < 1 / WIN_EVERY) {
          const double sm = s0 + w * (0.3 + 0.4 * hash((double)i + 3, k, f)), wy = y0 + 0.9;
          face(out, {{at(sm - WIN_W / 2, d + 0.03, wy), at(sm + WIN_W / 2, d + 0.03, wy), at(sm + WIN_W / 2, d + 0.03, wy + WIN_H),
            at(sm - WIN_W / 2, d + 0.03, wy + WIN_H)}}, GLASS, glass);
        }
      }
    }
    // the parapet band over the skin
    face(out, {{at(0, 0, top), at(L, 0, top), at(L, 0, top + PARAPET), at(0, 0, top + PARAPET)}}, PANEL_A, metal);
  }
  capPolygon(out, ring, top + PARAPET, ROOF, conc);
  // the solar panels: tilted rows across the roof, clipped to the inset ring's x/z box
  const std::vector<P> inner = offsetRing(ring, -PV_INSET);
  double x0 = INFINITY, x1 = -INFINITY;
  for (const P& p : inner) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); }
  for (int r = 0; r < (int)PV_ROWS; r++) {
    const double x = x0 + (x1 - x0) * (r + 0.5) / PV_ROWS;
    // the z span of the inset ring at this x
    std::vector<double> zs;
    for (size_t i = 0; i < inner.size(); i++) {
      const P p = inner[i], q = inner[(i + 1) % inner.size()];
      if ((p.x - x) * (q.x - x) <= 0 && p.x != q.x) zs.push_back(p.z + (q.z - p.z) * (x - p.x) / (q.x - p.x));
    }
    if (zs.size() < 2) continue;
    double za = INFINITY, zb = -INFINITY;
    for (double z : zs) { za = std::min(za, z); zb = std::max(zb, z); }
    const double y = top + PARAPET + 0.2;
    face(out, {{{x - 1, y, zb}, {x - 1, y, za}, {x + 0.6, y + PV_TILT * 1.6, za}, {x + 0.6, y + PV_TILT * 1.6, zb}}}, PV, glass);
  }
}

}  // namespace citeu_n_ts
}  // namespace geo
