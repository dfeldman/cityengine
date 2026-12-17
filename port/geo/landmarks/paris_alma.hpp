// landmarks/paris/palaces/alma.ts — palaisAlma, russianCentreBlock and the exported helper insetRing. Line-by-line; `// alma.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {
namespace alma_ts {

using enframe::EN;
using enframe::Frame;
using P2e = EN;  // alma.ts: P2 = [east, north]

// alma.ts:21
inline const double STUCCO = surfaceTag("stucco");

// alma.ts:24-37 colours
inline const Rgb RENDER = hex("#cbc6bb");
inline const Rgb PIER = hex("#c9b893");
inline const Rgb BRICK = hex("#a65a3e");
inline const Rgb SHUTTER = hex("#ecebe6");
inline const Rgb GLASS = hex("#2b3236");
inline const Rgb IRON = hex("#1d1f21");
inline const Rgb ZINC = hex("#6a737b");
inline const Rgb ZINC_TOP = hex("#7a838a");
inline const Rgb STONE = hex("#e3d9c3");
inline const Rgb STONE_TRIM = hex("#d4c8ad");
inline const Rgb SLATE = hex("#4a525c");
inline const Rgb CHIMNEY = hex("#b0604a");
inline const Rgb PAVING = hex("#857f75");
inline const Rgb DOOR = hex("#6d7180");

// alma.ts:40 relation 1084225's outer ring (the registration ring)
inline const std::vector<EN> RING = {{-115.3, 39.0}, {-111.4, 27.4}, {-95.8, -17.0}, {-62.7, -10.1}, {-59.5, -25.5}, {-90.5, -31.8}, {-87.0, -42.0}, {-27.0, -29.5},
  {-20.7, -60.9}, {-18.5, -70.9}, {-8.9, -68.3}, {0.4, -65.8}, {-7.2, -28.5}, {-7.8, -25.3}, {19.1, -19.9}, {22.6, -19.2}, {17.4, 6.7}, {23.9, 8.1},
  {11.6, 68.5}, {-0.8, 66.7}, {-11.6, 64.5}, {1.0, 3.0}, {1.6, -1.3}, {1.4, -4.2}, {0.2, -8.3}, {-2.1, -11.6}, {-5.6, -14.3}, {-9.7, -15.8},
  {-14.2, -16.8}, {-15.1, -13.2}, {-24.9, -15.2}, {-24.1, -18.8}, {-28.9, -19.8}, {-36.7, -19.2}, {-41.0, -16.7}, {-43.8, -13.4}, {-45.3, -10.0},
  {-45.8, -6.7}, {-58.0, 55.0}, {-61.6, 54.3}, {-76.9, 51.2}, {-81.2, 50.3}, {-93.1, 46.0}, {-102.2, 43.2}, {-111.0, 40.6}};
// alma.ts:48 the annex ranges: the ring without the riding hall's spur
inline std::vector<EN> annexRing() {
  std::vector<EN> r;
  for (const EN& p : RING) if (!(p[1] < -29 && p[0] > -28 && p[0] < 1)) r.push_back(p);
  return r;
}
// alma.ts:50 the courts OSM cuts out of it
inline const std::vector<std::vector<EN>> COURTS = {
  {{-104.9, 31.2}, {-78.9, 39.2}, {-71.0, -1.1}, {-92.4, -5.5}},
  {{-50.8, -15.3}, {-48.5, -18.7}, {-44.5, -22.7}, {-42.4, -24.2}, {-42.7, -26.2}, {-48.3, -27.3}},
  {{2.7, -17.0}, {5.3, -13.8}, {6.7, -11.2}, {8.0, -7.8}, {8.7, -3.9}, {11.0, -15.3}},
};
// alma.ts:56 the riding hall (Vide du Manege)
inline const std::vector<EN> MANEGE = {{-27.0, -29.5}, {-7.2, -28.5}, {0.4, -65.8}, {-18.5, -70.9}};
// alma.ts:58 way 69045411, the old palace front on the quai: SW, SE, NE, NW
inline const std::vector<EN> FRONT = {{-50.0, 42.2}, {-14.0, 49.2}, {-16.9, 65.1}, {-53.4, 57.7}};
// alma.ts:60 the Cour d'honneur's floor
inline const std::vector<EN> COURT = {{-45.8, -6.7}, {-58.0, 55.0}, {-50.0, 42.2}, {-14.0, 49.2}, {-11.6, 64.5}, {1.0, 3.0}, {-9.7, -15.8}, {-28.9, -19.8}};

// alma.ts:62
inline std::vector<EN> ccw(const std::vector<EN>& r) {
  double A = 0;
  for (size_t i = 0; i < r.size(); i++) { const EN& p = r[i]; const EN& q = r[(i + 1) % r.size()]; A += p[0] * q[1] - q[0] * p[1]; }
  return A < 0 ? std::vector<EN>(r.rbegin(), r.rend()) : r;
}
// alma.ts:84
inline EN norm(const EN& v) {
  double l = jsHypot({v[0], v[1]});
  if (l == 0 || std::isnan(l)) l = 1;
  return {v[0] / l, v[1] / l};
}
// alma.ts:68 export function insetRing: a closed ring moved `d` to the left of travel, mitres clamped
inline std::vector<EN> insetRing(const std::vector<EN>& r, double d) {
  const size_t n = r.size();
  std::vector<EN> out;
  for (size_t i = 0; i < n; i++) {
    const EN& p = r[i];
    const EN& a = r[(i + n - 1) % n];
    const EN& b = r[(i + 1) % n];
    const EN t0 = norm({p[0] - a[0], p[1] - a[1]}), t1 = norm({b[0] - p[0], b[1] - p[1]});
    const EN l0 = {-t0[1], t0[0]}, l1 = {-t1[1], t1[0]};
    const EN m = norm({l0[0] + l1[0], l0[1] + l1[1]});
    const double k = jsMin(3, 1 / jsMax(0.2, m[0] * l1[0] + m[1] * l1[1]));
    out.push_back({p[0] + m[0] * d * k, p[1] + m[1] * d * k});
  }
  return out;
}

// alma.ts:86
struct Ctx { MeshBuilder& out; Frame F; };

// alma.ts:90 a planar polygon in east/north/height, normal toward `hint`, with a surface tag
inline void poly(Ctx& c, const std::vector<V3>& pts, const Rgb& col, const V3& hint, double tag = FIXED) {
  auto P = [&](const V3& v) -> V3 { return c.F.p(v[0], v[1], v[2]); };
  const V3 n = c.F.n(hint);
  double l = jsHypot({n[0], n[1], n[2]});
  if (l == 0 || std::isnan(l)) l = 1;
  const V3 nn = {n[0] / l, n[1] / l, n[2] / l};
  const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  if (pts.size() == 4) { c.out.quad({{P(pts[0]), P(pts[1]), P(pts[2]), P(pts[3])}}, nn, uv, col, tag); return; }
  for (size_t i = 1; i + 1 < pts.size(); i++) c.out.quad({{P(pts[0]), P(pts[i]), P(pts[i + 1]), P(pts[i + 1])}}, nn, uv, col, tag);
}

// alma.ts:102 one wall edge a->b (outward to the right) and the means of drawing on it
struct Edge {
  Ctx* c;
  double L;
  EN t, o;
  V3 hint;
  V3 at(double u, double h, double d) const { return {a[0] + t[0] * u + o[0] * d, a[1] + t[1] * u + o[1] * d, h}; }
  EN a;
  void rect(double u0, double u1, double h0, double h1, double d, const Rgb& col, double tag = FIXED) const {
    poly(*c, {at(u0, h0, d), at(u1, h0, d), at(u1, h1, d), at(u0, h1, d)}, col, hint, tag);
  }
  // alma.ts:112 a block standing proud: front and its two cheeks and a top
  void proud(double u0, double u1, double h0, double h1, double d0, double d1, const Rgb& col, double tag = FIXED) const {
    rect(u0, u1, h0, h1, d1, col, tag);
    poly(*c, {at(u0, h0, d0), at(u0, h0, d1), at(u0, h1, d1), at(u0, h1, d0)}, col, {-t[0], -t[1], 0}, tag);
    poly(*c, {at(u1, h0, d1), at(u1, h0, d0), at(u1, h1, d0), at(u1, h1, d1)}, col, {t[0], t[1], 0}, tag);
    poly(*c, {at(u0, h1, d0), at(u0, h1, d1), at(u1, h1, d1), at(u1, h1, d0)}, col, {0, 0, 1}, tag);
  }
  // alma.ts:120 a round-headed opening: jambs to `spring`, a half-round over, `d` out
  void arch(double u, double h0, double w, double spring, double d, const Rgb& col, const Rgb* ring = nullptr, double rw = 0.35) const {
    rect(u - w / 2, u + w / 2, h0, spring, d, col);
    const int N = 8;
    const double r = w / 2;
    std::vector<V3> pts = {at(u, spring, d)};
    for (int i = 0; i <= N; i++) { const double q = M_PI * (i / (double)N); pts.push_back(at(u + r * jsCos(q), spring + r * jsSin(q), d)); }
    for (size_t i = 1; i + 1 < pts.size(); i++) poly(*c, {pts[0], pts[i], pts[i + 1], pts[i + 1]}, col, hint);
    if (!ring) return;
    for (int i = 0; i < N; i++) {
      const double q0 = M_PI * (i / (double)N), q1 = M_PI * ((i + 1) / (double)N);
      poly(*c, {at(u + r * jsCos(q0), spring + r * jsSin(q0), d - 0.02), at(u + (r + rw) * jsCos(q0), spring + (r + rw) * jsSin(q0), d - 0.02),
        at(u + (r + rw) * jsCos(q1), spring + (r + rw) * jsSin(q1), d - 0.02), at(u + r * jsCos(q1), spring + r * jsSin(q1), d - 0.02)}, *ring, hint);
    }
  }
};
inline Edge edge(Ctx& c, const EN& a, const EN& b) {
  const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
  const EN t = {(b[0] - a[0]) / L, (b[1] - a[1]) / L};
  const EN o = {t[1], -t[0]};
  Edge e;
  e.c = &c; e.L = L; e.t = t; e.o = o; e.a = a; e.hint = {o[0], o[1], 0};
  return e;
}

// alma.ts:262
inline Rgb shadeOf(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }

// alma.ts:150 walls, a cornice and a low hipped zinc roof over rings (outer first, then courts), heights over the ground
inline void ranges(Ctx& c, const std::vector<EN>& outer, const std::vector<std::vector<EN>>& courts, double eaves, double rise, double inset,
                   const Rgb& wall, double wallTag, const Rgb& roof, const Rgb& top) {
  std::vector<std::vector<EN>> rings = {ccw(outer)};
  for (const auto& r : courts) { std::vector<EN> q = ccw(r); rings.push_back(std::vector<EN>(q.rbegin(), q.rend())); }
  std::vector<std::vector<EN>> inner;
  for (const auto& r : rings) inner.push_back(insetRing(r, inset));
  for (size_t k = 0; k < rings.size(); k++) {
    const auto& r = rings[k];
    for (size_t i = 0; i < r.size(); i++) {
      const EN& a = r[i];
      const EN& b = r[(i + 1) % r.size()];
      const Edge e = edge(c, a, b);
      if (e.L < 0.05) continue;
      e.rect(0, e.L, 0, eaves, 0, wall, wallTag);
      e.proud(-0.1, e.L + 0.1, eaves - 0.55, eaves, 0, 0.35, STONE_TRIM);
      const EN& ia = inner[k][i];
      const EN& ib = inner[k][(i + 1) % r.size()];
      poly(c, {{a[0], a[1], eaves}, {b[0], b[1], eaves}, {ib[0], ib[1], eaves + rise}, {ia[0], ia[1], eaves + rise}}, roof, {e.o[0], e.o[1], inset / rise});
    }
  }
  std::vector<Ring> rr;
  for (const auto& r : inner) { Ring q; for (const EN& en : r) q.push_back(c.F.xz(en[0], en[1])); rr.push_back(q); }
  capPolygonWithHoles(c.out, rr, c.F.y0 + eaves + rise, top, FIXED);
}

// alma.ts:177 the annex front: rendered walls between banded stone piers and quoined corners
inline void annexFront(Ctx& c, const EN& a, const EN& b, int seed) {
  const Edge e = edge(c, a, b);
  if (e.L < 3) return;
  const double bay = 3.6;
  const double nb = jsMax(1, jsRound((e.L - 1.6) / bay));
  const double step = (e.L - 1.6) / nb;
  // alma.ts:183 quoins at both ends: alternating long and short blocks
  for (const auto& us : std::array<std::array<double, 2>, 2>{{{0, 1}, {e.L, -1}}}) {
    const double u0 = us[0], s = us[1];
    int i = 0;
    for (double h = 0.3; h < 12.4; h += 0.62, i++) {
      const double w = i % 2 ? 0.55 : 0.9;
      e.proud(s > 0 ? u0 : u0 - w, s > 0 ? u0 + w : u0, h, h + 0.52, 0, 0.06, PIER);
    }
  }
  // alma.ts:190 the string courses at the floors
  e.rect(0, e.L, 4.55, 4.9, 0.07, PIER);
  e.rect(0, e.L, 8.45, 8.75, 0.07, PIER);
  e.rect(0, e.L, 0, 0.6, 0.05, shadeOf(RENDER, 0.92), STUCCO);
  for (int j = 0; j < (int)nb; j++) {
    const double u = 0.8 + step * (j + 0.5);
    // alma.ts:195 a banded pier every third bay
    if (j % 3 == 0 && j > 0) {
      const double pu = 0.8 + step * j;
      for (double h = 0.6; h < 12.2; h += 0.55) e.proud(pu - 0.45, pu + 0.45, h, h + 0.45, 0, 0.1, PIER);
    }
    // alma.ts:200 ground floor: an arched window or, now and then, a door
    if ((j + seed) % 7 == 3 && step > 2.4) {
      e.proud(u - 0.95, u + 0.95, 0, 3.3, 0, 0.08, PIER);
      e.rect(u - 0.7, u + 0.7, 0, 3.0, 0.1, DOOR);
    } else if (step > 2.2) {
      const double w = jsMin(1.8, step - 1.0);
      e.arch(u, 0.9, w, 2.9, 0.08, GLASS, &BRICK, 0.32);
      e.rect(u - w / 2 - 0.1, u + w / 2 + 0.1, 0.78, 0.9, 0.11, PIER);
      for (int k = 1; k < 4; k++) e.rect(u - w / 2, u + w / 2, 0.9 + k * 0.62, 0.9 + k * 0.62 + 0.05, 0.1, IRON);
    }
    // alma.ts:210 the upper storeys
    struct Up { double y, h; bool balc; };
    for (const Up& up : {Up{5.4, 2.2, true}, Up{9.2, 1.9, false}}) {
      const double y = up.y, h = up.h;
      const double w = 1.1;
      e.rect(u - w / 2, u + w / 2, y, y + h, 0.08, GLASS);
      e.rect(u - w / 2 - 0.12, u + w / 2 + 0.12, y + h, y + h + 0.3, 0.09, BRICK);
      e.rect(u - w / 2 - 0.15, u + w / 2 + 0.15, y - 0.14, y, 0.12, PIER);
      for (double s : {-1.0, 1.0}) {
        const double u0 = u + s * (w / 2 + 0.05), u1 = u + s * (w / 2 + 0.6);
        e.rect(jsMin(u0, u1), jsMax(u0, u1), y - 0.05, y + h + 0.05, 0.14, SHUTTER, STUCCO);
      }
      if (up.balc) { e.rect(u - w / 2, u + w / 2, y + 0.3, y + 0.38, 0.17, IRON); e.rect(u - w / 2, u + w / 2, y + 0.8, y + 0.88, 0.17, IRON); }
    }
  }
}

// alma.ts:264 the palace front: pale ashlar, rusticated ground floor; nine bays, the middle three brought forward under a pediment
inline void palaceFront(Ctx& c, const EN& a, const EN& b, bool gate) {
  const Edge e = edge(c, a, b);
  const int nb = 9;
  const double step = (e.L - 1.4) / nb;
  const double mid = e.L / 2;
  // alma.ts:270 rustication on the ground floor
  for (double h = 0.5; h < 4.6; h += 0.55) e.rect(0, e.L, h, h + 0.06, 0.04, STONE_TRIM);
  e.proud(0, e.L, 4.6, 5.05, 0, 0.25, STONE_TRIM);
  e.proud(0, e.L, 8.9, 9.2, 0, 0.15, STONE_TRIM);
  // alma.ts:274 the avant-corps
  const double c0 = mid - 1.5 * step - 0.3, c1 = mid + 1.5 * step + 0.3;
  e.proud(c0, c1, 0, 13.5, 0, 0.6, STONE);
  // alma.ts:277 corner chains
  for (double u : {0.35, e.L - 0.35, c0 + 0.35, c1 - 0.35}) for (double h = 0.4; h < 13; h += 0.9) e.proud(u - 0.35, u + 0.35, h, h + 0.6, 0.6 * (double)(u > c0 && u < c1), 0.6 * (double)(u > c0 && u < c1) + 0.06, STONE_TRIM);
  for (int j = 0; j < nb; j++) {
    const double u = 0.7 + step * (j + 0.5);
    const double d = u > c0 && u < c1 ? 0.6 : 0;
    if (gate && j == 4) {
      e.arch(u, 0, 3.8, 4.6, d + 0.05, IRON, &STONE_TRIM, 0.45);
    } else {
      e.arch(u, 0.7, 1.3, 3.4, d + 0.05, GLASS);
    }
    e.rect(u - 0.7, u + 0.7, 5.6, 8.4, d + 0.05, GLASS);
    e.rect(u - 0.85, u + 0.85, 8.4, 8.75, d + 0.1, STONE_TRIM);
    e.rect(u - 0.7, u + 0.7, 5.6, 5.7, d + 0.12, IRON);
    e.rect(u - 0.7, u + 0.7, 6.2, 6.27, d + 0.12, IRON);
    e.rect(u - 0.55, u + 0.55, 9.8, 11.8, d + 0.05, GLASS);
    e.rect(u - 0.7, u + 0.7, 9.65, 9.8, d + 0.1, STONE_TRIM);
  }
  // alma.ts:293 the entablature, the pediment over the avant-corps
  e.proud(c0 - 0.1, c1 + 0.1, 12.6, 13.5, 0.6, 0.8, STONE_TRIM);
  const double ph = 2.7;
  poly(c, {e.at(c0, 13.5, 0.8), e.at(c1, 13.5, 0.8), e.at(mid, 13.5 + ph, 0.8), e.at(mid, 13.5 + ph, 0.8)}, STONE, e.hint);
  poly(c, {e.at(c0 + 0.9, 13.75, 0.85), e.at(c1 - 0.9, 13.75, 0.85), e.at(mid, 13.5 + ph - 0.45, 0.85), e.at(mid, 13.5 + ph - 0.45, 0.85)}, STONE_TRIM, e.hint);
  // alma.ts:297 the roof over the pediment's back
  poly(c, {e.at(c0, 13.5, 0.8), e.at(mid, 13.5 + ph, 0.8), e.at(mid, 13.5 + ph, -4), e.at(c0, 13.5, -4)}, SLATE, {-e.t[0], -e.t[1], 1});
  poly(c, {e.at(c1, 13.5, 0.8), e.at(c1, 13.5, -4), e.at(mid, 13.5 + ph, -4), e.at(mid, 13.5 + ph, 0.8)}, SLATE, {e.t[0], e.t[1], 1});
  // alma.ts:300 the balustrade along the wings
  for (const auto& uu : std::array<std::array<double, 2>, 2>{{{0, c0}, {c1, e.L}}}) {
    const double u0 = uu[0], u1 = uu[1];
    e.proud(u0, u1, 13.5, 13.62, 0, 0.3, STONE_TRIM);
    for (double u = u0 + 0.25; u < u1 - 0.1; u += 0.32) e.proud(u - 0.07, u + 0.07, 13.62, 14.3, 0.08, 0.22, STONE_TRIM);
    e.proud(u0, u1, 14.3, 14.45, 0, 0.3, STONE_TRIM);
  }
  // alma.ts:306 dormers in the mansard, one over each wing bay
  for (int j = 0; j < nb; j++) {
    const double u = 0.7 + step * (j + 0.5);
    if (u > c0 && u < c1) continue;
    e.proud(u - 0.6, u + 0.6, 14.4, 16.2, -1.6, -0.9, STONE_TRIM);
    e.rect(u - 0.38, u + 0.38, 14.6, 15.8, -0.86, GLASS);
  }
}

}  // namespace alma_ts

