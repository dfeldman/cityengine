// lmT27: sf/ms-gardens.ts (msGardens). Line-by-line; `// ms-gardens.ts:N` tags. Names in geo::lmt27_gardens_ts.
// Plants are out.decks pushes (MeshBuilder::decks). Generic helpers are called as (name)(args) to dodge ADL.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "sf_pier39.hpp"
#include "sf_lmt10_stairs.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt27_gardens_ts {

// moscone-south.ts:101 LEVELS (DECK_H = 4, yerba-buena.ts:86)
inline constexpr double DECK_H = 4;
struct Levels { double street = 0, garden = DECK_H, mezzanine = DECK_H * 1.5, wall = DECK_H * 2, upper = DECK_H * 3; };
inline const Levels LEVELS{};

inline const double CONC = surfaceTag("concrete");  // :102
inline const Rgb PAVING{0.79, 0.77, 0.72}, PAVING_DK{0.64, 0.62, 0.58}, PRECAST{0.82, 0.81, 0.78}, PRECAST_DK{0.55, 0.54, 0.52};
inline const Rgb LAWN{0.35, 0.53, 0.26}, LAWN_DK{0.27, 0.43, 0.2}, RED_PAVING{0.65, 0.33, 0.26}, RED_PAVING_DK{0.52, 0.25, 0.2};
inline const Rgb WATER{0.27, 0.56, 0.55}, WATER_DK{0.18, 0.41, 0.42}, PLAY_BLUE{0.62, 0.76, 0.82}, PLAY_GREEN{0.6, 0.72, 0.5}, BED{0.3, 0.34, 0.22};

// :117
inline const double AX = M_PI / 4;
inline const double UX = jsCos(AX);
inline const double UZ = jsSin(AX);
inline const double VX = jsSin(AX);
inline const double VZ = -jsCos(AX);

// :129 / :131
inline P2 at(double u, double v) { return {UX * u + VX * v, UZ * u + VZ * v}; }
struct UV_ { double u, v; };
inline UV_ uvOf(const P2& p) { return {p.x * UX + p.z * UZ, p.x * VX + p.z * VZ}; }

// :139 PARK_RING
inline const Ring PARK_RING = {
  {-11.9, -49.4}, {-14.2, -51.1}, {-17.1, -52.5}, {-20.3, -53.6}, {-23.8, -54.2}, {-27.9, -54.2},
  {-31.8, -53.4}, {-35.0, -52.2}, {-37.5, -50.7}, {-40.6, -47.5}, {-43.1, -45.1}, {-43.4, -42.8},
  {-44.1, -40.0}, {-45.4, -37.6}, {-46.9, -35.8}, {-49.0, -34.0}, {-50.9, -33.1}, {-52.7, -32.3},
  {-56.1, -31.8}, {-57.7, -31.9}, {-59.9, -32.3}, {-62.2, -32.4}, {-65.3, -31.8}, {-67.3, -31.0},
  {-69.6, -29.3}, {-71.3, -27.6}, {-72.9, -25.0}, {-73.6, -21.9}, {-73.7, -20.0}, {-73.5, -16.4},
  {-73.1, -14.4}, {-72.4, -12.1}, {-72.0, -11.4}, {-74.5, -9.7}, {-71.9, -7.0}, {-62.6, 4.3},
  {-61.2, 5.7}, {-60.7, 6.3}, {-59.2, 7.7}, {-53.7, 12.7}, {-47.3, 6.3}, {-18.0, 35.8}, {-15.1, 32.7},
  {-13.4, 30.0}, {-11.2, 27.9}, {-9.4, 29.6}, {-7.4, 31.6}, {-8.6, 32.7}, {-5.4, 35.8}, {-2.2, 39.0},
  {12.6, 53.9}, {13.0, 54.2}, {13.7, 53.7}, {74.5, -5.7}, {69.0, -11.4}, {64.3, -15.9}, {39.8, 9.1},
  {-8.5, -39.5}, {-10.0, -45.2},
};

