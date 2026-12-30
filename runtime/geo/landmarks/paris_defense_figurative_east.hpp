// landmarks/paris/defense-famous/works/figurativeEast.ts — La Defense's figurative works of the east dalle (group figurative-east):
// Mitoraj's Grand Toscano, Miro's Personnages fantastiques, Pouvreau's stele, Delfino's Lieux du corps, Caillard's Hercules, Silva's
// Dame Lune, Derbre's La Terre, Torricini's Grenouille, Fenosa's Ophelie, Selinger's La Danse, de Miller's Somnambule, Siptrott's
// Hommes de la cite, Leygue's Corolles, Busato's Dialogue. `// figurativeEast.ts:N` tags. File-local helpers live in
// geo::figurative_east_ts; the builders are re-exported into geo at the end.
#pragma once
#include <cmath>
#include <utility>
#include <vector>

#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../models.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {

namespace figurative_east_ts {

// figurativeEast.ts:16-19 STAND_IN: which works draw their stand-in sculpture (all true in the TS; miro, pouvreau, corolles have no flag)
struct StandIn {
  bool toscano = true, hercules = true, dameLune = true, terre = true, ophelie = true, somnambule = true, hommes = true, lieux = true,
       danse = true, dialogue = true, grenouille = true;
};
inline constexpr StandIn STAND_IN{};

// figurativeEast.ts:20-25 colours
inline const Rgb PLINTH_STONE = hex("#a9a69d");
inline const Rgb WATER = hex("#6f93a8");
inline const Rgb GRANITE_G = hex("#8d8d8a");
inline const Rgb BLACKBRONZE = hex("#1f1d1c");
inline const Rgb VERDIGRIS = hex("#4f6f5c");

// figurativeEast.ts:27 SAMPLE_R
constexpr double SAMPLE_R = 2.5;

// figurativeEast.ts:28-36 dalle: the ground of the dalle at the model's middle (max over a few samples)
inline double dalle(const Fit& fit) {
  if (!fit.groundAt) return fit.grade.value_or(0);
  double m = fit.grade.value_or(0);
  const double samples[5][2] = {{0, 0}, {SAMPLE_R, 0}, {-SAMPLE_R, 0}, {0, SAMPLE_R}, {0, -SAMPLE_R}};
  for (const auto& s : samples) {
    const double v = fit.groundAt(s[0], s[1]);
    if (std::isfinite(v)) m = jsMax(m, v);
  }
  return m;
}

// figurativeEast.ts:38-43 lifted: run a drawing, then lift what it drew by dy (the dalle's height)
template <class F>
inline void lifted(MeshBuilder& out, double dy, F draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from; i < out.positions.size(); i += 3) out.positions[i + 1] += dy;
}

// figurativeEast.ts:44-50 lathe: a body of revolution, profile [height above y0, radius] pairs
inline void lathe(MeshBuilder& out, double cx, double cz, double y0, const std::vector<std::pair<double, double>>& prof, const Rgb& c,
                  int sides = 14) {
  for (size_t i = 0; i + 1 < prof.size(); i++) {
    const double h0 = prof[i].first, r0 = prof[i].second, h1 = prof[i + 1].first, r1 = prof[i + 1].second;
    prism(out, cx, cz, y0 + h0, y0 + h1, jsMax(0.01, r0), sides, c, FIXED, jsMax(0.01, r1), i == 0 || i + 2 == prof.size());
  }
}

// figurativeEast.ts:51-56 plinth: two stone steps at (cx, cz), half-sizes hx, hz, height h; returns its top
inline double plinth(MeshBuilder& out, double cx, double cz, double hx, double hz, double h, const Rgb& c = PLINTH_STONE) {
  block(out, cx - hx, cx + hx, cz - hz, cz + hz, 0, h * 0.4, shade(c, 0.9));
  block(out, cx - hx * 0.85, cx + hx * 0.85, cz - hz * 0.85, cz + hz * 0.85, h * 0.4, h, c);
  return h;
}

