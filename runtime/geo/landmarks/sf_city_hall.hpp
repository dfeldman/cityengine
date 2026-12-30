// sf/city-hall.ts — San Francisco City Hall (line-by-line). `// city-hall.ts:N` tags on every block.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace cityhall {  // city-hall.ts module scope

// city-hall.ts:24-35
constexpr Rgb GRANITE{0.82, 0.81, 0.78};
constexpr Rgb RUSTIC{0.72, 0.71, 0.68};
constexpr Rgb DEEP{0.64, 0.63, 0.6};
constexpr Rgb SHADOW{0.5, 0.5, 0.49};
constexpr Rgb DARK{0.27, 0.28, 0.3};
constexpr Rgb LEAD{0.5, 0.55, 0.62};
constexpr Rgb LEAD_DARK{0.38, 0.42, 0.48};
constexpr Rgb GILT{0.82, 0.66, 0.24};
constexpr Rgb RELIEF{0.88, 0.87, 0.84};

inline ColumnOpts colOpts(ColumnOrder order, ColumnTier tier) {
  ColumnOpts co;
  co.order = order;
  co.tier = tier;
  return co;
}

inline ColumnOpts colTier(ColumnTier tier) {
  ColumnOpts co;
  co.tier = tier;
  return co;
}

// city-hall.ts:106 a point on the drum's cylinder: tangent coordinate `u`, `w` outward
inline V3 at(double a, double r, double u, double y, double w = 0) {
  const double s = jsSin(a);
  const double c = jsCos(a);
  return {s * (r + w) + c * u, y, c * (r + w) - s * u};
}

// city-hall.ts:113 a box in the tangent frame at (a, r)
inline void tbox(MeshBuilder& out, double a, double r, double y, double hu, double hy, double hw, const Rgb& colour, double u = 0) {
  const double s = jsSin(a);
  const double c = jsCos(a);
  auto P = [&](double du, double dy, double dw) -> V3 { return at(a, r, u + du, y + dy, dw); };
  out.quad({P(-hu, -hy, hw), P(hu, -hy, hw), P(hu, hy, hw), P(-hu, hy, hw)}, V3{s, 0, c}, UVQ, colour, 0);
  out.quad({P(hu, -hy, -hw), P(-hu, -hy, -hw), P(-hu, hy, -hw), P(hu, hy, -hw)}, V3{-s, 0, -c}, UVQ, colour, 0);
  out.quad({P(hu, -hy, hw), P(hu, -hy, -hw), P(hu, hy, -hw), P(hu, hy, hw)}, V3{c, 0, -s}, UVQ, colour, 0);
  out.quad({P(-hu, -hy, -hw), P(-hu, -hy, hw), P(-hu, hy, hw), P(-hu, hy, -hw)}, V3{-c, 0, s}, UVQ, colour, 0);
  out.quad({P(-hu, hy, hw), P(hu, hy, hw), P(hu, hy, -hw), P(-hu, hy, -hw)}, V3{0, 1, 0}, UVQ, colour, 0);
  out.quad({P(-hu, -hy, -hw), P(hu, -hy, -hw), P(hu, -hy, hw), P(-hu, -hy, hw)}, V3{0, -1, 0}, UVQ, colour, 0);
}

// city-hall.ts:129 a flat panel on the wall at (a, r), facing outward
inline void panel(MeshBuilder& out, double a, double r, double y, double w, double h, const Rgb& colour) {
  out.quad({at(a, r, -w / 2, y), at(a, r, w / 2, y), at(a, r, w / 2, y + h), at(a, r, -w / 2, y + h)},
           V3{jsSin(a), 0, jsCos(a)}, UVQ, colour, 0);
}

// city-hall.ts:135 a stone urn on the axis at (a, r)
inline void urn(MeshBuilder& out, double a, double r, double y, double h, double w, const Rgb& colour, int sides = 8) {
  const V3 p = at(a, r, 0, y);
  const double x = p[0];
  const double z = p[2];
  const double b = w / 2;
  column_ts::lathe(out, x, z, {{b * 0.42, y}, {b, y + h * 0.4}, {b * 0.4, y + h * 0.7}, {b * 0.55, y + h * 0.8}, {b * 0.12, y + h * 0.95}, {0.01, y + h}},
        sides, colour, 0);
}