// :157 JOIN
struct Join { double v, u0, u1; int i; };
inline Join computeJoin() {
  bool have = false;
  Join best{0, 0, 0, 0};
  for (int i = 0; i < (int)PARK_RING.size(); i++) {
    const UV_ a = uvOf(PARK_RING[i]);
    const UV_ b = uvOf(PARK_RING[(i + 1) % PARK_RING.size()]);
    if (std::abs(a.v - b.v) > 1) continue;
    if (std::abs(a.u - b.u) < 20) continue;
    const double v = (a.v + b.v) / 2;
    if (v > 0 || (have && v > best.v)) continue;
    best = {v, jsMin(a.u, b.u), jsMax(a.u, b.u), i};
    have = true;
  }
  return best;
}
inline const Join JOIN = computeJoin();

// :180
inline constexpr double FLOOR_R = 9.5, RIM_R = 22, MEZ_R = 27;

// :184
inline const double CU = (JOIN.u0 + JOIN.u1) / 2;
inline const double CV = JOIN.v + MEZ_R;
inline const P2 C = at(CU, CV);

// :189
inline P2 pol(double t, double r) { return {C.x + jsCos(t * M_PI * 2) * r, C.z + jsSin(t * M_PI * 2) * r}; }

// :193
inline const double NE = AX / (M_PI * 2);

// :200
inline const double T_HALF = jsAcos((JOIN.u1 - CU) / MEZ_R) / (M_PI * 2);
inline const double WALL_T0 = NE - T_HALF;
inline const double JOIN_T0 = NE + T_HALF;
inline const double JOIN_T1 = NE + jsAcos((JOIN.u0 - CU) / MEZ_R) / (M_PI * 2);
inline const double WALL_T1 = JOIN_T1;

// :209
inline constexpr double ESP_W = 0.055;
inline const std::array<std::array<double, 2>, 2> ESP = {{{WALL_T0, WALL_T0 + ESP_W}, {WALL_T1 - ESP_W, WALL_T1}}};
inline const double TER_T0 = WALL_T0 + ESP_W + 0.012;
inline const double TER_T1 = WALL_T1 - ESP_W - 0.012;
inline std::array<double, 5> computeCuts() {
  std::array<double, 5> c{};
  for (int k = 0; k < 5; k++) c[k] = TER_T0 + ((TER_T1 - TER_T0) * k) / 4;
  return c;
}
inline const std::array<double, 5> CUTS = computeCuts();
inline const std::array<double, 3> STEP_UP = {CUTS[1], CUTS[2], CUTS[3]};
inline const double RAMP_T = NE - T_HALF * 0.25;

// :238
inline Ring (oval)(double cu, double cv, double ru, double rv, int n = 40) {
  Ring r;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    r.push_back(at(cu + jsCos(a) * ru, cv + jsSin(a) * rv));
  }
  return r;
}

// :248
inline Ring (rect)(double u0, double v0, double u1, double v1) { return {at(u0, v0), at(u1, v0), at(u1, v1), at(u0, v1)}; }

// :252
inline Ring (strip)(double u0, double v0, double u1, double v1, double w) {
  const double du = u1 - u0;
  const double dv = v1 - v0;
  const double L = jsOr1(jsHypot({du, dv}));
  const double nu = (-dv / L) * (w / 2);
  const double nv = (du / L) * (w / 2);
  return {at(u0 + nu, v0 + nv), at(u1 + nu, v1 + nv), at(u1 - nu, v1 - nv), at(u0 - nu, v0 - nv)};
}

// :265
inline void (apron)(MeshBuilder& out, const Ring& ring, double yTop, double yBot, const Rgb& c, const Rgb& cD, double tag = CONC) {
  for (int i = 0; i < (int)ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.01) continue;
    const double nx = (b.z - a.z) / L;
    const double nz = -(b.x - a.x) / L;
    out.quad({{{a.x, yBot, a.z}, {b.x, yBot, b.z}, {b.x, yTop, b.z}, {a.x, yTop, a.z}}},
             {nx, 0, nz}, {{{0, 0}, {L / 4, 0}, {L / 4, (yTop - yBot) / 4}, {0, (yTop - yBot) / 4}}},
             i % 2 == 0 ? c : cD, tag);
  }
}

