// lmT12 e: paris/monuments/minor/ pavillon-petite-mairie, sculpture-bel-costume, sculpture-echiquier-richier, sculpture-idee-di-pietra.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_plaza_common.hpp"

namespace geo {

// ---- pavillon-petite-mairie.ts
namespace pavillon_petite_mairie_ts {
using namespace mk_ts;
constexpr double PLINTH_H = 0.4, PLINTH_OUT = 0.04, WALL_H = 3.5, PARAPET_H = 0.28, PARAPET_OUT = 0.08, TOWER_HW = 1.0, TOWER_BASE_H = 1.3, CLOCK_H = 1.1, BELFRY_H = 1.2, BELFRY_IN = 0.12;
constexpr double CORNICE_H = 0.18, CORNICE_OUT = 0.14, ROOF_H = 0.85, FINIAL_H = 0.5, CLOCK_R = 0.42;
inline void blockS(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c) {  // pavillon-petite-mairie.ts:23
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, surfaceTag("stucco"));
}
inline void clocks(MeshBuilder& q, double hw, double y) {  // :36
  const Rgb LOUVRE = hex("#4a4a48"), CLOCK = hex("#f4efe2");
  const double w = CLOCK_R * 2;
  for (Face face : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = (face == Face::mz || face == Face::mx) ? -hw : hw;
    pane(q, face, plane, 0, y - CLOCK_R, w, w, CLOCK, 0.03);
    pane(q, face, plane, 0, y - 0.03, CLOCK_R * 1.3, 0.06, LOUVRE, 0.04);
    pane(q, face, plane, 0.0, y, 0.06, CLOCK_R * 0.8, LOUVRE, 0.04);
  }
}
}  // namespace
inline void pavillonPetiteMairie(MeshBuilder& out, const Fit& fit) {  // :45
  using namespace pavillon_petite_mairie_ts;
  const Rgb WALL = hex("#ece3cd"), BASE = hex("#8a8c8c"), TRIM = hex("#6a6c6e"), LOUVRE = hex("#4a4a48"), ROOFC = hex("#6b6f73");
  const double g = fit.grade ? *fit.grade : 0;
  const double hx = fit.hx, hz = fit.hz;
  auto y = [&](double v) { return g + v; };
  blockS(out, -hx - PLINTH_OUT, hx + PLINTH_OUT, -hz - PLINTH_OUT, hz + PLINTH_OUT, y(0), y(PLINTH_H), BASE);
  blockS(out, -hx, hx, -hz, hz, y(PLINTH_H), y(WALL_H), WALL);
  blockS(out, -hx - PARAPET_OUT, hx + PARAPET_OUT, -hz - PARAPET_OUT, hz + PARAPET_OUT, y(WALL_H), y(WALL_H + 0.1), shade(WALL, 0.8));
  const double t = 0.18;
  blockS(out, -hx, hx, -hz, -hz + t, y(WALL_H), y(WALL_H + PARAPET_H), WALL);
  blockS(out, -hx, hx, hz - t, hz, y(WALL_H), y(WALL_H + PARAPET_H), WALL);
  blockS(out, -hx, -hx + t, -hz + t, hz - t, y(WALL_H), y(WALL_H + PARAPET_H), WALL);
  blockS(out, hx - t, hx, -hz + t, hz - t, y(WALL_H), y(WALL_H + PARAPET_H), WALL);
  blockS(out, -hx + t, hx - t, -hz + t, hz - t, y(WALL_H), y(WALL_H + 0.05), ROOFC);
  const double w = jsMin(jsMin(TOWER_HW, hx * 0.5), hz * 0.5);
  double y0 = WALL_H + 0.05;
  blockS(out, -w, w, -w, w, y(y0), y(y0 + TOWER_BASE_H), WALL);
  y0 += TOWER_BASE_H;
  blockS(out, -w, w, -w, w, y(y0), y(y0 + CLOCK_H), WALL);
  clocks(out, w, y(y0 + CLOCK_H / 2));
  y0 += CLOCK_H;
  blockS(out, -w - CORNICE_OUT, w + CORNICE_OUT, -w - CORNICE_OUT, w + CORNICE_OUT, y(y0), y(y0 + CORNICE_H), TRIM);
  y0 += CORNICE_H;
  const double b = w - BELFRY_IN;
  blockS(out, -b, b, -b, b, y(y0), y(y0 + BELFRY_H), WALL);
  for (Face face : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = (face == Face::mz || face == Face::mx) ? -b : b;
    pane(out, face, plane, 0, y(y0 + 0.2), b * 1.1, BELFRY_H - 0.4, LOUVRE, 0.03);
  }
  y0 += BELFRY_H;
  blockS(out, -b - 0.1, b + 0.1, -b - 0.1, b + 0.1, y(y0), y(y0 + 0.1), TRIM);
  y0 += 0.1;
  roof(out, -b - 0.1, b + 0.1, -b - 0.1, b + 0.1, y(y0), ROOF_H, b + 0.07, b + 0.07, ROOFC);
  blockS(out, -0.03, 0.03, -0.03, 0.03, y(y0 + ROOF_H), y(y0 + ROOF_H + FINIAL_H), TRIM);
}

