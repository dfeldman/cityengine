// landmarks/paris/monuments/minor/: monument-corps-expeditionnaire-russe, monument-defenseurs-belfort, monument-expansion-coloniale,
// monument-foret-candelabres, monument-grand-assistant.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"
#include "../models.hpp"

namespace geo {

// ---- monument-corps-expeditionnaire-russe.ts
namespace monument_corps_expeditionnaire_russe_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.4, HZ = 1.4;
constexpr double PL_HW = 1.5, PL_HD = 0.62, PL_H = 0.9, STEP_OUT = 0.12, STEP_H = 0.1, CAP_OUT = 0.05, CAP_H = 0.22;
inline void draw(MeshBuilder& q) {  // :16
  const Rgb GRANITE = hex("#2e3032"), BRONZE = hex("#6b5a3c");
  auto y = [](double v) { return G + v; };
  block(q, -PL_HW - STEP_OUT, PL_HW + STEP_OUT, -PL_HD - STEP_OUT, PL_HD + STEP_OUT, y(0), y(STEP_H), shade(GRANITE, 1.25));
  block(q, -PL_HW, PL_HW, -PL_HD, PL_HD, y(STEP_H), y(STEP_H + PL_H), GRANITE);
  block(q, -PL_HW - CAP_OUT, PL_HW + CAP_OUT, -PL_HD - CAP_OUT, PL_HD + CAP_OUT, y(STEP_H + PL_H), y(STEP_H + PL_H + CAP_H), shade(GRANITE, 1.1));
  for (int s : {-1, 1}) {
    PlaqueO p; p.x = 0; p.z = s * (PL_HD + CAP_OUT + 0.001); p.y0 = y(STEP_H + PL_H + 0.04); p.w = 2.6; p.h = 0.14; p.panel = shade(GRANITE, 1.1); p.letters = hex("#7d7f80"); p.lines = {0.95}; plaque(q, p);
  }
  { PlaqueO p; p.x = 0; p.z = -PL_HD - 0.001; p.y0 = y(STEP_H + 0.28); p.w = 1.5; p.h = 0.5; p.panel = BRONZE; p.letters = shade(BRONZE, 0.55); p.lines = {0.9, 0.85, 0.9, 0.7}; plaque(q, p); }
}
}  // namespace
inline void monumentCorpsExpeditionnaireRusse(MeshBuilder& out, const Fit& fit) { using namespace monument_corps_expeditionnaire_russe_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-defenseurs-belfort.ts
namespace monument_defenseurs_belfort_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.5;
constexpr double W = 1.8, D = 0.9, BASE_H = 1.0, PLINTH_HW = 0.38, PLINTH_OUT = 0.17, PLINTH_H = 1.2, WING_W = 0.5, WING_D = 0.55, WING_H = 2.25;
constexpr double PED_HW = 0.37, PED_HD = 0.27, PED_H = 3.3, MED_W = 0.34, MED_H = 0.5, MED_Y = 1.3;
inline void draw(MeshBuilder& q) {  // :17
  const Rgb STONE = hex("#a9a8a2"), BRONZE = hex("#3f5a4f"), INSCR = hex("#7d7c76");
  auto y = [](double v) { return G + v; };
  const double zf = -D / 2;
  block(q, -W / 2 - 0.1, W / 2 + 0.1, zf - 0.1, D / 2 + 0.1, y(0), y(0.08), shade(STONE, 0.9));
  block(q, -W / 2, W / 2, zf, D / 2, y(0.08), y(BASE_H), STONE);
  block(q, -W / 2 - 0.04, W / 2 + 0.04, zf - 0.04, D / 2 + 0.04, y(BASE_H - 0.07), y(BASE_H), shade(STONE, 1.05));
  block(q, -PLINTH_HW, PLINTH_HW, zf - PLINTH_OUT, zf, y(0.08), y(PLINTH_H), shade(STONE, 1.02));
  block(q, -PLINTH_HW - 0.04, PLINTH_HW + 0.04, zf - PLINTH_OUT - 0.04, zf + 0.02, y(PLINTH_H - 0.08), y(PLINTH_H), shade(STONE, 1.06));
  { PlaqueO p; p.x = 0; p.z = zf - PLINTH_OUT; p.y0 = y(0.62); p.w = 0.66; p.h = 0.5; p.panel = shade(STONE, 0.97); p.letters = INSCR; p.lines = {0.5, 0.9, 0.7}; plaque(q, p); }
  block(q, -0.24, 0.24, zf - PLINTH_OUT - 0.05, zf - PLINTH_OUT, y(0.16), y(0.4), BRONZE);
  block(q, -0.16, 0.16, zf - PLINTH_OUT - 0.05, zf - PLINTH_OUT, y(0.4), y(0.5), BRONZE);
  block(q, -0.17, 0.17, zf - PLINTH_OUT - 0.07, zf - PLINTH_OUT - 0.05, y(0.2), y(0.34), shade(BRONZE, 1.25));
  for (int sx : {-1, 1}) block(q, sx * 0.62 - 0.12, sx * 0.62 + 0.12, zf - 0.02, zf, y(0.55), y(0.7), INSCR);
  for (int sx : {-1, 1}) {
    const double zw = -WING_D / 2;
    const double lo = sx > 0 ? PED_HW - 0.05 : -W / 2 + 0.02, hi = sx > 0 ? W / 2 - 0.02 : -(PED_HW - 0.05);
    block(q, lo, hi, zw, WING_D / 2, y(BASE_H), y(WING_H - 0.25), STONE);
    block(q, lo + 0.04, hi - 0.04, zw + 0.02, WING_D / 2 - 0.02, y(WING_H - 0.25), y(WING_H - 0.1), shade(STONE, 1.03));
    block(q, lo + 0.1, hi - 0.1, zw + 0.04, WING_D / 2 - 0.04, y(WING_H - 0.1), y(WING_H), shade(STONE, 1.05));
    const double cx = (lo + hi) / 2;
    block(q, cx - MED_W / 2 - 0.03, cx + MED_W / 2 + 0.03, zw - 0.03, zw, y(MED_Y - 0.03), y(MED_Y + MED_H + 0.03), shade(STONE, 1.08));
    block(q, cx - MED_W / 2, cx + MED_W / 2, zw - 0.045, zw - 0.03, y(MED_Y), y(MED_Y + MED_H), BRONZE);
    block(q, cx - MED_W * 0.3, cx + MED_W * 0.3, zw - 0.055, zw - 0.045, y(MED_Y + MED_H * 0.5), y(MED_Y + MED_H * 0.9), shade(BRONZE, 1.3));
  }
  block(q, -PED_HW, PED_HW, -PED_HD, PED_HD, y(BASE_H), y(PED_H - 0.15), STONE);
  block(q, -PED_HW - 0.06, PED_HW + 0.06, -PED_HD - 0.06, PED_HD + 0.06, y(PED_H - 0.15), y(PED_H), shade(STONE, 1.06));
  block(q, -0.12, 0.12, -PED_HD - 0.02, -PED_HD, y(2.6), y(2.95), shade(STONE, 0.9));
  for (int sx : {-1, 1}) block(q, sx * (PED_HW + 0.02) - 0.08, sx * (PED_HW + 0.02) + 0.08, -PED_HD - 0.03, PED_HD + 0.03, y(PED_H - 0.45), y(PED_H - 0.2), shade(STONE, 1.04));
  block(q, -0.2, 0.2, -0.2, 0.2, y(PED_H), y(PED_H + 0.04), shade(STONE, 1.04));
}
}  // namespace
inline void monumentDefenseursBelfort(MeshBuilder& out, const Fit& fit) { using namespace monument_defenseurs_belfort_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-expansion-coloniale.ts
namespace monument_expansion_coloniale_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 7.0, HZ = 7.0;
constexpr double PIECES[4][5] = {{-4.9, 3.3, 1.0, 0.8, 0.14}, {-1.6, 4.4, 0.85, 0.75, 0.12}, {1.7, 1.1, 0.8, 0.7, 0.12}, {3.5, -2.8, 1.6, 0.7, 0.1}};
inline void draw(MeshBuilder& q) {  // :19
  const Rgb SLAB = hex("#7e796e"), DARK = hex("#5b574f");
  for (const auto& p : PIECES) {
    const double x = p[0], z = p[1], hw = p[2], hd = p[3], h = p[4];
    block(q, x - hw, x + hw, z - hd, z + hd, G, G + h, SLAB);
    block(q, x - hw * 0.9, x + hw * 0.7, z - hd * 0.8, z + hd * 0.9, G + h, G + h + 0.04, shade(DARK, 1.1));
  }
}
}  // namespace
inline void monumentExpansionColoniale(MeshBuilder& out, const Fit& fit) { using namespace monument_expansion_coloniale_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-foret-candelabres.ts
namespace monument_foret_candelabres_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.2, HZ = 2.2;
enum class Head { dbl, cone, globe, cobra, box, plain, crook };
struct Lamp { double x, z, h, lean, dir; Head head; };
constexpr Lamp LAMPS[9] = {
  {-3.2, 0.6, 9.6, 0, 0, Head::dbl}, {-2.6, -1.0, 6.8, 2, 200, Head::cone}, {-1.6, 0.9, 8.6, 0, 0, Head::globe}, {-0.9, -0.6, 10.2, 3, 30, Head::cobra},
  {0.2, 1.3, 7.2, 0, 0, Head::box}, {0.9, -0.9, 9.3, 7, 340, Head::crook}, {1.8, 0.4, 8.0, 4, 160, Head::dbl}, {2.7, -0.3, 11.4, 0, 0, Head::plain}, {3.3, 1.2, 6.2, 0, 0, Head::cone}};
constexpr double R0 = 0.11, R1 = 0.065;
inline void lamp(MeshBuilder& q, double x, double z, double h, double lean, double dir, Head head) {  // :25
  const Rgb POLE = hex("#45494d"), HEADC = hex("#5b5f63"), SHADE = hex("#d9dad6"), GLOBE = hex("#ecebe2");
  const double l = (lean * PI) / 180, d = (dir * PI) / 180;
  const V3 top = {x + jsSin(l) * h * jsCos(d), G + jsCos(l) * h, z + jsSin(l) * h * jsSin(d)};
  { LatheOpts o; o.capTop = true; lathe(q, x, z, {{0.2, G - 0.3}, {0.2, G + 0.35}, {R0, G + 0.5}}, 10, shade(POLE, 0.85), FIXED, o); }
  sweptTube(q, {{x, G + 0.4, z}, top}, [](double t) { return R0 + (R1 - R0) * t; }, 8, POLE);
  const double tx = top[0], ty = top[1], tz = top[2];
  switch (head) {
    case Head::dbl:
      sweptTube(q, {{tx - 1.1, ty - 0.1, tz}, {tx, ty + 0.15, tz}, {tx + 1.1, ty - 0.1, tz}}, 0.06, 6, POLE);
      for (int s : {-1, 1}) block(q, tx + s * 1.1 - 0.45, tx + s * 1.1 + 0.45, tz - 0.18, tz + 0.18, ty - 0.25, ty - 0.08, HEADC);
      break;
    case Head::cone: { LatheOpts o; o.capBottom = true; lathe(q, tx, tz, {{0.55, ty - 0.55}, {0.38, ty - 0.3}, {0.12, ty}, {0, ty + 0.05}}, 14, SHADE, FIXED, o); break; }
    case Head::globe:
      lathe(q, tx, tz, {{0, ty - 0.02}, {0.24, ty + 0.06}, {0.33, ty + 0.3}, {0.24, ty + 0.55}, {0, ty + 0.62}}, 12, GLOBE);
      break;
    case Head::cobra:
      sweptTube(q, {{tx, ty - 0.4, tz}, {tx + 0.5, ty + 0.15, tz}, {tx + 1.3, ty + 0.3, tz}, {tx + 2.0, ty + 0.2, tz}}, 0.06, 6, POLE);
      block(q, tx + 1.7, tx + 2.6, tz - 0.22, tz + 0.22, ty + 0.02, ty + 0.2, HEADC);
      break;
    case Head::box:
      block(q, tx - 0.25, tx + 0.25, tz - 0.25, tz + 0.25, ty, ty + 0.6, HEADC);
      block(q, tx - 0.32, tx + 0.32, tz - 0.32, tz + 0.32, ty + 0.6, ty + 0.7, shade(HEADC, 0.8));
      break;
    case Head::crook:
      sweptTube(q, {{tx, ty, tz}, {tx - 0.15, ty + 0.5, tz}, {tx - 0.6, ty + 0.75, tz}, {tx - 1.05, ty + 0.55, tz}, {tx - 1.15, ty + 0.25, tz}}, 0.055, 6, POLE);
      lathe(q, tx - 1.15, tz, {{0.08, ty + 0.25}, {0.28, ty - 0.1}, {0.22, ty - 0.35}, {0, ty - 0.4}}, 10, HEADC);
      break;
    case Head::plain:
      lathe(q, tx, tz, {{R1, ty}, {0.14, ty + 0.1}, {0.14, ty + 0.4}, {0, ty + 0.5}}, 10, HEADC);
      break;
  }
}
inline void draw(MeshBuilder& q) { for (const auto& l : LAMPS) lamp(q, l.x, l.z, l.h, l.lean, l.dir, l.head); }
}  // namespace
inline void foretCandelabres(MeshBuilder& out, const Fit& fit) { using namespace monument_foret_candelabres_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-grand-assistant.ts
namespace monument_grand_assistant_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 0.75, HZ = 0.75;
constexpr double PILLAR_HW = 0.55, PILLAR_H = 4.1, COURSE = 0.1, JIT = 0.035, CAP_HW = 0.5, CAP_H = 0.06;
inline void draw(MeshBuilder& q) {  // :14
  const Rgb SLATE = hex("#5d5f5a");
  const int n = int(jsRound(PILLAR_H / COURSE));
  for (int i = 0; i < n; i++) {
    const double a = jsSin(i * 12.9898) * 43758.5453, b = jsSin(i * 78.233) * 12345.678, s = jsSin(i * 3.7) * 0.5 + 0.5;
    const double ox = (a - std::floor(a) - 0.5) * 2 * JIT, oz = (b - std::floor(b) - 0.5) * 2 * JIT;
    const double hw = PILLAR_HW - 0.02 + s * 0.03;
    const double y0 = G + i * COURSE, y1 = y0 + COURSE - 0.012;
    block(q, ox - hw, ox + hw, oz - hw, oz + hw, y0, y1, shade(SLATE, 0.85 + 0.2 * s));
    block(q, -PILLAR_HW + 0.05, PILLAR_HW - 0.05, -PILLAR_HW + 0.05, PILLAR_HW - 0.05, y1, y0 + COURSE, shade(SLATE, 0.55));
  }
  block(q, -CAP_HW, CAP_HW, -CAP_HW, CAP_HW, G + PILLAR_H, G + PILLAR_H + CAP_H, shade(SLATE, 0.9));
}
}  // namespace
inline void monumentGrandAssistant(MeshBuilder& out, const Fit& fit) { using namespace monument_grand_assistant_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