// alma.ts:68 export function insetRing
inline std::vector<enframe::EN> insetRing(const std::vector<enframe::EN>& r, double d) { return alma_ts::insetRing(r, d); }

// alma.ts:313 export function palaisAlma(out, fit)
inline void palaisAlma(MeshBuilder& out, const Fit& fit) {
  using namespace alma_ts;
  Ctx c{out, enframe::registerRing(RING, fit)};  // alma.ts:314-315
  enframe::Tools T = enframe::tools(out, c.F);  // alma.ts:316
  // alma.ts:318 the annexes: the U round the court, the west block round the Cour de la Poste
  const std::vector<EN> ANNEX = annexRing();
  ranges(c, ANNEX, COURTS, 13, 2.2, 3.0, RENDER, STUCCO, ZINC, ZINC_TOP);
  std::vector<std::vector<EN>> rings = {ccw(ANNEX)};
  for (const auto& r : COURTS) { std::vector<EN> q = ccw(r); rings.push_back(std::vector<EN>(q.rbegin(), q.rend())); }
  for (size_t k = 0; k < rings.size(); k++) for (size_t i = 0; i < rings[k].size(); i++) annexFront(c, rings[k][i], rings[k][(i + 1) % rings[k].size()], (int)i + (int)k * 5);
  // alma.ts:322 the old palace front on the quai
  const std::vector<EN> fr = ccw(FRONT);
  ranges(c, fr, {}, 13.5, 4.6, 2.6, STONE, FIXED, SLATE, shadeOf(SLATE, 0.9));
  // alma.ts:325 quai face: NE->NW ; court face: SW->SE
  palaceFront(c, FRONT[2], FRONT[3], true);
  palaceFront(c, FRONT[0], FRONT[1], true);
  // alma.ts:328 the ends: windows only
  for (const auto& ab : std::array<std::array<EN, 2>, 2>{{{FRONT[1], FRONT[2]}, {FRONT[3], FRONT[0]}}}) {
    const Edge e = edge(c, ab[0], ab[1]);
    for (int j = 0; j < 3; j++) {
      const double u = e.L * (j + 0.5) / 3;
      e.arch(u, 0.7, 1.3, 3.4, 0.05, GLASS);
      e.rect(u - 0.7, u + 0.7, 5.6, 8.4, 0.05, GLASS);
      e.rect(u - 0.55, u + 0.55, 9.8, 11.8, 0.05, GLASS);
    }
  }
  // alma.ts:337 chimneys on the mansard's ridge line, and the flag over the centre
  const EN along = norm({FRONT[3][0] - FRONT[2][0], FRONT[3][1] - FRONT[2][1]});
  const EN mid = {(FRONT[0][0] + FRONT[1][0] + FRONT[2][0] + FRONT[3][0]) / 4, (FRONT[0][1] + FRONT[1][1] + FRONT[2][1] + FRONT[3][1]) / 4};
  const EN across = {-along[1], along[0]};
  for (double s : {-15.0, -9.0, 9.0, 15.0}) for (double q : {-3.6, 3.6}) {
    const EN p = {mid[0] + along[0] * s + across[0] * q, mid[1] + along[1] * s + across[1] * q};
    auto sq = [&](double dx, double dz) -> EN { return {p[0] + along[0] * dx + across[0] * dz, p[1] + along[1] * dx + across[1] * dz}; };
    T.prism({sq(-0.7, -0.4), sq(0.7, -0.4), sq(0.7, 0.4), sq(-0.7, 0.4)}, 15, 20.2, CHIMNEY);
    T.prism({sq(-0.8, -0.5), sq(0.8, -0.5), sq(0.8, 0.5), sq(-0.8, 0.5)}, 20.2, 20.5, STONE_TRIM);
  }
  const EN fp = {mid[0] + across[0] * 3, mid[1] + across[1] * 3};
  T.beam({fp[0], fp[1], 18}, {fp[0], fp[1], 24}, 0.06, IRON);
  const std::array<std::pair<Rgb, int>, 3> flag = {{{hex("#1f3f8f"), 0}, {hex("#f2f2f2"), 1}, {hex("#d42a32"), 2}}};
  for (const auto& ck : flag) {
    const Rgb& col = ck.first;
    const int k = ck.second;
    const EN p0 = {fp[0] + along[0] * 0.6 * k, fp[1] + along[1] * 0.6 * k};
    const EN p1 = {fp[0] + along[0] * 0.6 * (k + 1), fp[1] + along[1] * 0.6 * (k + 1)};
    poly(c, {{p0[0], p0[1], 22.6}, {p1[0], p1[1], 22.6}, {p1[0], p1[1], 23.9}, {p0[0], p0[1], 23.9}}, col, {across[0], across[1], 0});
    poly(c, {{p1[0], p1[1], 22.6}, {p0[0], p0[1], 22.6}, {p0[0], p0[1], 23.9}, {p1[0], p1[1], 23.9}}, col, {-across[0], -across[1], 0});
  }
  // alma.ts:356 the riding hall: a long rendered hall of tall arched windows under a pitched zinc roof
  const std::vector<EN> m = ccw(MANEGE);
  for (size_t i = 0; i < m.size(); i++) {
    const Edge e = edge(c, m[i], m[(i + 1) % m.size()]);
    e.rect(0, e.L, 0, 12, 0, RENDER, STUCCO);
    e.proud(-0.1, e.L + 0.1, 11.5, 12, 0, 0.35, STONE_TRIM);
    const double nb = jsMax(1, jsRound(e.L / 5));
    for (int j = 0; j < (int)nb; j++) {
      const double u = e.L * (j + 0.5) / nb;
      e.arch(u, 1.2, 2.4, 7.8, 0.07, GLASS, &BRICK, 0.4);
      if (j > 0) { const double pu = e.L * j / nb; for (double h = 0.4; h < 11.4; h += 0.55) e.proud(pu - 0.4, pu + 0.4, h, h + 0.45, 0, 0.09, PIER); }
    }
  }
  const EN &A = MANEGE[0], &B = MANEGE[1], &C = MANEGE[2], &D = MANEGE[3];
  const EN r0 = {(A[0] + B[0]) / 2, (A[1] + B[1]) / 2}, r1 = {(C[0] + D[0]) / 2, (C[1] + D[1]) / 2};
  const double RIDGE = 19;
  poly(c, {{B[0], B[1], 12}, {C[0], C[1], 12}, {r1[0], r1[1], RIDGE}, {r0[0], r0[1], RIDGE}}, ZINC, {1, -0.2, 1});
  poly(c, {{D[0], D[1], 12}, {A[0], A[1], 12}, {r0[0], r0[1], RIDGE}, {r1[0], r1[1], RIDGE}}, ZINC, {-1, 0.2, 1});
  poly(c, {{A[0], A[1], 12}, {B[0], B[1], 12}, {r0[0], r0[1], RIDGE}, {r0[0], r0[1], RIDGE}}, RENDER, {0, 1, 0}, STUCCO);
  poly(c, {{C[0], C[1], 12}, {D[0], D[1], 12}, {r1[0], r1[1], RIDGE}, {r1[0], r1[1], RIDGE}}, RENDER, {0, -1, 0}, STUCCO);
  // alma.ts:373 the glazed lantern down the ridge
  auto lerp = [](const EN& p, const EN& q, double t) -> EN { return {p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t}; };
  for (double s : {-1.0, 1.0}) {
    const EN q0 = lerp(r0, s > 0 ? B : A, 0.18), q1 = lerp(r1, s > 0 ? C : D, 0.18);
    poly(c, {{r0[0], r0[1], RIDGE + 0.05}, {r1[0], r1[1], RIDGE + 0.05}, {q1[0], q1[1], RIDGE - 1.2}, {q0[0], q0[1], RIDGE - 1.2}}, GLASS, {s, -0.2 * s, 1});
  }
  // alma.ts:378 the Cour d'honneur's paving
  T.cap(COURT, 0.04, PAVING);
}

