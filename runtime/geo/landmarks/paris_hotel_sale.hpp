// landmarks/paris/palaces/hotel-sale.ts — hotelSale (l'Hotel Sale, the Musee Picasso: the court front with its avant-corps and trophy).
// Line-by-line; `// hotel-sale.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace hotel_sale_ts {

// hotel-sale.ts:10-19 tunables (metres)
constexpr double EAVES = 11.4;
constexpr double RISE = 7.6;
constexpr double INSET = 3.8;
constexpr double BAY = 3.7;
constexpr double PROJ = 1.3;
constexpr double PED_RISE = 1.6;
constexpr double TROPHY = 2.4;
inline const char* STONE = "#cbbfaa";
constexpr double QUOIN = 0.16;

inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// hotel-sale.ts:23
inline double area(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i];
    const P2& q = r[(i + 1) % r.size()];
    s = s + p.x * q.z - q.x * p.z;
  }
  return s / 2;
}

// hotel-sale.ts:46 a segmental pediment: the face under an arc rising `rise` over u0..u1
inline void segPed(MeshBuilder& out, const palaces::Wall& w, double u0, double u1, double y0, double rise, double d, const Rgb& c) {
  const int n = 10;
  const P2 e0 = w.at(0, 0), e1 = w.at(1, 0);
  const double nx = -(e1.z - e0.z), nz = e1.x - e0.x;
  const double l = jsOr1(jsHypot({nx, nz}));
  const V3 N{nx / l, 0, nz / l};
  auto P = [&](double u, double y) -> V3 { const P2 q = w.at(u, d); return {q.x, y, q.z}; };
  for (int i = 0; i < n; i++) {
    const double ta = (double)i / n, tb = (double)(i + 1) / n;
    const double sa = 2 * ta - 1, sb = 2 * tb - 1;
    const double ya = y0 + rise * (1 - sa * sa), yb = y0 + rise * (1 - sb * sb);
    const double ua = u0 + (u1 - u0) * ta, ub = u0 + (u1 - u0) * tb;
    out.quad({{P(ua, y0), P(ub, y0), P(ub, yb), P(ua, ya)}}, N, UV, c, 0);
  }
}

// hotel-sale.ts:143 a dormer rising out of the cornice at u: a stone face in the wall plane with an oeil-de-boeuf, a slate hood over it
inline void dormer(MeshBuilder& out, const palaces::Wall& w, double heading, double u, const palaces::Pal& p) {
  const P2 f = w.at(u, -0.55);
  boxAlong(out, f.x, EAVES + 1.5, f.z, 0.95, 1.5, 0.55, heading, p.trim);
  const P2 h = w.at(u, -0.5);
  boxAlong(out, h.x, EAVES + 3.15, h.z, 1.1, 0.2, 0.9, heading, p.slate);
  segPed(out, w, u - 0.7, u + 0.7, EAVES + 3.0, 0.55, 0.02, p.trim);
  w.rect(u - 0.55, u - 0.35, EAVES + 0.4, EAVES + 2.9, shade(p.trim, 0.95), 0.05);
  w.rect(u + 0.35, u + 0.55, EAVES + 0.4, EAVES + 2.9, shade(p.trim, 0.95), 0.05);
  w.disc(u, EAVES + 1.6, 0.6, p.trim, 0.06);
  w.disc(u, EAVES + 1.6, 0.42, p.glass, 0.09);
}

