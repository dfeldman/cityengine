// landmarks/paris/versailles/minor/bassins-saisons.ts — the four Seasons basins of the Parc de Versailles: a stone curb round OSM's water, a
// rock island and (stand-ins off) the god's group. Complete line-by-line port; `// bassins-saisons.ts:N` tags. Names live in geo::bassins_saisons_ts.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"
#include "paris_versailles_gilt_kit.hpp"

namespace geo {
namespace bassins_saisons_ts {

using R2 = std::vector<std::array<double, 2>>;

// bassins-saisons.ts:15-21 Season
struct Rock { double r, h, seed; };
struct God { double h; int cherubs; };
struct Season { Rock rock; God god; R2 ring; };

// bassins-saisons.ts:24-37 SEASONS
inline const Season& seasonOf(int k) {
  static const Season S[4] = {
    {{3.0, 0.35, 3}, {1.2, 3},
     {{-7.84, 4.64}, {2.28, 8.92}, {4.60, 7.98}, {8.74, -2.37}, {7.83, -4.68}, {-2.25, -8.85}, {-4.56, -7.77}, {-8.78, 2.14}}},
    {{3.0, 0.35, 5}, {1.2, 3},
     {{-8.22, 4.19}, {-8.90, 2.45}, {-4.08, -8.10}, {-2.30, -8.82}, {8.21, -4.25}, {8.86, -2.58}, {4.05, 8.22}, {2.38, 8.88}}},
    {{2.6, 0.35, 8}, {1.1, 3},
     {{-0.60, 7.38}, {2.55, 7.00}, {4.68, 5.78}, {6.26, 3.91}, {7.11, 1.61}, {6.91, -1.68}, {5.81, -3.87}, {4.02, -5.55}, {2.68, -6.23}, {0.28, -6.69}, {-2.15, -6.32}, {-4.30, -5.13}, {-5.42, -3.98}, {-6.57, -1.82}, {-6.92, 0.61}, {-6.41, 3.00}, {-4.95, 5.26}, {-2.97, 6.70}}},
    {{2.7, 0.35, 11}, {1.3, 2},
     {{-5.11, 5.74}, {-3.12, 6.99}, {-0.84, 7.58}, {1.52, 7.44}, {3.72, 6.61}, {5.56, 5.15}, {6.88, 3.21}, {7.55, 0.95}, {7.51, -1.41}, {6.74, -3.63}, {5.35, -5.52}, {3.35, -6.96}, {0.99, -7.69}, {-1.47, -7.64}, {-3.79, -6.81}, {-5.73, -5.30}, {-7.09, -3.25}, {-7.74, -0.89}, {-7.60, 1.57}, {-6.70, 3.86}}}};
  return S[k];
}
enum { BACCHUS = 0, CERES = 1, FLORE = 2, SATURNE = 3 };

// bassins-saisons.ts:41-42 the procedural stand-ins, all off
constexpr bool STANDIN_GOD[4] = {false, false, false, false};
constexpr bool STANDIN_CHERUBS[4] = {false, false, false, false};

// bassins-saisons.ts:45-52 tunables
constexpr double CURB_OUT = 0.55, CURB_H = 0.32, CURB_DEPTH = 0.3;
constexpr double COPE_OVER = 0.05, COPE_H = 0.07;
constexpr double WATER_DROP[4] = {0.30, 0.46, 0.50, 0.38};
constexpr double ISLE_R = 1.9, ISLE_H = 0.2;
constexpr int ISLE_N = 11;
constexpr double CAP_R = 1.6, CAP_DEPTH = 0.03;
constexpr double CHERUB_H = 0.55, CHERUB_R = 1.0;
inline const Rgb STONE = hex("#c9c3b2"), LEAD = hex("#7d6a36"), GOLD = hex("#d4a82e");
inline const Rgb ISLE_ROCK = hex("#2a2622"), WET = hex("#060d12");

// bassins-saisons.ts:54
inline Ring grow(const R2& ring, double d) {
  Ring r;
  for (const auto& p : ring) { const double x = p[0], z = p[1]; const double l = jsOr1(jsHypot({x, z})); r.push_back({x * (1 + d / l), z * (1 + d / l)}); }
  return r;
}

// bassins-saisons.ts:60
inline void wall(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, bool inward) {
  const size_t n = ring.size();
  for (size_t i = 0; i < n; i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % n];
    const double dx = b.x - a.x, dz = b.z - a.z, l = jsOr1(jsHypot({dx, dz}));
    const double s = inward ? -1 : 1;
    const double nx = (dz / l) * s, nz = (-dx / l) * s;
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {nx, 0, nz}, UVQ, c, FIXED);
  }
}

