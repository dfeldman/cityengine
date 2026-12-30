// lmT12 c: paris/monuments/minor/ tombe-gaspard-monge, tombe-heloise-abelard.
#pragma once
#include "paris_lmt4_kit.hpp"

namespace geo {

// ---- tombe-gaspard-monge.ts
namespace tombe_gaspard_monge_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.75, HZ = 2.85;
constexpr double BX = 2.7, BZ = 2.8, DECK = 2.7, COPE_H = 0.17, COPE_OUT = 0.06, PIER = 0.55, PIER_TOP = 3.6, COURSE = 0.37;
constexpr double DOOR_W = 0.9, DOOR_H = 2.05, GRILLE_W = 0.48, GRILLE_H = 1.45, RAIL_H = 0.88, RAIL_PITCH = 1.55;
constexpr double AX = 1.05, AZ = 0.85, JAMB = 0.5, A_OPEN = 2.05, A_LINTEL = 0.6, PED_H = 0.95;
inline void discZ(MeshBuilder& q, double cx, double cy, double zc, double r, double s, const Rgb& c, int n = 14) {  // tombe-gaspard-monge.ts:42
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2;
    q.quad({{{cx, cy, zc}, {cx + jsCos(a0) * r, cy + jsSin(a0) * r, zc}, {cx + jsCos(a1) * r, cy + jsSin(a1) * r, zc}, {cx, cy, zc}}}, {0, 0, s}, UVQ, c, 0);
  }
}
inline void draw(MeshBuilder& q) {  // :50
  const Rgb RUBBLE = hex("#a39673"), RUBBLE_D = hex("#8d8062"), ASHLAR = hex("#bfb8a4"), PALE = hex("#cdc7b4"), DARK = hex("#8b8675"), VOID = hex("#1d1b1a"),
            IRON = hex("#1e1f21"), MARBLE = hex("#d9d6cc"), GROUND = hex("#7e7a5c");
  auto y = [](double v) { return G + v; };
  block(q, -HX, HX, -HZ, HZ, y(-0.02), y(0.03), GROUND);
  block(q, -BX, BX, -BZ, BZ, y(0), y(DECK - COPE_H), RUBBLE);
  for (int k = 1; k < 6; k++) {
    const double v = k * ((DECK - COPE_H) / 6);
    block(q, -BX + PIER - 0.01, BX - PIER + 0.01, -BZ - 0.012, BZ + 0.012, y(v), y(v + 0.035), RUBBLE_D);
    block(q, -BX - 0.012, BX + 0.012, -BZ + PIER - 0.01, BZ - PIER + 0.01, y(v + 0.1), y(v + 0.135), RUBBLE_D);
  }
  block(q, -BX - COPE_OUT, BX + COPE_OUT, -BZ - COPE_OUT, BZ + COPE_OUT, y(DECK - COPE_H), y(DECK), ASHLAR);
  const double n = jsRound((PIER_TOP - 0.12) / COURSE);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
    const double x0 = sx > 0 ? BX - PIER : -BX, z0 = sz > 0 ? BZ - PIER : -BZ;
    for (int k = 0; k < n; k++) {
      const double v0 = (k * (PIER_TOP - 0.12)) / n, v1 = ((k + 1) * (PIER_TOP - 0.12)) / n - 0.012;
      block(q, x0, x0 + PIER, z0, z0 + PIER, y(v0), y(v1), k % 2 ? ASHLAR : shade(ASHLAR, 0.95));
    }
    block(q, x0 - 0.05 * (sx < 0 ? 1 : 0), x0 + PIER + 0.05 * (sx > 0 ? 1 : 0), z0 - 0.05 * (sz < 0 ? 1 : 0), z0 + PIER + 0.05 * (sz > 0 ? 1 : 0), y(PIER_TOP - 0.12), y(PIER_TOP), PALE);
  }
  const double zf = -BZ;
  block(q, -DOOR_W, DOOR_W, zf - 0.07, zf, y(0), y(DOOR_H), PALE);
  block(q, -GRILLE_W - 0.1, GRILLE_W + 0.1, zf - 0.075, zf - 0.07, y(0), y(GRILLE_H + 0.1), shade(PALE, 0.9));
  block(q, -GRILLE_W, GRILLE_W, zf - 0.085, zf - 0.075, y(0), y(GRILLE_H), VOID);
  for (int i = 0; i <= 8; i++) { const double x = -GRILLE_W + (i * 2 * GRILLE_W) / 8; block(q, x - 0.012, x + 0.012, zf - 0.1, zf - 0.085, y(0), y(GRILLE_H), IRON); }
  for (int j = 0; j <= 8; j++) { const double v = (j * GRILLE_H) / 8; block(q, -GRILLE_W, GRILLE_W, zf - 0.1, zf - 0.085, y(v), y(v + 0.024), IRON); }
  block(q, -GRILLE_W - 0.1, GRILLE_W + 0.1, zf - 0.08, zf - 0.07, y(GRILLE_H + 0.18), y(DOOR_H - 0.1), shade(PALE, 0.93));
  const double ry = DECK, rt = DECK + RAIL_H;
  auto rail = [&](const std::array<double, 2>& a, const std::array<double, 2>& b) {
    const double len = jsHypot({b[0] - a[0], b[1] - a[1]}), m = jsMax(1, jsRound(len / RAIL_PITCH));
    for (int i = 0; i <= m; i++) {
      const double px = a[0] + ((b[0] - a[0]) * i) / m, pz = a[1] + ((b[1] - a[1]) * i) / m;
      beam(q, {px, y(ry), pz}, {px, y(rt), pz}, 0.022, IRON);
      if (i < m) {
        const double qx = a[0] + ((b[0] - a[0]) * (i + 1)) / m, qz = a[1] + ((b[1] - a[1]) * (i + 1)) / m;
        beam(q, {px, y(ry + 0.08), pz}, {qx, y(rt - 0.08), qz}, 0.012, IRON);
        beam(q, {px, y(rt - 0.08), pz}, {qx, y(ry + 0.08), qz}, 0.012, IRON);
      }
    }
    beam(q, {a[0], y(rt), a[1]}, {b[0], y(rt), b[1]}, 0.026, IRON);
    beam(q, {a[0], y(ry + 0.08), a[1]}, {b[0], y(ry + 0.08), b[1]}, 0.02, IRON);
  };
  const double ex = BX - PIER, ez = BZ - PIER, ei = 0.12;
  rail({-ex, -BZ + ei}, {ex, -BZ + ei});
  rail({-ex, BZ - ei}, {ex, BZ - ei});
  rail({-BX + ei, -ez}, {-BX + ei, ez});
  rail({BX - ei, -ez}, {BX - ei, ez});
  const double ty = DECK;
  block(q, -AX - 0.06, AX + 0.06, -AZ - 0.06, AZ + 0.06, y(ty), y(ty + 0.12), DARK);
  for (double sx : {-1.0, 1.0}) {
    const double x0 = sx < 0 ? -AX : AX - JAMB, x1 = x0 + JAMB;
    for (int k = 0; k < 5; k++) {
      const double v0 = 0.12 + (k * (A_OPEN - 0.12)) / 5, v1 = 0.12 + ((k + 1) * (A_OPEN - 0.12)) / 5 - 0.012;
      block(q, x0, x1, -AZ, AZ, y(ty + v0), y(ty + v1), k % 2 ? ASHLAR : shade(ASHLAR, 0.93));
    }
    discZ(q, sx * (AX - JAMB / 2), y(ty + 1.0), -AZ - 0.012, 0.12, -1, DARK, 10);
  }
  const double lt = ty + A_OPEN;
  block(q, -AX, AX, -AZ, AZ, y(lt), y(lt + 0.3), ASHLAR);
  block(q, -AX + 0.1, AX - 0.1, -AZ - 0.02, -AZ, y(lt + 0.06), y(lt + 0.22), shade(ASHLAR, 0.82));
  block(q, -AX + 0.1, AX - 0.1, AZ, AZ + 0.02, y(lt + 0.06), y(lt + 0.22), shade(ASHLAR, 0.82));
  block(q, -AX - 0.08, AX + 0.08, -AZ - 0.08, AZ + 0.08, y(lt + 0.3), y(lt + 0.42), PALE);
  block(q, -AX - 0.16, AX + 0.16, -AZ - 0.16, AZ + 0.16, y(lt + 0.42), y(lt + 0.52), PALE);
  block(q, -AX - 0.2, AX + 0.2, -AZ - 0.2, AZ + 0.2, y(lt + 0.52), y(lt + A_LINTEL), shade(PALE, 1.03));
  for (double s : {-1.0, 1.0}) {
    const double zz = s * (AZ + 0.085);
    discZ(q, 0, y(lt + 0.36), zz + s * 0.004, 0.09, s, DARK, 12);
    for (double sx : {-1.0, 1.0}) for (int i = 0; i < 3; i++) {
      block(q, sx * (0.12 + i * 0.1) - 0.045, sx * (0.12 + i * 0.1) + 0.045, s < 0 ? zz - 0.012 : zz, s < 0 ? zz : zz + 0.012, y(lt + 0.33 - i * 0.012), y(lt + 0.4 - i * 0.02), DARK);
    }
  }
  block(q, -AX + JAMB, AX - JAMB, -AZ + 0.02, AZ - 0.02, y(lt - 0.02), y(lt), VOID);
  block(q, -0.26, 0.26, -0.26, 0.26, y(ty + 0.12), y(ty + 0.24), MARBLE);
  block(q, -0.2, 0.2, -0.2, 0.2, y(ty + 0.24), y(ty + PED_H - 0.06), MARBLE);
  block(q, -0.24, 0.24, -0.24, 0.24, y(ty + PED_H - 0.06), y(ty + PED_H), MARBLE);
}
}  // namespace
inline void tombeGaspardMonge(MeshBuilder& out, const Fit& fit) { using namespace tombe_gaspard_monge_ts; fitted(out, fit, HX, HZ, draw); }

