// lmT12 b: paris/monuments/minor/ tombe-abbe-delille, -cenotaphe-baudelaire, -dantan, -dragon, -la-fontaine-moliere, -legru-lhenoret.
#pragma once
#include "paris_lmt4_kit.hpp"

namespace geo {

// ---- tombe-abbe-delille.ts
namespace tombe_abbe_delille_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.83, HZ = 1.5;
constexpr double KERB_H = 0.42, KERB_T = 0.18, TOMB_HW = 1.2, TOMB_HD = 0.72, TOMB_H = 1.45, TOMB_Z = 0.25, CORNICE_H = 0.14, CORNICE_OUT = 0.09, GABLE_H = 0.4;
constexpr double RAIL_H = 0.95, POST = 0.045, BAR_STEP = 0.16;
inline void railX(MeshBuilder& q, double x0, double x1, double z, double y0) {  // tombe-abbe-delille.ts:27
  const Rgb IRON = hex("#22252a");
  const double n = jsMax(1, jsRound((x1 - x0) / BAR_STEP));
  for (int i = 0; i <= n; i++) { const double x = x0 + ((x1 - x0) * i) / n; block(q, x - POST / 2, x + POST / 2, z - POST / 2, z + POST / 2, y0, y0 + RAIL_H, IRON); }
  block(q, x0, x1, z - POST / 2, z + POST / 2, y0 + RAIL_H - 0.06, y0 + RAIL_H - 0.02, IRON);
  block(q, x0, x1, z - POST / 2, z + POST / 2, y0 + 0.1, y0 + 0.14, IRON);
}
inline void railZ(MeshBuilder& q, double z0, double z1, double x, double y0) {  // :33
  const Rgb IRON = hex("#22252a");
  const double n = jsMax(1, jsRound((z1 - z0) / BAR_STEP));
  for (int i = 0; i <= n; i++) { const double z = z0 + ((z1 - z0) * i) / n; block(q, x - POST / 2, x + POST / 2, z - POST / 2, z + POST / 2, y0, y0 + RAIL_H, IRON); }
  block(q, x - POST / 2, x + POST / 2, z0, z1, y0 + RAIL_H - 0.06, y0 + RAIL_H - 0.02, IRON);
  block(q, x - POST / 2, x + POST / 2, z0, z1, y0 + 0.1, y0 + 0.14, IRON);
}
inline void draw(MeshBuilder& q) {  // :40
  const Rgb STONE = hex("#c9c3b2"), KERB = hex("#a9a396"), PANEL = hex("#e6e2d6");
  const double y0 = G;
  block(q, -HX, HX, -HZ, -HZ + KERB_T, y0, y0 + KERB_H, KERB);
  block(q, -HX, HX, HZ - KERB_T, HZ, y0, y0 + KERB_H, KERB);
  block(q, -HX, -HX + KERB_T, -HZ, HZ, y0, y0 + KERB_H, KERB);
  block(q, HX - KERB_T, HX, -HZ, HZ, y0, y0 + KERB_H, KERB);
  block(q, -HX + KERB_T, HX - KERB_T, -HZ + KERB_T, HZ - KERB_T, y0, y0 + KERB_H * 0.8, shade(KERB, 0.8));
  const double ry = y0 + KERB_H;
  railX(q, -HX + KERB_T / 2, HX - KERB_T / 2, -HZ + KERB_T / 2, ry);
  railX(q, -HX + KERB_T / 2, HX - KERB_T / 2, HZ - KERB_T / 2, ry);
  railZ(q, -HZ + KERB_T / 2, HZ - KERB_T / 2, -HX + KERB_T / 2, ry);
  railZ(q, -HZ + KERB_T / 2, HZ - KERB_T / 2, HX - KERB_T / 2, ry);
  const double by = y0 + KERB_H * 0.8;
  const double z0 = TOMB_Z - TOMB_HD, z1 = TOMB_Z + TOMB_HD;
  block(q, -TOMB_HW - 0.06, TOMB_HW + 0.06, z0 - 0.06, z1 + 0.06, by, by + 0.18, shade(STONE, 0.9));
  block(q, -TOMB_HW, TOMB_HW, z0, z1, by + 0.18, by + TOMB_H, STONE);
  block(q, -0.7, 0.7, z0 - 0.015, z0, by + 0.45, by + TOMB_H - 0.3, PANEL);
  const double cy = by + TOMB_H;
  block(q, -TOMB_HW - CORNICE_OUT, TOMB_HW + CORNICE_OUT, z0 - CORNICE_OUT, z1 + CORNICE_OUT, cy, cy + CORNICE_H, shade(STONE, 1.06));
  roof(q, -TOMB_HW - CORNICE_OUT, TOMB_HW + CORNICE_OUT, z0 - CORNICE_OUT, z1 + CORNICE_OUT, cy + CORNICE_H, GABLE_H, 0, TOMB_HD + CORNICE_OUT, shade(STONE, 0.95));
}
}  // namespace
inline void tombeAbbeDelille(MeshBuilder& out, const Fit& fit) { using namespace tombe_abbe_delille_ts; fitted(out, fit, HX, HZ, draw); }

