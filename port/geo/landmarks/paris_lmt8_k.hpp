// landmarks/paris/monuments/minor/: monument-siege-paris-1870, monument-soldats-noirs, monument-soldats-tchecoslovaques, monument-solidarnosc.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "models.hpp"

namespace geo {

// ---- monument-siege-paris-1870.ts
namespace monument_siege_paris_1870_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.2, HZ = 1.6;
constexpr double PY_HW = 0.62, PY_HD = 0.5, PY_H = 4.3, BASE_H = 0.35, CORN_H = 0.3, CORN_OVER = 0.1, CAP_H = 0.45, WING_X = 3.5, WING_H = 1.15, WING_T = 0.5;
constexpr double ROUND_R = 0.36, ROUND_Y = 3.15, FENCE_Z = -1.15, FENCE_H = 1.1, FENCE_X = 3.9, BAR_PITCH = 0.16;
inline void draw(MeshBuilder& q) {  // :15
  const Rgb STONE = hex("#aaa89f"), DARK = hex("#6f706a"), INSCR = hex("#85837a"), IRON = hex("#23282a");
  auto y = [](double v) { return G + v; };
  for (int sx : {-1, 1}) {
    const double a = sx * PY_HW, b = sx * WING_X;
    const double x0 = jsMin(a, b), x1 = jsMax(a, b);
    block(q, x0, x1, -WING_T / 2, WING_T / 2, y(0), y(WING_H), shade(STONE, 0.96));
    block(q, x0, x1 + sx * 0.04, -WING_T / 2 - 0.05, WING_T / 2 + 0.05, y(WING_H), y(WING_H + 0.1), shade(STONE, 1.04));
    const int n = 6; const double step = (WING_X - PY_HW) / n;
    for (int i = 0; i < n; i++) {
      const double cx = sx * (PY_HW + step * (i + 0.5));
      block(q, cx - 0.07, cx + 0.07, -WING_T / 2 - 0.04, -WING_T / 2, y(WING_H - 0.4), y(WING_H - 0.2), DARK);
      block(q, cx - step * 0.4, cx + step * 0.4, -WING_T / 2 - 0.02, -WING_T / 2, y(WING_H - 0.38), y(WING_H - 0.3), shade(STONE, 0.84));
    }
  }
  block(q, -PY_HW - 0.12, PY_HW + 0.12, -PY_HD - 0.12, PY_HD + 0.12, y(0), y(BASE_H), shade(STONE, 1.03));
  block(q, -PY_HW, PY_HW, -PY_HD, PY_HD, y(BASE_H), y(PY_H - CORN_H), STONE);
  const double dy = PY_H - CORN_H;
  for (int i = -4; i <= 4; i++) block(q, i * 0.13 - 0.04, i * 0.13 + 0.04, -PY_HD - 0.04, -PY_HD, y(dy - 0.1), y(dy), shade(STONE, 0.8));
  block(q, -PY_HW - CORN_OVER, PY_HW + CORN_OVER, -PY_HD - CORN_OVER, PY_HD + CORN_OVER, y(dy), y(PY_H), shade(STONE, 1.05));
  roof(q, -PY_HW - 0.02, PY_HW + 0.02, -PY_HD - 0.02, PY_HD + 0.02, y(PY_H), CAP_H, PY_HW * 0.8, PY_HD * 0.8, shade(STONE, 0.82));
  const int nr = 18;
  block(q, -ROUND_R, ROUND_R, -PY_HD - 0.025, -PY_HD, y(ROUND_Y - ROUND_R * 0.7), y(ROUND_Y + ROUND_R * 0.7), shade(STONE, 0.93));
  for (int i = 0; i < nr; i++) {
    const double a = (double(i) / nr) * PI * 2, cx = jsCos(a) * ROUND_R * 0.85, cy = jsSin(a) * ROUND_R * 0.85;
    block(q, cx - 0.045, cx + 0.045, -PY_HD - 0.05, -PY_HD, y(ROUND_Y + cy - 0.045), y(ROUND_Y + cy + 0.045), DARK);
  }
  { PlaqueO p; p.x = 0; p.z = -PY_HD; p.y0 = y(2.0); p.w = 0.85; p.h = 0.5; p.panel = shade(STONE, 0.98); p.letters = INSCR; p.lines = {0.7, 0.9, 0.9, 0.6}; plaque(q, p); }
  for (int i = 0; i < 9; i++) {
    const double t = double(i) / 8, cx = 0.18 - 0.1 * t, cy = 1.9 - 1.45 * t;
    block(q, cx - 0.06 - 0.12 * (1 - t), cx + 0.06 + 0.12 * (1 - t), -PY_HD - 0.03, -PY_HD, y(cy - 0.1), y(cy + 0.1), shade(STONE, 0.86));
  }
  const double x0 = -FENCE_X, x1 = FENCE_X;
  for (double x = x0; x <= x1 + 0.01; x += 1.3) block(q, x - 0.05, x + 0.05, FENCE_Z - 0.05, FENCE_Z + 0.05, y(0), y(FENCE_H + 0.08), IRON);
  for (double h : {0.12, FENCE_H - 0.06}) block(q, x0, x1, FENCE_Z - 0.02, FENCE_Z + 0.02, y(h), y(h + 0.05), IRON);
  for (double x = x0 + BAR_PITCH; x < x1; x += BAR_PITCH) block(q, x - 0.01, x + 0.01, FENCE_Z - 0.01, FENCE_Z + 0.01, y(0.1), y(FENCE_H - 0.02), IRON);
}
}  // namespace
inline void monumentSiegeParis1870(MeshBuilder& out, const Fit& fit) { using namespace monument_siege_paris_1870_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-soldats-noirs.ts
namespace monument_soldats_noirs_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.0, HZ = 2.2;
constexpr double STEPS[3][2] = {{3.9, 0.12}, {3.55, 0.12}, {3.2, 0.12}};
constexpr double DIE_HW = 1.0, DIE_HD = 0.45, DIE_Y1 = 1.1, SLAB_HW = 0.62, SLAB_HD = 0.17, SLAB_Y1 = 2.95, WING_X0 = 1.15, WING_X1 = 3.4, WING_T = 0.3, WING_H = 0.6;
inline void draw(MeshBuilder& q) {  // :15
  const Rgb STONE = hex("#cfc9ba"), PALE = hex("#dcd6c6"), DARK = hex("#aaa393"), TREAD = hex("#b8b2a2");
  auto y = [](double v) { return G + v; };
  double y0 = 0;
  for (int i = 0; i < 3; i++) {
    const double hw = STEPS[i][0], h = STEPS[i][1];
    const int k = 3 - 1 - i;
    block(q, -hw, hw, -1.2 - k * 0.35, 0.7, y(y0), y(y0 + h), shade(TREAD, 1 - 0.03 * i));
    y0 += h;
  }
  block(q, -DIE_HW - 0.08, DIE_HW + 0.08, -DIE_HD - 0.08, DIE_HD + 0.08, y(y0), y(y0 + 0.2), DARK);
  block(q, -DIE_HW, DIE_HW, -DIE_HD, DIE_HD, y(y0 + 0.2), y(DIE_Y1), STONE);
  block(q, -DIE_HW - 0.06, DIE_HW + 0.06, -DIE_HD - 0.06, DIE_HD + 0.06, y(DIE_Y1), y(DIE_Y1 + 0.1), PALE);
  { PlaqueO p; p.x = 0; p.z = -DIE_HD - 0.001; p.y0 = y(y0 + 0.4); p.w = 1.5; p.h = 0.5; p.panel = shade(STONE, 1.02); p.letters = shade(STONE, 0.5); p.lines = {0.85, 0.5, 0.6}; plaque(q, p); }
  const double y1 = y(DIE_Y1 + 0.1);
  block(q, -SLAB_HW, SLAB_HW, -SLAB_HD, SLAB_HD, y1, y(SLAB_Y1), PALE);
  const double f = 0.09, fd = SLAB_HD + 0.03;
  block(q, -SLAB_HW, -SLAB_HW + f, -fd, -SLAB_HD, y1, y(SLAB_Y1), STONE);
  block(q, SLAB_HW - f, SLAB_HW, -fd, -SLAB_HD, y1, y(SLAB_Y1), STONE);
  block(q, -SLAB_HW, SLAB_HW, -fd, -SLAB_HD, y(SLAB_Y1) - f, y(SLAB_Y1), STONE);
  block(q, -SLAB_HW, SLAB_HW, -fd, -SLAB_HD, y1, y1 + f, STONE);
  block(q, -SLAB_HW + f + 0.02, -0.12, -SLAB_HD - 0.07, -SLAB_HD, y1 + f, y1 + f + 0.28, DARK);
  block(q, -SLAB_HW + f + 0.1, -SLAB_HW + f + 0.3, -SLAB_HD - 0.08, -SLAB_HD, y1 + f + 0.28, y1 + f + 0.46, DARK);
  for (int s : {-1, 1}) {
    const double x0 = jsMin(s * WING_X0, s * WING_X1), x1 = jsMax(s * WING_X0, s * WING_X1);
    block(q, x0, x1, -WING_T / 2 - 0.45, WING_T / 2 - 0.45, y(y0), y(y0 + WING_H), STONE);
    block(q, x0 - 0.04, x1 + 0.04, -WING_T / 2 - 0.49, WING_T / 2 - 0.41, y(y0 + WING_H), y(y0 + WING_H + 0.06), PALE);
  }
}
}  // namespace
inline void monumentSoldatsNoirs(MeshBuilder& out, const Fit& fit) { using namespace monument_soldats_noirs_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-soldats-tchecoslovaques.ts
namespace monument_soldats_tchecoslovaques_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.4, HZ = 1.4;
constexpr double BASE_HW = 2.05, BASE_HD = 0.62, BASE_H = 0.14, SLAB_HW = 1.85, SLAB_HD = 0.27, SLAB_H = 1.2, JOINT_HW = 0.012, GROUP_PLINTH_H = 0.07, GRP_HW = 1.7, GRP_HD = 0.3;
constexpr double GROUND_PLQ_W = 0.95, GROUND_PLQ_D = 0.5, GROUND_PLQ_H = 0.07, GROUND_PLQ_Z = -1.05;
inline void draw(MeshBuilder& q) {  // :14
  const Rgb GRANITE = hex("#8e8680"), BRONZE = hex("#4f7566");
  auto y = [](double v) { return G + v; };
  block(q, -BASE_HW, BASE_HW, -BASE_HD, BASE_HD, y(0), y(BASE_H), shade(GRANITE, 0.9));
  block(q, -SLAB_HW, SLAB_HW, -SLAB_HD, SLAB_HD, y(BASE_H), y(BASE_H + SLAB_H), GRANITE);
  const double zf = -SLAB_HD;
  for (double jx : {-SLAB_HW / 3, SLAB_HW / 3}) block(q, jx - JOINT_HW, jx + JOINT_HW, zf - 0.004, zf, y(BASE_H), y(BASE_H + SLAB_H), shade(GRANITE, 0.55));
  const Rgb panel = shade(GRANITE, 1.05), letters = shade(GRANITE, 0.62);
  { PlaqueO p; p.x = 0; p.z = zf - 0.001; p.y0 = y(BASE_H + 0.62); p.w = 3.4; p.h = 0.4; p.panel = panel; p.letters = letters; p.lines = {0.9, 0.7}; plaque(q, p); }
  { PlaqueO p; p.x = 0; p.z = zf - 0.001; p.y0 = y(BASE_H + 0.08); p.w = 3.2; p.h = 0.46; p.panel = panel; p.letters = letters; p.lines = {0.9, 0.8, 0.6}; plaque(q, p); }
  block(q, -GRP_HW, GRP_HW, -GRP_HD, GRP_HD, y(BASE_H + SLAB_H), y(BASE_H + SLAB_H + GROUP_PLINTH_H), BRONZE);
  block(q, -GROUND_PLQ_W / 2, GROUND_PLQ_W / 2, GROUND_PLQ_Z - GROUND_PLQ_D / 2, GROUND_PLQ_Z + GROUND_PLQ_D / 2, y(0), y(GROUND_PLQ_H), shade(GRANITE, 0.55));
}
}  // namespace
inline void monumentSoldatsTchecoslovaques(MeshBuilder& out, const Fit& fit) { using namespace monument_soldats_tchecoslovaques_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-solidarnosc.ts
namespace monument_solidarnosc_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.9, HZ = 1.7;
constexpr double HW = 1.7, HL = 1.5, SLAB_H = 0.42, NOTCH = 1.0, PLQ_HW = 0.62, PLQ_HL = 0.42, PLQ_Z = -0.2, PLQ_H = 0.025, RIM = 0.05, FLAG_W = 0.3, FLAG_H = 0.1;
inline void draw(MeshBuilder& q) {  // :14
  const Rgb STONE = hex("#d9d4c6"), LIP = hex("#cfc9ba"), BRONZE = hex("#3b3631"), RED = hex("#b3262a"), WHITE = hex("#f0eee8");
  auto y = [](double v) { return G + v; };
  const double nx = HW - NOTCH, nz = HL - NOTCH;
  block(q, -HW, HW, -HL, nz, y(0), y(SLAB_H), STONE);
  block(q, -HW, nx, nz, HL, y(0), y(SLAB_H), STONE);
  block(q, -HW + 0.08, HW - 0.08, -HL + 0.08, nz, y(SLAB_H), y(SLAB_H + 0.01), shade(LIP, 0.97));
  block(q, -HW + 0.08, nx, nz, HL - 0.08, y(SLAB_H), y(SLAB_H + 0.01), shade(LIP, 0.97));
  const double top = SLAB_H + 0.01;
  block(q, -PLQ_HW - 2 * RIM, PLQ_HW + 2 * RIM, PLQ_Z - PLQ_HL - 2 * RIM, PLQ_Z + PLQ_HL + 2 * RIM, y(top), y(top + 0.01), WHITE);
  block(q, -PLQ_HW - RIM, PLQ_HW + RIM, PLQ_Z - PLQ_HL - RIM, PLQ_Z + PLQ_HL + RIM, y(top + 0.01), y(top + 0.02), RED);
  block(q, -PLQ_HW, PLQ_HW, PLQ_Z - PLQ_HL, PLQ_Z + PLQ_HL, y(top + 0.02), y(top + PLQ_H), BRONZE);
  const double fz = PLQ_Z - 0.1;
  block(q, -FLAG_W, 0, fz, fz + FLAG_H, y(top + PLQ_H), y(top + PLQ_H + 0.004), WHITE);
  block(q, -FLAG_W, 0, fz - FLAG_H, fz, y(top + PLQ_H), y(top + PLQ_H + 0.004), RED);
  block(q, 0.02, FLAG_W, fz, fz + FLAG_H, y(top + PLQ_H), y(top + PLQ_H + 0.004), RED);
  block(q, 0.02, FLAG_W, fz - FLAG_H, fz, y(top + PLQ_H), y(top + PLQ_H + 0.004), WHITE);
}
}  // namespace
inline void monumentSolidarnosc(MeshBuilder& out, const Fit& fit) { using namespace monument_solidarnosc_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
