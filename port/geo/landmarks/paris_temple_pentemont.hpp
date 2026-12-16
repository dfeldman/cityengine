// landmarks/paris/protestant.ts — Temple de Pentemont (Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace temple_pentemont_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:685 the OSM plan (no shift)
const std::vector<EN> PM_RING = {{8.6, 18.9}, {8.2, 18.8}, {7.7, 18.7}, {7.3, 18.4}, {7, 18.1}, {6.6, 17.6}, {1.8, 10}, {-3.9, 13.8}, {-15.4, -4.5}, {-17.4, -7.7}, {-13.1, -10.4},
  {-2.2, -17.2}, {3.8, -20}, {9.5, -11.3}, {17, 0.4}, {11.2, 4.1}, {16, 11.6}, {16.3, 12.3}, {16.4, 13.4}, {16.1, 14.6}, {15.7, 15.1}, {9.9, 18.7}, {9, 19}};
const EN PM_FA = {3.8, -20}, PM_FB = {-17.4, -7.7};      // the front plane, east to west (outward = SSW)
const Rgb PM_STONE = {0.74, 0.67, 0.52};
const Rgb PM_SLATE = {0.28, 0.30, 0.34};
const Rgb PM_DOOR = {0.12, 0.17, 0.15};
const Rgb PM_IRON = {0.07, 0.07, 0.08};
constexpr double PM_EAVE = 11.5;          // front cornice height
constexpr double PM_PED = 2.6;            // pediment rise
constexpr double PM_BLOCK_D = 25.0;       // depth of the main block behind the front
constexpr double PM_ATTIC_H = 4.6;        // curved attic above the cornice
constexpr double PM_ATTIC_U0 = 0.2;       // attic span as fractions of the front width
constexpr double PM_ATTIC_U1 = 0.8;
constexpr double PM_ATTIC_ARC = 0.45;     // height of the attic's curved top as a fraction of its half-width
constexpr double PM_ATTIC_D = 6.0;        // attic depth behind the front
constexpr double PM_DOOR_W = 2.3;
constexpr double PM_DOOR_H = 5.0;
constexpr double PM_COL_DX = 2.1;         // portal column offset from the axis
constexpr double PM_COL_R = 0.42;
constexpr double PM_COL_H = 6.4;
constexpr double PM_COL_D = 0.9;          // column projection
constexpr double PM_SIDE_DX = 7.4;        // side door offset from the axis
constexpr double PM_SIDE_W = 1.5;
constexpr double PM_SIDE_H = 3.6;
constexpr double PM_OCULUS_R = 0.8;
constexpr double PM_OCULUS_Y = 8.6;
constexpr double PM_COURSE = 1.1;         // ashlar joint spacing on the front
constexpr double PM_DRUM_R = 6.2;
constexpr double PM_DRUM_Y0 = 12.5;       // drum base (inside the main roof)
constexpr double PM_DRUM_Y1 = 16.5;
constexpr double PM_DOME_H = 4.6;
constexpr double PM_DOME_V = 12.0;        // dome axis distance behind the front
constexpr double PM_LANT_H = 2.6;
constexpr double PM_WIN_PITCH = 5.2;
constexpr double PM_WIN_W = 1.5;
constexpr double PM_WIN_H = 4.6;
constexpr double PM_WIN_Y = 2.4;

}  // namespace temple_pentemont_ts

