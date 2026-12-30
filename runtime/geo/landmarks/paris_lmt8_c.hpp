// landmarks/paris/monuments/minor/: fontaine-paix, fontaine-paradis, fontaine-petite-halle, fontaine-porte-doree, fontaine-pre-saint-gervais, fontaine-reine.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"

namespace geo {

// ---- fontaine-paix.ts
namespace fontaine_paix_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.65, HZ = 1.9;
constexpr double BASIN_H = 0.75, WALL = 0.38, END_UP = 0.18, PLINTH_X = 1.15, PLINTH_Z = 0.8, PLINTH_H = 1.15, DIE_X = 0.9, DIE_Z = 0.6, DIE_TOP = 4.15;
constexpr double CORNICE_H = 0.3, PEDIMENT_H = 0.65, BOWL_R = 0.42, BOWL_Y = 1.3;
constexpr double PANEL_Y[2] = {3.0, 3.6}, PANEL_HX[2] = {0.52, 0.36};
inline Ring rect(double hx, double hz) { return {{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}}; }
inline void mascaron(MeshBuilder& q, double x, double y, double z, double s) {  // fontaine-paix.ts:84
  const Rgb BRONZE = hex("#5f5846");
  block(q, x - 0.17, x + 0.17, s > 0 ? z : z - 0.06, s > 0 ? z + 0.06 : z, y - 0.17, y + 0.17, BRONZE);
  block(q, x - 0.05, x + 0.05, s > 0 ? z + 0.06 : z - 0.2, s > 0 ? z + 0.2 : z - 0.06, y - 0.05, y + 0.05, shade(BRONZE, 0.8));
}
inline void draw(MeshBuilder& q) {  // fontaine-paix.ts:50
  const Rgb STONE = hex("#c4b79b"), DARK = hex("#a39677"), RELIEF = hex("#8e8164"), KERB = hex("#b9ae95"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc");
  basin(q, rect(HX, HZ), rect(HX - WALL, HZ - WALL), 0, G + BASIN_H, STONE, WATER);
  falls(q, rect(HX, HZ), G + 0.1, G + BASIN_H - 0.05, shade(FALL, 0.97));
  for (int s : {-1, 1}) block(q, s * (HX - 0.55) - 0.55, s * (HX - 0.55) + 0.55, -HZ - 0.02, HZ + 0.02, G + BASIN_H, G + BASIN_H + END_UP, KERB);
  const double y0 = G + 0.05;
  block(q, -PLINTH_X, PLINTH_X, -PLINTH_Z, PLINTH_Z, y0, y0 + PLINTH_H - 0.12, shade(STONE, 0.97));
  block(q, -PLINTH_X - 0.08, PLINTH_X + 0.08, -PLINTH_Z - 0.08, PLINTH_Z + 0.08, y0 + PLINTH_H - 0.12, y0 + PLINTH_H, shade(STONE, 1.05));
  const double dy = y0 + PLINTH_H;
  const double top = y0 + DIE_TOP;
  block(q, -DIE_X, DIE_X, -DIE_Z, DIE_Z, dy, top, STONE);
  const double courses = jsRound((top - dy) / 0.55);
  for (int i = 1; i < courses; i++) {
    const double y = dy + ((top - dy) * i) / courses;
    block(q, -DIE_X - 0.015, DIE_X + 0.015, -DIE_Z - 0.015, DIE_Z + 0.015, y - 0.012, y + 0.012, shade(STONE, 0.85));
  }
  block(q, -DIE_X - 0.12, DIE_X + 0.12, -DIE_Z - 0.12, DIE_Z + 0.12, top, top + CORNICE_H, shade(STONE, 1.05));
  block(q, -DIE_X - 0.01, DIE_X + 0.01, -DIE_Z - 0.01, DIE_Z + 0.01, top - 0.38, top - 0.05, DARK);
  const double ry = top + CORNICE_H;
  const double hxr = DIE_X + 0.12;
  roof(q, -hxr, hxr, -DIE_Z - 0.12, DIE_Z + 0.12, ry, PEDIMENT_H, hxr, 0, shade(STONE, 0.93));
  const double py0 = y0 + PANEL_Y[0];
  const double py1 = y0 + PANEL_Y[1];
  for (int s : {-1, 1}) {
    block(q, -PANEL_HX[0], PANEL_HX[0], s * DIE_Z - (s < 0 ? 0.045 : 0), s * DIE_Z + (s > 0 ? 0.045 : 0), py0, py1, RELIEF);
    block(q, -0.3, 0.3, s * DIE_Z - (s < 0 ? 0.03 : 0), s * DIE_Z + (s > 0 ? 0.03 : 0), py1 + 0.12, py1 + 0.2, DARK);
    block(q, s * DIE_X - (s < 0 ? 0.045 : 0), s * DIE_X + (s > 0 ? 0.045 : 0), -PANEL_HX[1], PANEL_HX[1], py0, py1, RELIEF);
    block(q, s * DIE_X - (s < 0 ? 0.03 : 0), s * DIE_X + (s > 0 ? 0.03 : 0), -0.24, 0.24, py1 + 0.12, py1 + 0.2, DARK);
  }
  for (int s : {-1, 1}) {
    const double zf = s * DIE_Z;
    const double bz = zf + s * (BOWL_R * 0.55);
    mascaron(q, 0, y0 + 2.25, zf, s);
    { FountainBowlO fb; fb.depth = 0.38; fb.stem = 0.12; fb.drop = 0.07; fb.sides = 14; fb.body = shade(STONE, 1.02); fb.water = WATER; fountainBowl(q, 0, bz, y0 + BOWL_Y, BOWL_R, fb); }
    block(q, -0.07, 0.07, bz + s * (BOWL_R - 0.03) - 0.02, bz + s * (BOWL_R - 0.03) + 0.02, G + BASIN_H, y0 + BOWL_Y + 0.2, FALL);
  }
}
}  // namespace
inline void fontainePaix(MeshBuilder& out, const Fit& fit) { using namespace fontaine_paix_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-paradis.ts
namespace fontaine_paradis_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.2, HZ = 1.0;
constexpr double WALL_Z = 0.5, NICHE_BACK = 0.55, FRAME_T = 0.35, NICHE_R = 1.1, SILL = 3.6, SPRING = 4.4, SURROUND = 0.35;
constexpr double PLAQUE_W = 2.3, PLAQUE_H = 0.85, PLAQUE_GAP = 0.45, PANEL_TOP = 3.2, PANEL_BOT = 1.2;
inline void draw(MeshBuilder& q) {  // fontaine-paradis.ts:34
  const Rgb STONE = hex("#cfc4a8"), PALE = hex("#ddd3ba"), DARK = hex("#b3a78d");
  auto y = [](double v) { return G + v; };
  const double zb = WALL_Z - NICHE_BACK;
  const double zf = zb - FRAME_T;
  const double W = NICHE_R + SURROUND;
  const double crown = SPRING + NICHE_R;
  block(q, -W, W, zb, WALL_Z, y(SILL - 0.3), y(crown + SURROUND), shade(STONE, 0.93));
  block(q, -NICHE_R, NICHE_R, zb - 0.04, zb, y(SILL), y(SPRING), shade(STONE, 0.78));
  for (int sx : {-1, 1}) block(q, sx > 0 ? NICHE_R : -W, sx > 0 ? W : -NICHE_R, zf, zb, y(SILL - 0.3), y(SPRING), STONE);
  const int N = 26;
  for (int i = 0; i < N; i++) {
    const double xa = -W + (2 * W * i) / N, xb = -W + (2 * W * (i + 1)) / N, xm = (xa + xb) / 2;
    const double ro = std::sqrt(jsMax(0.0, W * W - xm * xm));
    const double ri = std::fabs(xm) < NICHE_R ? std::sqrt(jsMax(0.0, NICHE_R * NICHE_R - xm * xm)) : 0;
    block(q, xa, xb, zf, zb, y(SPRING + ri), y(SPRING + ro), STONE);
  }
  for (int i = 0; i <= 10; i++) {
    const double a = (double(i) / 10) * PI;
    beam(q, {0, y(SPRING), zb - 0.05}, {jsCos(a) * (NICHE_R - 0.04), y(SPRING + jsSin(a) * (NICHE_R - 0.04)), zb - 0.05}, 0.04, shade(STONE, 1.08));
  }
  block(q, -NICHE_R, NICHE_R, zb - 0.1, zb - 0.04, y(SPRING - 0.06), y(SPRING + 0.03), PALE);
  block(q, -W - 0.15, W + 0.15, zf - 0.2, WALL_Z, y(SILL - 0.3), y(SILL - 0.1), PALE);
  block(q, -W - 0.05, W + 0.05, zf - 0.1, WALL_Z, y(SILL - 0.1), y(SILL), shade(PALE, 1.03));
  block(q, -W, W, WALL_Z - 0.14, WALL_Z, y(PANEL_BOT), y(PANEL_TOP), DARK);
  block(q, -W + 0.2, W - 0.2, WALL_Z - 0.19, WALL_Z - 0.14, y(PANEL_BOT + 0.2), y(PANEL_TOP - 0.2), shade(STONE, 0.88));
  const double py = crown + SURROUND + PLAQUE_GAP;
  block(q, -PLAQUE_W / 2 - 0.35, PLAQUE_W / 2 + 0.35, WALL_Z - 0.2, WALL_Z, y(py - 0.25), y(py + PLAQUE_H + 0.25), shade(PALE, 0.98));
  { PlaqueO p; p.x = 0; p.z = WALL_Z - 0.2; p.y0 = y(py); p.w = PLAQUE_W; p.h = PLAQUE_H; p.panel = shade(STONE, 0.85); p.frame = DARK; p.fw = 0.05; p.letters = shade(STONE, 0.5); p.lines = {0.9, 0.95, 0.8, 0.9}; plaque(q, p); }
}
}  // namespace
inline void fontaineParadis(MeshBuilder& out, const Fit& fit) { using namespace fontaine_paradis_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-petite-halle.ts
namespace fontaine_petite_halle_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.26, HZ = 2.58;
constexpr double BX = 2.1, BZ = 2.42, PIL_W = 0.32, PIL_PROUD = 0.12, PLINTH_H = 0.55, WALL_H = 4.3, CORN_H = 0.35, CORN_OUT = 0.14, PED_H = 1.0, PED_DEPTH = 0.3, HIP_H = 1.5;
constexpr double NICHE_A = 0.9, NICHE_SPRING = 2.35, NICHE_D = 0.95, OCULUS_Y = 3.2, OCULUS_R = 0.34, DOOR_W = 0.5, DOOR_H = 2.05;
inline void oculus(MeshBuilder& q, double c, double yc, double s, double z = 0, bool onZ = false) {  // fontaine-petite-halle.ts:119
  const Rgb PALE = hex("#d9cba9"), DEEP = hex("#a8997c");
  auto a = [&](double u, double v) -> V3 { return onZ ? V3{u, v, z + 0.07} : V3{c + s * 0.06, v, u}; };
  const int n = 14;
  const double r = OCULUS_R;
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2;
    const V3 p0 = a(jsCos(a0) * r, yc + jsSin(a0) * r), p1 = a(jsCos(a1) * r, yc + jsSin(a1) * r);
    beam(q, p0, p1, 0.05, PALE);
  }
  if (onZ) block(q, -r * 0.8, r * 0.8, z + 0.04, z + 0.08, yc - r * 0.8, yc + r * 0.8, DEEP);
  else block(q, jsMin(c, c + s * 0.08), jsMax(c, c + s * 0.08), -r * 0.8, r * 0.8, yc - r * 0.8, yc + r * 0.8, DEEP);
}
inline void draw(MeshBuilder& q) {  // fontaine-petite-halle.ts:46
  const Rgb STONE = hex("#cdbd9a"), PALE = hex("#d9cba9"), DARK = hex("#9c8f74"), DEEP = hex("#a8997c"), WATER = hex("#6d93a0"), WOOD = hex("#4d4a44");
  auto y = [](double v) { return G + v; };
  const double top = WALL_H;
  block(q, -BX - 0.3, BX + 0.3, -BZ - 0.3, BZ + 0.3, y(-0.2), y(0.25), DARK);
  block(q, -BX - 0.14, BX + 0.14, -BZ - 0.14, BZ + 0.14, y(0.2), y(PLINTH_H), shade(STONE, 0.92));
  auto course = [&](double x0, double x1, double z0, double z1, const Rgb& c, double f) { block(q, x0, x1, z0, z1, y(PLINTH_H), y(top), shade(c, f)); };
  course(-BX, BX, -BZ + NICHE_D, BZ, STONE, 1);
  course(-BX, -NICHE_A, -BZ, -BZ + NICHE_D + 0.05, STONE, 1);
  course(NICHE_A, BX, -BZ, -BZ + NICHE_D + 0.05, STONE, 1);
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const double x0 = -NICHE_A + (double(i) / N) * 2 * NICHE_A, x1 = x0 + (2 * NICHE_A) / N;
    const double xc = (x0 + x1) / 2;
    const double h = NICHE_SPRING + std::sqrt(jsMax(0.0, NICHE_A * NICHE_A - xc * xc));
    block(q, x0, x1, -BZ, -BZ + NICHE_D + 0.05, y(h), y(top), shade(STONE, 1));
  }
  block(q, -NICHE_A, NICHE_A, -BZ + NICHE_D - 0.03, -BZ + NICHE_D + 0.05, y(PLINTH_H), y(NICHE_SPRING), DEEP);
  for (int i = 0; i < N; i++) {
    const double x0 = -NICHE_A + (double(i) / N) * 2 * NICHE_A, x1 = x0 + (2 * NICHE_A) / N;
    const double xc = (x0 + x1) / 2;
    const double h = NICHE_SPRING + std::sqrt(jsMax(0.0, NICHE_A * NICHE_A - xc * xc));
    block(q, x0, x1, -BZ + NICHE_D - 0.03, -BZ + NICHE_D + 0.05, y(NICHE_SPRING), y(h), DEEP);
  }
  const int M = 14;
  for (int i = 0; i < M; i++) {
    const double a0 = (double(i) / M) * PI, a1 = (double(i + 1) / M) * PI;
    const double r = NICHE_A + 0.1;
    beam(q, {jsCos(a0) * r, y(NICHE_SPRING + jsSin(a0) * r), -BZ - 0.04}, {jsCos(a1) * r, y(NICHE_SPRING + jsSin(a1) * r), -BZ - 0.04}, 0.07, PALE);
  }
  block(q, -NICHE_A - 0.05, NICHE_A + 0.05, -BZ - 0.05, -BZ + NICHE_D, y(PLINTH_H), y(PLINTH_H + 0.12), PALE);
  block(q, -0.55, 0.55, -BZ + NICHE_D - 0.5, -BZ + NICHE_D - 0.02, y(PLINTH_H), y(PLINTH_H + 0.55), shade(STONE, 0.9));
  block(q, -0.47, 0.47, -BZ + NICHE_D - 0.44, -BZ + NICHE_D - 0.08, y(PLINTH_H + 0.5), y(PLINTH_H + 0.54), WATER);
  beam(q, {0, y(1.4), -BZ + NICHE_D - 0.1}, {0, y(PLINTH_H + 0.55), -BZ + NICHE_D - 0.24}, 0.02, hex("#c4d8dc"));
  for (int sx : {-1, 1}) for (int sz : {-1, 1}) {
    const double cx = sx * (BX - PIL_W / 2 + PIL_PROUD), cz = sz * (BZ - PIL_W / 2 + PIL_PROUD);
    block(q, cx - PIL_W / 2 - PIL_PROUD / 2, cx + PIL_W / 2 + PIL_PROUD / 2, cz - PIL_W / 2 - PIL_PROUD / 2, cz + PIL_W / 2 + PIL_PROUD / 2, y(PLINTH_H), y(top), shade(PALE, 0.97));
    block(q, cx - PIL_W / 2 - PIL_PROUD / 2 - 0.05, cx + PIL_W / 2 + PIL_PROUD / 2 + 0.05, cz - PIL_W / 2 - PIL_PROUD / 2 - 0.05, cz + PIL_W / 2 + PIL_PROUD / 2 + 0.05, y(top - 0.18), y(top), PALE);
  }
  block(q, -BX - 0.04, BX + 0.04, -BZ - 0.04, BZ + 0.04, y(NICHE_SPRING - 0.05), y(NICHE_SPRING + 0.05), shade(PALE, 0.95));
  block(q, -BX - CORN_OUT - PIL_PROUD, BX + CORN_OUT + PIL_PROUD, -BZ - CORN_OUT - PIL_PROUD, BZ + CORN_OUT + PIL_PROUD, y(top), y(top + CORN_H), PALE);
  for (int sx : {-1, 1}) {
    const double xf = sx * (BX + 0.02);
    const double pw = 1.1;
    block(q, jsMin(xf, xf + sx * 0.05), jsMax(xf, xf + sx * 0.05), -pw, pw, y(PLINTH_H + 0.4), y(2.7), shade(PALE, 1.02));
    block(q, jsMin(xf, xf + sx * 0.03), jsMax(xf, xf + sx * 0.03), -pw + 0.08, pw - 0.08, y(PLINTH_H + 0.48), y(2.62), shade(STONE, 0.93));
    oculus(q, xf, y(OCULUS_Y), sx);
  }
  const double zf = BZ + 0.02;
  block(q, -DOOR_W - 0.12, DOOR_W + 0.12, zf, zf + 0.06, y(PLINTH_H), y(PLINTH_H + DOOR_H + 0.12), PALE);
  block(q, -DOOR_W, DOOR_W, zf + 0.03, zf + 0.09, y(PLINTH_H), y(PLINTH_H + DOOR_H), WOOD);
  block(q, -1.0, 1.0, zf, zf + 0.04, y(PLINTH_H + 0.9), y(2.8), shade(PALE, 1.02));
  block(q, -0.92, 0.92, zf, zf + 0.06, y(PLINTH_H + 0.98), y(2.72), shade(STONE, 0.93));
  block(q, -DOOR_W - 0.12, DOOR_W + 0.12, zf, zf + 0.06, y(PLINTH_H + DOOR_H + 0.12), y(PLINTH_H + DOOR_H + 0.2), shade(DARK, 0.9));
  oculus(q, 0, y(OCULUS_Y), 0, zf, true);
  const double ry = top + CORN_H;
  roof(q, -BX - CORN_OUT, BX + CORN_OUT, -BZ - CORN_OUT, BZ + CORN_OUT, y(ry), HIP_H, BX - 0.6, BZ - 0.6, shade(STONE, 0.86));
  for (int sz : {-1, 1}) {
    const double w = BX + 0.05;
    const double zc = sz * (BZ + CORN_OUT);
    roof(q, -w, w, jsMin(zc, zc - sz * PED_DEPTH), jsMax(zc, zc - sz * PED_DEPTH), y(ry), PED_H, w, 0, shade(STONE, 1.03));
  }
  for (int sx : {-1, 1}) {
    const double w = BZ + 0.05;
    const double xc = sx * (BX + CORN_OUT);
    roof(q, jsMin(xc, xc - sx * PED_DEPTH), jsMax(xc, xc - sx * PED_DEPTH), -w, w, y(ry), PED_H, 0, w, shade(STONE, 1.03));
  }
  block(q, -0.5, 0.5, -0.5, 0.5, y(ry + HIP_H), y(ry + HIP_H + 0.12), shade(DARK, 0.9));
}
}  // namespace
inline void fontainePetiteHalle(MeshBuilder& out, const Fit& fit) { using namespace fontaine_petite_halle_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-porte-doree.ts
namespace fontaine_porte_doree_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 36.5, HZ = 5.5;
constexpr double X_FOOT = -34.2;
constexpr int STEPS = 7;
constexpr double STEP_LEN = 8.2;
constexpr double X_TOP = X_FOOT + STEPS * STEP_LEN;
constexpr double TOP_POOL_LEN = 8, TOP_POOL_W = 8, COL_X = 33.6, WATER_W = 4.0, CHEEK = 1.1, RISE_FOOT = 0.0, RISE_TOP = 2.2;
constexpr double WATER_BELOW = 0.12, RIM_ABOVE = 0.55, MIN_DROP = 0.24, PED_W = 1.7, PED_H = 3.4;
constexpr double GILT_H[2] = {0.45, 0.45}, GILT_W[2] = {1.5, 1.2};
constexpr double PLAT_W = 2.9, PLAT_H = 0.4;
inline double ground(double x) { return G + RISE_FOOT + ((RISE_TOP - RISE_FOOT) * (x - X_FOOT)) / (COL_X - X_FOOT); }
inline std::vector<double> levels() {  // fontaine-porte-doree.ts:41
  std::vector<double> out;
  for (int k = 0; k <= STEPS; k++) {
    const double xm = k < STEPS ? X_FOOT + (k + 0.5) * STEP_LEN : X_TOP + TOP_POOL_LEN / 2;
    const double w = ground(xm) + RIM_ABOVE - WATER_BELOW;
    out.push_back(k ? jsMax(w, out[k - 1] + MIN_DROP) : w);
  }
  return out;
}
inline void pool(MeshBuilder& q, double x0, double x1, double w, double wl, double cheek, double skirt) {  // :53
  const Rgb STONE = hex("#cdc6b2"), WATER = hex("#7fa3ad");
  const double rim = wl + WATER_BELOW;
  block(q, x0, x1, -w / 2, w / 2, skirt, wl - 0.03, shade(STONE, 0.85));
  block(q, x0, x1, -w / 2, w / 2, wl - 0.03, wl, WATER);
  for (int s : {-1, 1}) {
    const double a = s * w / 2, b = s * (w / 2 + cheek);
    block(q, x0, x1, jsMin(a, b), jsMax(a, b), skirt, rim - 0.07, STONE);
    block(q, x0 - 0.03, x1 + 0.03, jsMin(a, b) - (s < 0 ? 0.06 : 0), jsMax(a, b) + (s > 0 ? 0.06 : 0), rim - 0.07, rim, shade(STONE, 1.07));
  }
}
inline void draw(MeshBuilder& q) {  // fontaine-porte-doree.ts:63
  const Rgb STONE = hex("#cdc6b2"), FALL = hex("#dbe8ea"), GRANITE = hex("#b6b9b2"), GILT = hex("#d9a92c");
  const std::vector<double> LEVELS = levels();
  const double SK = G - 0.5;
  const double w0 = WATER_W / 2 + CHEEK;
  block(q, X_FOOT - 1.0, X_FOOT, -w0 - 1.2, w0 + 1.2, SK, LEVELS[0] + WATER_BELOW + 0.1, STONE);
  block(q, X_FOOT - 1.05, X_FOOT + 0.03, -w0 - 1.26, w0 + 1.26, LEVELS[0] + WATER_BELOW + 0.1, LEVELS[0] + WATER_BELOW + 0.18, shade(STONE, 1.07));
  for (int k = 0; k < STEPS; k++) {
    const double x0 = X_FOOT + k * STEP_LEN, x1 = x0 + STEP_LEN;
    pool(q, x0, x1, WATER_W, LEVELS[k], CHEEK, SK);
    if (k) for (int s : {-1, 1}) {
      const double a = s * (WATER_W / 2 + CHEEK), b = s * (WATER_W / 2 + CHEEK + 0.7);
      block(q, x0 - 0.9, x0 + 0.2, jsMin(a, b), jsMax(a, b), SK, LEVELS[k] + WATER_BELOW + 0.2, shade(STONE, 0.97));
    }
    if (k) {
      block(q, x0, x0 + 0.35, -WATER_W / 2, WATER_W / 2, SK, LEVELS[k] + 0.04, STONE);
      block(q, x0 - 0.04, x0, -WATER_W / 2 + 0.2, WATER_W / 2 - 0.2, LEVELS[k - 1] - 0.02, LEVELS[k] + 0.02, FALL);
    }
  }
  pool(q, X_TOP, X_TOP + TOP_POOL_LEN, TOP_POOL_W, LEVELS[STEPS], CHEEK, SK);
  block(q, X_TOP, X_TOP + 0.35, -WATER_W / 2, WATER_W / 2, SK, LEVELS[STEPS] + 0.04, STONE);
  block(q, X_TOP - 0.04, X_TOP, -WATER_W / 2 + 0.2, WATER_W / 2 - 0.2, LEVELS[STEPS - 1] - 0.02, LEVELS[STEPS] + 0.02, FALL);
  const double yTop = LEVELS[STEPS] + WATER_BELOW + 0.02;
  block(q, X_TOP + TOP_POOL_LEN, COL_X + PLAT_W / 2 + 1.4, -TOP_POOL_W / 2 - CHEEK, TOP_POOL_W / 2 + CHEEK, SK, yTop, STONE);
  block(q, COL_X - PLAT_W / 2, COL_X + PLAT_W / 2, -PLAT_W / 2, PLAT_W / 2, yTop, yTop + PLAT_H, shade(STONE, 1.05));
  const double yc = yTop + PLAT_H;
  block(q, COL_X - PED_W / 2, COL_X + PED_W / 2, -PED_W / 2, PED_W / 2, yc, yc + PED_H, GRANITE);
  block(q, COL_X - PED_W / 2 - 0.08, COL_X + PED_W / 2 + 0.08, -PED_W / 2 - 0.08, PED_W / 2 + 0.08, yc + PED_H - 0.12, yc + PED_H, shade(GRANITE, 1.06));
  double y = yc + PED_H;
  for (int i = 0; i < 2; i++) {
    const double h = GILT_H[i];
    const double hw = GILT_W[i] / 2;
    block(q, COL_X - hw, COL_X + hw, -hw, hw, y, y + h, GILT);
    y += h;
  }
}
}  // namespace
inline void fontainePorteDoree(MeshBuilder& out, const Fit& fit) { using namespace fontaine_porte_doree_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-pre-saint-gervais.ts
namespace fontaine_pre_saint_gervais_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.65, HZ = 2.15;
constexpr double BODY_Z0 = -1.55, EAVES = 5.0, ROOF_H = 0.7, ROOF_OUT = 0.18, ROOF_INSET = 1.0, PLINTH_H = 0.35, PLINTH_OUT = 0.07, COURSE = 0.45;
constexpr double PORCH_HX = 0.95, PORCH_H = 2.45, CORN_H = 0.22, CORN_OUT = 0.1, NICHE_W = 1.15, NICHE_H = 1.85, NICHE_Y = 0.3;
constexpr double TABLET_W = 0.8, TABLET_Y = 3.15, TABLET_H = 1.15, SPOUT_Y = 0.85;
inline void draw(MeshBuilder& q) {  // fontaine-pre-saint-gervais.ts:42
  const Rgb STONE = hex("#bfb18f"), PALE = hex("#cbbf9f"), DARKER = hex("#a39673"), TILE = hex("#4d4742"), SHADOW = hex("#6f6755"), IRON = hex("#3a3a38"), WATER = hex("#a9c3cb");
  auto y = [](double v) { return G + v; };
  const double pz0 = BODY_Z0 - 0.6;
  block(q, -HX - PLINTH_OUT, HX + PLINTH_OUT, -HZ - PLINTH_OUT, HZ + PLINTH_OUT, y(0), y(PLINTH_H), DARKER);
  block(q, -HX, HX, BODY_Z0, HZ, y(PLINTH_H), y(EAVES), STONE);
  for (double h = PLINTH_H + COURSE; h < EAVES - 0.1; h += COURSE) block(q, -HX - 0.015, HX + 0.015, BODY_Z0 - 0.015, HZ + 0.015, y(h), y(h) + 0.035, shade(STONE, 0.9));
  block(q, -PORCH_HX, PORCH_HX, pz0, BODY_Z0, y(PLINTH_H), y(PORCH_H), PALE);
  for (double h = PLINTH_H + COURSE; h < PORCH_H - 0.1; h += COURSE) block(q, -PORCH_HX - 0.015, PORCH_HX + 0.015, pz0 - 0.015, BODY_Z0, y(h), y(h) + 0.035, shade(PALE, 0.9));
  block(q, -PORCH_HX - PLINTH_OUT, PORCH_HX + PLINTH_OUT, pz0 - PLINTH_OUT, BODY_Z0, y(0), y(PLINTH_H), DARKER);
  block(q, -PORCH_HX - CORN_OUT, PORCH_HX + CORN_OUT, pz0 - CORN_OUT, BODY_Z0, y(PORCH_H), y(PORCH_H + CORN_H), shade(PALE, 1.04));
  block(q, -PORCH_HX - CORN_OUT * 0.4, PORCH_HX + CORN_OUT * 0.4, pz0 - CORN_OUT * 0.4, BODY_Z0, y(PORCH_H + CORN_H), y(PORCH_H + CORN_H + 0.1), PALE);
  const double cz = pz0 + 0.3;
  column_ts::lathe(q, 0, cz, {{0.1, y(PORCH_H + CORN_H + 0.1)}, {0.16, y(PORCH_H + CORN_H + 0.2)}, {0.14, y(PORCH_H + CORN_H + 0.36)}, {0.06, y(PORCH_H + CORN_H + 0.5)}, {0.0, y(PORCH_H + CORN_H + 0.54)}}, 10, PALE);
  archedPane(q, pz0, 0, y(NICHE_Y), NICHE_W, NICHE_H, shade(SHADOW, 0.8));
  block(q, -NICHE_W / 2 - 0.06, NICHE_W / 2 + 0.06, pz0 - 0.1, pz0, y(NICHE_Y) - 0.12, y(NICHE_Y), PALE);
  block(q, -0.04, 0.04, pz0 - 0.16, pz0 - 0.04, y(SPOUT_Y), y(SPOUT_Y) + 0.07, IRON);
  pane(q, Face::mz, pz0, 0, y(NICHE_Y), 0.07, SPOUT_Y - NICHE_Y, WATER, 0.07);
  archedPane(q, BODY_Z0, 0, y(TABLET_Y), TABLET_W, TABLET_H, shade(STONE, 0.78));
  block(q, -HX - 0.08, HX + 0.08, BODY_Z0 - 0.08, HZ + 0.08, y(EAVES - 0.2), y(EAVES), shade(STONE, 1.05));
  roof(q, -HX - ROOF_OUT, HX + ROOF_OUT, BODY_Z0 - ROOF_OUT, HZ + ROOF_OUT, y(EAVES), ROOF_H, ROOF_INSET, ROOF_INSET, TILE);
}
}  // namespace
inline void fontainePreSaintGervais(MeshBuilder& out, const Fit& fit) { using namespace fontaine_pre_saint_gervais_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-reine.ts
namespace fontaine_reine_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.7, HZ = 1.6;
constexpr double FRONT_Z = -1.05, CEN_W = 0.8, WING_W = 0.95, WING_TURN = 0.62, NICHE_BACK = -0.62, NICHE_R = 0.66, NICHE_BASE = 2.45, SPRING = 2.65;
constexpr double TABLE_Y0 = 1.3, TABLE_Y1 = 2.15, CORNICE_Y = 4.0, CORNICE_H = 0.25, TOP_Y = 5.5, WIN_Y0 = 4.75, WIN_W = 0.55;
inline void draw(MeshBuilder& q) {  // fontaine-reine.ts:34
  const Rgb STONE = hex("#c9bc9c"), PALE = hex("#d6caad"), DARK = hex("#a89c80"), MOSS = hex("#7d8461");
  auto y = [](double v) { return G + v; };
  const double back = 1.4;
  const double crown = SPRING + NICHE_R;
  block(q, -CEN_W, CEN_W, FRONT_Z, back, y(0), y(NICHE_BASE), STONE);
  for (int k = 1; k < 4; k++) block(q, -CEN_W, CEN_W, FRONT_Z - 0.02, FRONT_Z, y(k * 0.6), y(k * 0.6 + 0.03), DARK);
  block(q, -0.55, 0.55, FRONT_Z - 0.05, FRONT_Z, y(TABLE_Y0), y(TABLE_Y1), PALE);
  block(q, -0.45, 0.45, FRONT_Z - 0.06, FRONT_Z - 0.05, y(TABLE_Y0 + 0.1), y(TABLE_Y1 - 0.1), shade(STONE, 0.95));
  block(q, -CEN_W - 0.05, CEN_W + 0.05, FRONT_Z - 0.12, FRONT_Z + 0.05, y(NICHE_BASE - 0.1), y(NICHE_BASE), PALE);
  block(q, -CEN_W, -NICHE_R, FRONT_Z, back, y(NICHE_BASE), y(SPRING), STONE);
  block(q, NICHE_R, CEN_W, FRONT_Z, back, y(NICHE_BASE), y(SPRING), STONE);
  block(q, -NICHE_R, NICHE_R, NICHE_BACK, back, y(NICHE_BASE), y(SPRING), shade(STONE, 0.78));
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const double y0 = SPRING + (NICHE_R * i) / N, y1 = SPRING + (NICHE_R * (i + 1)) / N;
    const double w = std::sqrt(jsMax(0.0004, NICHE_R * NICHE_R - y0 * y0 + 2 * y0 * SPRING - SPRING * SPRING));
    block(q, -CEN_W, -w, FRONT_Z, back, y(y0), y(y1), STONE);
    block(q, w, CEN_W, FRONT_Z, back, y(y0), y(y1), STONE);
    block(q, -w, w, NICHE_BACK, back, y(y0), y(y1), shade(STONE, 0.78));
  }
  block(q, -CEN_W, CEN_W, FRONT_Z, back, y(crown), y(CORNICE_Y), STONE);
  for (int i = 0; i <= 14; i++) {
    const double a = (double(i) / 14) * PI;
    const double x = jsCos(a) * (NICHE_R + 0.06), yy = SPRING + jsSin(a) * (NICHE_R + 0.06);
    block(q, x - 0.05, x + 0.05, FRONT_Z - 0.05, FRONT_Z, y(yy) - 0.05, y(yy) + 0.05, PALE);
  }
  block(q, -CEN_W - 0.55, CEN_W + 0.55, FRONT_Z - 0.3, back, y(CORNICE_Y), y(CORNICE_Y + CORNICE_H), PALE);
  block(q, -CEN_W - 0.45, CEN_W + 0.45, FRONT_Z - 0.34, back, y(CORNICE_Y + CORNICE_H), y(CORNICE_Y + CORNICE_H + 0.04), MOSS);
  block(q, -CEN_W, CEN_W, FRONT_Z + 0.1, back, y(CORNICE_Y + CORNICE_H), y(WIN_Y0), STONE);
  block(q, -0.22, 0.22, FRONT_Z + 0.04, FRONT_Z + 0.1, y(CORNICE_Y + 0.4), y(CORNICE_Y + 0.8), PALE);
  block(q, -CEN_W, -WIN_W / 2, FRONT_Z + 0.1, back, y(WIN_Y0), y(TOP_Y), STONE);
  block(q, WIN_W / 2, CEN_W, FRONT_Z + 0.1, back, y(WIN_Y0), y(TOP_Y), STONE);
  block(q, -WIN_W / 2, WIN_W / 2, NICHE_BACK, back, y(WIN_Y0), y(TOP_Y), shade(STONE, 0.7));
  block(q, -CEN_W, CEN_W, FRONT_Z + 0.1, back, y(TOP_Y), y(TOP_Y + 0.12), PALE);
  MeshBuilder wing;
  block(wing, 0, WING_W, 0, 1.2, y(0), y(NICHE_BASE), STONE);
  block(wing, 0, WING_W, 0, 1.2, y(NICHE_BASE), y(CORNICE_Y), STONE);
  block(wing, -0.05, WING_W + 0.05, -0.3, 1.2, y(CORNICE_Y), y(CORNICE_Y + CORNICE_H), PALE);
  block(wing, 0, WING_W, 0.1, 1.2, y(CORNICE_Y + CORNICE_H), y(TOP_Y + 0.12), STONE);
  for (int k = 1; k < 4; k++) block(wing, 0, WING_W, -0.02, 0, y(k * 0.6), y(k * 0.6 + 0.03), DARK);
  placed(q, wing, -WING_TURN, CEN_W, FRONT_Z);
  MeshBuilder wing2;
  block(wing2, -WING_W, 0, 0, 1.2, y(0), y(NICHE_BASE), STONE);
  block(wing2, -WING_W, 0, 0, 1.2, y(NICHE_BASE), y(CORNICE_Y), STONE);
  block(wing2, -WING_W - 0.05, 0.05, -0.3, 1.2, y(CORNICE_Y), y(CORNICE_Y + CORNICE_H), PALE);
  block(wing2, -WING_W, 0, 0.1, 1.2, y(CORNICE_Y + CORNICE_H), y(TOP_Y + 0.12), STONE);
  for (int k = 1; k < 4; k++) block(wing2, -WING_W, 0, -0.02, 0, y(k * 0.6), y(k * 0.6 + 0.03), DARK);
  placed(q, wing2, WING_TURN, -CEN_W, FRONT_Z);
}
}  // namespace
inline void fontaineReine(MeshBuilder& out, const Fit& fit) { using namespace fontaine_reine_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