// figurativeEast.ts:57-58 rnd: deterministic pseudo-random in [0,1)
inline double rnd(double i) {
  const double s = jsSin(i * 127.1 + 311.7) * 43758.5453;
  return s - std::floor(s);
}

// figurativeEast.ts:59-65 ball: a ball of radius r centred (cx, cy, cz), from stacked tapered prisms
inline void ball(MeshBuilder& out, double cx, double cy, double cz, double r, const Rgb& col, int bands = 6, int sides = 10) {
  for (int i = 0; i < bands; i++) {
    const double a0 = M_PI * (double(i) / bands) - M_PI / 2, a1 = M_PI * (double(i + 1) / bands) - M_PI / 2;
    prism(out, cx, cz, cy + r * jsSin(a0), cy + r * jsSin(a1), jsMax(0.001, r * jsCos(a0)), sides, col, FIXED,
          jsMax(0.001, r * jsCos(a1)), i == bands - 1);
  }
}

// figurativeEast.ts:68-76 Mitoraj, Le Grand Toscano
constexpr double TOSCANO_H = 3.7;
inline void toscano(MeshBuilder& out) {
  const double y = plinth(out, 0, 0, 2.0, 1.6, 0.6, GRANITE_G);
  if (!STAND_IN.toscano) return;
  const double H = TOSCANO_H;
  lathe(out, 0, 0, y, {{0, 1.25}, {0.15 * H, 1.45}, {0.5 * H, 1.55}, {0.82 * H, 1.2}, {0.93 * H, 0.65}, {H, 0.6}}, BLACKBRONZE, 14);
  for (double s : {-1.0, 1.0}) ball(out, s * 1.15, y + 0.72 * H, 0, 0.62, BLACKBRONZE, 5, 8);  // broken shoulders
  block(out, -0.2, 0.2, 1.38, 1.45, y + 0.5 * H, y + 0.5 * H + 0.4, hex("#3a3835"));           // chest patch
}

// figurativeEast.ts:78-95 Miro, Personnages fantastiques
constexpr double MIRO_H0 = 8.6, MIRO_H1 = 12, MIRO_GAP = 6;
inline const Rgb MIRO_BLUE = hex("#2f4fa8");
inline const Rgb MIRO_RED = hex("#d23a2c");
inline const Rgb MIRO_YEL = hex("#f2c92c");
inline void miro(MeshBuilder& out) {
  const double zA = MIRO_GAP / 2, zB = -MIRO_GAP / 2, HA = MIRO_H0, HB = MIRO_H1;
  block(out, -1.4, 1.4, zA - 1.4, zA + 1.4, 0, 0.3, hex("#bdb8ae"));
  block(out, -1.6, 1.6, zB - 1.6, zB + 1.6, 0, 0.3, hex("#bdb8ae"));
  // A
  lathe(out, 0, zA, 0.3, {{0, 0.9}, {0.5 * HA, 0.75}, {HA - 2.6, 0.8}}, MIRO_YEL, 12);
  ball(out, 0, HA - 1.45, zA, 1.45, MIRO_BLUE, 8, 14);
  ball(out, 0, HA - 1.3, zA - 1.3, 0.45, MIRO_RED, 4, 8);  // red eye toward B
  // B
  lathe(out, 0, zB, 0.3, {{0, 1.9}, {0.45 * HB, 1.35}, {0.8 * HB, 0.8}, {HB - 0.3, 0.12}}, MIRO_BLUE, 14);
  ball(out, 0, 0.62 * HB, zB, 0.95, MIRO_RED, 6, 10);                                    // red head
  strut(out, {0, 0.62 * HB, zB + 0.3}, {0, 0.66 * HB, zB + 2.4}, 1.5, 1.0, MIRO_RED);   // beak toward A
}