// ---- tombe-cenotaphe-baudelaire.ts
namespace tombe_cenotaphe_baudelaire_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.0, HZ = 1.4;
constexpr double SLAB_HW = 0.78, SLAB_Z0 = -1.2, SLAB_Z1 = 0.8, SLAB_H = 0.62, SLAB_LIP = 0.1, SLOPE = 0.12;
constexpr double STELE_HW = 0.66, STELE_Z0 = 0.8, STELE_Z1 = 1.25, STELE_TOP = 4.0, FOOT_H = 0.42, FOOT_OUT = 0.08, CAP_H = 0.12, CAP_OUT = 0.05;
inline void draw(MeshBuilder& q) {  // tombe-cenotaphe-baudelaire.ts:33
  const Rgb STONE = hex("#cfc9ba"), SLAB = hex("#a9a595"), MOSS = hex("#7f8466"), LETTER = hex("#4d4a42");
  auto y = [](double v) { return G + v; };
  block(q, -SLAB_HW - SLAB_LIP, SLAB_HW + SLAB_LIP, SLAB_Z0 - SLAB_LIP, SLAB_Z1, y(0), y(0.12), shade(SLAB, 0.85));
  block(q, -SLAB_HW, SLAB_HW, SLAB_Z0, SLAB_Z1, y(0.12), y(SLAB_H - SLOPE), SLAB);
  const int steps = 6;
  for (int i = 0; i < steps; i++) {
    const double z0 = SLAB_Z1 - ((i + 1) * (SLAB_Z1 - SLAB_Z0)) / steps, z1 = SLAB_Z1 - (i * (SLAB_Z1 - SLAB_Z0)) / steps;
    block(q, -SLAB_HW, SLAB_HW, z0, z1, y(SLAB_H - SLOPE), y(SLAB_H - SLOPE + (SLOPE * (steps - 1 - i)) / (steps - 1) + 0.001), i < 2 ? MOSS : SLAB);
  }
  { PlaqueO p; p.x = 0; p.z = SLAB_Z0; p.y0 = 0.22; p.w = 1.12; p.h = 0.2; p.panel = shade(SLAB, 0.93); p.letters = LETTER; p.lines = {0.92}; plaque(q, p); }
  block(q, -STELE_HW - FOOT_OUT, STELE_HW + FOOT_OUT, STELE_Z0 - FOOT_OUT, STELE_Z1 + FOOT_OUT, y(SLAB_H - SLOPE), y(SLAB_H - SLOPE + FOOT_H), shade(STONE, 0.94));
  block(q, -STELE_HW, STELE_HW, STELE_Z0, STELE_Z1, y(SLAB_H - SLOPE + FOOT_H), y(STELE_TOP), STONE);
  block(q, -STELE_HW - CAP_OUT, STELE_HW + CAP_OUT, STELE_Z0 - CAP_OUT, STELE_Z1 + CAP_OUT, y(STELE_TOP), y(STELE_TOP + CAP_H), shade(STONE, 1.04));
}
}  // namespace
inline void tombeCenotapheBaudelaire(MeshBuilder& out, const Fit& fit) { using namespace tombe_cenotaphe_baudelaire_ts; fitted(out, fit, HX, HZ, draw); }