// :281
inline void (arcFace)(MeshBuilder& out, double r, double t0, double t1, double yBot, double yTop, const Rgb& c, bool outward, double tag = CONC) {
  const double seg = jsMax(8, jsMin(96, jsRound(((t1 - t0) * M_PI * 2 * r) / 1.6)));
  const double s = outward ? 1 : -1;
  for (int i = 0; i < (int)seg; i++) {
    const P2 a = pol(t0 + ((t1 - t0) * i) / seg, r);
    const P2 b = pol(t0 + ((t1 - t0) * (i + 1)) / seg, r);
    const double mx = ((a.x + b.x) / 2 - C.x) / r * s;
    const double mz = ((a.z + b.z) / 2 - C.z) / r * s;
    out.quad({{{a.x, yBot, a.z}, {b.x, yBot, b.z}, {b.x, yTop, b.z}, {a.x, yTop, a.z}}},
             {mx, 0, mz}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, tag);
  }
}

// :296
inline Ring (arc)(double r, double t0, double t1) {
  const double seg = jsMax(6, jsMin(96, jsRound((std::abs(t1 - t0) * M_PI * 2 * r) / 1.6)));
  Ring line;
  for (int i = 0; i <= (int)seg; i++) line.push_back(pol(t0 + ((t1 - t0) * i) / seg, r));
  return line;
}

// :304
inline Ring (annulus)(double r0, double r1, double t0, double t1) {
  Ring a = (arc)(r1, t0, t1);
  const Ring b = (arc)(r0, t1, t0);
  a.insert(a.end(), b.begin(), b.end());
  return a;
}

// :308
inline Ring (disc)(double r, int n = 56) {
  Ring o;
  for (int i = 0; i < n; i++) o.push_back(pol((double)i / n, r));
  return o;
}

// :316
inline Ring plazaRing() {
  Ring a = (arc)(MEZ_R, JOIN_T0, JOIN_T1);
  a.push_back(at(JOIN.u0, JOIN.v));
  a.push_back(at(JOIN.u1, JOIN.v));
  return a;
}

// :336 SPLIT
inline int computeSplit() {
  int n = 1;
  const int N = (int)PARK_RING.size();
  while (n < N && uvOf(PARK_RING[(JOIN.i - n + N * 2) % N]).u <= JOIN.u1) n++;
  return n;
}
inline const int SPLIT = computeSplit();

// :343
inline Ring levelTwoRing() {
  const int N = (int)PARK_RING.size();
  Ring ring;
  for (int k = 0; k < SPLIT; k++) ring.push_back(PARK_RING[(JOIN.i - k + N * 2) % N]);
  const UV_ last = uvOf(ring.back());
  ring.push_back(at(JOIN.u1, last.v));
  ring.push_back(at(JOIN.u1, JOIN.v));
  return ring;
}

// :351
inline void levelTwo(MeshBuilder& out) {
  const Ring sw = levelTwoRing();
  capPolygon(out, sw, LEVELS.garden - 0.10, PAVING, CONC, 6);
  capPolygon(out, (disc)(MEZ_R), LEVELS.garden - 0.06, PAVING, CONC, 6);
  (apron)(out, sw, LEVELS.garden - 0.10, LEVELS.street, PRECAST, PRECAST_DK);
  const Ring lawn = (oval)(CU - 39, CV + 15, 11, 12);
  capPolygon(out, (oval)(CU - 39, CV + 15, 13.5, 14.5), LEVELS.garden + 0.09, PAVING_DK, CONC, 4);
  capPolygon(out, lawn, LEVELS.garden + 0.20, LAWN, 0, 6);
  capPolygon(out, (disc)(FLOOR_R), LEVELS.garden + 0.05, LAWN, 0, 6);
  capPolygon(out, (strip)(CU - FLOOR_R - 1, CV, CU + FLOOR_R + 1, CV, 3.4), LEVELS.garden + 0.14, PAVING, CONC, 3);
  capPolygon(out, (strip)(CU, CV - FLOOR_R - 1, CU, CV + FLOOR_R + 1, 3.4), LEVELS.garden + 0.14, PAVING, CONC, 3);
  capPolygon(out, (strip)(CU - 11, CV + 3, CU - 34, CV + 13, 9), LEVELS.garden + 0.14, PAVING, CONC, 4);
}