// figurativeEast.ts:97-104 Paul Belmondo, stele en hommage a Emmanuel Pouvreau
constexpr double STELE_H = 0.9;
inline void pouvreau(MeshBuilder& out) {
  block(out, -0.5, 0.5, -0.5, 0.5, 0, STELE_H, hex("#8f8f8c"));
  prism(out, 0, 0, STELE_H, STELE_H + 0.03, 0.4, 16, BLACKBRONZE, FIXED);
  block(out, -0.2, 0.2, 0.5, 0.52, 0.3, 0.6, BLACKBRONZE);
}

// figurativeEast.ts:106-117 Leonardo Delfino, Les Lieux du corps
constexpr double LIEUX_H = 3.0;
inline void lieux(MeshBuilder& out) {
  const double y = plinth(out, 0, 0, 2.6, 1.0, 0.4, GRANITE_G);
  if (!STAND_IN.lieux) return;
  // x, z, h, r
  const double FORMS[6][4] = {{-2.0, 0.1, 1.4, 0.35}, {-1.1, -0.2, 2.6, 0.38}, {-0.2, 0.2, LIEUX_H, 0.34},
                              {0.7, -0.1, 2.3, 0.4},  {1.5, 0.2, 1.7, 0.33},   {2.1, -0.2, 1.0, 0.5}};
  for (const auto& f : FORMS) {
    const double x = f[0], z = f[1], h = f[2], r = f[3];
    lathe(out, x, z, y, {{0, r * 1.5}, {0.35 * h, r}, {0.72 * h, r * 1.1}, {0.8 * h, r * 1.7}, {0.94 * h, r * 1.9}, {h, r * 0.8}},
          BLACKBRONZE, 10);  // column swelling to a mushroom cap
  }
  lathe(out, -0.6, 0.3, y, {{0, 0.5}, {0.4, 0.55}, {0.8, 0.35}}, BLACKBRONZE, 10);
}

// figurativeEast.ts:119-129 Leo Caillard, Hercules in the Wind
constexpr double HERC_H = 2.8;
inline void hercules(MeshBuilder& out) {
  const double y = plinth(out, 0, 0, 0.6, 0.6, 1.2, hex("#e8e6e0"));
  if (!STAND_IN.hercules) return;
  const double H = HERC_H;
  lathe(out, 0, 0, y, {{0, 0.5}, {0.08 * H, 0.8}, {0.4 * H, 1.0}, {0.55 * H, 0.55}, {0.6 * H, 0.45}, {0.88 * H, 0.45}, {H, 0.15}},
        hex("#f2f0ea"), 14);
  for (double dz : {-0.2, 0.2}) strut(out, {0, y + 0.55 * H, dz}, {-1.3, y + 0.5 * H, dz * 3}, 0.3, 0.4, hex("#f2f0ea"));  // windblown locks
}

// figurativeEast.ts:131-149 Julio Silva, Dame Lune
constexpr double LUNE_H = 4.5;
inline const Rgb LUNE_MARBLE = hex("#d6d6d2");
inline void dameLune(MeshBuilder& out) {
  const double y = plinth(out, 0, 0, 1.2, 1.2, 0.2, GRANITE_G);
  if (!STAND_IN.dameLune) return;
  const int SEG = 12;
  auto off = [](double t) { return jsSin(t * M_PI * 1.6) * 0.45 * t; };
  auto r = [](double t) { return 0.7 - 0.35 * jsSin(jsMin(1, t * 1.4) * M_PI / 2) + (t > 0.9 ? 0.0 : 0.0); };
  for (int i = 0; i < SEG; i++) {
    const double t0 = double(i) / SEG, t1 = double(i + 1) / SEG;
    prism(out, off(t0), 0, y + t0 * LUNE_H * 0.82, y + t1 * LUNE_H * 0.82, r(t0), 10, LUNE_MARBLE, FIXED, r(t1), false);
  }
  const double ox = jsSin(1 * M_PI * 1.6) * 0.45;
  box(out, ox, y + LUNE_H * 0.9, 0, 0.18, 0.62 * LUNE_H / 4.5, 0.62, LUNE_MARBLE, FIXED);  // the disc, flat to the x axis
  block(out, ox - 0.18, ox + 0.18, -0.2, 0.2, y + LUNE_H * 0.82 - 0.2, y + LUNE_H * 0.82 + 0.2, LUNE_MARBLE);
}