// ---- tombe-dantan.ts
namespace tombe_dantan_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.3, HZ = 0.9;
constexpr double SLAB_HW = 1.2, SLAB_HD = 0.8, SLAB_H = 0.22, PLINTH_HW = 1.05, PLINTH_HD = 0.65, PLINTH_H = 0.55, LEDGE_HW = 1.1, LEDGE_HD = 0.7, LEDGE_H = 0.7;
constexpr double STELE_HW = 0.9, STELE_HD = 0.38, STELE_H = 1.55, FRAME = 0.1, MED_R = 0.2, MED_DX = 0.33, PED_HW = 0.2, PED_HD = 0.26, PED_H = 0.12;
constexpr double CORN_HW = 1.0, CORN_HD = 0.46, CORN_H = 0.3, FRIEZE_HW = 0.72, FRIEZE_H = 0.3, ATT_HW = 0.62, ATT_HD = 0.3, ATT_H = 0.45, TOP_H = 0.2, CORNER_FIG = 0.5;
constexpr double MOURNER_X = 0.78;
constexpr double MOURNER_Z = -STELE_HD - 0.08;
inline void disc12(MeshBuilder& q, double cx, double cy, double zc, double r, const Rgb& c, int n = 14) {  // tombe-dantan.ts:44
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2;
    q.quad({{{cx, cy, zc}, {cx + jsCos(a0) * r, cy + jsSin(a0) * r, zc}, {cx + jsCos(a1) * r, cy + jsSin(a1) * r, zc}, {cx, cy, zc}}}, {0, 0, -1}, UVQ, c, 0);
  }
}
inline void draw(MeshBuilder& q) {  // :52
  const Rgb GREY = hex("#9d9a92"), GREY_D = hex("#85827a"), RED = hex("#5e4033"), OCHRE = hex("#cfc190"), GREEN = hex("#8a9c7a"), RING = hex("#2c3a2e"), CREAM = hex("#d8d3c4");
  auto y = [](double v) { return G + v; };
  double h = 0;
  block(q, -SLAB_HW, SLAB_HW, -SLAB_HD, SLAB_HD, y(0), y(SLAB_H), GREY_D); h += SLAB_H;
  block(q, -PLINTH_HW, PLINTH_HW, -PLINTH_HD, PLINTH_HD, y(h), y(h + PLINTH_H), GREY);
  { PlaqueO p; p.x = 0; p.z = -PLINTH_HD; p.y0 = y(h + 0.12); p.w = PLINTH_HW * 1.4; p.h = PLINTH_H - 0.24; p.panel = shade(GREY, 0.93); p.letters = shade(GREY, 0.7); p.lines = {0.55}; plaque(q, p); }
  for (double sx : {-1.0, 1.0}) block(q, sx * (PLINTH_HW - 0.15) - 0.07, sx * (PLINTH_HW - 0.15) + 0.07, -PLINTH_HD - 0.03, -PLINTH_HD, y(h + 0.08), y(h + PLINTH_H - 0.08), shade(GREY, 1.05));
  h += PLINTH_H;
  block(q, -LEDGE_HW, LEDGE_HW, -LEDGE_HD, LEDGE_HD, y(h), y(h + 0.12), shade(RED, 1.1));
  block(q, -LEDGE_HW + 0.06, LEDGE_HW - 0.06, -LEDGE_HD + 0.05, LEDGE_HD - 0.05, y(h + 0.12), y(h + LEDGE_H - 0.14), RED);
  block(q, -LEDGE_HW, LEDGE_HW, -LEDGE_HD, LEDGE_HD, y(h + LEDGE_H - 0.14), y(h + LEDGE_H), shade(RED, 1.15));
  disc12(q, 0, y(h + 0.36), -LEDGE_HD + 0.0, 0.1, shade(CREAM, 0.9));
  h += LEDGE_H;
  block(q, -STELE_HW, STELE_HW, -STELE_HD, STELE_HD, y(h), y(h + STELE_H), OCHRE);
  const double zf = -STELE_HD;
  const double fx0 = -STELE_HW + 0.35, fx1 = STELE_HW - 0.35;
  block(q, fx0, fx1, zf - 0.02, zf, y(h + 0.1), y(h + STELE_H - 0.12), GREEN);
  block(q, fx0 + FRAME * 0.5, fx1 - FRAME * 0.5, zf - 0.03, zf - 0.02, y(h + 0.1 + FRAME * 0.5), y(h + STELE_H - 0.12 - FRAME * 0.5), shade(OCHRE, 1.02));
  { PlaqueO p; p.x = 0; p.z = zf - 0.03; p.y0 = y(h + 0.5); p.w = 0.5; p.h = STELE_H - 1.0; p.panel = shade(OCHRE, 0.97); p.letters = shade(OCHRE, 0.7); p.lines = {0.8, 0.7, 0.8, 0.6, 0.75, 0.7}; plaque(q, p); }
  for (double my : {h + 0.28, h + STELE_H - 0.3}) for (double sx : {-1.0, 1.0}) {
    disc12(q, sx * MED_DX, y(my), zf - 0.035, MED_R, RING, 16);
    disc12(q, sx * MED_DX, y(my), zf - 0.045, MED_R * 0.82, CREAM, 16);
    block(q, sx * MED_DX - 0.045, sx * MED_DX + 0.045, zf - 0.06, zf - 0.045, y(my - 0.09), y(my + 0.09), shade(CREAM, 0.82));
  }
  for (double sx : {-1.0, 1.0}) block(q, sx * MOURNER_X - PED_HW, sx * MOURNER_X + PED_HW, MOURNER_Z - PED_HD + 0.0, MOURNER_Z + PED_HD, y(h), y(h + PED_H), shade(OCHRE, 0.9));
  h += STELE_H;
  block(q, -CORN_HW, CORN_HW, -CORN_HD, CORN_HD, y(h), y(h + CORN_H), shade(OCHRE, 1.04)); h += CORN_H;
  const double hCorn = h;
  block(q, -FRIEZE_HW, FRIEZE_HW, -STELE_HD + 0.02, STELE_HD, y(h), y(h + FRIEZE_H), OCHRE);
  for (int i = 0; i < 7; i++) {
    const double x = -FRIEZE_HW + 0.18 + i * ((2 * FRIEZE_HW - 0.36) / 6);
    block(q, x - 0.06, x + 0.06, -STELE_HD, -STELE_HD + 0.0 - 0.025, y(h + 0.07), y(h + FRIEZE_H - 0.07), shade(OCHRE, 0.78));
  }
  h += FRIEZE_H;
  block(q, -CORN_HW + 0.05, CORN_HW - 0.05, -CORN_HD + 0.04, CORN_HD - 0.04, y(h), y(h + 0.14), shade(OCHRE, 1.06)); h += 0.14;
  block(q, -ATT_HW, ATT_HW, -ATT_HD, ATT_HD, y(h), y(h + ATT_H), OCHRE);
  block(q, -0.3, 0.3, -ATT_HD - 0.05, -ATT_HD, y(h + 0.08), y(h + ATT_H - 0.1), shade(CREAM, 0.95));
  block(q, -0.14, 0.14, -ATT_HD - 0.09, -ATT_HD - 0.05, y(h + 0.14), y(h + ATT_H - 0.18), shade(CREAM, 0.8));
  h += ATT_H;
  block(q, -ATT_HW - 0.06, ATT_HW + 0.06, -ATT_HD - 0.05, ATT_HD + 0.05, y(h), y(h + TOP_H), shade(OCHRE, 1.05));
  for (double sx : {-1.0, 1.0}) {
    const double cx = sx * (CORN_HW - 0.1);
    block(q, cx - 0.1, cx + 0.1, -0.16, 0.16, y(hCorn), y(hCorn + CORNER_FIG), CREAM);
  }
}
}  // namespace
inline void tombeDantan(MeshBuilder& out, const Fit& fit) { using namespace tombe_dantan_ts; fitted(out, fit, HX, HZ, draw); }

