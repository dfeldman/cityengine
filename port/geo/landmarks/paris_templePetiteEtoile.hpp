// landmarks/paris/protestant.ts — templePetiteEtoile (81 rue Anatole-France, Levallois-Perret). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templePetiteEtoile_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2076-2099 the ring (way/64623212), front on rue Anatole-France
const std::vector<EN> PE_RING_V = {EN{-3516.1, 3600.9}, EN{-3516.3, 3600.7}, EN{-3504.6, 3581.3}, EN{-3491.8, 3589.0}, EN{-3503.5, 3608.4}};
constexpr EN PE_FA = {-3503.5, 3608.4}, PE_FB = {-3491.8, 3589.0};     // protestant.ts:2079 front, viewer's right to left
const Rgb PE_CREAM = {0.88, 0.82, 0.66};        // protestant.ts:2080
const Rgb PE_BRICK = {0.62, 0.29, 0.19};        // protestant.ts:2081
const Rgb PE_MEUL = {0.62, 0.55, 0.40};         // protestant.ts:2082
const Rgb PE_SLATE = {0.22, 0.25, 0.31};        // protestant.ts:2083
const Rgb PE_WOOD = {0.24, 0.13, 0.09};         // protestant.ts:2084
const Rgb PE_IRON = {0.07, 0.07, 0.08};         // protestant.ts:2085
const Rgb PE_GLASS = {0.15, 0.19, 0.27};        // protestant.ts:2086
constexpr double PE_EAVE = 4.6;                 // protestant.ts:2087 wall top under the sweeping roof
constexpr double PE_APEX_U = 6.5, PE_APEX = 13.5;   // protestant.ts:2088 nave ridge: u from the viewer's right, height
const std::array<std::array<double, 2>, 4> PE_PROF = {{{-0.4, 4.7}, {PE_APEX_U, PE_APEX}, {11.0, 8.2}, {15.5, 4.6}}};   // protestant.ts:2089 roof profile (u, y)
constexpr double PE_FRONT_OH = 0.6;             // protestant.ts:2090 roof lip beyond the front wall
constexpr double PE_TR_V = -5.5, PE_TR_HW = 5.3, PE_TR_Y = 11.6, PE_TR_OH = 0.5;   // protestant.ts:2091 cross-gable: ridge line v, half width, ridge height
constexpr double PE_SPIRE_Y0 = 13.2, PE_BELFRY_TOP = 15.2, PE_SPIRE_TIP = 22.0, PE_SPIRE_R = 1.0;   // protestant.ts:2092
constexpr double PE_PORTAL_U = 11.6, PE_PORTAL_W = 2.5, PE_PORTAL_H = 5.0, PE_ARCH_W = 3.6;   // protestant.ts:2093
constexpr double PE_WIN_W = 2.3, PE_WIN_Y0 = 5.7, PE_WIN_H = 5.2;   // protestant.ts:2094
constexpr double PE_LWIN_U = 16.5, PE_LWIN_W = 3.4;   // protestant.ts:2095
constexpr double PE_RAIL_V = 1.0, PE_RAIL_H = 1.1, PE_RAIL_STEP = 0.3;   // protestant.ts:2096

}  // namespace templePetiteEtoile_ts