// figurativeEast.ts:151-165 Louis Derbre, La Terre
constexpr double TERRE_D = 5.5, TERRE_TUBE = 0.38;
inline void terre(MeshBuilder& out) {
  const double y = plinth(out, 0, 0, 1.0, 1.0, 0.4, GRANITE_G);
  if (!STAND_IN.terre) return;
  const double R = TERRE_D / 2, cy = y + 0.7 + R;
  const int SEG = 24;
  auto bulge = [](double a) { return TERRE_TUBE * (0.8 + 0.5 * std::fabs(jsSin(a * 2))); };
  for (int i = 0; i < SEG; i++) {
    const double a0 = (double(i) / SEG) * M_PI * 2, a1 = (double(i + 1) / SEG) * M_PI * 2;
    strut(out, {R * jsCos(a0), cy + R * jsSin(a0), 0}, {R * jsCos(a1), cy + R * jsSin(a1), 0.0}, bulge(a0) * 2, bulge(a0) * 2, VERDIGRIS);
  }
  for (double sy : {-1.0, 1.0}) ball(out, 0.0, cy + sy * R * 0.55, 0, 0.3, VERDIGRIS, 4, 8);  // joined hands / heads
  block(out, -0.3, 0.3, -0.3, 0.3, y, y + 0.7, GRANITE_G);                                    // the ring stands on a stub
}

// figurativeEast.ts:167-186 Claude Torricini, La Grenouille
inline void grenouille(MeshBuilder& out) {
  prism(out, 0, 0, 0, 0.3, 1.25, 16, PLINTH_STONE, FIXED);
  prism(out, 0, 0, 0.3, 0.6, 0.85, 16, PLINTH_STONE, FIXED);
  if (STAND_IN.grenouille) {
    const Rgb FROG = hex("#5a4a2a");
    lathe(out, 0, 0, 0.6, {{0, 0.6}, {0.35, 0.55}, {0.7, 0.4}, {1.0, 0.3}}, FROG, 10);  // squat body
    ball(out, 0, 1.2, 0.3, 0.38, FROG, 4, 8);                                          // head with eye bump
    ball(out, 0, 1.45, 0.05, 0.12, FROG, 3, 6);
    block(out, -0.35, 0.35, 0.3, 0.85, 0.85, 0.98, FROG);                              // open mouth lip
  }
  for (int k = 0; k < 4; k++) {  // benches: arcs of granite blocks at r = 3.6
    for (int i = 0; i < 5; i++) {
      const double a = (k * 90 + 10 + i * 14) * M_PI / 180;
      box(out, jsCos(a) * 3.6, 0.25, jsSin(a) * 3.6, 0.55, 0.25, 0.4, GRANITE_G, FIXED);
    }
  }
}

// figurativeEast.ts:188-195 Fenosa, Ophelie
inline void ophelie(MeshBuilder& out) {
  block(out, -2.6, 2.6, -0.3, 0.3, 0, 2.4, hex("#b4b0a6"));
  block(out, -2.7, 2.7, -0.4, 0.4, 2.4, 2.9, hex("#4f6a3a"));  // ivy cap
  if (!STAND_IN.ophelie) return;
  for (double x : {-1.1, 1.1}) block(out, x - 0.5, x + 0.5, 0.3, 0.38, 0.3, 2.2, BLACKBRONZE);
}