// protestant.ts:722 templePentemont
inline void templePentemont(MeshBuilder& out, const Fit& fit) {
  using namespace temple_pentemont_ts;
  const enframe::Frame F = enframe::registerRing(PM_RING, fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb stone = PM_STONE, slate = PM_SLATE;
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0) {
    T.prism(ring, lo, hi, side, top, mottle);
  };
  const double L = jsHypot({PM_FB[0] - PM_FA[0], PM_FB[1] - PM_FA[1]});
  const EN fu = {(PM_FB[0] - PM_FA[0]) / L, (PM_FB[1] - PM_FA[1]) / L}, fn = {-fu[1], fu[0]};
  auto EN_ = [&](double u, double v) -> EN { return {PM_FA[0] + fu[0] * u + fn[0] * v, PM_FA[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};
  const double mid = L / 2;
  double area2 = 0;
  for (size_t i = 0; i < PM_RING.size(); i++) { const EN& p = PM_RING[i]; const EN& q = PM_RING[(i + 1) % PM_RING.size()]; area2 += p[0] * q[1] - q[0] * p[1]; }
  const double sa = area2 > 0 ? 1 : -1;

  // protestant.ts:738 body: main block to the cornice, the OSM plan (rear annexes, apse) a little lower, a flat lead-grey top
  pr(rect(0, L, -PM_BLOCK_D, 0), 0, PM_EAVE, stone, slate, 1.5);
  pr(PM_RING, 0, PM_EAVE - 2.5, stone, slate, 1.5);
  pr(rect(-0.3, L + 0.3, -PM_BLOCK_D - 0.3, 0.4), PM_EAVE - 0.6, PM_EAVE, tone(stone, 1.07), tone(stone, 0.9));   // cornice
  pr(rect(-0.3, L + 0.3, -PM_BLOCK_D - 0.3, 0.4), PM_EAVE - 0.6, PM_EAVE, tone(stone, 1.07), tone(stone, 0.9));

  // protestant.ts:745 front: pilasters, ashlar joints, pediment, curved attic with its glazed half-round window
  for (const double u : {0.25, L - 0.25}) pr(rect(u - 0.55, u + 0.55, 0, 0.2), 0, PM_EAVE - 0.6, tone(stone, 1.05), tone(stone, 1.05));
  for (double y = PM_COURSE; y < PM_EAVE - 0.8; y += PM_COURSE)
    T.poly({P(0.8, 0.03, y), P(L - 0.8, 0.03, y), P(L - 0.8, 0.03, y + 0.06), P(0.8, 0.03, y + 0.06)}, tone(stone, 0.72), hint);
  T.poly({P(-0.4, 0.3, PM_EAVE - 0.4), P(L + 0.4, 0.3, PM_EAVE - 0.4), P(mid, 0.3, PM_EAVE + PM_PED)}, tone(stone, 1.1), hint);
  T.poly({P(0.9, 0.34, PM_EAVE), P(L - 0.9, 0.34, PM_EAVE), P(mid, 0.34, PM_EAVE + PM_PED - 0.45)}, tone(stone, 0.93), hint);
  const double a0 = L * PM_ATTIC_U0, a1 = L * PM_ATTIC_U1, am = (a0 + a1) / 2, ar = (a1 - a0) / 2;
  pr(rect(a0, a1, -PM_ATTIC_D, -0.2), PM_EAVE - 0.3, PM_EAVE + PM_ATTIC_H, stone, slate, 1.5);
  const int NA = 14;
  auto arc = [&](double r, double v, double y0) -> std::vector<V3> {
    std::vector<V3> o;
    for (int i = 0; i <= NA; i++) { const double a = (protestant_ts::PI * i) / NA; o.push_back(P(am + jsCos(a) * r, v, y0 + jsSin(a) * r * PM_ATTIC_ARC)); }
    return o;
  };
  T.poly(arc(ar, -0.2, PM_EAVE + PM_ATTIC_H), tone(stone, 1.0), hint);
  T.poly(arc(ar - 0.9, -0.17, PM_EAVE + 0.8), Rgb{0.20, 0.26, 0.32}, hint);
  // protestant.ts:762 round-arched portal: free columns, hood, tall door; side doors with triangular hoods; oculi
  auto door = [&](double cu, double w, double h, double v, const Rgb& col) {
    const double r = w / 2;
    std::vector<V3> pts = {P(cu - r, v, 0.35), P(cu + r, v, 0.35)};
    for (int i = 0; i <= 10; i++) { const double a = (protestant_ts::PI * i) / 10; pts.push_back(P(cu + jsCos(a) * r, v, 0.35 + h - r + jsSin(a) * r)); }
    T.poly(pts, col, hint);
  };
  door(mid, PM_DOOR_W + 1.0, PM_DOOR_H + 0.8, 0.12, tone(stone, 1.12));
  door(mid, PM_DOOR_W, PM_DOOR_H, 0.16, PM_DOOR);
  auto octa = [&](const EN& c, double r) -> std::vector<EN> {
    std::vector<EN> o;
    for (int i = 0; i < 8; i++) o.push_back({c[0] + jsCos((double(i) / 8) * protestant_ts::PI * 2 + protestant_ts::PI / 8) * r, c[1] + jsSin((double(i) / 8) * protestant_ts::PI * 2 + protestant_ts::PI / 8) * r});
    return o;
  };
  for (int s : {-1, 1}) {
    const EN c = EN_(mid + s * PM_COL_DX, PM_COL_D);
    pr(octa(c, PM_COL_R * 1.3), 0, 0.4, tone(stone, 1.06), std::nullopt);
    pr(octa(c, PM_COL_R), 0.4, PM_COL_H, tone(stone, 1.03), tone(stone, 0.92));
    pr(octa(c, PM_COL_R * 1.4), PM_COL_H, PM_COL_H + 0.35, tone(stone, 1.08), std::nullopt);
  }
  const double pw = PM_COL_DX + 0.7;
  pr(rect(mid - pw, mid + pw, 0, PM_COL_D + 0.4), PM_COL_H + 0.35, PM_COL_H + 1.2, tone(stone, 1.06), tone(stone, 0.92));
  const double hv = PM_COL_D + 0.43;
  std::vector<V3> hood = {P(mid - pw, hv, PM_COL_H + 1.2), P(mid + pw, hv, PM_COL_H + 1.2)};
  for (int i = 0; i <= 10; i++) { const double a = (protestant_ts::PI * i) / 10; hood.push_back(P(mid + pw * jsCos(a), hv, PM_COL_H + 1.2 + 1.5 * jsSin(a))); }
  T.poly(hood, tone(stone, 1.08), hint);
  for (int s : {-1, 1}) {
    const double cu = mid + s * PM_SIDE_DX;
    door(cu, PM_SIDE_W + 0.5, PM_SIDE_H + 0.4, 0.1, tone(stone, 1.1));
    T.poly({P(cu - PM_SIDE_W / 2, 0.14, 0.4), P(cu + PM_SIDE_W / 2, 0.14, 0.4), P(cu + PM_SIDE_W / 2, 0.14, PM_SIDE_H + 0.2), P(cu - PM_SIDE_W / 2, 0.14, PM_SIDE_H + 0.2)}, PM_IRON, hint);
    T.poly({P(cu - PM_SIDE_W / 2 - 0.5, 0.45, PM_SIDE_H + 0.5), P(cu + PM_SIDE_W / 2 + 0.5, 0.45, PM_SIDE_H + 0.5), P(cu, 0.45, PM_SIDE_H + 1.4)}, tone(stone, 1.1), hint);
    const EN oc = EN_(cu + s * 0.2, 0.06);
    std::vector<V3> pts;
    for (int i = 0; i < 14; i++) {
      const double a = (double(i) / 14) * protestant_ts::PI * 2;
      pts.push_back({oc[0] + fu[0] * jsCos(a) * PM_OCULUS_R, oc[1] + fu[1] * jsCos(a) * PM_OCULUS_R, PM_OCULUS_Y + jsSin(a) * PM_OCULUS_R});
    }
    T.poly(pts, Rgb{0.12, 0.14, 0.17}, hint);
  }

  // protestant.ts:785 slate dome on a drum with arched oculi, a lantern and a vane
  const EN dc = EN_(mid, -PM_DOME_V);
  const V3 dpt = F.p(dc[0], dc[1], 0);
  const double dx = dpt[0], dz = dpt[2];
  prism(out, dx, dz, PM_DRUM_Y0, PM_DRUM_Y1, PM_DRUM_R, 16, tone(stone, 1.0));
  prism(out, dx, dz, PM_DRUM_Y1 - 0.4, PM_DRUM_Y1 + 0.3, PM_DRUM_R + 0.35, 16, tone(stone, 1.08));
  const int rings = 5;
  for (int k = 0; k < rings; k++) {
    const double t0 = double(k) / rings, t1 = double(k + 1) / rings;
    const double r0 = PM_DRUM_R * jsCos(t0 * 1.15), r1 = PM_DRUM_R * jsCos(t1 * 1.15);
    prism(out, dx, dz, PM_DRUM_Y1 + 0.3 + PM_DOME_H * jsSin(t0 * 1.15) / jsSin(1.15), PM_DRUM_Y1 + 0.3 + PM_DOME_H * jsSin(t1 * 1.15) / jsSin(1.15), r0 + 0.1, 16, slate, FIXED, r1 + 0.1, k == rings - 1);
  }
  const double top = PM_DRUM_Y1 + 0.3 + PM_DOME_H;
  for (int i = 0; i < 8; i++) {                                                // oculi on the drum
    const double a = (double(i) / 8) * protestant_ts::PI * 2 + protestant_ts::PI / 8;
    const EN c = {dc[0] + jsCos(a) * (PM_DRUM_R * 0.98), dc[1] + jsSin(a) * (PM_DRUM_R * 0.98)};
    const EN tu = {-jsSin(a), jsCos(a)};
    std::vector<V3> pts = {{c[0] - tu[0] * 0.9, c[1] - tu[1] * 0.9, PM_DRUM_Y0 + 1.4}, {c[0] + tu[0] * 0.9, c[1] + tu[1] * 0.9, PM_DRUM_Y0 + 1.4}};
    for (int j = 0; j <= 8; j++) {
      const double an = (protestant_ts::PI * j) / 8;
      pts.push_back({c[0] + tu[0] * jsCos(an) * 0.9, c[1] + tu[1] * jsCos(an) * 0.9, PM_DRUM_Y0 + 1.4 + 1.3 + jsSin(an) * 0.9});
    }
    T.poly(pts, Rgb{0.16, 0.19, 0.24}, {jsCos(a), jsSin(a), 0});
  }
  prism(out, dx, dz, top, top + PM_LANT_H, 1.1, 8, tone(stone, 1.05), FIXED, 0.9);
  prism(out, dx, dz, top + PM_LANT_H, top + PM_LANT_H + 1.1, 1.0, 8, slate, FIXED, 0.05);
  box(out, dx, top + PM_LANT_H + 1.9, dz, 0.05, 0.9, 0.05, hex("#3c3c3c"), 0);

  // protestant.ts:804 tall rectangular barred windows along the long OSM walls, each with a small triangular hood
  for (size_t i = 0; i < PM_RING.size(); i++) {
    const EN a = PM_RING[i], b = PM_RING[(i + 1) % PM_RING.size()];
    const double Le = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (Le < 8) continue;
    const EN u = {(b[0] - a[0]) / Le, (b[1] - a[1]) / Le}, nrm = {u[1] * sa, -u[0] * sa};
    if (nrm[0] * fn[0] + nrm[1] * fn[1] > 0.8) continue;                         // the front itself
    const double nb = jsMax(1, std::floor((Le - 2) / PM_WIN_PITCH));
    for (int k = 0; k < (int)nb; k++) {
      const double t = (Le - (nb - 1) * PM_WIN_PITCH) / 2 + k * PM_WIN_PITCH;
      const EN c = {a[0] + u[0] * t, a[1] + u[1] * t};
      auto q = [&](double du, double y, double off) -> V3 { return {c[0] + u[0] * du + nrm[0] * off, c[1] + u[1] * du + nrm[1] * off, y}; };
      const double w = PM_WIN_W / 2;
      T.poly({q(-w - 0.25, PM_WIN_Y - 0.2, 0.04), q(w + 0.25, PM_WIN_Y - 0.2, 0.04), q(w + 0.25, PM_WIN_Y + PM_WIN_H + 0.2, 0.04), q(-w - 0.25, PM_WIN_Y + PM_WIN_H + 0.2, 0.04)}, tone(stone, 1.12), {nrm[0], nrm[1], 0});
      T.poly({q(-w, PM_WIN_Y, 0.08), q(w, PM_WIN_Y, 0.08), q(w, PM_WIN_Y + PM_WIN_H, 0.08), q(-w, PM_WIN_Y + PM_WIN_H, 0.08)}, Rgb{0.14, 0.16, 0.2}, {nrm[0], nrm[1], 0});
      T.poly({q(-w - 0.5, PM_WIN_Y + PM_WIN_H + 0.3, 0.3), q(w + 0.5, PM_WIN_Y + PM_WIN_H + 0.3, 0.3), q(0, PM_WIN_Y + PM_WIN_H + 1.2, 0.3)}, tone(stone, 1.1), {nrm[0], nrm[1], 0});
    }
  }
}

}  // namespace geo
