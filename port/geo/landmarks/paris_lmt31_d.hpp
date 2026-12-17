// lmT31 (d): paris/catholic/saint-jacques-neuilly.ts, saint-jean-deux-moulins.ts, saint-honore-eylau-nouvelle.ts. Line-by-line; `// file.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace lmt31 {
namespace d_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;

// ================================================================ saint-jacques-neuilly.ts
namespace jn {
constexpr double AXIS_DEG = 213.9;  // :16
constexpr double U_FRONT = -9.2, U_END = 13.8;
constexpr double NAVE_V0 = -7.6, NAVE_V1 = 1.6;
constexpr double NAVE_EAVE = 8.6, RIDGE_H = 12.2;
constexpr double WING_H = 7.0;
constexpr double WING_V0 = -13.2, ANNEX_V1 = 16.3, ANNEX_U1 = 12.0;
constexpr double TOWER_U1 = -4.4;
constexpr double SHOULDER_H = 10.4;
constexpr double BELFRY_H = 11.5, BELFRY_V = 2.6;
constexpr double APEX_H = 13.0;
constexpr double TURRET_W = 1.9, TURRET_H = 11.3;
constexpr double VC = (NAVE_V0 + NAVE_V1) / 2;
inline const std::vector<EN>& RING() {
  static const std::vector<EN> r = {{-19.0, 3.2}, {-16.9, 0.3}, {-12.5, -6.1}, {-5.1, -16.6}, {-2.2, -20.8}, {-0.0, -19.4}, {6.0, -15.4}, {8.8, -13.6}, {16.6, -8.6}, {8.8, 3.0}, {8.6, 5.1}, {8.1, 4.8}, {6.3, 7.4}, {5.1, 9.2}, {5.6, 9.6}, {4.5, 11.2}, {3.7, 10.7}, {0.2, 15.8}, {-3.2, 13.6}, {-2.6, 12.7}, {-13.9, 5.0}, {-14.7, 6.0}};
  return r;
}
}  // namespace jn
inline void saintJacquesNeuilly(MeshBuilder& out, const Fit& fit) {  // :34
  using namespace jn;
  const enframe::Frame F = enframe::registerRing(RING(), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb brick = hex("#6b3a2c"), band = hex("#7c4634"), trim = hex("#b39b74"), roofC = hex("#4d5058"), glass = hex("#2e3548"), door = hex("#2a2018"), dark = hex("#1f1c1c"), letter = hex("#b8ad92");

  const ChurchKit k(AXIS_DEG, T, roofC, brick, shade(roofC, 0.9), 12, 0.35, 0.12);
  const std::optional<Rgb> none;
  auto P = [&](double u, double v, double h) { return k.P(u, v, h); };
  auto en = [&](double u, double v) { return k.en(u, v); };
  auto rectP = [](double t, double y0, double w, double h) -> std::vector<Pt2> { return {{t - w / 2, y0}, {t + w / 2, y0}, {t + w / 2, y0 + h}, {t - w / 2, y0 + h}}; };
  auto lancet = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {
    k.decal(u, v, nu, nv, 0.04, k.pointed(t, y0 - 0.15, w + 0.45, h + 0.3), band);
    k.decal(u, v, nu, nv, 0.09, k.pointed(t, y0, w, h), glass);
  };
  auto hint = [&](double a, double b) { const EN e = en(a, b); return V3{e[0], e[1], 0}; };

  k.solid(U_FRONT, U_END, NAVE_V0, NAVE_V1, 0, NAVE_EAVE, brick, none, 1.6);
  k.cornice(U_FRONT, U_END, NAVE_V0, NAVE_V1, NAVE_EAVE, 0.4, 0.15);
  k.ridge('u', U_FRONT, U_END, VC, (NAVE_V1 - NAVE_V0) / 2 + 0.2, NAVE_EAVE, RIDGE_H);
  k.solid(U_FRONT, U_END - 1, WING_V0, NAVE_V0, 0, WING_H, brick, none, 1.6);
  k.solid(U_FRONT, ANNEX_U1, NAVE_V1, ANNEX_V1, 0, WING_H, brick, none, 1.6);
  k.cornice(U_FRONT, U_END - 1, WING_V0, NAVE_V0, WING_H, 0.3, 0.1);
  k.cornice(U_FRONT, ANNEX_U1, NAVE_V1, ANNEX_V1, WING_H, 0.3, 0.1);
  T.cap(RING(), WING_H, shade(roofC, 0.85));
  T.poly({P(U_END, NAVE_V0, NAVE_EAVE), P(U_END, NAVE_V1, NAVE_EAVE), P(U_END, VC, RIDGE_H)}, brick, hint(1, 0));

  const int nb = 4;
  const double bl = (U_END - U_FRONT - 5) / nb;
  for (int i = 0; i < nb; i++) {
    const double u = U_FRONT + 5 + (i + 0.5) * bl;
    const double vs[2][2] = {{NAVE_V0, -1}, {NAVE_V1, 1}};
    for (const auto& vn : vs) { const double v = vn[0], nv = vn[1]; if (v == NAVE_V0 || u < ANNEX_U1 - 4) lancet(u, v, 0, nv, 0, 5.0, 0.8, 3.2); }
    k.decal(u, WING_V0, 0, -1, 0.05, k.round(0, 2.4, 1.1, 2.4), glass);
    if (u < ANNEX_U1 - 1) k.decal(u, ANNEX_V1, 0, 1, 0.05, k.round(0, 2.4, 1.1, 2.4), glass);
  }

  const double FU = U_FRONT;
  k.solid(FU, TOWER_U1, NAVE_V0, NAVE_V1, 0, SHOULDER_H, brick, none, 1.4);
  k.solid(FU + 0.2, TOWER_U1, VC - BELFRY_V, VC + BELFRY_V, SHOULDER_H, BELFRY_H, brick, none, 1.4);
  T.poly({P(FU + 0.2, VC - BELFRY_V, BELFRY_H), P(FU + 0.2, VC + BELFRY_V, BELFRY_H), P(FU + 0.2, VC, APEX_H)}, brick, hint(-1, 0));
  T.poly({P(TOWER_U1, VC - BELFRY_V, BELFRY_H), P(TOWER_U1, VC + BELFRY_V, BELFRY_H), P(TOWER_U1, VC, APEX_H)}, brick, hint(1, 0));
  for (const int s : {-1, 1}) {
    const double v0 = s < 0 ? NAVE_V0 : NAVE_V1 - TURRET_W, v1 = v0 + TURRET_W;
    k.solid(FU - 0.15, FU + 2.0, v0, v1, SHOULDER_H, TURRET_H, band, none, 1.4);
    k.ridge('v', v0, v1, FU + 0.9, 1.1, TURRET_H, TURRET_H + 1.1, 0.05);
    T.poly({P(FU - 0.15, v0 + 0.05, TURRET_H), P(FU - 0.15, v1 - 0.05, TURRET_H), P(FU - 0.15, (v0 + v1) / 2, TURRET_H + 1.1)}, band, hint(-1, 0));
  }
  for (const int s : {-1, 1}) T.poly({P(FU - 0.05, VC + s * (BELFRY_V + 0.15), BELFRY_H - 0.05), P(FU - 0.05, VC + s * (BELFRY_V + 0.15), BELFRY_H + 0.15), P(FU - 0.05, VC, APEX_H + 0.2), P(FU - 0.05, VC, APEX_H)}, trim, hint(-1, 0));
  auto f = [&](double off, const std::vector<Pt2>& pts, const Rgb& col) { k.decal(FU, VC, -1, 0, off, pts, col); };
  f(0.05, k.pointed(0, 0, 6.2, 5.8), band); f(0.1, k.pointed(0, 0, 5.0, 5.0), brick); f(0.14, k.pointed(0, 0, 3.3, 4.1), band); f(0.18, k.pointed(0, 0, 2.5, 3.6), door);
  for (const double t : {-1.15, 1.15}) {
    f(0.05, k.pointed(t, 6.0, 1.45, 4.3), band); f(0.1, k.pointed(t, 6.15, 0.95, 3.9), glass);
    f(0.06, k.pointed(t, 10.3, 1.25, 1.7), band); f(0.1, k.pointed(t, 10.35, 0.85, 1.55), dark);
  }
  for (const double t : {-1.0, -0.35, 0.35, 1.0}) f(0.06, k.round(t, 12.0, 0.4, 0.55), dark);
  for (const double t : {-0.55, 0.0, 0.5}) f(0.12, rectP(t, 12.45, 0.12, 0.45), letter);
  f(0.12, rectP(0, 12.55, 0.9, 0.08), letter);
  k.decal(FU, VC, -1, 0, 0.1, rectP(0, APEX_H, 0.14, 1.9), letter); k.decal(FU, VC, -1, 0, 0.1, rectP(0, APEX_H + 1.1, 0.9, 0.14), letter);
  k.decal(FU, WING_V0 + 1.2, -1, 0, 0.05, k.disc(0, 5.3, 0.55), dark);
  k.decal(FU, NAVE_V1 + 1.7, -1, 0, 0.05, rectP(0, 2.2, 1.2, 1.3), glass); k.decal(FU, NAVE_V1 + 5.5, -1, 0, 0.05, k.round(0, 0, 1.4, 2.6), door);
  k.decal(FU, WING_V0 + 5.0, -1, 0, 0.05, k.round(0, 0, 1.4, 2.6), door);
  k.cornice(FU, TOWER_U1, NAVE_V0, NAVE_V1, SHOULDER_H, 0.3, 0.12);
  for (int j = 0; j < 3; j++) k.solid(FU - 0.8 - j * 0.4, FU + 0.2, VC - 2.4 + j * 0.25, VC + 2.4 - j * 0.25, 0, 0.45 - j * 0.12, shade(roofC, 1.4), std::optional<Rgb>(shade(roofC, 1.5)), 0);
}

// ================================================================ saint-jean-deux-moulins.ts
namespace dm {
constexpr double AXIS_DEG = 27;  // :15
constexpr double HALL_H = 7, PARAPET_H = 0.55;
constexpr double SLAB_H = 33, SLAB_BAY = 3.2, SLAB_FLOOR = 3, WIN_W = 1.3, WIN_H = 1.4;
constexpr int SLAB_FLOORS = 11;
constexpr EN TOWER_C = {4, -2};
constexpr double TOWER_HALF = 2.7, TOWER_H = 15, BELL_H = 11.5, CROSS_H = 6.2;
constexpr double BOX_V = -7.0, BOX_U0 = -19, BOX_U1 = -2, BOX_STEP = 1.55, BOX_Y0 = 2.7, BOX_Y1 = 5.1;
constexpr EN ORIGIN = {24, 10};
inline EN loc(const EN& p) { return {p[0] - ORIGIN[0], p[1] - ORIGIN[1]}; }
inline std::vector<EN> mapLoc(const std::vector<EN>& v) { std::vector<EN> o; for (const EN& p : v) o.push_back(loc(p)); return o; }
inline const std::vector<EN>& CHURCH() {
  static const std::vector<EN> r = mapLoc({{1.7, 5.2}, {7.4, -6.1}, {18.4, -0.5}, {19, -1.7}, {35.1, 6.4}, {25.5, 25.3}, {24.4, 24.8}, {23.8, 26}, {9.3, 18.6}, {11.3, 14.8}, {4.8, 11.5}, {6.7, 7.8}});
  return r;
}
inline const std::vector<EN>& SLAB() {
  static const std::vector<EN> r = mapLoc({{-80.9, -51}, {7.4, -6.1}, {1.7, 5.2}, {-0.2, 9}, {-23.8, -3}, {-21.8, -6.8}, {-26.8, -9.3}, {-28.7, -5.6}, {-52.2, -17.6}, {-50.3, -21.3}, {-55.3, -23.8}, {-57.2, -20.1}, {-88.4, -36}, {-84.9, -43}, {-83.4, -45.9}});
  return r;
}
inline const std::vector<EN>& RING() {
  static const std::vector<EN> r = mapLoc({{-80.9, -51}, {7.4, -6.1}, {18.4, -0.5}, {19, -1.7}, {35.1, 6.4}, {25.5, 25.3}, {24.4, 24.8}, {23.8, 26}, {9.3, 18.6}, {11.3, 14.8}, {4.8, 11.5}, {6.7, 7.8}, {1.7, 5.2}, {-0.2, 9}, {-23.8, -3}, {-21.8, -6.8}, {-26.8, -9.3}, {-28.7, -5.6}, {-52.2, -17.6}, {-50.3, -21.3}, {-55.3, -23.8}, {-57.2, -20.1}, {-88.4, -36}, {-84.9, -43}, {-83.4, -45.9}});
  return r;
}
}  // namespace dm
inline void saintJeanDeuxMoulins(MeshBuilder& out, const Fit& fit) {  // :40
  using namespace dm;
  const enframe::Frame F = enframe::registerRing(RING(), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb render = hex("#e8e4d8"), tower = hex("#ebe8de"), slabC = hex("#d6cbb6"), panel = hex("#a68a72"), glass = hex("#4a5668"), dark = hex("#2a2b2e"), cross = hex("#d6b13a"), wood = hex("#5a3d2b"), mosaic = hex("#8fb2d4");
  const ChurchKit k(AXIS_DEG, T, render, render, render);
  auto P = [&](double u, double v, double h) { return k.P(u, v, h); };
  auto hint = [&](double a, double b) { const EN e = k.en(a, b); return V3{e[0], e[1], 0}; };
  const double A = (AXIS_DEG * PI) / 180, CA = jsCos(A), SA = jsSin(A);
  auto uv = [&](const EN& p) -> EN { return {p[0] * CA + p[1] * SA, -p[0] * SA + p[1] * CA}; };
  auto rectc = [&](double cu, double cv, double hu, double hv, double y0, double y1, const Rgb& side, const Rgb& top) { k.solid(cu - hu, cu + hu, cv - hv, cv + hv, y0, y1, side, std::optional<Rgb>(top), 2); };

  T.prism(CHURCH(), 0, HALL_H, render, std::optional<Rgb>(hex("#8a8882")), 2);
  std::vector<EN> ch2;
  for (const EN& p : CHURCH()) ch2.push_back({p[0] * 1.015, p[1] * 1.015});
  T.prism(ch2, HALL_H - 0.1, HALL_H + PARAPET_H, shade(render, 1.02), std::optional<Rgb>(shade(render, 0.9)), 0);

  for (double u = BOX_U0; u <= BOX_U1; u += BOX_STEP) {
    k.solid(u - 0.45, u + 0.45, BOX_V - 0.5, BOX_V + 0.1, BOX_Y0, BOX_Y1, shade(render, 0.88), std::optional<Rgb>(shade(render, 0.8)), 0);
    k.decal(u, BOX_V - 0.5, 0, -1, 0.03, {{-0.3, BOX_Y0 + 0.4}, {0.3, BOX_Y0 + 0.4}, {0.3, BOX_Y1 - 0.4}, {-0.3, BOX_Y1 - 0.4}}, glass);
  }

  const EN tuv = uv(loc({TOWER_C[0] + ORIGIN[0], TOWER_C[1] + ORIGIN[1]}));
  const double tu = tuv[0], tv = tuv[1];
  rectc(tu, tv, TOWER_HALF, TOWER_HALF, 0, TOWER_H, tower, shade(tower, 0.9));
  k.solid(tu - TOWER_HALF - 0.2, tu + TOWER_HALF + 0.2, tv - TOWER_HALF - 0.2, tv + TOWER_HALF + 0.2, TOWER_H - 0.4, TOWER_H, shade(tower, 0.95), std::optional<Rgb>(shade(tower, 0.88)), 0);
  const double nus[2][2] = {{0, -1}, {1, 0}};
  for (const auto& n : nus) {
    const double nu = n[0], nv = n[1];
    const double wu = tu + nu * TOWER_HALF, wv = tv + nv * TOWER_HALF;
    k.decal(wu, wv, nu, nv, 0.04, {{-0.75, BELL_H}, {0.75, BELL_H}, {0.75, BELL_H + 2.2}, {-0.75, BELL_H + 2.2}}, dark);
    k.decal(wu, wv, nu, nv, 0.06, {{-0.07, BELL_H + 0.2}, {0.07, BELL_H + 0.2}, {0.07, BELL_H + 1.8}, {-0.07, BELL_H + 1.8}}, shade(dark, 1.8));
    k.decal(wu, wv, nu, nv, 0.05, {{-0.12, 3.4}, {0.12, 3.4}, {0.12, 7.4}, {-0.12, 7.4}}, wood);
    k.decal(wu, wv, nu, nv, 0.05, {{-0.9, 5.9}, {0.9, 5.9}, {0.9, 6.2}, {-0.9, 6.2}}, wood);
  }
  const double cx = tu, cz = tv;
  for (const int s : {-1, 1}) {
    T.poly({P(cx + 0.02 * s, cz - 0.15, TOWER_H), P(cx + 0.02 * s, cz + 0.15, TOWER_H), P(cx + 0.02 * s, cz + 0.15, TOWER_H + CROSS_H), P(cx + 0.02 * s, cz - 0.15, TOWER_H + CROSS_H)}, cross, hint(s, 0));
    T.poly({P(cx + 0.02 * s, cz - 1.6, TOWER_H + CROSS_H * 0.62), P(cx + 0.02 * s, cz + 1.6, TOWER_H + CROSS_H * 0.62), P(cx + 0.02 * s, cz + 1.6, TOWER_H + CROSS_H * 0.62 + 0.3), P(cx + 0.02 * s, cz - 1.6, TOWER_H + CROSS_H * 0.62 + 0.3)}, cross, hint(s, 0));
  }

  const double eu = uv(loc({35.1, 6.4}))[0];
  const double ev = tv + 7.0;
  const std::vector<Pt2> fig = {{-0.5, 1.0}, {0.9, 1.0}, {1.2, 2.2}, {1.0, 3.8}, {0.45, 5.1}, {0.1, 5.5}, {-0.35, 5.1}, {-0.7, 3.8}, {-1.0, 2.2}};
  k.decal(eu - 1.2, ev, 1, 0, 0.05, fig, mosaic);

  T.prism(SLAB(), 0, SLAB_H, slabC, std::optional<Rgb>(hex("#9b958a")), 3);
  EN sc = {0, 0};
  for (const EN& p : SLAB()) sc = {sc[0] + p[0] / SLAB().size(), sc[1] + p[1] / SLAB().size()};
  const size_t ns = SLAB().size();
  for (size_t i = 0; i < ns; i++) {
    const EN a = SLAB()[i], b = SLAB()[(i + 1) % ns];
    const double L = std::hypot(b[0] - a[0], b[1] - a[1]);
    if (L < 8) continue;
    const EN d = {(b[0] - a[0]) / L, (b[1] - a[1]) / L};
    EN nrm = {d[1], -d[0]};
    if ((a[0] - sc[0]) * nrm[0] + (a[1] - sc[1]) * nrm[1] < 0) nrm = {-nrm[0], -nrm[1]};
    const int nb = (int)std::floor(L / SLAB_BAY);
    for (int kk = 0; kk < nb; kk++) {
      const double t0 = (kk + 0.5) * (L / nb);
      const EN base = {a[0] + d[0] * t0 + nrm[0] * 0.05, a[1] + d[1] * t0 + nrm[1] * 0.05};
      for (int f = 0; f < SLAB_FLOORS; f++) {
        const double y = 1.1 + f * SLAB_FLOOR, h = WIN_H, w = WIN_W / 2;
        auto q = [&](double s, double hh) -> V3 { return {base[0] + d[0] * s, base[1] + d[1] * s, hh}; };
        const V3 nh{nrm[0], nrm[1], 0};
        T.poly({q(-w, y), q(w, y), q(w, y + h), q(-w, y + h)}, glass, nh);
        if ((kk + f) % 3 == 0) T.poly({q(-w - 0.25, y + h), q(w + 0.25, y + h), q(w + 0.25, y + h + 0.9), q(-w - 0.25, y + h + 0.9)}, panel, nh);
      }
    }
  }
}

}  // namespace d_ts
}  // namespace lmt31
}  // namespace geo