// :390
inline Ring mezRing() {
  const int N = (int)PARK_RING.size();
  Ring ring;
  for (int k = 0; k < N - SPLIT; k++) ring.push_back(PARK_RING[(JOIN.i + 1 + k) % N]);
  const UV_ last = uvOf(ring.back());
  ring.push_back(at(JOIN.u1, last.v));
  const Ring a = (arc)(MEZ_R, WALL_T0, JOIN_T0);
  ring.insert(ring.end(), a.begin(), a.end());
  return ring;
}

// :417
inline const double GU = JOIN.u1;
inline Ring POND() { return (oval)(GU + 28.4, CV + 46, 5, 12); }
inline Ring PLAY() { return (oval)(GU + 13.4, CV + 21, 7, 6); }
inline std::vector<Ring> sunkRings() {
  Ring a = POND(), b = PLAY();
  std::reverse(a.begin(), a.end());
  std::reverse(b.begin(), b.end());
  return {a, b};
}

// :406
inline void mezzanine(MeshBuilder& out) {
  const Ring ring = mezRing();
  std::vector<Ring> rings{ring};
  for (const Ring& s : sunkRings()) rings.push_back(s);
  capPolygonWithHoles(out, rings, LEVELS.mezzanine - 0.06, PAVING_DK, CONC, 6);
  (apron)(out, ring, LEVELS.mezzanine - 0.06, LEVELS.street, PRECAST, PRECAST_DK);
}

// :435
inline constexpr double TER_RISER = 0.2;
inline constexpr double TER_RUN = RIM_R - FLOOR_R;

inline void amphitheatre(MeshBuilder& out) {
  const double gap = 0.024;
  for (int k = 0; k < 4; k++) {
    lmt10::ArcStairOpts o;
    o.from = CUTS[k] + gap / 2; o.to = CUTS[k + 1] - gap / 2;
    o.anchor = "top"; o.climb = "in"; o.tread = "alternate"; o.riser = TER_RISER; o.run = TER_RUN;
    o.colour = PAVING; o.grass = k % 2 == 0 ? LAWN : LAWN_DK; o.material = "concrete";
    lmt10::arcStair(out, C, RIM_R, LEVELS.garden, LEVELS.mezzanine, o);
  }
  for (const double t : CUTS) {
    const double th = t * M_PI * 2;
    const P2 head = pol(t, RIM_R);
    const double tx = jsSin(th);
    const double tz = -jsCos(th);
    const P2 a{head.x - tx * 1.7, head.z - tz * 1.7};
    const P2 b{head.x + tx * 1.7, head.z + tz * 1.7};
    StairOpts so;
    so.anchor = "top"; so.riser = TER_RISER; so.run = TER_RUN; so.tread = "paving";
    so.colour = PAVING; so.treadColour = PAVING_DK; so.material = "concrete";
    stair(out, a, b, LEVELS.garden, LEVELS.mezzanine, so);
  }
}