// city-hall.ts:142 a balustrade round the axis at radius r
inline void ring(MeshBuilder& out, double r, double y, double h, double pitch, const Rgb& colour, int sides) {
  column_ts::lathe(out, 0, 0, {{r - 0.18, y}, {r + 0.18, y + 0.02}, {r + 0.18, y + 0.22}, {r - 0.18, y + 0.24}}, sides, colour, 0);
  column_ts::lathe(out, 0, 0, {{r - 0.16, y + h - 0.2}, {r + 0.16, y + h - 0.18}, {r + 0.16, y + h}, {r - 0.16, y + h + 0.02}}, sides, colour, 0);
  const double n = std::max(8.0, jsRound((2 * M_PI * r) / pitch));
  for (int i = 0; i < (int)n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    prism(out, jsSin(a) * r, jsCos(a) * r, y + 0.2, y + h - 0.2, 0.09, 4, colour, 0, 0.09, false);
  }
}

// city-hall.ts:153 the dome's profile
constexpr double DOME_R = 16;
constexpr double DOME_Y = 58;
constexpr double DOME_RISE = 15;
const double DOME_TOP = 80.4 * (M_PI / 180);  // city-hall.ts:156 where the profile reaches the lantern's foot

// city-hall.ts:157 radius and height at a latitude t in [0, 1]
inline std::array<double, 2> domeAt(double t, double out = 0) {
  const double th = t * DOME_TOP;
  return {DOME_R * std::pow(jsCos(th), 0.8) + out, DOME_Y + DOME_RISE * jsSin(th)};
}

// city-hall.ts:163 a patch lying on the dome's surface
inline void domePatch(MeshBuilder& out, double a, double hw, double t0, double t1, double lift, const Rgb& colour) {
  const std::array<double, 2> d0p = domeAt(t0, lift);
  const std::array<double, 2> d1p = domeAt(t1, lift);
  const double r0 = d0p[0];
  const double y0 = d0p[1];
  const double r1 = d1p[0];
  const double y1 = d1p[1];
  const double d0 = hw / r0;
  const double d1 = hw / r1;
  auto p = [](double aa, double r, double y) -> V3 { return {jsSin(aa) * r, y, jsCos(aa) * r}; };
  const double tm = ((t0 + t1) / 2) * DOME_TOP;
  out.quad({p(a - d0, r0, y0), p(a + d0, r0, y0), p(a + d1, r1, y1), p(a - d1, r1, y1)},
           V3{jsSin(a) * jsCos(tm), jsSin(tm), jsCos(a) * jsCos(tm)}, UVQ, colour, 0);
}

constexpr int BAYS = 16;   // city-hall.ts:174
constexpr int SIDES = 40;  // city-hall.ts:175