// figurativeEast.ts:197-208 Shelomo Selinger, La Danse
inline void danse(MeshBuilder& out) {
  const Rgb GR = hex("#a9a095");
  for (int k = 0; k < 4; k++) {
    const double cx = (k - 1.5) * 4.0, hx = 1.8;
    block(out, cx - hx, cx + hx, -0.6, 0.6, 0, 0.9, GR);
    block(out, cx - hx + 0.2, cx + hx - 0.2, -0.45, 0.45, 0.9, 1.0, hex("#4f6a3a"));  // planting
    if (!STAND_IN.danse) continue;
    for (int i = 0; i < 5; i++) ball(out, cx - hx + 0.5 + i * 0.7, 0.5 + 0.12 * (i % 2), 0.62, 0.3, GR, 4, 8);  // relief bosses
  }
}

// figurativeEast.ts:210-223 Henri de Miller, Le Somnambule
constexpr double SOMN_H = 3.2;
inline void somnambule(MeshBuilder& out) {
  box(out, 0, 0.6, 0, 0.6, 0.6, 0.6, GRANITE_G, FIXED);
  ball(out, 0.1, 1.45, 0, 0.45, hex("#6a4a2a"), 5, 10);
  if (!STAND_IN.somnambule) return;
  const double y = 1.8;
  strut(out, {0.1, y, 0}, {0.55, y + 0.55 * SOMN_H, 0}, 0.16, 0.12, BLACKBRONZE);               // leaning torso
  strut(out, {0.1, y, 0}, {-0.5, y - 0.1, 0}, 0.1, 0.1, BLACKBRONZE);                            // trailing leg
  strut(out, {0.55, y + 0.55 * SOMN_H, 0}, {-0.6, y + 0.9 * SOMN_H, 0}, 0.08, 0.08, BLACKBRONZE);  // raised arm
  strut(out, {0.55, y + 0.55 * SOMN_H, 0}, {1.5, y + 0.5 * SOMN_H, 0}, 0.08, 0.08, BLACKBRONZE);   // other arm
  ball(out, 0.62, y + 0.62 * SOMN_H, 0, 0.12, BLACKBRONZE, 3, 6);
}

// figurativeEast.ts:225-237 France and Hughes Siptrott, Les Hommes de la cite
constexpr double HOMMES_H = 2.3;
inline void hommes(MeshBuilder& out) {
  block(out, -3.0, 3.0, -1.4, 1.4, 0, 0.12, hex("#c9c3b6"));
  if (!STAND_IN.hommes) return;
  const double POS[8][2] = {{-2.4, 0.3}, {-1.6, -0.5}, {-0.8, 0.4}, {0.1, -0.4}, {0.9, 0.5}, {1.8, -0.2}, {2.5, 0.6}, {-0.2, 1.0}};
  for (int i = 0; i < 8; i++) {
    const double x = POS[i][0], z = POS[i][1];
    const double h = HOMMES_H * (0.92 + 0.12 * rnd(i));
    lathe(out, x, z, 0.12, {{0, 0.28}, {0.2 * h, 0.32}, {0.62 * h, 0.34}, {0.82 * h, 0.3}, {0.88 * h, 0.12}, {0.93 * h, 0.14}, {h, 0.1}},
          i % 2 ? VERDIGRIS : hex("#6a5a3a"), 8);
  }
}

// figurativeEast.ts:239-255 Louis Leygue, La Fontaine des corolles
constexpr double COROLLE_H = 5.0;
inline void corolles(MeshBuilder& out) {
  const double POOL = 4.2;
  block(out, -POOL, POOL, -POOL, POOL, 0, 0.45, hex("#8f8c85"));
  block(out, -POOL + 0.35, POOL - 0.35, -POOL + 0.35, POOL - 0.35, 0.45, 0.47, WATER);
  lathe(out, 0, 0, 0.45, {{0, 0.5}, {0.3 * COROLLE_H, 0.35}, {0.6 * COROLLE_H, 0.3}}, BLACKBRONZE, 10);
  // dx, height share, radius, tilt (z lean)
  const double BOWLS[3][4] = {{0.0, 0.2, 2.1, 0.0}, {0.4, 0.55, 1.6, 0.35}, {-0.3, 0.85, 1.2, -0.3}};
  for (const auto& b : BOWLS) {
    const double dx = b[0], hs = b[1], r = b[2], tilt = b[3];
    const double y0 = 0.45 + hs * COROLLE_H;
    for (int i = 0; i < 4; i++) {
      const double t0 = double(i) / 4, t1 = double(i + 1) / 4;
      prism(out, dx + tilt * t0 * 2, tilt * t0 * 0.8, y0 + t0 * 0.9, y0 + t1 * 0.9, r * (0.35 + 0.65 * t0), 14, BLACKBRONZE, FIXED,
            r * (0.35 + 0.65 * t1), i == 0);
    }
  }
}

