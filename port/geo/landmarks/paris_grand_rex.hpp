// landmarks/paris/palaces/grand-rex.ts — grandRex (Le Grand Rex, 1 boulevard Poissonniere). Line-by-line; `// grand-rex.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace grand_rex_ts {

// grand-rex.ts:7-16
constexpr double FIXED_ = 0;
constexpr double HX = 28.45;
constexpr double HZ = 21.05;
inline const Rgb WHITE = hex("#efe9da");
inline const Rgb RED = hex("#b3262a");
inline const Rgb BLACK = hex("#202024");
inline const Rgb GOLD = hex("#c8a155");
// grand-rex.ts:19
inline Ring PLAN() { return palaces::pts({22.3, 21, -28.4, 13.1, -21.9, -18.6, -19.1, -21, 28.45, -21}); }
// grand-rex.ts:92 The tower faces the crossing: its local -z turned to the corner cut's outward normal.
constexpr double TOWER_TURN = 0.707;
constexpr double TOWER_X = -14.6;
constexpr double TOWER_Z = -12.9;

inline palaces::LetterOpts LO(double h, const Rgb& c, double wide, double th, std::optional<double> gap, double tag, double d, bool both = false) {
  palaces::LetterOpts o{h, c};
  o.wide = wide;
  o.th = th;
  o.gap = gap;
  o.tag = tag;
  o.d = d;
  o.both = both;
  return o;
}
inline palaces::LetterOpts LO2(double h, const Rgb& c, double wide, double th, std::optional<double> gap, double d) {
  palaces::LetterOpts o{h, c};
  o.wide = wide;
  o.th = th;
  o.gap = gap;
  o.d = d;
  return o;
}

// grand-rex.ts:100
inline void walls(MeshBuilder& out, const Ring& ring, double y, const Rgb& c) {
  double area = 0;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) area += ring[i].x * ring[(i + 1) % n].z - ring[(i + 1) % n].x * ring[i].z;
  const double s = area > 0 ? 1 : -1;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % n];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    out.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, y, b.z}, {a.x, y, a.z}}}, V3{(b.z - a.z) / L * s, 0, -(b.x - a.x) / L * s}, UVQ, c, FIXED_);
  }
}

// grand-rex.ts:113 A point `t` metres along the Rue Poissonniere wall from the corner, `d` out from it, and the wall's outward normal.
constexpr double SIDE_AX = -21.9, SIDE_AZ = -18.6;
constexpr double SIDE_BX = -28.4, SIDE_BZ = 13.1;
inline const double SIDE_L = jsHypot({SIDE_BX - SIDE_AX, SIDE_BZ - SIDE_AZ});
inline const std::array<double, 2> SIDE_T = {(SIDE_BX - SIDE_AX) / SIDE_L, (SIDE_BZ - SIDE_AZ) / SIDE_L};
inline const V3 SIDE_N = {-SIDE_T[1], 0, SIDE_T[0]};
inline void sideRect(MeshBuilder& out, double t0, double t1, double y0, double y1, const Rgb& c, double d = 0.06, double tag = FIXED_) {
  auto P = [&](double t, double y) -> V3 { return {SIDE_AX + SIDE_T[0] * t + SIDE_N[0] * d, y, SIDE_AZ + SIDE_T[1] * t + SIDE_N[2] * d}; };
  out.quad({{P(t0, y0), P(t1, y0), P(t1, y1), P(t0, y1)}}, SIDE_N, UVQ, c, tag);
}

// grand-rex.ts:121
inline void sideWindows(MeshBuilder& out, const palaces::Pal& p) {
  for (double t = 11; t < SIDE_L - 1.5; t += 3.2) {
    for (const double y : {12.5, 15.6, 18.4}) sideRect(out, t - 0.75, t + 0.75, y, y + 1.9, p.glass);
  }
  // grand-rex.ts:125 the band between them and the street
  sideRect(out, 9, SIDE_L, 10.8, 11.2, shade(WHITE, 0.82), 0.04);
  // grand-rex.ts:127 the pylon at the tower's side
  sideRect(out, 8.3, 9.3, 6, 20.8, shade(WHITE, 0.86), 0.08);
}