// hotel-sale.ts:68 court
inline void court(MeshBuilder& out, const palaces::Wall& w, double heading, const palaces::Pal& p) {
  const double d = 0.2;
  const Rgb iron{0.1, 0.1, 0.1};
  w.slab(0, w.L, 0, EAVES, d, p.stone, 0.05);
  // hotel-sale.ts:72-77 rusticated quoins at both ends
  for (const int end : {0, 1}) {
    int k = 0;
    for (double y = 0.6; y < EAVES - 0.8; y += 0.95, k++) {
      const double lw = k % 2 ? 0.55 : 1.0;
      const double u0 = end ? w.L - lw : 0;
      w.rect(u0, u0 + lw, y, y + 0.85, shade(p.stone, k % 2 ? 0.93 : 1.02), d + QUOIN);
    }
  }
  // hotel-sale.ts:79-82 plinth, string course between the storeys, the cornice
  w.slab(-0.05, w.L + 0.05, 0, 0.6, d + 0.08, shade(p.stone, 0.9), 0);
  w.slab(-0.05, w.L + 0.05, 5.0, 5.3, d + 0.12, p.trim, 0);
  w.slab(-0.15, w.L + 0.15, EAVES - 0.5, EAVES, d + 0.5, p.trim, 0);
  const int n = (int)jsMax(3, jsRound(w.L / BAY));
  const double step = w.L / n;
  const double mid = (n - 1) / 2.0;
  // hotel-sale.ts:86-100
  for (int i = 0; i < n; i++) {
    const double m = step * (i + 0.5);
    const double hw = 0.7;
    w.rect(m - hw - 0.18, m + hw + 0.18, 0.8, 4.4, p.trim, d + 0.03);
    w.rect(m - hw, m + hw, 0.95, 4.3, p.glass, d + 0.06);
    w.rect(m - hw - 0.18, m + hw + 0.18, 5.9, 10.4, p.trim, d + 0.03);
    w.rect(m - hw, m + hw, 6.05, 10.3, p.glass, d + 0.06);
    w.rect(m - hw - 0.1, m + hw + 0.1, 6.05, 6.9, iron, d + 0.2);
    w.slab(m - hw - 0.3, m + hw + 0.3, 10.4, 10.65, d + 0.15, p.trim, 0);
    if (std::fabs(i - mid) > 1.1 && i % 2 == 0) dormer(out, w, heading, m, p);
  }
  // hotel-sale.ts:101-118 the avant-corps
  const double c = step * (mid + 0.5);
  const double half = step * 1.5;
  const double dd = d + PROJ;
  w.slab(c - half, c + half, 0, EAVES, dd, shade(p.stone, 1.04), 0.05);
  w.slab(c - half - 0.1, c + half + 0.1, 0, 0.6, dd + 0.08, shade(p.stone, 0.9), 0);
  w.slab(c - half - 0.1, c + half + 0.1, 5.0, 5.3, dd + 0.12, p.trim, 0);
  for (int k = -1; k <= 1; k++) {
    const double m = c + k * step;
    w.rect(m - 0.9, m + 0.9, 0.8, 4.4, p.trim, dd + 0.03);
    w.rect(m - 0.7, m + 0.7, 0.95, 4.3, k == 0 ? shade(p.dark, 1.2) : p.glass, dd + 0.06);
    w.rect(m - 0.9, m + 0.9, 5.9, 10.4, p.trim, dd + 0.03);
    w.rect(m - 0.7, m + 0.7, 6.05, 10.3, p.glass, dd + 0.06);
    w.rect(m - 0.8, m + 0.8, 6.05, 6.9, iron, dd + 0.2);
    w.slab(m - 1.0, m + 1.0, 10.4, 10.7, dd + 0.15, p.trim, 0);
  }
  for (const double s : {-1.0, 1.0}) for (const double o : {0.25, 0.9}) w.slab(c + s * (half - o) - 0.2, c + s * (half - o) + 0.2, 0.6, EAVES - 0.5, dd + 0.2, p.trim, 0);
  w.slab(c - half - 0.3, c + half + 0.3, EAVES - 0.7, EAVES + 0.3, dd + 0.45, p.trim, 0);
  segPed(out, w, c - half - 0.3, c + half + 0.3, EAVES + 0.3, PED_RISE + 0.9, dd + 0.45, shade(p.trim, 1.03));
  segPed(out, w, c - half + 0.4, c + half - 0.4, EAVES + 0.5, PED_RISE + 0.3, dd + 0.5, shade(p.stone, 0.88));
  // hotel-sale.ts:121-127 the trophy
  const P2 t = w.at(c, dd + 0.3);
  const double y = EAVES + 0.3 + PED_RISE + 0.9;
  box(out, t.x, y + 0.5, t.z, 1.8, 1.0, 0.5, p.trim, 0);
  box(out, t.x, y + 1.4, t.z, 1.1, 0.9, 0.45, shade(p.trim, 1.05), 0);
  box(out, t.x, y + TROPHY - 0.1, t.z, 0.5, 1.4, 0.4, shade(p.trim, 0.97), 0);
  for (const double s : {-1.0, 1.0}) { const P2 q = w.at(c + s * 1.1, dd + 0.3); box(out, q.x, y + 0.8, q.z, 0.35, 1.6, 0.35, shade(p.trim, 0.95), 0); }
  // hotel-sale.ts:129-130 side urns on the pediment's feet
  for (const double s : {-1.0, 1.0}) { const P2 q = w.at(c + s * (half + 0.1), dd + 0.3); box(out, q.x, EAVES + 1.1, q.z, 0.6, 1.0, 0.6, p.trim, 0); }
}

}  // namespace hotel_sale_ts