// ---- tombe-dragon.ts
namespace tombe_dragon_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.0, HZ = 0.8;
constexpr double BASE_HW = 0.42, BASE_HD = 0.27, BASE_H = 0.2, ST_HW = 0.31, ST_HD = 0.075, ST_H = 1.5;
constexpr int ARCH_STRIPS = 14;
constexpr double REL = 0.03, MEDAL_R = 0.215, MEDAL_Y = 1.24;
inline void draw(MeshBuilder& q) {  // tombe-dragon.ts:28
  const Rgb STONE = hex("#d4cfc2");
  const Rgb DEEP = shade(STONE, 0.8);
  const double y0 = G + BASE_H;
  block(q, -BASE_HW, BASE_HW, -BASE_HD, BASE_HD, G, y0, shade(STONE, 0.86));
  const double rise = ST_H - ST_HW;
  block(q, -ST_HW, ST_HW, -ST_HD, ST_HD, y0, y0 + rise, STONE);
  for (int i = 0; i < ARCH_STRIPS; i++) {
    const double a0 = (double(i) / ARCH_STRIPS) * (PI / 2), a1 = (double(i + 1) / ARCH_STRIPS) * (PI / 2);
    const double w = ST_HW * jsCos(a1);
    block(q, -w, w, -ST_HD, ST_HD, y0 + rise + ST_HW * jsSin(a0), y0 + rise + ST_HW * jsSin(a1), STONE);
  }
  const double zf = -ST_HD - 0.001;
  const double my = y0 + MEDAL_Y;
  block(q, -MEDAL_R * 0.9, MEDAL_R * 0.9, zf - 0.004, zf, my - MEDAL_R * 0.9, my + MEDAL_R * 0.9, DEEP);
  hoop(q, {0, my, zf - REL / 2}, {0, 0, 1}, MEDAL_R, 0.035, shade(STONE, 0.93), 20);
  block(q, -0.07, 0.07, zf - REL, zf, my - MEDAL_R - 0.03, my - MEDAL_R + 0.03, shade(STONE, 0.95));
  block(q, -0.1, 0.1, zf - REL, zf, my - 0.15, my - 0.04, shade(STONE, 0.97));
  block(q, -0.055, 0.055, zf - REL * 1.4, zf, my - 0.04, my + 0.07, shade(STONE, 1.02));
  block(q, -0.065, 0.065, zf - REL * 1.4, zf, my + 0.07, my + 0.16, shade(STONE, 0.9));
  const double cy = y0 + 0.2;
  block(q, -0.25, -0.2, zf - REL, zf, cy, cy + 0.85, shade(STONE, 0.96));
  block(q, -0.27, -0.18, zf - REL, zf, cy + 0.85, cy + 0.9, shade(STONE, 0.94));
  block(q, 0.19, 0.24, zf - REL, zf, cy, cy + 0.9, shade(STONE, 0.96));
  block(q, -0.12, 0.1, zf - REL, zf, y0 + 0.12, y0 + 0.2, shade(STONE, 0.95));
  block(q, -0.06, 0.06, zf - REL * 1.4, zf, y0 + 0.2, y0 + 0.3, shade(STONE, 0.98));
  auto rows = [&](double zz, double sg, double ya, double h, double w, const std::vector<double>& fr) {
    const double st = h / fr.size();
    for (size_t k = 0; k < fr.size(); k++) {
      const double f = fr[k];
      const double yc = ya + h - st * (k + 0.5), lw = w * f;
      block(q, -lw / 2, lw / 2, sg < 0 ? zz - 0.006 : zz, sg < 0 ? zz : zz + 0.006, yc - st * 0.25, yc + st * 0.25, DEEP);
    }
  };
  rows(zf, -1, y0 + 0.4, 0.5, 0.4, {0.5, 0.9, 0.8, 0.9, 0.7, 0.9, 0.8, 0.6});
  rows(ST_HD + 0.001, 1, y0 + 0.15, 1.05, 0.5, {0.7, 0.9, 0.9, 0.8, 0.9, 0.9, 0.8, 0.9, 0.9, 0.8, 0.9, 0.7});
}
}  // namespace
inline void tombeDragon(MeshBuilder& out, const Fit& fit) { using namespace tombe_dragon_ts; fitted(out, fit, HX, HZ, draw); }