// city-hall.ts:177 the dome stage, in its own frame about the drum's axis
inline void domeStage(MeshBuilder& out) {
  const double roof = 28.5;
  // city-hall.ts:179-190 the podium: a square base with a pedestal and an urn at each corner
  box(out, 0, (roof + 36.2) / 2, 0, 21, (36.2 - roof) / 2, 21, GRANITE, 0);
  box(out, 0, 36.4, 0, 21.6, 0.3, 21.6, GRANITE, 0);
  for (double y = roof + 1.5; y < 35.5; y += 1.7) box(out, 0, y, 0, 21.02, 0.04, 21.02, SHADOW, 0);
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      box(out, sx * 19.2, (roof + 37.6) / 2, sz * 19.2, 3, (37.6 - roof) / 2, 3, GRANITE, 0);
      box(out, sx * 19.2, 37.8, sz * 19.2, 3.3, 0.2, 3.3, GRANITE, 0);
      const double a = jsAtan2(sx, sz);
      urn(out, a, 19.2 * std::sqrt(2.0), 38, 3.4, 2.4, GRANITE, 10);
    }
  }
  // city-hall.ts:192-196 the drum: its wall, the plinth the paired columns stand on, the balustrade round its foot
  const double wall = 17;
  prism(out, 0, 0, 36.2, 54.2, wall, SIDES, GRANITE, 0, wall, false);
  column_ts::lathe(out, 0, 0, {{19.6, 36.2}, {19.6, 39.2}, {19.2, 39.5}}, SIDES, GRANITE, 0);
  ring(out, 20.6, 36.5, 1.3, 1.8, GRANITE, SIDES);
  const double colR = 18.6;
  // city-hall.ts:197-224 the bays: window, pair of columns, entablature break, attic and urn
  for (int i = 0; i < BAYS; i++) {
    const double a = M_PI + ((double)i / BAYS) * M_PI * 2;
    const double pa = a + M_PI / BAYS;
    panel(out, a, wall + 0.05, 41, 2.4, 6, DARK);
    for (double s : {-1.0, 1.0}) tbox(out, a, wall, 44, 0.36, 3.1, 0.3, GRANITE, s * 1.5);
    tbox(out, a, wall, 40.8, 1.8, 0.25, 0.4, GRANITE);
    tbox(out, a, wall, 47.3, 1.95, 0.3, 0.45, GRANITE);
    const double pz = wall + 0.42;
    out.quad({at(a, pz, -2, 47.6), at(a, pz, 2, 47.6), at(a, pz, 0, 48.9), at(a, pz, 0, 48.9)}, V3{jsSin(a), 0, jsCos(a)}, UVQ, DEEP, 0);
    out.quad({at(a, pz, -2, 47.6), at(a, pz - 0.42, -2, 47.6), at(a, pz - 0.42, 0, 48.9), at(a, pz, 0, 48.9)},
             V3{jsSin(a) * 0.6 - jsCos(a) * 0.6, 0.8, jsCos(a) * 0.6 + jsSin(a) * 0.6}, UVQ, GRANITE, 0);
    out.quad({at(a, pz, 0, 48.9), at(a, pz - 0.42, 0, 48.9), at(a, pz - 0.42, 2, 47.6), at(a, pz, 2, 47.6)},
             V3{jsSin(a) * 0.6 + jsCos(a) * 0.6, 0.8, jsCos(a) * 0.6 - jsSin(a) * 0.6}, UVQ, GRANITE, 0);
    for (double s : {-1.0, 1.0}) {
      const V3 q = at(pa, colR, s * 1.25, 0);
      column(out, q[0], q[2], 39.5, 51.5, 0.72, GRANITE, colOpts(ColumnOrder::doric, ColumnTier::mid));
    }
    tbox(out, pa, 18.65, 52.75, 2.2, 1.25, 0.95, GRANITE);
    tbox(out, pa, 18.65, 54.1, 2.45, 0.2, 1.2, GRANITE);
    panel(out, a, 16.65, 55.2, 3.6, 2, RELIEF);
    tbox(out, pa, 17.6, 56.1, 0.95, 2.1, 0.9, GRANITE);
    tbox(out, pa, 17.6, 58.3, 1.1, 0.12, 1.05, GRANITE);
    urn(out, pa, 17.6, 58.4, 2.8, 1.6, GRANITE);
  }
  // city-hall.ts:225-229 the entablature between the breaks, its cornice stepping out, and the attic wall
  column_ts::lathe(out, 0, 0, {{18.1, 51.5}, {18.1, 53.3}, {18.7, 53.5}, {18.7, 54.0}, {18.2, 54.3}}, SIDES, GRANITE, 0);
  prism(out, 0, 0, 54.3, 55.0, 17.6, SIDES, GRANITE, 0, 17.6, true);
  prism(out, 0, 0, 55.0, 58.0, 16.6, SIDES, GRANITE, 0, 16.6, false);
  column_ts::lathe(out, 0, 0, {{16.6, 58.0}, {16.9, 58.1}, {16.9, 58.45}, {16.2, 58.55}}, SIDES, GRANITE, 0);
  // city-hall.ts:230-253 the dome: a lathe from the gilt foot band to the crown rim, the ribs in pairs, an oculus and a cartouche a bay
  const int RINGS = 14;
  std::vector<std::array<double, 2>> prof;
  for (int k = 0; k <= RINGS; k++) prof.push_back(domeAt((double)k / RINGS));
  column_ts::lathe(out, 0, 0, {{DOME_R + 0.12, DOME_Y - 0.1}, {DOME_R + 0.12, DOME_Y + 0.5}, {prof[1][0], prof[1][1]}}, SIDES, GILT, 0);
  std::vector<std::pair<double, double>> dome;
  for (size_t k = 1; k < prof.size(); k++) dome.push_back({prof[k][0], prof[k][1]});
  column_ts::lathe(out, 0, 0, dome, SIDES, LEAD, 0);
  const double rTop = prof[RINGS][0];
  const double yTop = prof[RINGS][1];
  column_ts::lathe(out, 0, 0, {{rTop, yTop}, {rTop + 0.5, yTop + 0.1}, {rTop + 0.5, yTop + 0.4}, {rTop - 0.2, yTop + 0.5}}, 24, GILT, 0);
  prism(out, 0, 0, yTop + 0.4, yTop + 0.5, rTop - 0.2, 24, LEAD, 0, rTop - 0.2, true);
  for (int i = 0; i < BAYS; i++) {
    const double a = M_PI + (((double)i + 0.5) / BAYS) * M_PI * 2;
    for (double s : {-1.0, 1.0}) {
      for (int k = 1; k < RINGS; k++) {
        const double da = (s * 0.5) / prof[k][0];
        domePatch(out, a + da, 0.13, (double)k / RINGS, (double)(k + 1) / RINGS, 0.14, GILT);
      }
    }
    // city-hall.ts:246-251 in the panel: the cartouche with its swags, the oculus in a gilt frame
    const double b = a + M_PI / BAYS;
    domePatch(out, b, 0.6, 0.52, 0.585, 0.12, GILT);
    domePatch(out, b, 0.22, 0.47, 0.52, 0.12, GILT);
    domePatch(out, b, 0.55, 0.67, 0.725, 0.1, GILT);
    domePatch(out, b, 0.38, 0.68, 0.715, 0.16, DARK);
  }
  // city-hall.ts:254 the crown: the gilt balustrade round the lantern's foot
  ring(out, rTop + 0.7, yTop + 0.5, 1.2, 0.8, GILT, 24);
  const double lb = yTop + 0.5;
  // city-hall.ts:258-260 the lantern: a lead core, gilt columns at the corners, a gilt entablature with urns over the pairs
  prism(out, 0, 0, lb, lb + 1.6, 3.4, 16, LEAD, 0, 3.4, true);
  const double ly = lb + 1.6;
  prism(out, 0, 0, ly, ly + 5.5, 2.2, 16, LEAD, 0, 2.2, false);
  for (int i = 0; i < 4; i++) {
    const double a = M_PI + ((double)i / 4) * M_PI * 2;
    panel(out, a, 2.22, ly + 0.8, 1.3, 3.4, DARK);
    for (double s : {-1.0, 1.0}) {
      const double pa = a + M_PI / 4;
      const V3 q = at(pa, 3.1, s * 0.55, 0);
      column(out, q[0], q[2], ly, ly + 5.5, 0.26, GILT, colTier(ColumnTier::far));
    }
  }
  column_ts::lathe(out, 0, 0, {{3.3, ly + 5.5}, {3.3, ly + 6.2}, {3.8, ly + 6.4}, {3.8, ly + 6.8}, {3.2, ly + 7.0}}, 16, GILT, 0);
  prism(out, 0, 0, ly + 6.8, ly + 7.0, 3.2, 16, LEAD_DARK, 0, 3.2, true);
  for (int i = 0; i < 4; i++) urn(out, M_PI + (((double)i + 0.5) / 4) * M_PI * 2, 3.2, ly + 7.0, 1.7, 0.9, GILT);
  // city-hall.ts:273-278 the roof, the spire and the finial
  const double ry = ly + 7.0;
  column_ts::lathe(out, 0, 0, {{3.0, ry}, {2.3, ry + 0.8}, {1.5, ry + 1.8}, {1.0, ry + 3.0}}, 16, LEAD_DARK, 0);
  column_ts::lathe(out, 0, 0, {{1.1, ry + 3.0}, {1.15, ry + 3.6}, {0.95, ry + 4.0}}, 8, GILT, 0);
  column_ts::lathe(out, 0, 0, {{0.95, ry + 4.0}, {0.5, ry + 7.0}, {0.14, ry + 10.0}}, 8, LEAD_DARK, 0);
  const double fy = ry + 10.0;
  column_ts::lathe(out, 0, 0, {{0.14, fy}, {0.38, fy + 0.5}, {0.42, fy + 1.0}, {0.16, fy + 1.6}, {0.3, fy + 1.9}, {0.02, fy + 2.2}}, 8, GILT, 0);
}

}  // namespace cityhall

