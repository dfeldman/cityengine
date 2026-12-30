// landmarks/paris/monuments/minor/: monument-morts-pere-lachaise, monument-opex, monument-physichromie-cruz-diez, monument-port-vendres-maillol.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "models.hpp"

namespace geo {

// ---- monument-morts-pere-lachaise.ts
namespace monument_morts_pere_lachaise_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 7.05, HZ = 4.0;
constexpr double BODY_HW = 4.2, FRONT_Z = -1.5, BACK_Z = 2.0, LEDGE_Y1 = 3.0, LEDGE_OUT = 0.14, UP_FRONT_Z = -0.8, TOP_Y = 6.0, CORN_H = 0.18, CORN_OUT = 0.14;
constexpr double DOOR_HW = 0.85, DOOR_Y1 = 5.4, DOOR_BACK_Z = -0.1, FRAME_W = 0.3, LINTEL_Y1 = 5.75, WING_X1 = 6.6, WING_TOP = 5.3;
constexpr double WDOOR_X0 = 5.0, WDOOR_X1 = 6.0, WDOOR_Y0 = 1.7, WDOOR_Y1 = 3.5;
constexpr double STAIR_RISE = 0.16, STAIR_RUN = 0.36;
constexpr int STAIR_N = 10;
constexpr double STAIR_X0 = 4.4, STAIR_X1 = 6.9, PANEL_HW = 1.45, PANEL_Y0 = 0.7, PANEL_Y1 = 2.3;
inline void draw(MeshBuilder& q) {  // :24
  const Rgb STONE = hex("#bab5a6"), PALE = hex("#c6c1b2"), DARK = hex("#8f8b7e"), TREAD = hex("#a8a496"), VOID = hex("#1d1c1b"), BRONZE = hex("#4a5446"), BED = hex("#7a6a58"), FLOWER = hex("#a04258"), PAVE = hex("#aaa699");
  auto y = [](double v) { return G + v; };
  block(q, -HX - 1.2, HX + 1.2, -HZ - 1.0, FRONT_Z, G - 0.01, G + 0.03, PAVE);
  block(q, -3.6, 3.6, FRONT_Z - 0.75, FRONT_Z - 0.2, G, G + 0.2, BED);
  for (int i = 0; i < 9; i++) block(q, -3.4 + i * 0.8, -3.0 + i * 0.8, FRONT_Z - 0.7, FRONT_Z - 0.3, G + 0.2, G + 0.28, i % 3 == 1 ? FLOWER : hex("#d2b04a"));
  block(q, -BODY_HW, BODY_HW, FRONT_Z, BACK_Z, y(0), y(0.35), DARK);
  block(q, -BODY_HW, BODY_HW, FRONT_Z + 0.04, BACK_Z, y(0.35), y(LEDGE_Y1), STONE);
  block(q, -BODY_HW - 0.02, BODY_HW + 0.02, FRONT_Z - LEDGE_OUT, BACK_Z, y(LEDGE_Y1), y(LEDGE_Y1 + 0.15), PALE);
  const double U0 = LEDGE_Y1 + 0.15;
  block(q, -BODY_HW, -DOOR_HW, UP_FRONT_Z, BACK_Z, y(U0), y(TOP_Y), STONE);
  block(q, DOOR_HW, BODY_HW, UP_FRONT_Z, BACK_Z, y(U0), y(TOP_Y), STONE);
  block(q, -DOOR_HW, DOOR_HW, UP_FRONT_Z, BACK_Z, y(DOOR_Y1), y(TOP_Y), STONE);
  block(q, -DOOR_HW, DOOR_HW, DOOR_BACK_Z, BACK_Z, y(U0), y(DOOR_Y1), VOID);
  block(q, -BODY_HW - CORN_OUT, BODY_HW + CORN_OUT, UP_FRONT_Z - CORN_OUT, BACK_Z, y(TOP_Y), y(TOP_Y + CORN_H), PALE);
  const double fz = UP_FRONT_Z - 0.06;
  block(q, -DOOR_HW - FRAME_W, -DOOR_HW, fz, UP_FRONT_Z, y(LEDGE_Y1 + 0.15), y(LINTEL_Y1), PALE);
  block(q, DOOR_HW, DOOR_HW + FRAME_W, fz, UP_FRONT_Z, y(LEDGE_Y1 + 0.15), y(LINTEL_Y1), PALE);
  block(q, -DOOR_HW - FRAME_W, DOOR_HW + FRAME_W, fz, UP_FRONT_Z, y(DOOR_Y1), y(LINTEL_Y1), PALE);
  { PlaqueO p; p.x = 0; p.z = fz - 0.0; p.y0 = y(LINTEL_Y1 + 0.05); p.w = 2.2; p.h = 0.18; p.panel = shade(PALE, 1.02); p.letters = shade(STONE, 0.45); p.lines = {0.9}; plaque(q, p); }
  const double pz = FRONT_Z + 0.04;
  block(q, -PANEL_HW - 0.1, PANEL_HW + 0.1, pz - 0.05, pz, y(PANEL_Y0 - 0.1), y(PANEL_Y1 + 0.1), PALE);
  block(q, -PANEL_HW, PANEL_HW, pz - 0.02, pz - 0.001, y(PANEL_Y0), y(PANEL_Y1), shade(STONE, 0.9));
  block(q, -0.9, 0.5, pz - 0.1, pz - 0.02, y(PANEL_Y0 + 0.15), y(PANEL_Y0 + 0.4), DARK);
  block(q, -0.25, 0.1, pz - 0.14, pz - 0.02, y(PANEL_Y0 + 0.4), y(PANEL_Y0 + 1.0), DARK);
  for (int s : {-1, 1}) {
    const double x0 = s > 0 ? BODY_HW : -WING_X1, x1 = s > 0 ? WING_X1 : -BODY_HW;
    block(q, x0, x1, UP_FRONT_Z, BACK_Z - 0.4, y(0), y(WING_TOP), STONE);
    block(q, x0 - (s < 0 ? CORN_OUT : 0), x1 + (s > 0 ? CORN_OUT : 0), UP_FRONT_Z - CORN_OUT, BACK_Z - 0.4, y(WING_TOP), y(WING_TOP + CORN_H), PALE);
    const double dx0 = s * WDOOR_X0, dx1 = s * WDOOR_X1, lo = jsMin(dx0, dx1), hi = jsMax(dx0, dx1);
    block(q, lo - 0.12, hi + 0.12, UP_FRONT_Z - 0.08, UP_FRONT_Z, y(WDOOR_Y0 - 0.1), y(WDOOR_Y1 + 0.12), PALE);
    block(q, lo, hi, UP_FRONT_Z - 0.1, UP_FRONT_Z - 0.04, y(WDOOR_Y0), y(WDOOR_Y1), BRONZE);
    const double sx0 = jsMin(s * STAIR_X0, s * STAIR_X1), sx1 = jsMax(s * STAIR_X0, s * STAIR_X1);
    for (int i = 0; i < STAIR_N; i++) {
      const double z1 = UP_FRONT_Z - (STAIR_N - 1 - i) * STAIR_RUN;
      block(q, sx0, sx1, z1 - STAIR_RUN, i == STAIR_N - 1 ? UP_FRONT_Z : z1, y(0), y((i + 1) * STAIR_RISE), shade(TREAD, 1 - 0.015 * i));
    }
    block(q, s > 0 ? sx1 : sx0 - 0.3, s > 0 ? sx1 + 0.3 : sx0, UP_FRONT_Z - STAIR_N * STAIR_RUN, UP_FRONT_Z, y(0), y(STAIR_N * STAIR_RISE + 0.4), STONE);
  }
}
}  // namespace
inline void monumentMortsPereLachaise(MeshBuilder& out, const Fit& fit) { using namespace monument_morts_pere_lachaise_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-opex.ts
namespace monument_opex_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 18.5, HZ = 18.5;
constexpr double WALL_T = 1.5, WALL_H = 0.85, GAP_W = 5, PLAZA_T = 0.45, POLE_X = -3.6, POLE_Z = -2.2, POLE_H = 8.5, FLAG_W = 1.7, FLAG_H = 1.1;
constexpr int NAMES_ROWS = 3;
constexpr double NAMES_ROWH = 0.1, NAMES_ROWGAP = 0.14, NAMES_Y0 = 0.18;
inline double hash(double i) { const double s = jsSin(i * 127.1 + 311.7) * 43758.5453; return s - std::floor(s); }
inline void names(MeshBuilder& q, const Rgb& GILT, char axis, double a, double b, double at, double dir, double seed) {  // :16
  const double d = 0.012;
  for (int r = 0; r < NAMES_ROWS; r++) {
    const double y = G + NAMES_Y0 + r * (NAMES_ROWH + NAMES_ROWGAP);
    double t = a + 0.25; int i = 0;
    while (t < b - 0.3) {
      const double w = 0.25 + hash(seed + r * 131 + i) * 0.6;
      const double t1 = jsMin(t + w, b - 0.2);
      const double p0 = at, p1 = at + dir * d;
      if (axis == 'x') block(q, t, t1, jsMin(p0, p1), jsMax(p0, p1), y, y + NAMES_ROWH, GILT);
      else block(q, jsMin(p0, p1), jsMax(p0, p1), t, t1, y, y + NAMES_ROWH, GILT);
      t = t1 + 0.12 + hash(seed + i * 7 + r) * 0.1;
      i++;
    }
  }
}
inline void draw(MeshBuilder& q) {  // :37
  const Rgb GRANITE = hex("#26272a"), SLATE = hex("#7d8084"), GRASS = hex("#58724a"), GILT = hex("#b9a064");
  const Rgb BLUE = hex("#1f3a8a"), WHITE = hex("#e8e8e8"), RED = hex("#c4222b"), STEEL = hex("#b8bcc0");
  auto y = [](double v) { return G + v; };
  const double hi = HX - WALL_T;
  pavedPatch(q, -HX, HX, -HZ, HZ, y(-0.3), y(PLAZA_T), SLATE, 1.5);
  auto run = [&](double x0, double x1, double z0, double z1) {
    block(q, x0, x1, z0, z1, y(0), y(WALL_H), GRANITE);
    block(q, x0 + 0.12, x1 - 0.12, z0 + 0.12, z1 - 0.12, y(WALL_H), y(WALL_H + 0.1), GRASS);
  };
  const double g = GAP_W / 2;
  run(-HX, -g, -HZ, -HZ + WALL_T);
  run(g, HX, -HZ, -HZ + WALL_T);
  run(-HX, HX, HZ - WALL_T, HZ);
  run(-HX, -HX + WALL_T, -HZ + WALL_T, HZ - WALL_T);
  run(HX - WALL_T, HX, -HZ + WALL_T, HZ - WALL_T);
  names(q, GILT, 'x', -hi, -g, -HZ + WALL_T, 1, 11);
  names(q, GILT, 'x', g, hi, -HZ + WALL_T, 1, 23);
  names(q, GILT, 'x', -hi, hi, HZ - WALL_T, -1, 37);
  names(q, GILT, 'z', -hi, hi, -HX + WALL_T, 1, 53);
  names(q, GILT, 'z', -hi, hi, HX - WALL_T, -1, 71);
  block(q, POLE_X - 0.06, POLE_X + 0.06, POLE_Z - 0.06, POLE_Z + 0.06, y(0), y(POLE_H), STEEL);
  const double fy = POLE_H - FLAG_H - 0.15, fw = FLAG_W / 3;
  const Rgb cs[3] = {BLUE, WHITE, RED};
  for (int i = 0; i < 3; i++) block(q, POLE_X + 0.07 + i * fw, POLE_X + 0.07 + (i + 1) * fw, POLE_Z - 0.015, POLE_Z + 0.015, y(fy), y(fy + FLAG_H), cs[i]);
}
}  // namespace
inline void monumentOpex(MeshBuilder& out, const Fit& fit) { using namespace monument_opex_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-physichromie-cruz-diez.ts
namespace monument_physichromie_cruz_diez_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 8.6, HZ = 8.6;
constexpr double ARC_R = 7.9, ARC_A0 = 27, ARC_A1 = 154, H = 2.6, CORE_T = 0.08, FOOT_H = 0.18, FIN_PITCH = 0.11, FIN_DEPTH = 0.12, FIN_T = 0.02;
inline Rgb along(const std::vector<Rgb>& list, double t) {  // :11
  const double f = t * (list.size() - 1);
  const int i = int(jsMin(double(list.size() - 2), std::floor(f)));
  const double u = f - i;
  const Rgb a = list[i], b = list[i + 1];
  return {a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u};
}
inline void finBox(MeshBuilder& q, double cx, double cz, double a, double hw, double hd, double y0, double y1, const Rgb& c) {  // :16
  const double t[2] = {jsCos(a), jsSin(a)}, n[2] = {-jsSin(a), jsCos(a)};
  auto P = [&](double u, double v, double y) -> V3 { return {cx + t[0] * u + n[0] * v, y, cz + t[1] * u + n[1] * v}; };
  const double ring[4][2] = {{-hw, -hd}, {hw, -hd}, {hw, hd}, {-hw, hd}};
  const V3 norms[4] = {{-n[0], 0, -n[1]}, {t[0], 0, t[1]}, {n[0], 0, n[1]}, {-t[0], 0, -t[1]}};
  for (int i = 0; i < 4; i++) {
    const double* p = ring[i]; const double* r = ring[(i + 1) % 4];
    q.quad({{P(p[0], p[1], y0), P(r[0], r[1], y0), P(r[0], r[1], y1), P(p[0], p[1], y1)}}, norms[i], UVQ, c, FIXED);
  }
  q.quad({{P(ring[0][0], ring[0][1], y1), P(ring[1][0], ring[1][1], y1), P(ring[2][0], ring[2][1], y1), P(ring[3][0], ring[3][1], y1)}}, {0, 1, 0}, UVQ, c, FIXED);
}
inline void draw(MeshBuilder& q) {  // :35
  const Rgb FRAME = hex("#3c3d40");
  std::vector<Rgb> SOUTH, NORTH, ACCENT;
  for (const char* s : {"#b8583a", "#c86a46", "#d0705c", "#c9867f", "#b79ea4", "#94a0b4", "#8895a8"}) SOUTH.push_back(hex(s));
  for (const char* s : {"#5f7fa6", "#6e98b0", "#8fb4a8", "#c8b25c", "#d58c42", "#c75b3a", "#a6443a"}) NORTH.push_back(hex(s));
  for (const char* s : {"#f2efe6", "#1f2a44", "#e2c33c"}) ACCENT.push_back(hex(s));
  const double a0 = (ARC_A0 * PI) / 180, a1 = (ARC_A1 * PI) / 180;
  const double len = ARC_R * (a1 - a0);
  const int n = int(jsRound(len / FIN_PITCH));
  for (int i = 0; i <= n; i++) {
    const double s = double(i) / n, a = a1 - s * (a1 - a0);
    const double x = ARC_R * jsCos(a), z = ARC_R * jsSin(a);
    const double tang = a - PI / 2;
    const bool isAcc = i % 9 == 4;
    const Rgb accC = isAcc ? ACCENT[(i / 9) % ACCENT.size()] : Rgb{0, 0, 0};
    finBox(q, x, z, tang, FIN_PITCH / 2 + 0.004, CORE_T / 2, G + FOOT_H, G + H, shade(FRAME, 1.3));
    const double off = CORE_T / 2 + FIN_DEPTH / 2;
    finBox(q, x - jsCos(a) * off, z - jsSin(a) * off, a, FIN_DEPTH / 2, FIN_T / 2, G + FOOT_H, G + H, isAcc ? accC : along(SOUTH, s));
    finBox(q, x + jsCos(a) * off, z + jsSin(a) * off, a, FIN_DEPTH / 2, FIN_T / 2, G + FOOT_H, G + H, isAcc ? accC : along(NORTH, s));
    if (i % 2 == 0) {
      finBox(q, x, z, tang, FIN_PITCH + 0.01, CORE_T / 2 + FIN_DEPTH + 0.02, G, G + FOOT_H, FRAME);
      finBox(q, x, z, tang, FIN_PITCH + 0.01, CORE_T / 2 + FIN_DEPTH + 0.01, G + H, G + H + 0.05, FRAME);
    }
  }
}
}  // namespace
inline void monumentPhysichromieCruzDiez(MeshBuilder& out, const Fit& fit) { using namespace monument_physichromie_cruz_diez_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-port-vendres-maillol.ts
namespace monument_port_vendres_maillol_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.2;
constexpr double BLK_HW = 1.0, BLK_HD = 0.5, BLK_H = 0.85, FOOT_H = 0.1, FOOT_OUT = 0.08;
inline void draw(MeshBuilder& q) {  // :9
  const Rgb GRANITE = hex("#6f6c68");
  auto y = [](double v) { return G + v; };
  block(q, -BLK_HW - FOOT_OUT, BLK_HW + FOOT_OUT, -BLK_HD - FOOT_OUT, BLK_HD + FOOT_OUT, y(0), y(FOOT_H), shade(GRANITE, 0.85));
  block(q, -BLK_HW, BLK_HW, -BLK_HD, BLK_HD, y(FOOT_H), y(BLK_H), GRANITE);
  block(q, -BLK_HW - 0.02, BLK_HW + 0.02, -BLK_HD - 0.02, BLK_HD + 0.02, y(BLK_H - 0.08), y(BLK_H), shade(GRANITE, 1.08));
}
}  // namespace
inline void monumentPortVendresMaillol(MeshBuilder& out, const Fit& fit) { using namespace monument_port_vendres_maillol_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