// :471
inline constexpr double STEP_W = 0.028;
inline std::vector<std::array<double, 2>> openSpans(double t0, double t1) {
  std::vector<std::array<double, 2>> parts{{t0, t1}};
  for (const auto& e : ESP) {
    const double e0 = e[0], e1 = e[1];
    std::vector<std::array<double, 2>> next;
    for (const auto& ab : parts) {
      const double a = ab[0], b = ab[1];
      if (e1 <= a || e0 >= b) { next.push_back({a, b}); continue; }
      if (e0 > a) next.push_back({a, e0});
      if (e1 < b) next.push_back({e1, b});
    }
    parts = next;
  }
  std::vector<std::array<double, 2>> res;
  for (const auto& ab : parts) if (ab[1] - ab[0] > 0.004) res.push_back(ab);
  return res;
}

// :485
inline void dividingWall(MeshBuilder& out) {
  const double yW = LEVELS.wall;
  std::vector<std::array<double, 2>> spans;
  {
    double t = WALL_T0;
    for (const double g : STEP_UP) { spans.push_back({t, g - STEP_W / 2}); t = g + STEP_W / 2; }
    spans.push_back({t, WALL_T1});
  }
  for (const auto& sp : spans) {
    const double t0 = sp[0], t1 = sp[1];
    if (t1 - t0 < 0.004) continue;
    capPolygon(out, (annulus)(RIM_R, MEZ_R, t0, t1), yW, PAVING, CONC, 5);
    for (const auto& ab : openSpans(t0, t1)) (arcFace)(out, RIM_R, ab[0], ab[1], LEVELS.garden, yW, PRECAST, false);
    for (const auto& tg : std::array<std::array<double, 2>, 2>{{{t0, -1}, {t1, 1}}}) {
      const double t = tg[0], sg = tg[1];
      const P2 a = pol(t, RIM_R);
      const P2 b = pol(t, MEZ_R);
      const double th = t * M_PI * 2;
      out.quad({{{a.x, LEVELS.garden, a.z}, {b.x, LEVELS.garden, b.z}, {b.x, yW, b.z}, {a.x, yW, a.z}}},
               {jsSin(th) * sg, 0, -jsCos(th) * sg}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, PRECAST_DK, CONC);
    }
  }
  (arcFace)(out, MEZ_R, WALL_T0, JOIN_T0, LEVELS.street, yW, PRECAST, true);

  {
    const Ring ring = plazaRing();
    capPolygon(out, ring, yW, PAVING, CONC, 6);
    const std::array<std::array<P2, 2>, 2> pairs = {{{at(JOIN.u0, JOIN.v), pol(JOIN_T1, MEZ_R)}, {pol(JOIN_T0, MEZ_R), at(JOIN.u1, JOIN.v)}}};
    for (const auto& ab : pairs) {
      const P2 a = ab[0], b = ab[1];
      (apron)(out, {a, b, b, a}, yW, LEVELS.street, PRECAST, PRECAST_DK);
      sf_pier39_ts::RailOpts ro; ro.kind = "posts"; ro.colour = PRECAST_DK;
      sf_pier39_ts::railing(out, {a, b}, yW, ro);
    }
  }

  for (const double g : STEP_UP) {
    const double th = g * M_PI * 2;
    const P2 foot = pol(g, RIM_R);
    const double tx = -jsSin(th);
    const double tz = jsCos(th);
    const double half = (STEP_W * M_PI * 2 * RIM_R) / 2 - 0.4;
    StairOpts so;
    so.riser = 0.15; so.run = MEZ_R - RIM_R - 0.6; so.tread = "paving";
    so.colour = PAVING; so.treadColour = PAVING_DK; so.material = "concrete";
    stair(out, P2{foot.x - tx * half, foot.z - tz * half}, P2{foot.x + tx * half, foot.z + tz * half}, LEVELS.mezzanine, yW, so);
    if (g >= JOIN_T0) continue;
    capPolygon(out, (annulus)(MEZ_R, MEZ_R + 4.5, g - STEP_W / 2, g + STEP_W / 2), yW, PAVING, CONC, 4);
    (apron)(out, (annulus)(MEZ_R, MEZ_R + 4.5, g - STEP_W / 2, g + STEP_W / 2), yW, LEVELS.mezzanine - 0.06, PRECAST, PRECAST_DK);
  }
  for (const double t : {WALL_T0, WALL_T1}) {
    const P2 a = pol(t, RIM_R);
    const P2 b = pol(t, MEZ_R);
    const double s = t == WALL_T0 ? 1 : -1;
    const double th = t * M_PI * 2;
    out.quad({{{a.x, LEVELS.garden, a.z}, {b.x, LEVELS.garden, b.z}, {b.x, yW, b.z}, {a.x, yW, a.z}}},
             {jsSin(th) * s, 0, -jsCos(th) * s}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, PRECAST_DK, CONC);
  }

  for (const auto& e : ESP) {
    lmt10::ArcStairOpts o;
    o.from = e[0]; o.to = e[1]; o.anchor = "top"; o.climb = "in"; o.preset = "esplanade";
    o.riser = 0.5; o.run = RIM_R - FLOOR_R - 0.5; o.rail = "both"; o.railKind = "posts";
    o.colour = PAVING; o.treadColour = PAVING_DK; o.grass = LAWN; o.material = "concrete";
    lmt10::arcStair(out, C, RIM_R, LEVELS.garden, LEVELS.wall, o);
  }

  {
    const double th = RAMP_T * M_PI * 2;
    const P2 head = pol(RAMP_T, MEZ_R);
    const double tx = -jsSin(th);
    const double tz = jsCos(th);
    lmt10::RampOpts ro;
    ro.anchor = "top"; ro.kerb = 0.25; ro.rail = "both"; ro.railKind = "posts"; ro.colour = PAVING; ro.material = "concrete";
    lmt10::ramp(out, P2{head.x - tx * 4, head.z - tz * 4}, P2{head.x + tx * 4, head.z + tz * 4}, LEVELS.mezzanine, LEVELS.wall, ro);
  }
}