// city-hall.ts:38 San Francisco City Hall: block, colonnades, end pavilions, portico, then the dome stage
inline void cityHall(MeshBuilder& out, const Fit& fit) {
  using namespace cityhall;
  const double hx = std::min(66.0, std::max(50.0, fit.hx));  // city-hall.ts:39
  const double hz = std::min(48.0, std::max(36.0, fit.hz));  // city-hall.ts:40
  const double base = 8;    // city-hall.ts:41
  const double eaves = 25;  // city-hall.ts:42
  const double attic = 28.5;  // city-hall.ts:43
  // city-hall.ts:44-47 the block: base, walls, cornice, attic
  box(out, 0, base / 2, 0, hx, base / 2, hz, RUSTIC, 0);
  box(out, 0, (base + eaves) / 2, 0, hx - 1, (eaves - base) / 2, hz - 1, GRANITE, 0);
  box(out, 0, eaves + 0.7, 0, hx + 0.4, 0.7, hz + 0.4, GRANITE, 0);
  box(out, 0, attic - 1, 0, hx - 0.6, 1.8, hz - 0.6, GRANITE, 0);
  // city-hall.ts:49-75 the rusticated base's courses and arched windows, and the colonnade over it, on every face
  for (int ax = 0; ax < 2; ax++) {
    const bool isX = ax == 0;
    const double len = isX ? hx : hz;
    const double other = isX ? hz : hx;
    // at(u, y, d): x-axis faces take (u, y, s*(other+d)); z-axis faces take (s*(other+d), y, u)
    auto at = [&](double s, double u, double y, double d) -> V3 {
      return isX ? V3{u, y, s * (other + d)} : V3{s * (other + d), y, u};
    };
    for (double s : {-1.0, 1.0}) {
      for (double y = 1.6; y < base; y += 1.6) {
        const V3 q = at(s, 0, y, 0.02);
        box(out, q[0], q[1], q[2], isX ? len : 0.05, 0.06, isX ? 0.05 : len, SHADOW, 0);
      }
      // city-hall.ts:58 the columns of the two-storey colonnade, engaged, with the windows between them
      const int n = (int)jsRound((2 * len - 24) / 5);
      for (int i = 0; i <= n; i++) {
        const double u = -len + 12 + ((2 * len - 24) * i) / n;
        const V3 q = at(s, u, 0, 0.5);
        column(out, q[0], q[2], base + 0.5, eaves - 0.2, 0.55, GRANITE, colOpts(ColumnOrder::doric, ColumnTier::mid));
        if (i < n) {
          const double um = u + (2 * len - 24) / n / 2;
          const V3 w = at(s, um, 0, -0.95);
          for (const auto& yr : {std::array<double, 2>{base + 1.5, base + 7}, std::array<double, 2>{base + 9, eaves - 2}}) {
            box(out, w[0], (yr[0] + yr[1]) / 2, w[2], isX ? 1 : 0.06, (yr[1] - yr[0]) / 2, isX ? 0.06 : 1, DARK, 0);
          }
          const V3 b = at(s, um, 0, 0.03);
          box(out, b[0], base / 2 - 0.3, b[2], isX ? 0.9 : 0.05, 2.2, isX ? 0.05 : 0.9, DARK, 0);
        }
      }
    }
  }
  // city-hall.ts:77-84 the end pavilions, stepping forward on the long fronts, each under a pediment
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      box(out, sx * (hx - 7), (base + eaves) / 2, sz * (hz + 0.8), 7, (eaves + base) / 2, 1.2, GRANITE, 0);
    }
    const double x0 = sx > 0 ? hx - 14 : -hx;
    const double x1 = sx > 0 ? hx : -hx + 14;
    pediment(out, x0, x1, -hz - 2, eaves + 1.4, 4.2, 2, DEEP);
  }
  // city-hall.ts:86-96 the centre: the portico of six columns, its pediment, the doors behind it
  const double pz = -hz - 5;
  // city-hall.ts:88 the wall behind the columns, in the portico's shade
  box(out, 0, (base + eaves) / 2, -hz - 1.1, 14.5, (eaves - base) / 2, 0.1, SHADOW, 0);
  // city-hall.ts:90 the six of the portico are the building's face: the near tier, Doric as they are
  for (int i = 0; i < 6; i++) column(out, -12.5 + i * 5, pz, base, eaves, 0.9, GRANITE, colOpts(ColumnOrder::doric, ColumnTier::near));
  box(out, 0, eaves + 0.9, pz + 2.5, 15, 0.9, 3.5, GRANITE, 0);
  box(out, 0, eaves - 0.15, pz - 1.02, 15, 0.15, 0.02, SHADOW, 0);  // city-hall.ts:92
  box(out, 0, base / 2, pz + 2.5, 15, base / 2, 3.5, RUSTIC, 0);
  pediment(out, -15, 15, pz - 1, eaves + 1.8, 7, 4, DEEP);  // city-hall.ts:94
  box(out, 0, eaves + 1.95, pz - 1.1, 15.3, 0.15, 0.1, GRANITE, 0);  // city-hall.ts:95
  for (double x : {-5.0, 0.0, 5.0}) box(out, x, 3.6, -hz - 0.05, 1.6, 3.2, 0.06, DARK, 0);  // city-hall.ts:96
  domeStage(out);  // city-hall.ts:97
}

}  // namespace geo
