// landmarks/paris/protestant.ts — Temple de la Redemption (Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace temple_redemption_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:538 the OSM plan (no shift: RD_RING is used as written)
const std::vector<EN> RD_RING = {{-20.1, -12.4}, {14.4, -16.7}, {16.1, -3.7}, {17.3, -3.8}, {17.6, -0.6}, {16.4, -0.4}, {16.6, 1.4}, {17.4, 2.1}, {17.3, 6.2},
  {9.9, 7.5}, {9.9, 11.2}, {3.2, 11.4}, {3.2, 7.6}, {-19.2, 8.5}, {-17.1, 8.3}, {-17.3, 6.5}, {-18.2, 2.2}, {-15.6, 1.8}, {-16.2, -2.8}, {-16.9, -8.2}, {-19.5, -8.0}};
const EN RD_FA = {-20.0, -12.4}, RD_FB = {-19.2, 8.4};   // protestant.ts:540 the front plane, south to north (outward = west)
const Rgb RD_STONE = {0.63, 0.58, 0.47};                 // protestant.ts:541
const Rgb RD_SLATE = {0.30, 0.31, 0.34};                 // protestant.ts:542
const Rgb RD_DOOR = {0.50, 0.10, 0.14};                  // protestant.ts:543
const Rgb RD_IRON = {0.07, 0.07, 0.08};                  // protestant.ts:544
constexpr double RD_EAVE = 9.0;                          // protestant.ts:545 cornice height
constexpr double RD_PED = 3.6;                           // protestant.ts:546 pediment rise
constexpr double RD_NAVE_L = 27.0;                       // protestant.ts:547 gable roof depth from the front
constexpr double RD_ARCH_R = 4.5;                        // protestant.ts:548 intrados radius of the colossal arch
constexpr double RD_ARCH_B = 1.15;                       // protestant.ts:549 voussoir band thickness
constexpr double RD_ARCH_Y = 3.0;                        // protestant.ts:550 springing height
constexpr double RD_COL_DX = 1.95;                       // protestant.ts:551 column offset from the axis
constexpr double RD_COL_R = 0.42;                        // protestant.ts:552
constexpr double RD_COL_H = 4.2;                         // protestant.ts:553
constexpr double RD_PORT_D = 1.15;                       // protestant.ts:554 column centre depth in front of the wall
constexpr double RD_DOOR_W = 2.4;                        // protestant.ts:555
constexpr double RD_DOOR_H = 4.2;                        // protestant.ts:556 to the apex
constexpr double RD_COURSE = 0.85;                       // protestant.ts:557 rustication course height on the flanks
constexpr double RD_RAIL_D = 2.7;                        // protestant.ts:558 railing distance from the front
constexpr double RD_RAIL_H = 1.8;                        // protestant.ts:559
constexpr double RD_BAR = 0.36;                          // protestant.ts:560 bar spacing
constexpr double RD_LANT = 2.1;                          // protestant.ts:561 lantern width
constexpr double RD_LANT_V = 9.0;                        // protestant.ts:562 lantern distance behind the front
constexpr double RD_WIN_W = 1.7;                         // protestant.ts:563
constexpr double RD_WIN_H = 4.8;                         // protestant.ts:564
constexpr double RD_WIN_Y = 2.6;                         // protestant.ts:565
constexpr double RD_WIN_PITCH = 4.2;                     // protestant.ts:566

}  // namespace temple_redemption_ts