// ---- tombe-la-fontaine-moliere.ts
namespace tombe_la_fontaine_moliere_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.4, HZ = 1.9;
constexpr double GAP_X = 1.75, PL_W = 0.62, PL_L = 1.1, PL_H = 0.32, PL2_W = 0.5, PL2_L = 0.98, PL2_H = 0.38;
constexpr double TUB_L = 0.95, TUB_W0 = 0.36, TUB_W1 = 0.52, TUB_H = 0.62, LID = 0.12, LID_OUT = 0.07, PLQ_W = 0.32, PLQ_H = 0.42, PLQ_OUT = 0.1, RAIL_H = 0.7, RAIL_PITCH = 0.14;
inline void sarcophagus(MeshBuilder& q, double cx) {  // tombe-la-fontaine-moliere.ts:33
  const Rgb STONE = hex("#cfc8b4"), STONE_D = hex("#aaa28c"), LIP = hex("#8e8a78"), BRONZE = hex("#2c2a27");
  auto y = [](double v) { return G + v; };
  block(q, cx - PL_W, cx + PL_W, -PL_L, PL_L, y(0), y(PL_H), shade(STONE, 0.93));
  block(q, cx - PL2_W, cx + PL2_W, -PL2_L, PL2_L, y(PL_H), y(PL_H + PL2_H), STONE);
  const double y0 = PL_H + PL2_H;
  const int N = 6;
  for (int i = 0; i < N; i++) {
    const double t0 = double(i) / N, t1 = double(i + 1) / N;
    const double w = TUB_W0 + (TUB_W1 - TUB_W0) * std::pow(t1, 1.6);
    const double l = TUB_L - 0.12 * (1 - t1);
    block(q, cx - w, cx + w, -l, l, y(y0 + t0 * TUB_H), y(y0 + t1 * TUB_H + 0.004), i % 2 ? STONE : shade(STONE, 0.97));
  }
  const double yt = y0 + TUB_H;
  block(q, cx - TUB_W1 - LID_OUT, cx + TUB_W1 + LID_OUT, -TUB_L - LID_OUT, TUB_L + LID_OUT, y(yt), y(yt + LID), LIP);
  for (double s : {-1.0, 1.0}) {
    const double wx = TUB_W0 + (TUB_W1 - TUB_W0) * 0.25 + 0.01;
    block(q, s < 0 ? cx - wx - 0.02 : cx + wx - 0.01, s < 0 ? cx - wx + 0.01 : cx + wx + 0.02, -0.6, 0.6, y(y0 + 0.08), y(y0 + 0.34), BRONZE);
    block(q, s < 0 ? cx - TUB_W1 - LID_OUT - 0.012 : cx + TUB_W1 + LID_OUT, s < 0 ? cx - TUB_W1 - LID_OUT : cx + TUB_W1 + LID_OUT + 0.012, -0.55, 0.55, y(yt + 0.03), y(yt + LID - 0.03), STONE_D);
  }
  const double zf = -(TUB_L - 0.12 * 0) - 0.02;
  block(q, cx - 0.2, cx + 0.2, zf - 0.14, zf + 0.04, y(yt - 0.24), y(yt - 0.06), STONE);
  block(q, cx - PLQ_W, cx + PLQ_W, zf - PLQ_OUT, zf, y(yt - 0.14), y(yt - 0.14 + PLQ_H), shade(STONE, 1.05));
  block(q, cx - PLQ_W + 0.05, cx + PLQ_W - 0.05, zf - PLQ_OUT - 0.008, zf - PLQ_OUT, y(yt - 0.1), y(yt - 0.14 + PLQ_H - 0.04), STONE_D);
}
inline void draw(MeshBuilder& q) {  // :63
  const Rgb IRON = hex("#1d1e20"), GROUND = hex("#8a8466");
  auto y = [](double v) { return G + v; };
  block(q, -HX, HX, -HZ, HZ, y(-0.02), y(0.03), GROUND);
  sarcophagus(q, -GAP_X);
  sarcophagus(q, GAP_X);
  const double zr = -HZ + 0.35;
  const double n = jsRound((2 * (HX - 0.4)) / RAIL_PITCH);
  for (int i = 0; i <= n; i++) { const double x = -HX + 0.4 + (i * 2 * (HX - 0.4)) / n; beam(q, {x, y(0), zr}, {x, y(RAIL_H), zr}, 0.01, IRON); }
  beam(q, {-HX + 0.4, y(RAIL_H), zr}, {HX - 0.4, y(RAIL_H), zr}, 0.016, IRON);
  beam(q, {-HX + 0.4, y(0.12), zr}, {HX - 0.4, y(0.12), zr}, 0.014, IRON);
}
}  // namespace
inline void tombeLaFontaineMoliere(MeshBuilder& out, const Fit& fit) { using namespace tombe_la_fontaine_moliere_ts; fitted(out, fit, HX, HZ, draw); }