// grand-rex.ts:132 The street storey, its canopy, the Rex Club, the black marquee and its bills.
inline void streetFoot(MeshBuilder& out, const palaces::Pal& p) {
  using palaces::rectOn;
  using palaces::litOn;
  using palaces::lettersOn;
  const double wz = -21;
  rectOn(out, Face::mz, wz, -18.8, 22.8, 0, 3.5, p.dark, 0.06);
  for (double x = -14; x < 22; x += 3.6) rectOn(out, Face::mz, wz, x - 0.14, x + 0.14, 0, 3.5, shade(WHITE, 0.72), 0.09);
  // grand-rex.ts:136 the Rex Club
  block(out, 22.8, 28.45, wz - 0.5, wz, 2.7, 4.4, RED);
  lettersOn(out, Face::mz, wz - 0.5, 25.6, 3.15, "REX CLUB", LO(0.72, WHITE, 0.6, 0.12, 0.09, EMIT, 0.02));
  rectOn(out, Face::mz, wz, 23, 28.3, 0, 2.7, shade(p.dark, 1.2), 0.06);
  sideRect(out, 0, SIDE_L, 0, 3.5, p.dark, 0.06);
  for (double t = 10; t < SIDE_L; t += 3.6) sideRect(out, t - 0.14, t + 0.14, 0, 3.5, shade(WHITE, 0.72), 0.09);
  // grand-rex.ts:142 the canopy along the boulevard: red-edged, its black soffit; along the Rue Poissonniere the same
  const double yA = 3.8;
  const double yB = 4.75;
  block(out, -14, 22.8, wz - 1.8, wz, yA, yB, BLACK);
  litOn(out, Face::mz, wz - 1.8, -14, 22.8, yB - 0.42, yB, RED, 0.03);
  block(out, -14, 22.8, wz - 1.82, wz, yB, yB + 0.1, RED);
  // grand-rex.ts:148 along the side
  auto S = [&](double t, double d, double y) -> V3 { return {SIDE_AX + SIDE_T[0] * t + SIDE_N[0] * d, y, SIDE_AZ + SIDE_T[1] * t + SIDE_N[2] * d}; };
  out.quad({{S(8, 1.8, yA), S(SIDE_L, 1.8, yA), S(SIDE_L, 1.8, yB), S(8, 1.8, yB)}}, SIDE_N, UVQ, BLACK, FIXED_);
  out.quad({{S(8, 1.85, yB - 0.42), S(SIDE_L, 1.85, yB - 0.42), S(SIDE_L, 1.85, yB), S(8, 1.85, yB)}}, SIDE_N, UVQ, RED, EMIT);
  out.quad({{S(8, 0, yB), S(SIDE_L, 0, yB), S(SIDE_L, 1.85, yB), S(8, 1.85, yB)}}, V3{0, 1, 0}, UVQ, RED, FIXED_);
  out.quad({{S(8, 0, yA), S(SIDE_L, 0, yA), S(SIDE_L, 1.85, yA), S(8, 1.85, yA)}}, V3{0, -1, 0}, UVQ, shade(BLACK, 0.8), FIXED_);
}