// protestant.ts:2100 templePetiteEtoile
inline void templePetiteEtoile(MeshBuilder& out, const Fit& fit) {
  using namespace templePetiteEtoile_ts;
  const enframe::Frame F = enframe::registerRing(PE_RING_V, fit);   // protestant.ts:2101
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:2101
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2102 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({PE_FB[0] - PE_FA[0], PE_FB[1] - PE_FA[1]});   // protestant.ts:2103
  const EN fu = {(PE_FB[0] - PE_FA[0]) / L, (PE_FB[1] - PE_FA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:2104
  auto EN_ = [&](double u, double v) -> EN { return {PE_FA[0] + fu[0] * u + fn[0] * v, PE_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:2105 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:2106
  const double W = L;   // protestant.ts:2107
  double D = 0;   // protestant.ts:2108
  for (const EN& q : PE_RING_V) D = jsMax(D, -((q[0] - PE_FA[0]) * fn[0] + (q[1] - PE_FA[1]) * fn[1]));
  const V3 hF = {fn[0], fn[1], 0}, hB = {-fn[0], -fn[1], 0}, hL = {fu[0], fu[1], 0}, hR = {-fu[0], -fu[1], 0};   // protestant.ts:2109
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:2110
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hF);
  };
  auto side = [&](double v0, double v1, double y0, double y1, double u, const Rgb& col) {   // protestant.ts:2112 on the left flank (u = W), facing +u
    poly({P(u, v0, y0), P(u, v1, y0), P(u, v1, y1), P(u, v0, y1)}, col, hL);
  };
  auto profY = [&](double u) -> double {   // protestant.ts:2114
    for (size_t i = 0; i + 1 < PE_PROF.size(); i++) {
      const double a = PE_PROF[i][0], ya = PE_PROF[i][1], b = PE_PROF[i + 1][0], yb = PE_PROF[i + 1][1];
      if (u <= b) return ya + ((yb - ya) * (u - a)) / (b - a);
    }
    return PE_PROF[PE_PROF.size() - 1][1];
  };

  // ---- body: stucco walls to the eaves, then the gable walls under the profile   (protestant.ts:2123)
  pr(PE_RING_V, 0, PE_EAVE, tone(PE_CREAM, 0.95), PE_SLATE, 0.8, 0.04);   // protestant.ts:2124
  {   // protestant.ts:2125
    const double y0 = profY(0) - 0.15;
    auto wall = [&](double v, const V3& h) {   // protestant.ts:2126
      poly({P(0, v, PE_EAVE - 0.1), P(0, v, y0), P(PE_APEX_U, v, PE_APEX - 0.15), P(11.0, v, 8.05), P(15.5, v, PE_EAVE), P(15.5, v, PE_EAVE - 0.1)}, tone(PE_CREAM, 1.0), h);
    };
    wall(0.03, hF);   // protestant.ts:2127
    poly({P(0, 0, PE_EAVE - 0.1), P(0, -D, PE_EAVE - 0.1), P(0, -D, y0), P(0, 0, y0)}, tone(PE_CREAM, 0.9), hR);   // protestant.ts:2128 right wall up to the steep slope's foot
    poly({P(0, -D - 0.03, PE_EAVE - 0.1), P(0, -D - 0.03, y0), P(PE_APEX_U, -D - 0.03, PE_APEX - 0.15), P(11.0, -D - 0.03, 8.05), P(15.5, -D - 0.03, PE_EAVE), P(15.5, -D - 0.03, PE_EAVE - 0.1)}, tone(PE_CREAM, 0.95), hB);   // protestant.ts:2129
  }

  // ---- roofs: the swept nave roof (profile across, ridge along the depth)   (protestant.ts:2131)
  const double vF = PE_FRONT_OH, vR = -D - 0.4;   // protestant.ts:2132
  for (size_t i = 0; i + 1 < PE_PROF.size(); i++) {   // protestant.ts:2133
    const double a = PE_PROF[i][0], ya = PE_PROF[i][1], b = PE_PROF[i + 1][0], yb = PE_PROF[i + 1][1];
    const bool right = i == 0;   // protestant.ts:2134
    // protestant.ts:2135 TS `nx` (outward lean) only feeds the hint as `1 + 0 * nx`, which is 1 for finite nx
    const double s = right ? -0.6 : 0.6;
    poly({P(a, vF, ya), P(b, vF, yb), P(b, vR, yb), P(a, vR, ya)}, right ? tone(PE_SLATE, 1.08) : tone(PE_SLATE, 0.9 + 0.06 * double(i)), V3{fu[0] * s, fu[1] * s, 1.0});   // protestant.ts:2136
  }
  for (size_t i = 0; i + 1 < PE_PROF.size(); i++) {   // protestant.ts:2137 barge boards along the front lip
    const double a = PE_PROF[i][0], ya = PE_PROF[i][1], b = PE_PROF[i + 1][0], yb = PE_PROF[i + 1][1];
    poly({P(a, vF + 0.04, ya), P(b, vF + 0.04, yb), P(b, vF + 0.04, yb - 0.4), P(a, vF + 0.04, ya - 0.4)}, PE_WOOD, hF);   // protestant.ts:2138
  }
  poly({P(15.5, -D, PE_EAVE + 0.1), P(W + 0.3, -D, PE_EAVE - 0.3), P(W + 0.3, -PE_TR_HW * 2 + PE_TR_V + 1.6, PE_EAVE - 0.3), P(15.5, -PE_TR_HW * 2 + PE_TR_V + 1.6, PE_EAVE + 0.1)}, tone(PE_SLATE, 0.95), V3{fu[0] * 0.3, fu[1] * 0.3, 1.0});   // protestant.ts:2141

  // ---- the cross-gable on the left flank, ridge along u from the nave to the flank   (protestant.ts:2143)
  {   // protestant.ts:2144
    const double hw = PE_TR_HW + PE_TR_OH, uE = W + 0.4, y0 = PE_EAVE - 0.2;
    poly({P(PE_APEX_U - 0.6, PE_TR_V, PE_TR_Y), P(uE, PE_TR_V, PE_TR_Y), P(uE, PE_TR_V + hw, y0), P(PE_APEX_U - 0.6, PE_TR_V + hw, y0)}, tone(PE_SLATE, 1.0), V3{fn[0] * 0.6, fn[1] * 0.6, 1.0});   // protestant.ts:2145
    poly({P(uE, PE_TR_V, PE_TR_Y), P(PE_APEX_U - 0.6, PE_TR_V, PE_TR_Y), P(PE_APEX_U - 0.6, PE_TR_V - hw, y0), P(uE, PE_TR_V - hw, y0)}, tone(PE_SLATE, 0.88), V3{-fn[0] * 0.6, -fn[1] * 0.6, 1.0});   // protestant.ts:2146
    poly({P(W + 0.02, PE_TR_V + PE_TR_HW, PE_EAVE - 0.1), P(W + 0.02, PE_TR_V - PE_TR_HW, PE_EAVE - 0.1), P(W + 0.02, PE_TR_V, PE_TR_Y - 0.15)}, tone(PE_CREAM, 1.0), hL);   // protestant.ts:2147
    for (const double s : {-1.0, 1.0}) poly({P(uE + 0.03, PE_TR_V + s * hw, y0), P(uE + 0.03, PE_TR_V, PE_TR_Y), P(uE + 0.03, PE_TR_V, PE_TR_Y - 0.4), P(uE + 0.03, PE_TR_V + s * hw, y0 - 0.4)}, PE_WOOD, hL);   // protestant.ts:2148
    // oculus with a brick ring and tracery   (protestant.ts:2149)
    const double cy = 7.3;   // protestant.ts:2150
    auto ring = [&](double r, double off, const Rgb& col) {   // protestant.ts:2150
      std::vector<V3> pts;
      for (int i = 0; i < 20; i++) { const double a = (double(i) / 20) * protestant_ts::PI * 2; pts.push_back(P(W + off, PE_TR_V + r * jsCos(a), cy + r * jsSin(a))); }
      poly(pts, col, hL);
    };
    ring(1.4, 0.04, PE_BRICK); ring(1.05, 0.07, tone(PE_CREAM, 1.1)); ring(0.85, 0.1, PE_GLASS);   // protestant.ts:2154
    for (const double a : {0.0, protestant_ts::PI / 2}) {   // protestant.ts:2155
      const double c = jsCos(a), s = jsSin(a), V = PE_TR_V;
      poly({P(W + 0.12, V - 0.82 * c - 0.03 * s, cy - 0.82 * s + 0.03 * c), P(W + 0.12, V + 0.82 * c - 0.03 * s, cy + 0.82 * s + 0.03 * c), P(W + 0.12, V + 0.82 * c + 0.03 * s, cy + 0.82 * s - 0.03 * c), P(W + 0.12, V - 0.82 * c + 0.03 * s, cy - 0.82 * s - 0.03 * c)}, tone(PE_CREAM, 1.1), hL);
    }
  }

  // ---- plinth of rubble and brick bands on the front and the left flank   (protestant.ts:2158)
  band(0, W, 0, 1.0, 0.05, PE_MEUL); band(0, W, 1.0, 2.5, 0.05, PE_BRICK);   // protestant.ts:2159
  side(0, -D, 0, 1.0, W + 0.03, PE_MEUL); side(0, -D, 1.0, 2.5, W + 0.03, PE_BRICK);   // protestant.ts:2160
  for (double y = 1.0; y < 2.5; y += 0.3) band(0, W, y, y + 0.03, 0.06, tone(PE_BRICK, 0.8));   // protestant.ts:2161

  // ---- the nave window, pointed, in a brick surround, with a sill panel and an awning over the grilled windows   (protestant.ts:2162)
  {   // protestant.ts:2163
    const EN c = EN_(PE_APEX_U + 0.15, 0);
    protestant_ts::ogive(T, c, fu, fn, PE_WIN_Y0 - 0.5, PE_WIN_W + 1.2, PE_WIN_H + 1.1, PE_BRICK, 0.04);   // protestant.ts:2164
    protestant_ts::gothicWindow(T, c, fu, fn, PE_WIN_Y0, PE_WIN_W, PE_WIN_H, 3, tone(PE_CREAM, 1.12), PE_GLASS);   // protestant.ts:2165
    band(PE_APEX_U + 0.15 - 1.3, PE_APEX_U + 0.15 + 1.3, 4.6, 5.2, 0.08, tone(PE_CREAM, 1.1));   // protestant.ts:2166
    const double au = PE_APEX_U + 0.15;   // protestant.ts:2167
    poly({P(au - 1.7, 1.3, 3.9), P(au + 1.7, 1.3, 3.9), P(au + 1.7, 0.0, 4.5), P(au - 1.7, 0.0, 4.5)}, tone(PE_SLATE, 1.1), V3{fn[0] * 0.5, fn[1] * 0.5, 1.0});   // protestant.ts:2168
    for (const double s : {-1.0, 1.0}) poly({P(au + s * 1.7, 1.3, 3.9), P(au + s * 1.7, 0.0, 4.5), P(au + s * 1.7, 0.0, 3.9)}, PE_SLATE, V3{fu[0] * s, fu[1] * s, 0.0});   // protestant.ts:2169
    const double wy0 = 1.3, wy1 = 2.8;   // protestant.ts:2170
    band(au - 1.6, au + 1.6, wy0 - 0.15, wy1 + 0.15, 0.08, tone(PE_CREAM, 1.12)); band(au - 1.5, au + 1.5, wy0, wy1, 0.12, PE_GLASS);   // protestant.ts:2171
    for (int k = 1; k < 6; k++) band(au - 1.5 + (3 * k) / 6.0 - 0.03, au - 1.5 + (3 * k) / 6.0 + 0.03, wy0, wy1, 0.15, PE_IRON);   // protestant.ts:2172
    band(au - 1.5, au + 1.5, (wy0 + wy1) / 2 - 0.03, (wy0 + wy1) / 2 + 0.03, 0.15, PE_IRON);   // protestant.ts:2173
  }

  // ---- the portal: brick pointed arch, scrolled iron gate   (protestant.ts:2175)
  {   // protestant.ts:2176
    const EN c = EN_(PE_PORTAL_U, 0);
    protestant_ts::ogive(T, c, fu, fn, 0.4, PE_ARCH_W, PE_PORTAL_H + 0.8, PE_BRICK, 0.1);   // protestant.ts:2177
    protestant_ts::ogive(T, c, fu, fn, 0.5, PE_PORTAL_W, PE_PORTAL_H, PE_GLASS, 0.16);   // protestant.ts:2178
    for (int k = -4; k <= 4; k++) { const double uu = PE_PORTAL_U + (k * PE_PORTAL_W) / 9.5, hh = 3.4 - std::fabs(double(k)) * 0.28; band(uu - 0.025, uu + 0.025, 0.5, 0.5 + hh, 0.2, PE_IRON); }   // protestant.ts:2179
    band(PE_PORTAL_U - PE_PORTAL_W / 2, PE_PORTAL_U + PE_PORTAL_W / 2, 3.3, 3.38, 0.21, PE_IRON);   // protestant.ts:2180
    band(PE_PORTAL_U - 0.03, PE_PORTAL_U + 0.03, 0.5, 5.0, 0.21, PE_IRON);   // protestant.ts:2181
    band(PE_PORTAL_U - PE_ARCH_W / 2 - 0.1, PE_PORTAL_U + PE_ARCH_W / 2 + 0.1, 1.0, 2.5, 0.07, PE_BRICK);   // protestant.ts:2182 brick band returns under the arch
  }

  // ---- grilled windows left of the portal, small brick squares in the stucco   (protestant.ts:2184)
  {   // protestant.ts:2185
    const double wy0 = 1.4, wy1 = 2.9, a = PE_LWIN_U - PE_LWIN_W / 2, b = PE_LWIN_U + PE_LWIN_W / 2;
    band(a - 0.15, b + 0.15, wy0 - 0.15, wy1 + 0.15, 0.08, tone(PE_CREAM, 1.12)); band(a, b, wy0, wy1, 0.12, PE_GLASS);
    for (int k = 1; k < 8; k++) band(a + ((b - a) * k) / 8 - 0.025, a + ((b - a) * k) / 8 + 0.025, wy0, wy1, 0.15, PE_IRON);   // protestant.ts:2186
    band(a, b, (wy0 + wy1) / 2 - 0.03, (wy0 + wy1) / 2 + 0.03, 0.15, PE_IRON);   // protestant.ts:2187
    for (const std::array<double, 2>& uy : std::array<std::array<double, 2>, 4>{{{3.6, 8.4}, {9.7, 9.9}, {19.5, 3.3}, {13.9, 6.4}}}) band(uy[0] - 0.3, uy[0] + 0.3, uy[1] - 0.3, uy[1] + 0.3, 0.06, PE_BRICK);   // protestant.ts:2188
    poly({P(0, 1.1, 3.4), P(2.6, 1.1, 3.4), P(2.6, 0, 4.2), P(0, 0, 4.2)}, tone(PE_SLATE, 1.1), V3{fn[0] * 0.5, fn[1] * 0.5, 1.0});   // protestant.ts:2189 little lean-to hood at the right end
  }

  // ---- iron railing on the pavement edge, brick wall stub at the left   (protestant.ts:2192)
  for (double u = 0.1; u < W; u += PE_RAIL_STEP) band(u - 0.02, u + 0.02, 0.2, PE_RAIL_H, PE_RAIL_V, PE_IRON);   // protestant.ts:2193
  band(0, W, PE_RAIL_H - 0.1, PE_RAIL_H - 0.04, PE_RAIL_V + 0.01, PE_IRON); band(0, W, 0.25, 0.31, PE_RAIL_V + 0.01, PE_IRON);   // protestant.ts:2194
  pr({EN_(14.0, PE_RAIL_V - 0.15), EN_(W, PE_RAIL_V - 0.15), EN_(W, PE_RAIL_V + 0.15), EN_(14.0, PE_RAIL_V + 0.15)}, 0, 0.85, PE_BRICK, tone(PE_BRICK, 1.1));   // protestant.ts:2195

  // ---- slate spire at the crossing: square belfry with louvres, eight faces to a cross   (protestant.ts:2197)
  {   // protestant.ts:2198
    const EN sc = EN_(PE_APEX_U, PE_TR_V);
    pr(protestant_ts::rectPoly(sc, PE_SPIRE_R * 1.1, 8), PE_SPIRE_Y0, PE_BELFRY_TOP, tone(PE_SLATE, 1.1), tone(PE_SLATE, 0.9));   // protestant.ts:2199
    const std::vector<EN> ring8 = protestant_ts::rectPoly(sc, PE_SPIRE_R * 1.05, 8);   // protestant.ts:2200
    for (size_t i = 0; i < 8; i++) {   // protestant.ts:2201
      const EN p = ring8[i], q = ring8[(i + 1) % 8];
      const double mx = (p[0] + q[0]) / 2 - sc[0], my = (p[1] + q[1]) / 2 - sc[1];
      poly({V3{p[0], p[1], PE_BELFRY_TOP - 0.1}, V3{q[0], q[1], PE_BELFRY_TOP - 0.1}, V3{sc[0], sc[1], PE_SPIRE_TIP}}, i % 2 ? tone(PE_SLATE, 0.92) : tone(PE_SLATE, 1.08), V3{mx, my, 0.15});   // protestant.ts:2202-2203
    }
    const std::vector<EN> ring4 = protestant_ts::rectPoly(sc, PE_SPIRE_R * 0.7, 4);   // protestant.ts:2204 louvres: dark panels on the belfry faces
    for (size_t i = 0; i < 4; i++) {   // protestant.ts:2205
      const EN p = ring4[i], q = ring4[(i + 1) % 4];
      poly({V3{p[0], p[1], PE_SPIRE_Y0 + 0.9}, V3{q[0], q[1], PE_SPIRE_Y0 + 0.9}, V3{q[0], q[1], PE_BELFRY_TOP - 0.5}, V3{p[0], p[1], PE_BELFRY_TOP - 0.5}}, PE_WOOD, V3{(p[0] + q[0]) / 2 - sc[0], (p[1] + q[1]) / 2 - sc[1], 0.0});
    }
    pr(protestant_ts::rectPoly(sc, 0.05, 4), PE_SPIRE_TIP, PE_SPIRE_TIP + 1.1, PE_IRON, PE_IRON);   // protestant.ts:2208
  }
}

}  // namespace geo