// hotel-sale.ts:28 hotelSale
inline void hotelSale(MeshBuilder& out, const Fit& fit) {
  using namespace hotel_sale_ts;
  // hotel-sale.ts:29-30
  const palaces::Pal p = palaces::palette(STONE, "#454c52");
  const Ring ring0 = fit.ring && fit.ring->size() > 2 ? *fit.ring : palaces::pts({-fit.hx, -fit.hz, fit.hx, -fit.hz, fit.hx, fit.hz, -fit.hx, fit.hz});
  Ring outer = area(ring0) > 0 ? ring0 : Ring(ring0.rbegin(), ring0.rend());
  // hotel-sale.ts:32-33
  std::vector<Ring> rings{outer};
  if (fit.holes) for (const Ring& h : *fit.holes) rings.push_back(area(h) < 0 ? h : Ring(h.rbegin(), h.rend()));
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = BAY;
  eo.win = 1.35;
  eo.rise = RISE;
  eo.inset = INSET;
  eo.dormers = false;
  eo.storeys = {{0.5, 3.4}, {5.6, 4.4}};
  palaces::extrude(out, rings, p, eo);
  // hotel-sale.ts:36
  std::vector<EdgeAt> all;
  for (size_t i = 0; i < outer.size(); i++) all.push_back(edgeAt(outer, (int)i));
  // hotel-sale.ts:38-50 dormers up the slate on every long wall
  for (const EdgeAt& e : all) {
    if (e.L < 6) continue;
    const int nb = (int)jsMax(1, jsRound((e.L - 1.2) / BAY));
    const double stp = (e.L - 1.2) / nb;
    for (int j = 0; j < nb; j += 2) {
      const double u = 0.6 + stp * (j + 0.5);
      const double k = 0.4;
      const double x = e.a.x + e.tx * u - e.nx * INSET * k, z = e.a.z + e.tz * u - e.nz * INSET * k;
      const double y = EAVES + RISE * k;
      boxAlong(out, x, y + 1.0, z, 0.7, 1.0, 0.55, e.heading, p.trim);
      boxAlong(out, x + e.nx * 0.58, y + 1.0, z + e.nz * 0.58, 0.45, 0.7, 0.02, e.heading, p.glass);
      boxAlong(out, x - e.nx * 0.1, y + 2.15, z - e.nz * 0.1, 0.85, 0.15, 0.8, e.heading, p.slate);
    }
  }
  // hotel-sale.ts:51-67 the court front and the garden front
  for (const int sgn : {-1, 1}) {
    struct FE { const EdgeAt* e; int i; };
    std::vector<FE> fe;
    for (size_t i = 0; i < all.size(); i++) if (all[i].nz * sgn > 0.9 && all[i].L > 1.2) fe.push_back({&all[i], (int)i});
    std::vector<std::vector<FE>> runs;
    for (const FE& f : fe) {
      if (!runs.empty() && f.i - runs.back().back().i <= 4) runs.back().push_back(f); else runs.push_back({f});
    }
    if (runs.empty()) continue;
    auto score = [&](const std::vector<FE>& r) { double t = 0; for (const FE& x : r) t = t + x.e->L * (x.e->nz * sgn > 0.99 ? 3 : 1); return t; };
    std::vector<std::vector<FE>> sorted = runs;
    std::stable_sort(sorted.begin(), sorted.end(), [&](const std::vector<FE>& a, const std::vector<FE>& b) { return score(b) - score(a) < 0; });
    const auto& run = sorted[0];
    const P2 A = run.front().e->a;
    const P2 B = run.back().e->b;
    const palaces::Wall w = palaces::wallOn(out, A, B);
    court(out, w, edgeAt(Ring{A, B}, 0).heading, p);
  }
}

}  // namespace geo