// ---- sculpture-bel-costume.ts
namespace sculpture_bel_costume_ts {
using namespace mk_ts;
using palaces::fitted;
using V2 = std::array<double, 2>;
constexpr double HX = 1.6, HZ = 1.0;
constexpr double FIG_H = 4.05, STROKE_T = 0.34, OUTLINE = 0.035, BAND_PITCH = 0.42, BAND_W = 0.035, CELL_SHARE = 0.55;
constexpr double BASE0 = 1.35, BASE1 = 0.8, BASE2 = 0.1;
constexpr double FOOT_PX0 = 172, FOOT_PX1 = 440, TOP_PX = 58;
struct Stroke { std::vector<V2> pts; double w; };
inline const std::vector<Stroke>& strokes() {  // sculpture-bel-costume.ts:32
  static const std::vector<Stroke> S = {
    {{{62, 178}, {85, 150}, {120, 128}, {160, 118}, {200, 108}}, 28},
    {{{100, 128}, {92, 100}, {110, 85}, {130, 92}}, 22},
    {{{150, 112}, {165, 88}, {188, 72}}, 24},
    {{{195, 108}, {205, 90}}, 20},
    {{{155, 145}, {158, 215}}, 62},
    {{{150, 215}, {160, 260}, {175, 300}, {180, 320}}, 95},
    {{{110, 245}, {80, 275}, {75, 320}, {90, 360}}, 36},
    {{{62, 270}, {68, 300}}, 26},
    {{{205, 245}, {240, 205}, {252, 150}, {248, 95}, {245, 72}}, 40},
    {{{222, 68}, {264, 70}}, 26},
    {{{135, 315}, {128, 380}, {132, 432}}, 34},
    {{{195, 315}, {205, 380}, {214, 432}}, 38},
    {{{225, 300}, {245, 345}, {242, 385}}, 30},
  };
  return S;
}
inline void disc12(MeshBuilder& q, const V2& c, double r, double z0, double z1, const Rgb& col, int n = 14) {  // :53
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2;
    const V2 p0{c[0] + jsCos(a0) * r, c[1] + jsSin(a0) * r}, p1{c[0] + jsCos(a1) * r, c[1] + jsSin(a1) * r};
    const double am = (a0 + a1) / 2;
    q.quad({{{p0[0], p0[1], z0}, {p1[0], p1[1], z0}, {p1[0], p1[1], z1}, {p0[0], p0[1], z1}}}, {jsCos(am), jsSin(am), 0}, UVQ, col, FIXED);
    q.quad({{{c[0], c[1], z0}, {p1[0], p1[1], z0}, {p0[0], p0[1], z0}, {c[0], c[1], z0}}}, {0, 0, -1}, UVQ, col, FIXED);
    q.quad({{{c[0], c[1], z1}, {p0[0], p0[1], z1}, {p1[0], p1[1], z1}, {c[0], c[1], z1}}}, {0, 0, 1}, UVQ, col, FIXED);
  }
}
inline void bar(MeshBuilder& q, const V2& a, const V2& b, double w, double z0, double z1, const Rgb& col) {  // :66
  const double l = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
  const V2 n{-(b[1] - a[1]) / l * w / 2, (b[0] - a[0]) / l * w / 2};
  const V2 c[4] = {{a[0] + n[0], a[1] + n[1]}, {b[0] + n[0], b[1] + n[1]}, {b[0] - n[0], b[1] - n[1]}, {a[0] - n[0], a[1] - n[1]}};
  q.quad({{{c[3][0], c[3][1], z1}, {c[2][0], c[2][1], z1}, {c[1][0], c[1][1], z1}, {c[0][0], c[0][1], z1}}}, {0, 0, 1}, UVQ, col, FIXED);
  q.quad({{{c[0][0], c[0][1], z0}, {c[1][0], c[1][1], z0}, {c[2][0], c[2][1], z0}, {c[3][0], c[3][1], z0}}}, {0, 0, -1}, UVQ, col, FIXED);
  const int IJ[2][3] = {{0, 1, 1}, {2, 3, -1}};
  for (const auto& e : IJ) {
    const int i = e[0], j = e[1];
    const double s = e[2];
    q.quad({{{c[i][0], c[i][1], z0}, {c[j][0], c[j][1], z0}, {c[j][0], c[j][1], z1}, {c[i][0], c[i][1], z1}}}, {n[0] * s, n[1] * s, 0}, UVQ, col, FIXED);
  }
}
inline void draw(MeshBuilder& q) {  // :78
  const Rgb WHITE = hex("#f1efe8"), BLACK = hex("#161616"), RED = hex("#c4232c"), BLUE = hex("#2b5da6"), SLAB = hex("#c9c3b6");
  block(q, -BASE0, BASE0, -BASE1, BASE1, G, G + BASE2, SLAB);
  const double s = FIG_H / (FOOT_PX1 - TOP_PX);
  const double y0 = G + BASE2;
  auto P = [&](const V2& p) -> V2 { return {(FOOT_PX0 - p[0]) * s, y0 + (FOOT_PX1 - p[1]) * s}; };
  const double t = STROKE_T / 2;
  int k = 0;
  for (const Stroke& st : strokes()) {
    std::vector<V2> pts;
    for (const V2& p : st.pts) pts.push_back(P(p));
    const double w = st.w * s;
    struct L { double ww, tt; Rgb col; };
    for (const L& l : {L{w + OUTLINE * 2, t - 0.01, BLACK}, L{w, t, WHITE}}) {
      for (const V2& p : pts) disc12(q, p, l.ww / 2, -l.tt, l.tt, l.col);
      for (size_t i = 0; i + 1 < pts.size(); i++) bar(q, pts[i], pts[i + 1], l.ww, -l.tt, l.tt, l.col);
    }
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      const V2 a = pts[i], b = pts[i + 1];
      const double len = jsHypot({b[0] - a[0], b[1] - a[1]});
      const double nb = jsMax(1, jsRound(len / BAND_PITCH));
      for (int j = 0; j <= nb; j++) {
        const double f = j / nb;
        const V2 m{a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f};
        const V2 dir{(b[0] - a[0]) / len, (b[1] - a[1]) / len};
        for (double z : {-t - 0.004, t + 0.004}) {
          const double lean = 0.25 * jsSin(k * 1.7);
          const V2 e{-dir[1] + dir[0] * lean, dir[0] + dir[1] * lean};
          bar(q, {m[0] - e[0] * w * 0.5, m[1] - e[1] * w * 0.5}, {m[0] + e[0] * w * 0.5, m[1] + e[1] * w * 0.5}, BAND_W, z - 0.002, z + 0.002, BLACK);
          if (j < nb && (jsSin(k * 2.3 + j) * 0.5 + 0.5) < CELL_SHARE) {
            const V2 c{m[0] + dir[0] * len / nb * 0.5, m[1] + dir[1] * len / nb * 0.5};
            const double off = 0.18 * jsSin(k * 3.1 + j * 1.3) * w;
            const V2 cc{c[0] - dir[1] * off, c[1] + dir[0] * off};
            const double half = jsMin(len / nb, w) * 0.28;
            const Rgb col = (k + j) % 3 == 0 ? BLUE : RED;
            bar(q, {cc[0] - dir[0] * half, cc[1] - dir[1] * half}, {cc[0] + dir[0] * half, cc[1] + dir[1] * half}, half * 1.3 + 0.05, z - 0.002, z + 0.002, BLACK);
            bar(q, {cc[0] - dir[0] * (half - 0.025), cc[1] - dir[1] * (half - 0.025)}, {cc[0] + dir[0] * (half - 0.025), cc[1] + dir[1] * (half - 0.025)}, half * 1.3, z - 0.003, z + 0.003, col);
          }
          k++;
        }
      }
    }
  }
}
}  // namespace
inline void sculptureBelCostume(MeshBuilder& out, const Fit& fit) { using namespace sculpture_bel_costume_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-echiquier-richier.ts
namespace sculpture_echiquier_richier_ts {
using namespace mk_ts;
using palaces::fitted;
using plaza_common_ts::blob;
constexpr double HX = 10, HZ = 1.6;
constexpr double SPACING = 4.6, ROW_WOBBLE = 0.9, PED_H = 1.1, PED_W = 0.5, FIG_H = 2.2, LIMB_R = 0.035;
inline void rod(MeshBuilder& q, const std::vector<V3>& pts, double r0, double r1 = NAN) {  // sculpture-echiquier-richier.ts:31
  const Rgb BRONZE = hex("#3e3a33");
  if (std::isnan(r1)) r1 = r0 * 0.6;
  sweptTube(q, pts, [r0, r1](double t) { return r0 + (r1 - r0) * t; }, 6, BRONZE, true);
  for (const V3& p : pts) blob(q, p[0], p[1], p[2], r0 * 1.4, r0 * 1.4, r0 * 1.4, shade(BRONZE, 1.1), 6, 4);
}
inline void piece(MeshBuilder& q, double x, double y0, double z, double h, int kind) {  // :36
  const Rgb BRONZE = hex("#3e3a33");
  auto Y = [&](double f) { return y0 + f * h; };
  const double sx = kind == 4 ? 0.2 : 0.13;
  for (double s : {-1.0, 1.0}) rod(q, {{x + s * sx, Y(0), z}, {x + s * sx * 0.8, Y(0.22), z - 0.06}, {x + s * 0.07, Y(0.42), z}}, LIMB_R * 1.2);
  const double tw = kind == 4 ? 0.24 : 0.17;
  blob(q, x, Y(0.56), z, tw, 0.16 * h, 0.08, BRONZE, 8, 6);
  hoop(q, {x, Y(0.56), z}, {0, 0, 1}, tw * 1.05, 0.025, shade(BRONZE, 1.15), 12);
  rod(q, {{x - tw, Y(0.68), z}, {x - tw - 0.1, Y(0.52), z - 0.05}, {x - tw - 0.05, Y(0.4), z - 0.12}}, LIMB_R);
  rod(q, {{x + tw, Y(0.68), z}, {x + tw + 0.12, Y(0.55), z}, {x + tw + 0.08, Y(0.44), z + 0.04}}, LIMB_R);
  const V3 neck{x, Y(0.74), z};
  rod(q, {{x, Y(0.68), z}, neck}, LIMB_R * 1.3);
  if (kind == 0) {
    blob(q, x, Y(0.79), z, 0.09, 0.1, 0.09, BRONZE, 8, 5);
    for (double s : {-1.0, 1.0}) rod(q, {{x + s * 0.11, Y(0.82), z}, {x + s * 0.13, Y(1.0), z}}, 0.02, 0.018);
    for (int i = 0; i < 4; i++) rod(q, {{x - 0.12, Y(0.85 + i * 0.045), z}, {x + 0.12, Y(0.85 + i * 0.045), z}}, 0.014, 0.014);
  } else if (kind == 1) {
    blob(q, x, Y(0.8), z, 0.08, 0.11, 0.1, BRONZE, 8, 5);
    rod(q, {{x, Y(0.82), z - 0.06}, {x, Y(0.8), z - 0.3}}, 0.045, 0.01);
    rod(q, {{x, Y(0.88), z + 0.02}, {x, Y(1.0), z + 0.08}}, 0.03, 0.012);
  } else if (kind == 2) {
    rod(q, {neck, {x, Y(0.88), z - 0.08}, {x, Y(0.86), z - 0.34}}, 0.07, 0.05);
    blob(q, x, Y(0.86), z - 0.36, 0.06, 0.07, 0.09, BRONZE, 8, 5);
    for (double s : {-1.0, 1.0}) rod(q, {{x + s * 0.04, Y(0.9), z - 0.08}, {x + s * 0.05, Y(1.0), z - 0.06}}, 0.02, 0.008);
  } else if (kind == 3) {
    blob(q, x, Y(0.8), z, 0.08, 0.09, 0.08, BRONZE, 8, 5);
    sweptTube(q, {{x, Y(0.84), z}, {x, Y(0.92), z}, {x, Y(1.0), z}}, [](double t) { return 0.1 * (1 - t) + 0.01; }, 8, BRONZE, true);
  } else {
    const double r = 0.13, y1 = Y(0.76), y2 = Y(1.0);
    const double D[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (const auto& d : D) rod(q, {{x + d[0] * r, y1, z + d[1] * r}, {x + d[0] * r, y2, z + d[1] * r}}, 0.02, 0.02);
    const double AB[4][4] = {{-1, -1, 1, -1}, {1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}};
    for (double yy : {y1, y2}) for (const auto& e : AB) {
      rod(q, {{x + e[0] * r, yy, z + e[1] * r}, {x + e[2] * r, yy, z + e[3] * r}}, 0.018, 0.018);
    }
  }
}
inline void draw(MeshBuilder& q) {  // :85
  const Rgb BRONZE = hex("#3e3a33"), PED = hex("#2f2d2a");
  const double SCALE[5] = {1.08, 1.0, 0.96, 1.02, 0.9};
  for (int i = 0; i < 5; i++) {
    const double x = (i - 2) * SPACING, z = jsSin(i * 2.1) * ROW_WOBBLE;
    box(q, x, G + PED_H / 2, z, PED_W / 2, PED_H / 2, PED_W / 2, PED, FIXED);
    box(q, x, G + PED_H + 0.03, z, 0.2, 0.03, 0.15, shade(BRONZE, 0.9), FIXED);
    piece(q, x, G + PED_H + 0.06, z, FIG_H * SCALE[i], i);
  }
}
}  // namespace
inline void sculptureEchiquierRichier(MeshBuilder& out, const Fit& fit) { using namespace sculpture_echiquier_richier_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-idee-di-pietra.ts
namespace sculpture_idee_di_pietra_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.2, HZ = 3.2;
constexpr double TRUNK_H = 4.2, TRUNK_R0 = 0.24, TRUNK_R1 = 0.14, LEAN = 0.35, TOP = 9.0;
inline double rnd(double i) {  // sculpture-idee-di-pietra.ts:30
  const double s = jsSin(i * 91.7 + 17.3) * 43758.5453;
  return s - std::floor(s);
}
inline void grow(MeshBuilder& q, const V3& p, const V3& dir, double len, double r, int depth, double seed) {  // :35
  const Rgb BRONZE = hex("#4a4034");
  const V3 e{p[0] + dir[0] * len, jsMin(G + TOP, p[1] + dir[1] * len), p[2] + dir[2] * len};
  limb(q, p, e, r, r * 0.65, shade(BRONZE, 0.92 + rnd(seed) * 0.15), len * 0.06, {dir[2], 0, -dir[0]}, 4);
  if (depth <= 0) return;
  for (int k = 0; k < 2; k++) {
    const double a = jsAtan2(dir[2], dir[0]) + (k ? 1 : -1) * (0.5 + rnd(seed + k) * 0.6);
    const double tilt = 0.55 + rnd(seed * 3 + k) * 0.35;
    const V3 d{jsCos(a) * jsCos(tilt), jsSin(tilt), jsSin(a) * jsCos(tilt)};
    grow(q, e, d, len * 0.72, r * 0.62, depth - 1, seed * 2 + k + 3);
  }
}
inline void draw(MeshBuilder& q) {  // :46
  const Rgb BRONZE = hex("#4a4034"), GRANITE = hex("#8d887c");
  const V3 STONE_AT{0.55, 6.0, 0.2}, STONE_R{0.75, 0.6, 0.65};
  const V3 top{LEAN, G + TRUNK_H, 0};
  limb(q, {0, G - 0.1, 0}, top, TRUNK_R0, TRUNK_R1, BRONZE, 0.12, {0, 0, 1}, 8);
  for (int i = 0; i < 5; i++) {
    const double a = (double(i) / 5) * PI * 2 + 0.4;
    limb(q, {0, G + 0.35, 0}, {jsCos(a) * 0.7, G + 0.02, jsSin(a) * 0.7}, 0.13, 0.05, BRONZE, 0, {0, 1, 0}, 3);
  }
  for (int i = 0; i < 3; i++) {
    const double a = (double(i) / 3) * PI * 2 + 0.3;
    grow(q, top, {jsCos(a) * 0.45, 0.9, jsSin(a) * 0.45}, 2.0, TRUNK_R1 * 0.8, 3, 7 + i * 11);
  }
  { BlobO o; o.yawDeg = 25; o.pitchDeg = 10; o.tag = surfaceTag("rock"); o.rings = 8; o.segs = 12; blob(q, {STONE_AT[0], G + STONE_AT[1], STONE_AT[2]}, STONE_R, GRANITE, o); }
  limb(q, {LEAN, G + TRUNK_H, 0}, {STONE_AT[0] + 0.5, G + STONE_AT[1] - 0.45, STONE_AT[2] + 0.4}, 0.12, 0.08, BRONZE, 0.1);
  limb(q, {LEAN, G + TRUNK_H, 0}, {STONE_AT[0] - 0.3, G + STONE_AT[1] - 0.5, STONE_AT[2] - 0.45}, 0.12, 0.08, BRONZE, 0.1);
}
}  // namespace
inline void sculptureIdeeDiPietra(MeshBuilder& out, const Fit& fit) { using namespace sculpture_idee_di_pietra_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
