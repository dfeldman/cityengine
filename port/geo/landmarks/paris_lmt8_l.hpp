// landmarks/paris/monuments/minor/: monument-travailleurs-municipaux, monument-vent-des-batailles, monument-victimes-juin, monument-victimes-opera-comique.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "models.hpp"

namespace geo {

// ---- monument-travailleurs-municipaux.ts
namespace monument_travailleurs_municipaux_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.4, HZ = 2.4;
constexpr double BASE_HW = 0.85, BASE_HD = 0.75, BASE_H = 1.15, PIER_X = 1.15, PIER_HW = 0.28, PIER_HD = 0.3, PIER_H = 1.3;
constexpr double WALL_R = 1.9, WALL_T = 0.3, WALL_H = 0.55, PED_HW = 0.8, PED_HD = 0.7, PED_H = 1.2, OB_W0 = 0.95, OB_W1 = 0.6, OB_H = 3.0, OB_TIP = 0.4;
inline void draw(MeshBuilder& q) {  // :15
  const Rgb STONE = hex("#cfc9b8"), DARK = hex("#6e6f68"), DOOR = hex("#8d9a97"), INSCR = hex("#9a9588");
  auto y = [](double v) { return G + v; };
  const int n = 14;
  for (int i = 0; i < n; i++) {
    const double a = PI * (i + 0.5) / n;
    const double cx = jsCos(a) * WALL_R, cz = jsSin(a) * WALL_R * 0.9;
    const double s = WALL_T * 0.62;
    block(q, cx - s, cx + s, cz - s, cz + s, y(0), y(WALL_H), shade(STONE, 0.94));
    block(q, cx - s - 0.03, cx + s + 0.03, cz - s - 0.03, cz + s + 0.03, y(WALL_H), y(WALL_H + 0.07), shade(STONE, 1.04));
  }
  for (int sx : {-1, 1}) {
    const double px = sx * PIER_X;
    block(q, px - PIER_HW, px + PIER_HW, -PIER_HD, PIER_HD, y(0), y(PIER_H), STONE);
    block(q, px - PIER_HW - 0.04, px + PIER_HW + 0.04, -PIER_HD - 0.04, PIER_HD + 0.04, y(PIER_H), y(PIER_H + 0.1), shade(STONE, 1.04));
    block(q, px - 0.15, px + 0.15, -PIER_HD - 0.04, -PIER_HD, y(PIER_H - 0.5), y(PIER_H - 0.2), shade(STONE, 0.85));
    block(q, px - 0.08, px + 0.08, -PIER_HD - 0.06, -PIER_HD - 0.04, y(PIER_H - 0.43), y(PIER_H - 0.27), DARK);
    block(q, sx > 0 ? BASE_HW : -PIER_X + PIER_HW, sx > 0 ? PIER_X - PIER_HW : -BASE_HW, -0.2, 0.2, y(0), y(0.75), shade(STONE, 0.97));
  }
  block(q, -BASE_HW, BASE_HW, -BASE_HD, BASE_HD, y(0), y(BASE_H), STONE);
  block(q, -BASE_HW - 0.05, BASE_HW + 0.05, -BASE_HD - 0.05, BASE_HD + 0.05, y(BASE_H - 0.1), y(BASE_H), shade(STONE, 1.05));
  for (int sx : {-1, 1}) {
    block(q, sx * 0.02 + (sx > 0 ? 0 : -0.36), sx * 0.02 + (sx > 0 ? 0.36 : 0), -BASE_HD - 0.03, -BASE_HD, y(0.12), y(BASE_H - 0.2), DOOR);
    block(q, sx * 0.2 - 0.12, sx * 0.2 + 0.12, -BASE_HD - 0.045, -BASE_HD - 0.03, y(0.25), y(0.6), shade(DOOR, 0.82));
    block(q, sx * 0.2 - 0.12, sx * 0.2 + 0.12, -BASE_HD - 0.045, -BASE_HD - 0.03, y(0.7), y(0.85), shade(DOOR, 0.82));
  }
  block(q, -0.012, 0.012, -BASE_HD - 0.04, -BASE_HD, y(0.12), y(BASE_H - 0.2), DARK);
  const double pedY = BASE_H;
  block(q, -PED_HW - 0.06, PED_HW + 0.06, -PED_HD - 0.06, PED_HD + 0.06, y(pedY), y(pedY + 0.1), shade(STONE, 1.04));
  block(q, -PED_HW, PED_HW, -PED_HD, PED_HD, y(pedY + 0.1), y(pedY + PED_H), STONE);
  { PlaqueO p; p.x = 0; p.z = -PED_HD; p.y0 = y(pedY + PED_H - 0.5); p.w = 1.0; p.h = 0.4; p.panel = shade(STONE, 0.97); p.letters = INSCR; p.lines = {0.8, 0.9, 0.5, 0.9}; plaque(q, p); }
  const double oy = pedY + PED_H;
  block(q, -OB_W0 / 2 - 0.05, OB_W0 / 2 + 0.05, -OB_W0 / 2 - 0.05, OB_W0 / 2 + 0.05, y(oy), y(oy + 0.12), shade(STONE, 1.03));
  { ObeliskO o; o.w0 = OB_W0; o.w1 = OB_W1; o.c = shade(STONE, 1.02); o.tip = OB_TIP; o.tipC = shade(STONE, 0.97); obelisk(q, 0, 0, y(oy + 0.12), y(oy + 0.12 + OB_H), o); }
  auto wAt = [](double v) { return OB_W0 + (OB_W1 - OB_W0) * (v / OB_H); };
  const double VH[2][2] = {{0.5, 0.9}, {1.5, 0.9}};
  for (const auto& vh : VH) {
    const double v = vh[0], hh = vh[1];
    const double w = wAt(v + hh / 2);
    PlaqueO p; p.x = 0; p.z = -wAt(v) / 2 + 0.001; p.y0 = y(oy + 0.12 + v); p.w = w * 0.78; p.h = hh; p.panel = shade(STONE, 0.95); p.letters = INSCR; p.lines = {0.9, 0.9, 0.9, 0.8, 0.9, 0.9, 0.9, 0.8}; plaque(q, p);
  }
}
}  // namespace
inline void monumentTravailleursMunicipaux(MeshBuilder& out, const Fit& fit) { using namespace monument_travailleurs_municipaux_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-vent-des-batailles.ts
namespace monument_vent_des_batailles_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 6.4, HZ = 4.2;
constexpr double WALL_L = 12, WALL_H = 0.95, WALL_T = 0.4, WALL_Z = -3.4, STEP_H = 0.12, STEP_OUT = 0.25, MOUND_H = 0.7;
constexpr int TUBES = 9, SHEETS = 12;
constexpr double HEAP_X = 4.2, HEAP_Z = 1.4, HEAP_H = 4.2;
inline double rnd(double i) { const double s = jsSin(i * 57.3 + 9.1) * 43758.5453; return s - std::floor(s); }
inline void tube(MeshBuilder& q, const V3& p0, const V3& p1, double r, const Rgb& c, double tag, int n = 14) {  // :15
  const V3 d = {p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
  const double l = jsOr1(jsHypot({d[0], d[1], d[2]}));
  const V3 t = {d[0] / l, d[1] / l, d[2] / l};
  V3 s = std::fabs(t[1]) > 0.9 ? V3{1, 0, 0} : V3{t[2], 0, -t[0]};
  const double sl = jsHypot({s[0], s[1], s[2]}); s = {s[0] / sl, s[1] / sl, s[2] / sl};
  const V3 u = {t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]};
  auto dir = [&](double k) -> V3 { const double a = (k / n) * PI * 2; return {s[0] * jsCos(a) + u[0] * jsSin(a), s[1] * jsCos(a) + u[1] * jsSin(a), s[2] * jsCos(a) + u[2] * jsSin(a)}; };
  for (int k = 0; k < n; k++) {
    const V3 a = dir(k), b = dir(k + 1), m = dir(k + 0.5);
    auto P = [&](const V3& p, const V3& v) -> V3 { return {p[0] + v[0] * r, p[1] + v[1] * r, p[2] + v[2] * r}; };
    q.quad({{P(p0, a), P(p0, b), P(p1, b), P(p1, a)}}, m, UVQ, c, tag);
  }
}
inline void draw(MeshBuilder& q) {  // :36
  const Rgb GRANITE = hex("#8b8a86"), STEEL = hex("#b9bcbf"), EARTH = hex("#4f5a35");
  const double gran = surfaceTag("granite"), metal = surfaceTag("metal");
  box(q, 0, G + STEP_H / 2, WALL_Z - STEP_OUT / 2, WALL_L / 2 + STEP_OUT, STEP_H / 2, WALL_T / 2 + STEP_OUT / 2, shade(GRANITE, 0.92), gran);
  box(q, 0, G + WALL_H / 2, WALL_Z, WALL_L / 2, WALL_H / 2, WALL_T / 2, GRANITE, gran);
  for (int r = 0; r < 3; r++) {
    const double y = G + WALL_H * (0.8 - r * 0.22), w = WALL_L * (0.92 - r * 0.25);
    box(q, 0, y, WALL_Z - WALL_T / 2 - 0.004, w / 2, 0.045, 0.005, shade(GRANITE, 0.62), gran);
  }
  { BlobO o; o.tag = surfaceTag("foliage"); o.rings = 6; o.segs = 18; blob(q, {0, G - 0.2, HEAP_Z * 0.3}, {HEAP_X + 1, MOUND_H + 0.2, HEAP_Z + 1.3}, EARTH, o); }
  const double base = G + MOUND_H * 0.7;
  for (int i = 0; i < TUBES; i++) {
    const double cx = (rnd(i) * 2 - 1) * HEAP_X * 0.8, cz = (rnd(i + 20) * 2 - 1) * HEAP_Z;
    const double r = 0.3 + rnd(i + 40) * 0.3, len = 1.6 + rnd(i + 60) * 1.6;
    const double a = rnd(i + 80) * PI, tilt = (rnd(i + 100) * 0.9 + 0.1) * (i % 3 == 0 ? 1.2 : 0.5);
    const V3 d = {jsCos(a) * jsCos(tilt), jsSin(tilt), jsSin(a) * jsCos(tilt)};
    const double cy = base + r + rnd(i + 120) * (HEAP_H - 2 * r - base + G) * 0.55;
    const V3 p0 = {cx - d[0] * len / 2, jsMax(base, cy - d[1] * len / 2), cz - d[2] * len / 2};
    const V3 p1 = {cx + d[0] * len / 2, cy + d[1] * len / 2, cz + d[2] * len / 2};
    tube(q, p0, p1, r, shade(STEEL, 0.9 + rnd(i) * 0.2), metal);
    { BlobO o; o.tag = metal; o.rings = 6; o.segs = 12; blob(q, p1, {r * 0.75, r * 0.75, r * 0.75}, STEEL, o); }
  }
  for (int i = 0; i < SHEETS; i++) {
    const double a = (double(i) / SHEETS) * PI * 2 + rnd(i + 300);
    const V3 foot = {jsCos(a) * HEAP_X * 0.55 * rnd(i + 310), base, jsSin(a) * HEAP_Z * 0.8};
    const double lean = 0.3 + rnd(i + 320) * 0.5;
    const double h = 1.8 + rnd(i + 330) * (HEAP_H - 2);
    const V3 top = {foot[0] + jsCos(a) * h * lean, base + h, foot[2] + jsSin(a) * h * lean * 0.6};
    const V3 s = {-jsSin(a + 0.6), 0, jsCos(a + 0.6)};
    taperedPlate(q, foot, top, s, 1.0 + rnd(i + 340) * 0.8, 0.12, 0.02, shade(STEEL, 0.85 + rnd(i + 350) * 0.3), metal);
  }
  box(q, -1.2, G + 1.5, 0.6, 0.35, 1.5, 0.22, hex("#a9a59b"), surfaceTag("concrete"));
}
}  // namespace
inline void monumentVentDesBatailles(MeshBuilder& out, const Fit& fit) { using namespace monument_vent_des_batailles_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-victimes-juin.ts
namespace monument_victimes_juin_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.5;
constexpr double PLINTH1_HW = 1.1, PLINTH1_HD = 0.62, PLINTH1_H = 0.3, PLINTH2_HW = 1.0, PLINTH2_HD = 0.55, PLINTH2_H = 0.5;
constexpr double PANEL_HW = 0.82, PANEL_HD = 0.4, PANEL_H = 2.1, BAND_HW = 0.88, BAND_HD = 0.45, BAND_H = 0.22, DIE_HW = 0.7, DIE_HD = 0.34, DIE_H = 1.15;
constexpr double CORN_HW = 0.78, CORN_HD = 0.4, CORN_H = 0.14, GABLE_H = 0.2, ACRO = 0.12, MEDAL = 0.17;
constexpr int COLS = 3;
inline void draw(MeshBuilder& q) {  // :17
  const Rgb STONE = hex("#c8c3b6"), ROCK = hex("#a39e92"), INSCR = hex("#9a9588");
  auto y = [](double v) { return G + v; };
  double h = 0;
  block(q, -PLINTH1_HW, PLINTH1_HW, -PLINTH1_HD, PLINTH1_HD, y(h), y(h + PLINTH1_H), shade(ROCK, 0.92)); h += PLINTH1_H;
  block(q, -PLINTH2_HW, PLINTH2_HW, -PLINTH2_HD, PLINTH2_HD, y(h), y(h + PLINTH2_H), ROCK);
  for (int i = 0; i < 6; i++) {
    const double x0 = -PLINTH2_HW + 0.12 + i * 0.33;
    block(q, x0, x0 + 0.22, -PLINTH2_HD - 0.03, -PLINTH2_HD, y(h + 0.08 + (i % 2) * 0.18), y(h + 0.22 + (i % 2) * 0.18), shade(ROCK, 1.06));
  }
  h += PLINTH2_H;
  block(q, -PANEL_HW, PANEL_HW, -PANEL_HD, PANEL_HD, y(h), y(h + PANEL_H), STONE);
  const double colW = (2 * PANEL_HW) / COLS;
  for (int c = 0; c < COLS; c++) {
    const double xc = -PANEL_HW + colW * (c + 0.5);
    { PlaqueO p; p.x = xc; p.z = -PANEL_HD; p.y0 = y(h + 0.1); p.w = colW * 0.8; p.h = PANEL_H - 0.55; p.panel = shade(STONE, 0.97); p.letters = INSCR; p.lines = {0.9, 0.8, 0.9, 0.7, 0.9, 0.85, 0.8, 0.9, 0.7, 0.9, 0.8, 0.85, 0.9, 0.7}; plaque(q, p); }
    block(q, xc - MEDAL, xc + MEDAL, -PANEL_HD - 0.05, -PANEL_HD, y(h + PANEL_H - 0.2 - 2 * MEDAL), y(h + PANEL_H - 0.2), shade(STONE, 0.88));
    block(q, xc - MEDAL * 0.55, xc + MEDAL * 0.55, -PANEL_HD - 0.075, -PANEL_HD - 0.05, y(h + PANEL_H - 0.2 - 1.55 * MEDAL), y(h + PANEL_H - 0.2 - 0.45 * MEDAL), INSCR);
    if (c > 0) block(q, -PANEL_HW + colW * c - 0.01, -PANEL_HW + colW * c + 0.01, -PANEL_HD - 0.02, -PANEL_HD, y(h + 0.08), y(h + PANEL_H - 0.45), shade(STONE, 0.8));
  }
  h += PANEL_H;
  block(q, -BAND_HW, BAND_HW, -BAND_HD, BAND_HD, y(h), y(h + BAND_H), shade(STONE, 1.03));
  { PlaqueO p; p.x = 0; p.z = -BAND_HD; p.y0 = y(h + 0.04); p.w = BAND_HW * 1.7; p.h = BAND_H - 0.08; p.panel = shade(STONE, 0.95); p.letters = INSCR; p.lines = {0.9, 0.8}; plaque(q, p); }
  h += BAND_H;
  block(q, -DIE_HW, DIE_HW, -DIE_HD, DIE_HD, y(h), y(h + DIE_H), STONE);
  { PlaqueO p; p.x = 0; p.z = -DIE_HD; p.y0 = y(h + 0.05); p.w = 0.9; p.h = 0.14; p.panel = shade(STONE, 0.95); p.letters = INSCR; p.lines = {0.7}; plaque(q, p); }
  const double ry = h + 0.25, rh = DIE_H - 0.4;
  block(q, -0.5, 0.5, -DIE_HD - 0.03, -DIE_HD, y(ry), y(ry + rh), shade(STONE, 0.94));
  block(q, -0.07, 0.07, -DIE_HD - 0.06, -DIE_HD - 0.03, y(ry + rh * 0.3), y(ry + rh * 0.78), INSCR);
  block(q, -0.3, 0.3, -DIE_HD - 0.055, -DIE_HD - 0.03, y(ry + rh * 0.5), y(ry + rh * 0.62), INSCR);
  block(q, -0.42, -0.34, -DIE_HD - 0.05, -DIE_HD - 0.03, y(ry + 0.05), y(ry + rh - 0.05), INSCR);
  block(q, 0.34, 0.42, -DIE_HD - 0.05, -DIE_HD - 0.03, y(ry + 0.05), y(ry + rh - 0.05), INSCR);
  h += DIE_H;
  block(q, -CORN_HW, CORN_HW, -CORN_HD, CORN_HD, y(h), y(h + CORN_H), shade(STONE, 1.04)); h += CORN_H;
  roof(q, -CORN_HW + 0.04, CORN_HW - 0.04, -CORN_HD + 0.04, CORN_HD - 0.04, y(h), GABLE_H, CORN_HW - 0.04, 0, shade(STONE, 0.92));
  for (int sx : {-1, 1}) for (int sz : {-1, 1}) {
    const double cx = sx * (CORN_HW - ACRO / 2), cz = sz * (CORN_HD - ACRO / 2);
    block(q, cx - ACRO / 2, cx + ACRO / 2, cz - ACRO / 2, cz + ACRO / 2, y(h), y(h + ACRO * 1.2), STONE);
  }
}
}  // namespace
inline void monumentVictimesJuin(MeshBuilder& out, const Fit& fit) { using namespace monument_victimes_juin_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-victimes-opera-comique.ts
namespace monument_victimes_opera_comique_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.7, HZ = 1.7;
constexpr double STEP1_HW = 1.45, STEP1_HD = 1.35, STEP1_H = 0.3, STEP2_HW = 1.2, STEP2_HD = 1.0, STEP2_H = 0.3, STELE_HW = 0.5, STELE_T = 0.2, STELE_H = 1.35, SHOULDER = 0.28, STELE_Z = 0.55;
inline void draw(MeshBuilder& q) {  // :15
  const Rgb STONE = hex("#9a9a94");
  auto y = [](double v) { return G + v; };
  block(q, -STEP1_HW, STEP1_HW, -STEP1_HD, STEP1_HD, y(0), y(STEP1_H), shade(STONE, 0.95));
  block(q, -STEP2_HW, STEP2_HW, -STEP2_HD, STEP2_HD, y(STEP1_H), y(STEP1_H + STEP2_H), STONE);
  const double y0 = STEP1_H + STEP2_H;
  const double body = STELE_H - SHOULDER;
  block(q, -STELE_HW, STELE_HW, STELE_Z - STELE_T, STELE_Z + STELE_T, y(y0), y(y0 + body), shade(STONE, 1.04));
  for (int i = 0; i < 4; i++) {
    const double a = (i + 0.5) / 4;
    const double hw = STELE_HW * std::sqrt(1 - a * a * 0.85);
    block(q, -hw, hw, STELE_Z - STELE_T, STELE_Z + STELE_T, y(y0 + body + (SHOULDER * i) / 4), y(y0 + body + (SHOULDER * (i + 1)) / 4), shade(STONE, 1.04));
  }
  { PlaqueO p; p.x = 0; p.z = STELE_Z - STELE_T - 0.001; p.y0 = y(y0 + 0.35); p.w = 0.78; p.h = 0.75; p.panel = shade(STONE, 0.9); p.letters = shade(STONE, 0.55); p.lines = {0.4, 0.7, 0.9, 0.6, 0.8, 0.5}; plaque(q, p); }
}
}  // namespace
inline void monumentVictimesOperaComique(MeshBuilder& out, const Fit& fit) { using namespace monument_victimes_opera_comique_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