// bassins-saisons.ts:71
inline void season(MeshBuilder& out, const Fit& fit, int key) {
  const Season& s = seasonOf(key);
  const double y = fit.grade.value_or(0);
  Ring wr;
  for (const auto& p : s.ring) wr.push_back({p[0], p[1]});
  const Ring water = monuments::ccw(wr);
  R2 w;
  for (const P2& p : water) w.push_back({p.x, p.z});
  const Ring outer = monuments::ccw(grow(w, CURB_OUT)), cope = monuments::ccw(grow(w, CURB_OUT + COPE_OVER));
  // bassins-saisons.ts:79-82 the curb
  wall(out, outer, y, y + CURB_H, STONE, false);
  wall(out, cope, y + CURB_H - COPE_H, y + CURB_H, shade(STONE, 1.05), false);
  const Ring wrev(water.rbegin(), water.rend());
  capPolygonWithHoles(out, {cope, wrev}, y + CURB_H, shade(STONE, 1.08), FIXED);
  wall(out, water, y - CURB_DEPTH, y + CURB_H, shade(STONE, 0.82), true);
  // bassins-saisons.ts:84-87 the island
  const double wl = y - WATER_DROP[key];
  Ring capr;
  for (int i = 0; i < 14; i++) capr.push_back({jsCos((double)i / 14 * 2 * M_PI) * CAP_R, jsSin((double)i / 14 * 2 * M_PI) * CAP_R});
  capPolygonWithHoles(out, {monuments::ccw(capr)}, wl - CAP_DEPTH, WET, FIXED);
  const Rock& R = s.rock;
  gilt_kit_ts::rockPile(out, 0, wl - 0.1, 0, R.r * ISLE_R / 3, ISLE_H, ISLE_ROCK, R.seed, ISLE_N);
  // bassins-saisons.ts:92-104 the stand-in group (off)
  const double y0 = wl + ISLE_H, H = s.god.h;
  auto lie = [&](double x0, double z0, double x1, double z1, double ry0, double ry1, double r, const Rgb& c) { beam(out, {x0, y0 + ry0, z0}, {x1, y0 + ry1, z1}, r, c); };
  if (STANDIN_GOD[key]) {
    lie(-0.9, 0.1, 0.5, -0.1, 0.18, 0.3, 0.26, LEAD);
    lie(0.5, -0.1, 1.0, -0.45, 0.3, 0.1, 0.12, LEAD);
    lie(-0.5, 0.0, -0.1, 0.1, 0.4, H * 0.75, 0.1, GOLD);
    prism(out, -0.95, 0.15, y0 + 0.18, y0 + 0.18 + H * 0.28, 0.14, 8, GOLD, FIXED, 0.12);
  }
  for (int i = 0; STANDIN_CHERUBS[key] && i < s.god.cherubs; i++) {
    const double a = ((double)i / s.god.cherubs) * M_PI * 2 + 0.9, cx = jsCos(a) * CHERUB_R * 1.3, cz = jsSin(a) * CHERUB_R * 1.3;
    lie(cx - 0.2, cz, cx + 0.2, cz + 0.1, 0.12, 0.2, 0.1, LEAD);
    prism(out, cx - 0.28, cz, y0 + 0.12, y0 + 0.12 + CHERUB_H * 0.4, 0.09, 7, GOLD, FIXED, 0.07);
  }
}

}  // namespace bassins_saisons_ts

// bassins-saisons.ts:106-109
inline void versaillesBassinBacchus(MeshBuilder& out, const Fit& fit) { bassins_saisons_ts::season(out, fit, bassins_saisons_ts::BACCHUS); }
inline void versaillesBassinCeres(MeshBuilder& out, const Fit& fit) { bassins_saisons_ts::season(out, fit, bassins_saisons_ts::CERES); }
inline void versaillesBassinFlore(MeshBuilder& out, const Fit& fit) { bassins_saisons_ts::season(out, fit, bassins_saisons_ts::FLORE); }
inline void versaillesBassinSaturne(MeshBuilder& out, const Fit& fit) { bassins_saisons_ts::season(out, fit, bassins_saisons_ts::SATURNE); }

}  // namespace geo