// protestant.ts:568 templeRedemption
inline void templeRedemption(MeshBuilder& out, const Fit& fit) {
  using namespace temple_redemption_ts;
  const enframe::Frame F = enframe::registerRing(RD_RING, fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb stone = RD_STONE;
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0) {
    T.prism(ring, lo, hi, side, top, mottle);
  };
  const double L = jsHypot({RD_FB[0] - RD_FA[0], RD_FB[1] - RD_FA[1]});
  const EN fu = {(RD_FB[0] - RD_FA[0]) / L, (RD_FB[1] - RD_FA[1]) / L}, fn = {-fu[1], fu[0]};
  auto EN_ = [&](double u, double v) -> EN { return {RD_FA[0] + fu[0] * u + fn[0] * v, RD_FA[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};
  const double mid = L / 2;
  double area2 = 0;
  for (size_t i = 0; i < RD_RING.size(); i++) { const EN& p = RD_RING[i]; const EN& q = RD_RING[(i + 1) % RD_RING.size()]; area2 += p[0] * q[1] - q[0] * p[1]; }
  const double sa = area2 > 0 ? 1 : -1;

  // protestant.ts:579 the body: the front block and the OSM plan (rear halls, annexes) at a lower height
  pr(rect(0, L, -RD_NAVE_L - 4, 0), 0, RD_EAVE, stone, std::nullopt, 1.5);
  pr(RD_RING, 0, RD_EAVE - 0.5, stone, RD_SLATE, 1.5);
  pr(rect(-0.35, L + 0.35, -RD_NAVE_L - 4, 0.45), RD_EAVE - 0.65, RD_EAVE, tone(stone, 1.07), tone(stone, 0.9));   // cornice
  // protestant.ts:584 gable roof: two slate slopes over the nave and the back gable
  const double top = RD_EAVE + RD_PED, nl = -RD_NAVE_L;
  T.poly({P(-0.3, 0.5, RD_EAVE - 0.3), P(-0.3, nl, RD_EAVE - 0.3), P(mid, nl, top), P(mid, 0.5, top)}, RD_SLATE, {-fu[0] * 0.45, -fu[1] * 0.45, 0.9});
  T.poly({P(L + 0.3, nl, RD_EAVE - 0.3), P(L + 0.3, 0.5, RD_EAVE - 0.3), P(mid, 0.5, top), P(mid, nl, top)}, RD_SLATE, {fu[0] * 0.45, fu[1] * 0.45, 0.9});
  T.poly({P(0, nl, RD_EAVE), P(L, nl, RD_EAVE), P(mid, nl, top)}, stone, {-fn[0], -fn[1], 0});

  // protestant.ts:589 front: flank rustication, pediment, colossal arch, tympanum, portico, door
  auto flank = [&](double u0, double u1) {
    for (double y = RD_COURSE; y < RD_EAVE - 0.6; y += RD_COURSE)
      T.poly({P(u0, 0.04, y), P(u1, 0.04, y), P(u1, 0.04, y + 0.07), P(u0, 0.04, y + 0.07)}, tone(stone, 0.68), hint);
  };
  const double aw = RD_ARCH_R + RD_ARCH_B;
  flank(0, mid - aw); flank(mid + aw, L);
  // protestant.ts:596 pediment: raking cornice and tympanum field
  T.poly({P(-0.5, 0.2, RD_EAVE - 0.25), P(L + 0.5, 0.2, RD_EAVE - 0.25), P(mid, 0.2, top + 0.6)}, tone(stone, 1.1), hint);
  T.poly({P(0.7, 0.24, RD_EAVE + 0.1), P(L - 0.7, 0.24, RD_EAVE + 0.1), P(mid, 0.24, top - 0.15)}, tone(stone, 0.95), hint);
  // protestant.ts:600 arch: straight jambs then radiating voussoirs
  const int N = 22;
  const double ay = RD_ARCH_Y;
  for (int i = 0; i < N; i++) {
    const double a0 = protestant_ts::PI - (protestant_ts::PI * i) / N, a1 = protestant_ts::PI - (protestant_ts::PI * (i + 1)) / N, f = i % 2 ? 1.07 : 0.93;
    auto q = [&](double a, double r) -> V3 { return P(mid + jsCos(a) * r, 0.16, ay + jsSin(a) * r); };
    T.poly({q(a0, RD_ARCH_R), q(a0, aw), q(a1, aw), q(a1, RD_ARCH_R)}, tone(stone, f), hint);
  }
  for (int s : {-1, 1}) {
    int k = 0;
    for (double y = 0.4; y < ay; y += RD_COURSE, k++) {
      const double y1 = jsMin(ay, y + RD_COURSE - 0.06), f = k % 2 ? 1.05 : 0.94;
      T.poly({P(mid + s * RD_ARCH_R, 0.16, y), P(mid + s * aw, 0.16, y), P(mid + s * aw, 0.16, y1), P(mid + s * RD_ARCH_R, 0.16, y1)}, tone(stone, f), hint);
    }
  }
  // protestant.ts:610 recessed tympanum: darker, rectangle + semicircle
  std::vector<V3> tym = {P(mid - RD_ARCH_R, 0.1, 0.3), P(mid + RD_ARCH_R, 0.1, 0.3)};
  for (int i = 0; i <= 14; i++) { const double a = (protestant_ts::PI * i) / 14; tym.push_back(P(mid + jsCos(a) * RD_ARCH_R, 0.1, ay + jsSin(a) * RD_ARCH_R)); }
  T.poly(tym, tone(stone, 0.8), hint);
  // protestant.ts:615 door: round-headed, with a pale archivolt
  auto door = [&](double w, double h, double v, const Rgb& col) {
    const double r = w / 2;
    std::vector<V3> pts = {P(mid - r, v, 0.5), P(mid + r, v, 0.5)};
    for (int i = 0; i <= 10; i++) { const double a = (protestant_ts::PI * i) / 10; pts.push_back(P(mid + jsCos(a) * r, v, 0.5 + h - r + jsSin(a) * r)); }
    T.poly(pts, col, hint);
  };
  door(RD_DOOR_W + 0.55, RD_DOOR_H + 0.3, 0.12, tone(stone, 1.12));
  door(RD_DOOR_W, RD_DOOR_H, 0.16, RD_DOOR);
  // protestant.ts:622 portico: two columns, entablature with its inscription, a segmental cap
  auto octa = [&](const EN& c, double r) -> std::vector<EN> {
    std::vector<EN> o;
    for (int i = 0; i < 8; i++) o.push_back({c[0] + jsCos((double(i) / 8) * protestant_ts::PI * 2 + protestant_ts::PI / 8) * r, c[1] + jsSin((double(i) / 8) * protestant_ts::PI * 2 + protestant_ts::PI / 8) * r});
    return o;
  };
  for (int s : {-1, 1}) {
    const EN c = EN_(mid + s * RD_COL_DX, -0.0 + RD_PORT_D);
    pr(octa(c, RD_COL_R), 0.3, RD_COL_H, tone(stone, 1.02), tone(stone, 0.9));
    pr(octa(c, RD_COL_R * 1.35), 0, 0.3, tone(stone, 1.06), std::nullopt);
    pr(octa(c, RD_COL_R * 1.35), RD_COL_H, RD_COL_H + 0.25, tone(stone, 1.08), std::nullopt);
  }
  const double pw = RD_COL_DX + 0.75;
  pr(rect(mid - pw, mid + pw, 0, RD_PORT_D + 0.55), RD_COL_H + 0.25, RD_COL_H + 1.35, tone(stone, 1.05), tone(stone, 0.9));
  const double fv = RD_PORT_D + 0.58;
  T.poly({P(mid - pw + 0.4, fv, RD_COL_H + 0.45), P(mid + pw - 0.4, fv, RD_COL_H + 0.45), P(mid + pw - 0.4, fv, RD_COL_H + 1.1), P(mid - pw + 0.4, fv, RD_COL_H + 1.1)}, tone(stone, 0.72), hint);
  std::vector<V3> cap = {P(mid - pw, fv, RD_COL_H + 1.35), P(mid + pw, fv, RD_COL_H + 1.35)};
  for (int i = 0; i <= 10; i++) { const double t = double(i) / 10, a = protestant_ts::PI * t; cap.push_back(P(mid + pw * jsCos(a), fv, RD_COL_H + 1.35 + 1.0 * jsSin(a))); }
  T.poly(cap, tone(stone, 1.08), hint);
  // protestant.ts:636 railing on a low plinth, open at the door
  const double rd = RD_RAIL_D;
  pr(rect(0, L, rd - 0.15, rd + 0.15), 0, 0.5, tone(stone, 1.0), tone(stone, 1.1));
  for (double u = 0.3; u < L; u += RD_BAR) {
    if (std::fabs(u - mid) < 1.5) continue;
    const EN c = EN_(u, rd);
    pr({{c[0] - 0.03, c[1] - 0.03}, {c[0] + 0.03, c[1] - 0.03}, {c[0] + 0.03, c[1] + 0.03}, {c[0] - 0.03, c[1] + 0.03}}, 0.5, RD_RAIL_H, RD_IRON, RD_IRON);
  }
  for (double y : {0.7, RD_RAIL_H - 0.05}) pr(rect(0, L, rd - 0.04, rd + 0.04), y, y + 0.07, RD_IRON, RD_IRON);

  // protestant.ts:647 lantern on the ridge: stone drum, dark arched openings, a pyramid cap and a cross
  const EN lc = EN_(mid, -RD_LANT_V);
  const double h = RD_LANT / 2, ly = top - 0.2;
  pr({{lc[0] - h, lc[1] - h}, {lc[0] + h, lc[1] - h}, {lc[0] + h, lc[1] + h}, {lc[0] - h, lc[1] + h}}, ly, ly + 2.4, stone, tone(stone, 0.9), 1.5);
  for (const EN& nv : std::vector<EN>{fn, {-fn[0], -fn[1]}, fu, {-fu[0], -fu[1]}}) {
    const double nx = nv[0], ny = nv[1];
    const double ux = -ny, uy = nx;
    auto q = [&](double t, double y) -> V3 { return {lc[0] + nx * (h + 0.03) + ux * t, lc[1] + ny * (h + 0.03) + uy * t, y}; };
    T.poly({q(-0.5, ly + 0.6), q(0.5, ly + 0.6), q(0.5, ly + 1.9), q(-0.5, ly + 1.9)}, Rgb{0.12, 0.12, 0.13}, {nx, ny, 0});
  }
  const V3 lp = F.p(lc[0], lc[1], ly + 2.4);
  const double lx = lp[0], lyy = lp[1], lz = lp[2];
  prism(out, lx, lz, lyy, lyy + 1.1, h * 1.25, 4, RD_SLATE, protestant_ts::PI / 4, 0.25);
  box(out, lx, lyy + 1.6, lz, 0.06, 0.5, 0.06, hex("#3c3c3c"), 0);
  box(out, lx, lyy + 1.8, lz, 0.3, 0.06, 0.06, hex("#3c3c3c"), 0);

  // protestant.ts:661 tall round-headed windows along the long OSM walls
  for (size_t i = 0; i < RD_RING.size(); i++) {
    const EN a = RD_RING[i], b = RD_RING[(i + 1) % RD_RING.size()];
    const double Le = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (Le < 8) continue;
    const EN u = {(b[0] - a[0]) / Le, (b[1] - a[1]) / Le}, nrm = {u[1] * sa, -u[0] * sa};
    if (nrm[0] < -0.8 && std::fabs(a[0] - RD_FA[0]) < 4) continue;          // the front itself
    const double nb = jsMax(1, std::floor((Le - 2) / RD_WIN_PITCH));
    for (int k = 0; k < (int)nb; k++) {
      const double t = (Le - (nb - 1) * RD_WIN_PITCH) / 2 + k * RD_WIN_PITCH;
      const EN c = {a[0] + u[0] * t, a[1] + u[1] * t};
      auto win = [&](double w, double hh, double y0, double off, const Rgb& col) {
        const double r = w / 2;
        std::vector<V3> pts = {{c[0] - u[0] * r + nrm[0] * off, c[1] - u[1] * r + nrm[1] * off, y0}, {c[0] + u[0] * r + nrm[0] * off, c[1] + u[1] * r + nrm[1] * off, y0}};
        for (int j = 0; j <= 8; j++) {
          const double an = (protestant_ts::PI * j) / 8;
          pts.push_back({c[0] + u[0] * jsCos(an) * r + nrm[0] * off, c[1] + u[1] * jsCos(an) * r + nrm[1] * off, y0 + hh - r + jsSin(an) * r});
        }
        T.poly(pts, col, {nrm[0], nrm[1], 0});
      };
      win(RD_WIN_W + 0.5, RD_WIN_H + 0.3, RD_WIN_Y - 0.15, 0.04, tone(stone, 1.12));
      win(RD_WIN_W, RD_WIN_H, RD_WIN_Y, 0.08, Rgb{0.15, 0.18, 0.24});
    }
  }
}

}  // namespace geo