// alma.ts:388 export function russianCentreBlock(out, fit)
inline void russianCentreBlock(MeshBuilder& out, const Fit& fit) {
  using namespace alma_ts;
  Ring ring;
  if (fit.ring && fit.ring->size() >= 3) ring = *fit.ring;
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const double H = fit.height > 0 ? fit.height : 15;
  const double floors = jsMax(2, jsRound(H / 3.6));
  const double fh = H / floors;
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= ring.size(); cz /= ring.size();
  const Rgb WHITE = hex("#efede6"), GLASSB = hex("#3a4448"), ROOF = hex("#6e8a4c"), MULLION = hex("#d9d8d2");
  const double tagW = surfaceTag("stucco");
  const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i];
    const P2& b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
    if (nx * (mx - cx) + nz * (mz - cz) < 0) { nx = -nx; nz = -nz; }
    auto P = [&](const P2& p, double y, double d) -> V3 { return {p.x + nx * d, y, p.z + nz * d}; };
    auto q = [&](double y0, double y1, double d, const Rgb& col, double tag = FIXED) {
      out.quad({{P(a, y0, d), P(b, y0, d), P(b, y1, d), P(a, y1, d)}}, V3{nx, 0, nz}, uv, col, tag);
    };
    for (int f = 0; f < (int)floors; f++) {
      const double y = f * fh;
      const double band = f == 0 ? 1.2 : 1.0;
      q(y, y + band, 0, WHITE, tagW);
      out.quad({{P(a, y + band, 0), P(b, y + band, 0), P(b, y + band, -0.6), P(a, y + band, -0.6)}}, V3{0, -1, 0}, uv, shadeOf(WHITE, 0.8), tagW);
      q(y + band, y + fh, -0.6, GLASSB);
      out.quad({{P(a, y + fh, -0.6), P(b, y + fh, -0.6), P(b, y + fh, 0), P(a, y + fh, 0)}}, V3{0, 1, 0}, uv, WHITE, tagW);
      // alma.ts:424 slim mullions across the glass
      const double n = jsMax(1, jsRound(L / 1.6));
      for (int k = 1; k < (int)n; k++) {
        const double t = k / n;
        const double px = a.x + (b.x - a.x) * t, pz = a.z + (b.z - a.z) * t;
        const double tx = (b.x - a.x) / L * 0.05, tz = (b.z - a.z) / L * 0.05;
        out.quad({{V3{px - tx + nx * -0.55, y + band, pz - tz + nz * -0.55}, V3{px + tx + nx * -0.55, y + band, pz + tz + nz * -0.55},
          V3{px + tx + nx * -0.55, y + fh, pz + tz + nz * -0.55}, V3{px - tx + nx * -0.55, y + fh, pz - tz + nz * -0.55}}}, V3{nx, 0, nz}, uv, MULLION, tagW);
      }
    }
    // alma.ts:432 the parapet
    q(H, H + 0.9, 0, WHITE, tagW);
    q(H, H + 0.9, -0.3, WHITE, tagW);
    out.quad({{P(a, H + 0.9, 0), P(b, H + 0.9, 0), P(b, H + 0.9, -0.3), P(a, H + 0.9, -0.3)}}, V3{0, 1, 0}, uv, WHITE, tagW);
  }
  capPolygonWithHoles(out, {ring}, H + 0.35, ROOF, surfaceTag("foliage"));
}

}  // namespace geo
