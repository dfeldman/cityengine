// landmarks/paris/batch1/hospitals.ts — Lariboisiere's gallery, the Georges-Pompidou glass and the Ernests' pool, line-by-line.
// `// batch1/hospitals.ts:N` tags on every block. File-local names live in geo::batch1_hospitals_ts.
// The pool's water (out.water pool) goes to MeshBuilder.water.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch1_hospitals_ts {  // hospitals.ts file-local names
// Math.PI, the same double as V8's
inline constexpr double kPi = 3.141592653589793;
inline constexpr double kPiHalf = kPi / 2;
// hospitals.ts:11
inline const std::array<V2, 4> HUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// hospitals.ts (ensErnests) — a ring point
struct Pt {
  double x, z;
};
}  // namespace batch1_hospitals_ts

namespace batch1_hospitals {
using namespace batch1_hospitals_ts;
using batch1_hospitals_ts::Pt;  // hides any geo::Pt (roofs.hpp etc.) included earlier

// hospitals.ts:17 — lariboisiereGallery: the arcade round three sides of the cour d'honneur, a terrace on it with its balustrade
inline void lariboisiereGallery(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb S = hex("#ddd3bd"), DK = shade(S, 0.72), BACK = hex("#3b3a36");
  const double H = y + 5.6;
  const double HX = 20, HZ = 52, D = 4;
  const palaces::Pal p = palaces::palette("#ddd3bd");
  // a side of it, as a wall of arches in its own frame
  auto side = [&](double L, double x, double z, double a) {
    MeshBuilder q;
    const int n = std::max(1, (int)std::round(L / 4.2));
    std::vector<double> centres;
    for (int i = 0; i < n; i++) centres.push_back(-L / 2 + ((i + 0.5) * L) / n);
    palaces::arcade(q, 0, -L / 2, L / 2, y, H, centres, 2.5, 3.9, 0.45, S, DK, BACK, 4);
    placed(out, q, a, x, z);
  };
  side(HZ * 2, -HX, 0, kPiHalf);
  side(HZ * 2, HX, 0, -kPiHalf);
  side(HX * 2, 0, HZ, kPi);
  // the terrace on it, the back of it where a pavilion doesn't cover it, its rail
  block(out, -HX - D, -HX, -HZ, HZ, H - 0.1, H + 0.1, shade(S, 1.04));
  block(out, HX, HX + D, -HZ, HZ, H - 0.1, H + 0.1, shade(S, 1.04));
  block(out, -HX, HX, HZ, HZ + D, H - 0.1, H + 0.1, shade(S, 1.04));
  block(out, -HX - D, -HX - D + 0.3, -HZ, HZ, y, H, DK);
  block(out, HX + D - 0.3, HX + D, -HZ, HZ, y, H, DK);
  block(out, -HX - D, HX + D, HZ + D - 0.3, HZ + D, y, H, DK);
  for (double s : {-1.0, 1.0}) block(out, s * (HX + D / 2) - D / 2, s * (HX + D / 2) + D / 2, -HZ - 0.3, -HZ, y, H, S);
  palaces::balustrade(out, -HX, HX, -HZ, HZ, H + 0.1, p, {{std::vector<palaces::F>{Face::mx, Face::px, Face::pz}}, 0.9});
}

// hospitals.ts:47 — hegpGlass: the teal vaults over the halls of the Georges-Pompidou, and the drum at the Rue Leblanc corner
inline void hegpGlass(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0) + 19.5;
  const Rgb G = hex("#5b95a0"), ST = hex("#c7ccc9");
  const double glass = surfaceTag("glass");
  // (a vault from a to b, width w, ribs at 5 m) a, b in the entry's frame
  auto vault = [&](double ax, double az, double bx, double bz, double w) {
    const double L = jsHypot({bx - ax, bz - az}), ux = (bx - ax) / L, uz = (bz - az) / L, nx = -uz, nz = ux;
    auto P = [&](double t, double s, double h) -> V3 { return {ax + ux * t + nx * s, y + h, az + uz * t + nz * s}; };
    const std::array<std::array<double, 2>, 6> prof = {{{-1, 0}, {-0.7, 2}, {-0.3, 3}, {0.3, 3}, {0.7, 2}, {1, 0}}};
    for (size_t k = 0; k + 1 < prof.size(); k++) {
      const double s0 = prof[k][0], h0 = prof[k][1], s1 = prof[k + 1][0], h1 = prof[k + 1][1];
      const V3 n = {nx * (h0 - h1), std::fabs(s1 - s0) * (w / 2), nz * (h0 - h1)};
      out.quad({{P(0, s0 * w / 2, h0), P(0, s1 * w / 2, h1), P(L, s1 * w / 2, h1), P(L, s0 * w / 2, h0)}}, n, HUV, shade(G, 0.92 + k * 0.05), glass);
    }
    for (double t : {0.0, L}) out.quad({{P(t, -w / 2, 0), P(t, w / 2, 0), P(t, w * 0.15, 3), P(t, -w * 0.15, 3)}}, {ux, 0, uz}, HUV, shade(G, 0.85), glass);
    for (double t = 0; t <= L; t += 5) {
      for (size_t k = 0; k + 1 < prof.size(); k++) {
        const double s0 = prof[k][0], h0 = prof[k][1], s1 = prof[k + 1][0], h1 = prof[k + 1][1];
        const V3 a = P(t, s0 * w / 2, h0 + 0.05), b = P(t, s1 * w / 2, h1 + 0.05);
        block(out, std::min(a[0], b[0]) - 0.06, std::max(a[0], b[0]) + 0.06, std::min(a[2], b[2]) - 0.06, std::max(a[2], b[2]) + 0.06, std::min(a[1], b[1]),
              std::max(a[1], b[1]) + 0.06, ST);
      }
    }
  };
  // (grid: the entry stands at (24, −13) of the 48.8390 2.2735 grid)
  auto o = [](double e, double n) -> std::array<double, 2> { return {e - 24, n + 13}; };
  auto v = [&](std::array<double, 2> a, std::array<double, 2> b, double w) {
    const auto A = o(a[0], a[1]), B = o(b[0], b[1]);
    vault(A[0], A[1], B[0], B[1], w);
  };
  v({-5, 40}, {58, 12}, 15);
  v({83, 5}, {128, -22}, 15);
  v({142, -31}, {168, -50}, 14);
  // the rotunda
  const auto c = o(137, -97);
  const double cx = c[0], cz = c[1];
  const double y0 = fit.grade.value_or(0);
  prism(out, cx, cz, y0, y0 + 11, 11.5, 28, hex("#d9d9d2"), surfaceTag("concrete"));
  prism(out, cx, cz, y0, y0 + 9, 11.6, 28, hex("#5f7c88"), glass);
  prism(out, cx, cz, y0 + 11, y0 + 11.6, 12.1, 28, hex("#efece3"), surfaceTag("concrete"));
  prism(out, cx, cz, y0 + 11.6, y0 + 13.5, 6.5, 20, G, glass, 3.5);
}