// grand-rex.ts:158 The tower around its own origin, its front at z = -8 toward the crossing.
inline void tower(MeshBuilder& out, const palaces::Pal& p) {
  using palaces::rectOn;
  using palaces::litOn;
  using palaces::lettersOn;
  const double W = 6.5;
  const double zF = -9.4;
  const double capY = 26;
  // grand-rex.ts:165 the front mass, standing proud of the walls behind, and its flanks
  block(out, -W, W, zF, 7, 0, capY, WHITE);
  block(out, -W - 0.5, W + 0.5, zF - 0.5, 7, capY - 1, capY, p.trim);
  block(out, -W + 1, W - 1, -6.5, 6, capY, capY + 1.4, shade(WHITE, 0.98));
  // grand-rex.ts:169 the three tall bays: a red frame, a pale fluted screen with its gold fans, standing in the wall
  for (const double x : {-3.3, 0.0, 3.3}) {
    litOn(out, Face::mz, zF, x - 1.25, x + 1.25, 6.2, 23.4, RED, 0.04);
    rectOn(out, Face::mz, zF, x - 1.0, x + 1.0, 6.5, 23.1, hex("#b6ab8f"), 0.07);
    for (double y = 7; y < 23; y += 0.75) {
      // grand-rex.ts:173 a fan: bright and dark ribs alternately, gold after dark
      litOn(out, Face::mz, zF, x - 1.0, x + 1.0, y, y + 0.22, GOLD, 0.09);
    }
    for (const double t : {-0.5, 0.0, 0.5}) rectOn(out, Face::mz, zF, x + t - 0.03, x + t + 0.03, 6.5, 23.1, shade(p.dark, 2), 0.11);
  }
  // grand-rex.ts:178 the piers between them, standing out
  for (const double x : {-4.95, -1.65, 1.65, 4.95}) block(out, x - 0.32, x + 0.32, zF - 0.45, zF, 5.4, 24.5, WHITE);
  // grand-rex.ts:180 the black poster panels on the tower's flanks
  for (const double s : {-1.0, 1.0}) {
    block(out, s * W - 0.85, s * W + 0.85, zF - 0.25, zF + 1.6, 6, 21, BLACK);
  }
  lettersOn(out, Face::mz, zF - 0.5, 0, 24.7, "REX", LO2(0.95, shade(WHITE, 0.72), 0.8, 0.15, 0.35, 0.02));
  // grand-rex.ts:185 the black curved marquee and its bills, in front of the bays
  const double mz = zF;
  const double rx = 8.6;
  const double rz = 2.2;
  const double end = M_PI / 2;
  palaces::BandOpts b14;
  b14.segs = 14;
  palaces::BandOpts b14e = b14;
  b14e.tag = EMIT;
  palaces::bandRound(out, 0, mz, rx, rz, -end, end, 3.5, 4.75, BLACK, b14);
  palaces::bandRound(out, 0, mz, rx + 0.04, rz + 0.04, -end, end, 3.6, 4.1, hex("#d6e2ef"), b14e);
  palaces::bandRound(out, 0, mz, rx + 0.08, rz + 0.08, -end, end, 4.4, 4.75, RED, b14e);
  for (int i = 0; i < 12; i++) {
    const double a0 = -end + ((i / 12.0) * M_PI);
    const double a1 = -end + (((i + 1) / 12.0) * M_PI);
    auto P = [&](double a, double y, double rr) -> V3 { return {jsSin(a) * rx * rr, y, mz - jsCos(a) * rz * rr}; };
    out.quad({{P(a0, 4.75, 0), P(a0, 4.75, 1), P(a1, 4.75, 1), P(a1, 4.75, 0)}}, V3{0, 1, 0}, UVQ, RED, FIXED_);
    out.quad({{P(a0, 3.5, 0), P(a0, 3.5, 1), P(a1, 3.5, 1), P(a1, 3.5, 0)}}, V3{0, -1, 0}, UVQ, shade(BLACK, 0.8), FIXED_);
  }
  rectOn(out, Face::mz, zF, -6.5, 6.5, 0, 3.4, p.dark, 0.05);
  for (const double x : {-6.0, -3.5, -1.2, 1.2, 3.5, 6.0}) rectOn(out, Face::mz, zF, x - 0.18, x + 0.18, 0, 3.4, shade(WHITE, 0.72), 0.08);
  // grand-rex.ts:204 the lantern: three tiers on the cap, buttressed; rim; letters
  const double y0 = capY + 1.4;
  auto tier = [&](double y, double h, double r, double r1, int fins, double finR) {
    prism(out, 0, 0, y, y + h, r, 16, WHITE, FIXED_, r1, false);
    for (int k = 0; k < fins; k++) {
      const double a = ((double)k / fins) * M_PI * 2;
      const double fx = jsSin(a) * finR;
      const double fz = jsCos(a) * finR;
      prism(out, fx, fz, y, y + h - 0.3, 0.42, 6, WHITE, FIXED_, 0.42);
      if (k % 2) {
        const double gx = jsSin(a + M_PI / fins) * (r - 0.05);
        const double gz = jsCos(a + M_PI / fins) * (r - 0.05);
        const double tx = jsCos(a + M_PI / fins);
        const double tz = -jsSin(a + M_PI / fins);
        const double nx = jsSin(a + M_PI / fins);
        const double nz = jsCos(a + M_PI / fins);
        out.quad({{{gx - tx * 0.42 + nx * 0.03, y + 0.5, gz - tz * 0.42 + nz * 0.03}, {gx + tx * 0.42 + nx * 0.03, y + 0.5, gz + tz * 0.42 + nz * 0.03},
                   {gx + tx * 0.42 + nx * 0.03, y + h - 0.7, gz + tz * 0.42 + nz * 0.03}, {gx - tx * 0.42 + nx * 0.03, y + h - 0.7, gz - tz * 0.42 + nz * 0.03}}},
                 V3{nx, 0, nz}, UVQ, GOLD, EMIT);
      }
    }
    prism(out, 0, 0, y + h - 0.15, y + h + 0.15, r + 0.45, 16, shade(WHITE, 1.02), FIXED_, r1 + 0.45);
  };
  tier(y0, 3.6, 5.2, 5.0, 12, 5.05);
  tier(y0 + 3.75, 3.6, 3.9, 3.7, 10, 3.75);
  tier(y0 + 7.5, 2.6, 2.9, 2.7, 8, 2.75);
  prism(out, 0, 0, y0 + 10.25, y0 + 10.9, 2.95, 16, shade(WHITE, 0.96), FIXED_, 2.3);
  // grand-rex.ts:228 the letters on their iron frame: gold, lit, on the front and back to the boulevard
  const double yL = y0 + 11;
  for (const double x : {-2.3, -0.8, 0.8, 2.3}) strut(out, {x, yL, -0.6}, {x, yL + 3.2, -0.6}, 0.07, 0.07, p.dark, FIXED_, false);
  strut(out, {-2.6, yL + 0.2, -0.6}, {2.6, yL + 0.2, -0.6}, 0.07, 0.07, p.dark, FIXED_, false);
  lettersOn(out, Face::mz, -0.6, 0, yL + 0.1, "REX", LO(3.3, GOLD, 0.72, 0.46, 0.42, EMIT, 0.08, true));
}