// :622
inline void childrensGarden(MeshBuilder& out) {
  const double y = LEVELS.mezzanine;
  capPolygon(out, (oval)(GU + 15.4, CV - 8, 7, 7), y + 0.14, RED_PAVING, CONC, 3);
  capPolygon(out, (oval)(GU + 15.4, CV - 8, 4.6, 4.6), y + 0.22, RED_PAVING_DK, CONC, 2);
  const Ring basin = (oval)(GU + 15.4, CV - 8, 2.6, 2.6, 28);
  capPolygon(out, basin, y - 0.35, WATER, 0, 3);
  (apron)(out, basin, y + 0.30, y - 0.35, RED_PAVING_DK, RED_PAVING, CONC);

  const Ring play = PLAY();
  capPolygon(out, play, y - 0.45, PLAY_GREEN, 0, 5);
  capPolygon(out, (oval)(GU + 10, CV + 18, 4, 3), y - 0.30, PLAY_BLUE, 0, 5);
  capPolygon(out, (oval)(GU + 18, CV + 23, 4, 3), y - 0.26, PLAY_BLUE, 0, 5);
  (apron)(out, play, y + 0.1, y - 0.45, PAVING_DK, PAVING, CONC);

  const Ring pond = POND();
  capPolygon(out, pond, y - 0.95, WATER, 0, 6);
  capPolygon(out, (oval)(GU + 28.4, CV + 46, 2.8, 8), y - 1.0, WATER_DK, 0, 6);
  (apron)(out, pond, y + 0.15, y - 0.95, PAVING_DK, PAVING, CONC);

  const Ring ovalLawn = (oval)(GU + 29.4, CV - 8, 4, 8);
  capPolygon(out, (oval)(GU + 29.4, CV - 8, 5.5, 9.5), y + 0.14, PAVING_DK, CONC, 4);
  capPolygon(out, ovalLawn, y + 0.22, LAWN, 0, 6);

  const std::array<std::array<double, 5>, 6> walk = {{
    {GU + 29.5, CV + 9, GU + 15.4, CV - 8, 7},
    {GU + 15.4, CV - 8, GU + 29.4, CV - 8, 6},
    {GU + 15.4, CV - 8, GU + 13.4, CV + 21, 5},
    {GU + 29.5, CV + 9, GU + 27.4, CV + 23, 6},
    {GU + 27.4, CV + 23, GU + 24.4, CV + 36, 5},
    {GU + 13.4, CV + 21, GU + 24.4, CV + 36, 4},
  }};
  for (const auto& w : walk) capPolygon(out, (strip)(w[0], w[1], w[2], w[3], w[4]), y + 0.06, PAVING, CONC, 4);

  const std::array<Ring, 4> beds = {
    (rect)(GU + 6.4, CV + 28, GU + 20.4, CV + 32),
    (rect)(GU + 23.4, CV + 61, GU + 33.4, CV + 66),
    (oval)(GU + 26.4, CV + 25, 4, 4),
    (rect)(GU + 7.4, CV - 17.5, GU + 21.4, CV - 15.5),
  };
  for (const Ring& b : beds) {
    capPolygon(out, b, y + 0.30, BED, 0, 4);
    DeckReq d; d.ring = b; d.y = y + 0.30;
    out.decks.push_back(d);
  }
}