// hospitals.ts:84 — ensErnests: the round stone-edged basin of the Cour aux Ernests (its pool water goes to out.water)
inline void ensErnests(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0) + 0.05, A = 4.5, B = 4.5;
  const Rgb ST = hex("#d3c9b4");
  const int n = 24;
  std::vector<Pt> ring;
  for (int k = 0; k < n; k++) {
    const double t = ((double)k / n) * kPi * 2;
    ring.push_back({jsCos(t) * A, jsSin(t) * B});
  }
  for (int k = 0; k < n; k++) {
    const Pt a = ring[k], b = ring[(k + 1) % n];
    auto o = [](const Pt& p) -> Pt { return {p.x * 1.1, p.z * 1.1}; };
    const Pt ao = o(a), bo = o(b);
    out.quad({{{a.x, y + 0.3, a.z}, {ao.x, y + 0.3, ao.z}, {bo.x, y + 0.3, bo.z}, {b.x, y + 0.3, b.z}}}, {0, 1, 0}, HUV, ST, surfaceTag("ashlar"));
    out.quad({{{ao.x, y + 0.3, ao.z}, {ao.x, y - 0.1, ao.z}, {bo.x, y - 0.1, bo.z}, {bo.x, y + 0.3, bo.z}}}, {ao.x, 0, ao.z}, HUV, shade(ST, 0.86),
             surfaceTag("ashlar"));
  }
  {  // :97 the pool water
    std::vector<P2> wr; for (const Pt& q : ring) wr.push_back({q.x, q.z});
    out.water.push_back(water::poolF(wr, y + 0.18, {0.32, 0.42, 0.4}));
  }
  for (const auto& q : std::array<std::array<double, 2>, 3>{{{-2, 1}, {1.4, -1.4}, {2.6, 1.5}}}) {
    const double x = q[0], z = q[1];
    block(out, x - 0.2, x + 0.2, z - 0.07, z + 0.07, y + 0.19, y + 0.205, hex("#d9772b"));
  }
}

}  // namespace batch1_hospitals
}  // namespace geo