// ---- tombe-legru-lhenoret.ts
namespace tombe_legru_lhenoret_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.65, HZ = 0.72;
constexpr double PLINTH_HW = 1.65, PLINTH_HD = 0.72, PLINTH_H = 0.26, PLINTH2_HW = 1.5, PLINTH2_HD = 0.62, PLINTH2_H = 0.12;
constexpr double DRUM_X = 0.98, DRUM_Z = 0.0, DRUM_R = 0.4, DRUM_H = 0.5, STELE_HW = 0.5, STELE_HD = 0.17, STELE_H = 1.9, SLAB_HW = 0.46, SLAB_HD = 0.36, SLAB_H = 0.28, CHAIN_R = 0.018;
inline void draw(MeshBuilder& q) {  // tombe-legru-lhenoret.ts:34
  const Rgb STONE = hex("#bdb8aa"), PLINTH = hex("#8f8c84"), BRONZE = hex("#4f6a5c");
  auto y = [](double v) { return G + v; };
  block(q, -PLINTH_HW, PLINTH_HW, -PLINTH_HD, PLINTH_HD, y(0), y(PLINTH_H), PLINTH);
  block(q, -PLINTH2_HW, PLINTH2_HW, -PLINTH2_HD, PLINTH2_HD, y(PLINTH_H), y(PLINTH_H + PLINTH2_H), shade(PLINTH, 1.06));
  const double y1 = PLINTH_H + PLINTH2_H;
  for (double s : {-1.0, 1.0}) {
    prism(q, s * DRUM_X, DRUM_Z, y(y1), y(y1 + DRUM_H), DRUM_R, 20, shade(STONE, 0.95));
    prism(q, s * DRUM_X, DRUM_Z, y(y1 + DRUM_H), y(y1 + DRUM_H + 0.05), DRUM_R + 0.03, 20, shade(STONE, 1.05));
  }
  const double sy = y1;
  block(q, -STELE_HW, STELE_HW, -STELE_HD, STELE_HD, y(sy), y(sy + STELE_H * 0.82), STONE);
  block(q, -STELE_HW - 0.06, STELE_HW + 0.06, -STELE_HD - 0.03, STELE_HD + 0.03, y(sy + STELE_H * 0.82), y(sy + STELE_H), shade(STONE, 1.04));
  for (double s : {-1.0, 1.0}) {
    prism(q, s * (STELE_HW - 0.02), -STELE_HD - 0.04, y(sy + STELE_H * 0.86), y(sy + STELE_H * 0.86 + 0.06), 0.13, 12, shade(STONE, 0.9));
  }
  block(q, -0.17, 0.17, -STELE_HD - 0.045, -STELE_HD, y(sy + STELE_H * 0.5), y(sy + STELE_H * 0.78), shade(STONE, 0.86));
  block(q, -0.3, 0.3, -STELE_HD - 0.02, -STELE_HD, y(sy + 0.05), y(sy + STELE_H * 0.3), shade(STONE, 0.8));
  block(q, -SLAB_HW, SLAB_HW, -PLINTH2_HD + 0.04, -PLINTH2_HD + 0.04 + SLAB_HD, y(sy), y(sy + SLAB_H * 0.6), shade(STONE, 0.92));
  block(q, -SLAB_HW + 0.04, SLAB_HW - 0.04, -PLINTH2_HD + 0.1, -PLINTH2_HD + SLAB_HD, y(sy + SLAB_H * 0.6), y(sy + SLAB_H), shade(STONE, 0.98));
  std::vector<V3> path;
  const int N = 14;
  const double cz = -DRUM_R - 0.05;
  for (int i = 0; i <= N; i++) {
    const double t = double(i) / N, x = -DRUM_X + 2 * DRUM_X * t;
    path.push_back({x, y(y1 + DRUM_H * 0.55 - 0.22 * jsSin(PI * t)), cz + 0.05 * jsSin(PI * t) * -1});
  }
  sweptTube(q, path, CHAIN_R * 1.6, 6, BRONZE);
}
}  // namespace
inline void tombeLegruLhenoret(MeshBuilder& out, const Fit& fit) { using namespace tombe_legru_lhenoret_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