// figurativeEast.ts:257-275 Gualtiero Busato, La Fontaine du dialogue
constexpr double DIALOGUE_H = 1.9;
inline void dialogue(MeshBuilder& out) {
  prism(out, 0, 0, 0, 0.12, 4.1, 20, hex("#bdb6a8"), FIXED);
  for (int i = 0; i < 16; i++) {
    const double a = (double(i) / 16) * M_PI * 2;
    if (i % 4 == 0) continue;
    box(out, jsCos(a) * 3.6, 0.3, jsSin(a) * 3.6, 0.7, 0.3, 0.3, GRANITE_G, FIXED);
  }
  block(out, -0.45, 0.45, -0.45, 0.45, 0.12, DIALOGUE_H, BLACKBRONZE);
  if (!STAND_IN.dialogue) return;
  const Rgb GOLDB = hex("#8a6a30");
  lathe(out, -0.3, 0, DIALOGUE_H, {{0, 0.35}, {0.5, 0.3}, {0.9, 0.2}}, GOLDB, 8);
  lathe(out, 0.3, 0, DIALOGUE_H, {{0, 0.3}, {0.45, 0.28}, {0.8, 0.2}}, GOLDB, 8);
  ball(out, -0.3, DIALOGUE_H + 1.05, 0, 0.17, GOLDB, 3, 6);
  ball(out, 0.3, DIALOGUE_H + 0.95, 0, 0.17, GOLDB, 3, 6);
}

// figurativeEast.ts:277-292 the exported works: each draws lifted by the dalle's height (the TS wrap)
inline void defenseToscano(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { toscano(out); }); }
inline void defenseMiro(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { miro(out); }); }
inline void defensePouvreau(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { pouvreau(out); }); }
inline void defenseLieuxDuCorps(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { lieux(out); }); }
inline void defenseHercules(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { hercules(out); }); }
inline void defenseDameLune(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { dameLune(out); }); }
inline void defenseTerreDerbre(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { terre(out); }); }
inline void defenseGrenouille(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { grenouille(out); }); }
inline void defenseOphelie(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { ophelie(out); }); }
inline void defenseDanse(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { danse(out); }); }
inline void defenseSomnambule(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { somnambule(out); }); }
inline void defenseHommesCite(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { hommes(out); }); }
inline void defenseCorolles(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { corolles(out); }); }
inline void defenseDialogue(MeshBuilder& out, const Fit& fit) { lifted(out, dalle(fit), [&]() { dialogue(out); }); }

}  // namespace figurative_east_ts

// the builders' public names, in geo
using figurative_east_ts::defenseCorolles;
using figurative_east_ts::defenseDameLune;
using figurative_east_ts::defenseDanse;
using figurative_east_ts::defenseDialogue;
using figurative_east_ts::defenseGrenouille;
using figurative_east_ts::defenseHercules;
using figurative_east_ts::defenseHommesCite;
using figurative_east_ts::defenseLieuxDuCorps;
using figurative_east_ts::defenseMiro;
using figurative_east_ts::defenseOphelie;
using figurative_east_ts::defensePouvreau;
using figurative_east_ts::defenseSomnambule;
using figurative_east_ts::defenseTerreDerbre;
using figurative_east_ts::defenseToscano;

}  // namespace geo