// grand-rex.ts:50
inline void draw(MeshBuilder& out) {
  using palaces::rectOn;
  using palaces::litOn;
  using palaces::lettersOn;
  const palaces::Pal p = palaces::palette("#efe9da", "#60666a");
  const double groundZ = -21;
  // grand-rex.ts:53 the walls: PLAN to 21 m, flat roofs and the rear block with its windows
  grand_rex_ts::walls(out, PLAN(), 21, WHITE);
  palaces::slab(out, PLAN(), 20.9, 21, hex("#a5a49d"));
  block(out, -24, 21, -4, 13.4, 21, 30, shade(WHITE, 0.98));
  for (double x = -22; x < 21; x += 3.2) {
    for (const double y : {23.0, 26.4}) {
      rectOn(out, Face::mz, -4, x - 0.7, x + 0.7, y, y + 1.9, p.glass, 0.06);
    }
  }
  for (double z = -2; z < 12.5; z += 3.2) {
    for (const double y : {23.0, 26.4}) rectOn(out, Face::px, 21, z - 0.7, z + 0.7, y, y + 1.9, p.glass, 0.06);
  }
  block(out, -24.2, 21.2, -4.2, 13.6, 29.7, 30.3, p.trim);
  // grand-rex.ts:65 the step along the boulevard's wall head
  block(out, -14, 26, -19, -4, 21, 23, shade(WHITE, 0.97));
  // grand-rex.ts:67 the boulevard wall: the frame and the great letters, the blade at the far end
  const double wz = groundZ;
  const double fx0 = -5.5;
  const double fx1 = 21;
  const double fy0 = 6.4;
  const double fy1 = 18.8;
  const std::array<std::array<double, 4>, 4> fr = {{{fx0, fx1, fy0, fy0 + 0.35}, {fx0, fx1, fy1 - 0.35, fy1}, {fx0, fx0 + 0.35, fy0, fy1}, {fx1 - 0.35, fx1, fy0, fy1}}};
  for (const auto& r : fr) {
    litOn(out, Face::mz, wz, r[0], r[1], r[2], r[3], RED, 0.08);
  }
  lettersOn(out, Face::mz, wz, (fx0 + fx1) / 2, 8.2, "REX", LO(8.2, RED, 0.72, 1.0, 1.5, EMIT, 0.1));
  // grand-rex.ts:77 the pale pier at the far end, the blade on it
  block(out, 23, 28.45, wz, -15, 0, 25, shade(WHITE, 0.97));
  block(out, 25.5, 26.4, wz - 1.5, wz, 9, 21, RED);
  struct CY { const char* ch; double y; };
  for (const CY& e : {CY{"R", 17.5}, CY{"E", 14}, CY{"X", 10.5}}) {
    lettersOn(out, Face::mz, wz - 1.5, 25.95, e.y, e.ch, LO(2.6, WHITE, 0.28, 0.2, std::nullopt, EMIT, 0.02));
    lettersOn(out, Face::px, 26.4, wz - 0.75, e.y, e.ch, LO(2.6, WHITE, 0.5, 0.28, std::nullopt, EMIT, 0.02));
    lettersOn(out, Face::mx, 25.5, wz - 0.75, e.y, e.ch, LO(2.6, WHITE, 0.5, 0.28, std::nullopt, EMIT, 0.02));
  }
  // grand-rex.ts:85 the Rue Poissonniere side: the wall's short grid of windows, the step back above
  sideWindows(out, p);
  // grand-rex.ts:87 the street storey and the canopy round everything
  streetFoot(out, p);
  // grand-rex.ts:89 the tower, drawn in its own frame facing the crossing
  MeshBuilder part;
  tower(part, p);
  placed(out, part, TOWER_TURN, TOWER_X, TOWER_Z);
}

}  // namespace grand_rex_ts

// grand-rex.ts:37
inline void grandRex(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, grand_rex_ts::HX, grand_rex_ts::HZ, [](MeshBuilder& q) { grand_rex_ts::draw(q); });
}

}  // namespace geo