// ---- tombe-heloise-abelard.ts
namespace tombe_heloise_abelard_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.7, HZ = 2.95;
constexpr double BW = 1.55, BD = 1.95, PIER = 0.32, PIER_UP = 3.25, SPRING = 2.45;
constexpr int N_FRONT = 3, N_SIDE = 4;
constexpr double COL_R = 0.085, COL_BASE = 0.3, ENT_H = 0.28, ENT_OUT = 0.12, GABLE_H = 1.85, CHEST_HW = 0.5, CHEST_HD = 1.05, CHEST_H = 0.85, FENCE_H = 1.35, BAR_PITCH = 0.17, KERB_H = 0.2;
inline void discZ(MeshBuilder& q, double cx, double cy, double zc, double r, double s, const Rgb& c, int n = 14) {  // tombe-heloise-abelard.ts:38
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2;
    q.quad({{{cx, cy, zc}, {cx + jsCos(a0) * r, cy + jsSin(a0) * r, zc}, {cx + jsCos(a1) * r, cy + jsSin(a1) * r, zc}, {cx, cy, zc}}}, {0, 0, s}, UVQ, c, 0);
  }
}
inline void arcade(const std::function<void(double, double, double, double)>& put, double a, double b, int n, double spring, double top, int slices = 7) {  // :46
  const double w = (b - a) / n;
  const double rise = w * 0.866;
  for (int i = 0; i < n; i++) {
    const double xa = a + i * w, xb = xa + w;
    const double dy = rise / slices;
    for (int k = 0; k < slices; k++) {
      const double ym = (k + 0.5) * dy;
      const double s = std::sqrt(jsMax(0.0, w * w - ym * ym));
      const double left = xb - s, right = xa + s;
      const double y0 = spring + k * dy, y1 = y0 + dy;
      if (left - xa > 0.005) put(xa, left, y0, y1);
      if (xb - right > 0.005) put(right, xb, y0, y1);
    }
    put(xa, xb, spring + rise, top);
  }
}
inline void pinnacle(MeshBuilder& q, double x, double z, double y0, double h, double r) {  // :64
  const Rgb STONE = hex("#bdb6a2"), PALE = hex("#cbc4b0");
  prism(q, x, z, y0, y0 + h * 0.55, r, 4, STONE, 0, r, true, PI / 4);
  prism(q, x, z, y0 + h * 0.55, y0 + h * 0.62, r * 1.25, 4, PALE, 0, r * 1.25, true, PI / 4);
  prism(q, x, z, y0 + h * 0.62, y0 + h, r * 1.1, 4, STONE, 0, 0, true, PI / 4);
}
inline void draw(MeshBuilder& q) {  // :70
  const Rgb STONE = hex("#bdb6a2"), PALE = hex("#cbc4b0"), DARK = hex("#8b8675"), SLATE = hex("#55585e"), VOID = hex("#23211f"), IRON = hex("#1b1c1e"), GROUND = hex("#8a8466");
  auto y = [](double v) { return G + v; };
  block(q, -HX, HX, -HZ, HZ, y(-0.02), y(0.03), GROUND);
  block(q, -HX, HX, -HZ, -HZ + 0.18, y(0), y(KERB_H), DARK);
  block(q, -HX, HX, HZ - 0.18, HZ, y(0), y(KERB_H), DARK);
  block(q, -HX, -HX + 0.18, -HZ, HZ, y(0), y(KERB_H), DARK);
  block(q, HX - 0.18, HX, -HZ, HZ, y(0), y(KERB_H), DARK);
  auto bar = [&](double x, double z) { block(q, x - 0.012, x + 0.012, z - 0.012, z + 0.012, y(KERB_H), y(FENCE_H), IRON); };
  const double fx = HX - 0.09, fz = HZ - 0.09;
  for (double x = -fx; x <= fx + 0.01; x += BAR_PITCH) { bar(x, -fz); bar(x, fz); }
  for (double z = -fz + BAR_PITCH; z < fz; z += BAR_PITCH) { bar(-fx, z); bar(fx, z); }
  block(q, -fx, fx, -fz - 0.02, -fz + 0.02, y(FENCE_H - 0.25), y(FENCE_H - 0.2), IRON);
  block(q, -fx, fx, fz - 0.02, fz + 0.02, y(FENCE_H - 0.25), y(FENCE_H - 0.2), IRON);
  block(q, -fx - 0.02, -fx + 0.02, -fz, fz, y(FENCE_H - 0.25), y(FENCE_H - 0.2), IRON);
  block(q, fx - 0.02, fx + 0.02, -fz, fz, y(FENCE_H - 0.25), y(FENCE_H - 0.2), IRON);
  block(q, -fx, fx, -fz - 0.025, -fz + 0.025, y(FENCE_H - 0.03), y(FENCE_H), IRON);
  block(q, -fx, fx, fz - 0.025, fz + 0.025, y(FENCE_H - 0.03), y(FENCE_H), IRON);
  block(q, -fx - 0.025, -fx + 0.025, -fz, fz, y(FENCE_H - 0.03), y(FENCE_H), IRON);
  block(q, fx - 0.025, fx + 0.025, -fz, fz, y(FENCE_H - 0.03), y(FENCE_H), IRON);
  block(q, -BW - 0.5, BW + 0.5, -BD - 0.5, BD + 0.5, y(0.03), y(0.17), DARK);
  block(q, -BW - 0.25, BW + 0.25, -BD - 0.25, BD + 0.25, y(0.17), y(COL_BASE), shade(DARK, 1.05));
  const double pe = PIER;
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
    const double x0 = sx > 0 ? BW - pe : -BW, z0 = sz > 0 ? BD - pe : -BD;
    block(q, x0, x0 + pe, z0, z0 + pe, y(COL_BASE), y(PIER_UP), STONE);
    block(q, x0 - 0.04 * (sx > 0 ? 0 : 1), x0 + pe + 0.04 * (sx > 0 ? 1 : 0), z0 - 0.04 * (sz > 0 ? 0 : 1), z0 + pe + 0.04 * (sz > 0 ? 1 : 0), y(COL_BASE), y(COL_BASE + 0.35), DARK);
  }
  const double T = 0.28;
  for (double s : {-1.0, 1.0}) {
    const double z0 = s < 0 ? -BD : BD - T, z1 = s < 0 ? -BD + T : BD;
    arcade([&](double u0, double u1, double y0, double y1) { block(q, u0, u1, z0, z1, y(y0), y(y1), STONE); }, -BW + pe, BW - pe, N_FRONT, SPRING, PIER_UP);
  }
  for (double s : {-1.0, 1.0}) {
    const double x0 = s < 0 ? -BW : BW - T, x1 = s < 0 ? -BW + T : BW;
    arcade([&](double u0, double u1, double y0, double y1) { block(q, x0, x1, u0, u1, y(y0), y(y1), STONE); }, -BD + pe, BD - pe, N_SIDE, SPRING, PIER_UP);
  }
  auto col = [&](double x, double z) {
    block(q, x - 0.13, x + 0.13, z - 0.13, z + 0.13, y(COL_BASE), y(COL_BASE + 0.18), DARK);
    prism(q, x, z, y(COL_BASE + 0.18), y(SPRING - 0.15), COL_R, 8, PALE);
    block(q, x - 0.15, x + 0.15, z - 0.15, z + 0.15, y(SPRING - 0.15), y(SPRING), PALE);
  };
  for (double sz : {-1.0, 1.0}) for (int i = 1; i < N_FRONT; i++) col(-BW + pe + (i * (2 * BW - 2 * pe)) / N_FRONT, sz * (BD - T / 2));
  for (double sx : {-1.0, 1.0}) for (int i = 1; i < N_SIDE; i++) col(sx * (BW - T / 2), -BD + pe + (i * (2 * BD - 2 * pe)) / N_SIDE);
  block(q, -BW + T, BW - T, -BD + T, BD - T, y(PIER_UP), y(PIER_UP + ENT_H), VOID);
  block(q, -BW - ENT_OUT, BW + ENT_OUT, -BD - ENT_OUT, BD + ENT_OUT, y(PIER_UP), y(PIER_UP + ENT_H), PALE);
  for (int i = 0; i < 12; i++) {
    const double x = -BW + 0.1 + (i * (2 * BW - 0.2)) / 11;
    block(q, x - 0.05, x + 0.05, -BD - ENT_OUT - 0.03, -BD - ENT_OUT, y(PIER_UP - 0.1), y(PIER_UP), DARK);
    block(q, x - 0.05, x + 0.05, BD + ENT_OUT, BD + ENT_OUT + 0.03, y(PIER_UP - 0.1), y(PIER_UP), DARK);
  }
  const double yb = PIER_UP + ENT_H;
  const double rx = BW + ENT_OUT, rz = BD + ENT_OUT;
  const double apex = yb + GABLE_H;
  for (double sx : {-1.0, 1.0}) {
    q.quad({{{sx * rx, y(yb), -rz}, {sx * rx, y(yb), rz}, {0, y(apex), rz}, {0, y(apex), -rz}}}, {sx * GABLE_H, rx, 0}, UVQ, SLATE, 0);
  }
  for (double s : {-1.0, 1.0}) {
    const double zf = s * rz;
    q.quad({{{-rx, y(yb), zf}, {rx, y(yb), zf}, {0, y(apex), zf}, {0, y(apex), zf}}}, {0, 0, s}, UVQ, STONE, 0);
    for (double sx : {-1.0, 1.0}) beam(q, {sx * rx, y(yb + 0.04), zf + s * 0.03}, {sx * 0.05, y(apex - 0.03), zf + s * 0.03}, 0.055, PALE);
    const double wz = zf + s * 0.02, wy = y(yb + 0.9);
    discZ(q, 0, wy, wz, 0.5, s, PALE);
    for (int i = 0; i < 3; i++) {
      const double a = PI / 2 + (i * PI * 2) / 3;
      discZ(q, jsCos(a) * 0.2, wy + jsSin(a) * 0.2, wz + s * 0.012, 0.19, s, VOID);
    }
    for (double sx : {-1.0, 1.0}) {
      discZ(q, sx * 1.02, y(yb + 0.18), wz, 0.2, s, PALE, 12);
      discZ(q, sx * 1.02, y(yb + 0.18), wz + s * 0.012, 0.14, s, DARK, 12);
      block(q, sx * 1.02 - 0.05, sx * 1.02 + 0.05, wz + (s < 0 ? -0.04 : 0), wz + (s < 0 ? 0 : 0.04), y(yb + 0.1), y(yb + 0.28), STONE);
      block(q, sx * (rx - 0.03) - 0.07, sx * (rx - 0.03) + 0.07, zf + (s < 0 ? -0.45 : 0), zf + (s < 0 ? 0 : 0.45), y(yb - 0.16), y(yb - 0.02), DARK);
    }
    block(q, -0.36, 0.36, zf + (s < 0 ? -0.035 : 0), zf + (s < 0 ? 0 : 0.035), y(yb + 1.4), y(yb + 1.68), DARK);
    for (int i = 0; i < 3; i++) block(q, -0.26 + i * 0.26, -0.18 + i * 0.26, zf + (s < 0 ? -0.06 : 0), zf + (s < 0 ? 0 : 0.06), y(yb + 1.42), y(yb + 1.64), PALE);
    pinnacle(q, 0, zf - s * 0.06, y(apex - 0.35), 1.0, 0.14);
    for (double sx : {-1.0, 1.0}) pinnacle(q, sx * (rx - 0.1), zf - s * 0.08, y(yb), 1.15, 0.09);
  }
  block(q, -0.05, 0.05, -rz, rz, y(apex - 0.04), y(apex + 0.06), PALE);
  block(q, -CHEST_HW - 0.07, CHEST_HW + 0.07, -CHEST_HD - 0.07, CHEST_HD + 0.07, y(COL_BASE), y(COL_BASE + 0.12), DARK);
  block(q, -CHEST_HW, CHEST_HW, -CHEST_HD, CHEST_HD, y(COL_BASE + 0.12), y(COL_BASE + CHEST_H), STONE);
  block(q, -CHEST_HW - 0.06, CHEST_HW + 0.06, -CHEST_HD - 0.06, CHEST_HD + 0.06, y(COL_BASE + CHEST_H), y(COL_BASE + CHEST_H + 0.15), PALE);
  const double ly = COL_BASE + CHEST_H + 0.15;
  for (double s : {-1.0, 1.0}) {
    const double cx = s * 0.22, hw = 0.15, z0 = -0.9, z1 = 0.9;
    const Rgb c = s < 0 ? shade(PALE, 1.04) : PALE;
    block(q, cx - hw - 0.04, cx + hw + 0.04, z0 - 0.02, z0 + 0.34, y(ly), y(ly + 0.07), DARK);
    block(q, cx - 0.09, cx + 0.09, z0 + 0.04, z0 + 0.3, y(ly + 0.07), y(ly + 0.2), c);
    block(q, cx - 0.1, cx + 0.1, z0 + 0.04, z0 + 0.12, y(ly + 0.17), y(ly + 0.22), STONE);
    block(q, cx - hw, cx + hw, z0 + 0.34, z0 + 1.1, y(ly), y(ly + 0.17), c);
    block(q, cx - hw * 0.7, cx + hw * 0.7, z0 + 1.1, z1, y(ly), y(ly + 0.12), c);
    block(q, cx - 0.06, cx + 0.06, z0 + 0.5, z0 + 0.72, y(ly + 0.17), y(ly + 0.21), STONE);
  }
  for (double s : {-1.0, 1.0}) {
    for (int i = 0; i < 4; i++) {
      const double z0 = -CHEST_HD + 0.12 + i * ((2 * CHEST_HD - 0.2) / 4);
      block(q, s > 0 ? CHEST_HW : -CHEST_HW - 0.02, s > 0 ? CHEST_HW + 0.02 : -CHEST_HW, z0, z0 + 0.38, y(COL_BASE + 0.25), y(COL_BASE + CHEST_H - 0.15), DARK);
    }
  }
}
}  // namespace
inline void tombeHeloiseAbelard(MeshBuilder& out, const Fit& fit) { using namespace tombe_heloise_abelard_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