// :694
inline const double WALK_CU = CU - 40;
inline const double WALK_CV = CV - 14;

inline void museumWalkway(MeshBuilder& out) {
  const P2 c = at(WALK_CU, WALK_CV);
  const double headR = 5;
  {
    lmt10::ArcStairOpts o;
    o.from = NE - 0.05; o.to = NE + 0.05; o.anchor = "top"; o.climb = "out"; o.tread = "paving";
    o.riser = 0.4; o.run = 11; o.rail = "both"; o.railKind = "posts";
    o.colour = PAVING; o.treadColour = PAVING_DK; o.grass = LAWN; o.material = "concrete";
    lmt10::arcStair(out, c, headR, LEVELS.garden, LEVELS.upper, o);
  }
  const Ring deck = (strip)(WALK_CU - 1, WALK_CV, WALK_CU - 18, WALK_CV - 3, 9);
  capPolygon(out, deck, LEVELS.upper + 0.02, PAVING, CONC, 4);
  (apron)(out, deck, LEVELS.upper, LEVELS.upper - 0.9, PRECAST_DK, PRECAST);
  for (int i = 0; i < 4; i++) {
    const EdgeAt e = edgeAt(deck, i);
    if (e.L < 12) continue;
    sf_pier39_ts::RailOpts ro; ro.kind = "posts"; ro.colour = PRECAST_DK;
    sf_pier39_ts::railing(out, {e.a, e.b}, LEVELS.upper, ro);
  }
  {
    const EdgeAt e = edgeAt(deck, 2);
    sf_pier39_ts::RailOpts ro; ro.kind = "posts"; ro.colour = PRECAST_DK;
    sf_pier39_ts::railing(out, {e.a, e.b}, LEVELS.upper, ro);
  }
  for (int k = 0; k <= 5; k++) {
    const double t = (double)k / 5;
    const double u = WALK_CU - 1 - t * 17;
    for (const double dv : {-3.4, 3.4}) {
      const P2 p = at(u, WALK_CV - 3 * t + dv);
      const Ring ring = {{p.x - 0.45, p.z - 0.45}, {p.x + 0.45, p.z - 0.45}, {p.x + 0.45, p.z + 0.45}, {p.x - 0.45, p.z + 0.45}};
      (apron)(out, ring, LEVELS.upper - 0.9, LEVELS.garden, PRECAST, PRECAST_DK);
    }
  }
}

// :220
inline void msGardens(MeshBuilder& out, const Fit& /*fit*/) {
  levelTwo(out);
  mezzanine(out);
  amphitheatre(out);
  dividingWall(out);
  childrensGarden(out);
  museumWalkway(out);
}

}  // namespace lmt27_gardens_ts
}  // namespace geo
