// lmT23: sf/tea-garden-main-gate.ts (teaGardenMainGate). Line-by-line; `// tea-garden-main-gate.ts:N`. Names in geo::lmt23_tea_main_gate_ts.
#pragma once
#include "sf_lmt23_tea_kit.hpp"

namespace geo {
namespace lmt23_tea_main_gate_ts {
using namespace lmt23_tea_kit_ts;

constexpr double HEIGHT = 10.5;  // :31
inline const Rgb WOOD{0.48, 0.40, 0.31}, DARKWOOD{0.30, 0.25, 0.20}, PLASTER{0.90, 0.87, 0.80}, TILE{0.36, 0.40, 0.44};  // :32
inline const Rgb SLATE{0.26, 0.28, 0.31}, GILT{0.85, 0.64, 0.24}, GRANITE{0.62, 0.62, 0.60}, DARK{0.12, 0.10, 0.09};

// :41 a stepped bracket cluster
inline void bracket(MeshBuilder& out, double x, double y, double z, double s) {
  B(out, x, y, z, s * 0.8, s * 0.8, s * 0.3, DARKWOOD);
  B(out, x, y + s * 0.3, z, s * 1.6, s * 0.5, s * 0.25, DARKWOOD);
  B(out, x, y + s * 0.3, z, s * 0.5, s * 1.6, s * 0.25, DARKWOOD);
  B(out, x, y + s * 0.55, z, s * 2.2, s * 0.45, s * 0.25, DARKWOOD);
  B(out, x, y + s * 0.55, z, s * 0.45, s * 2.2, s * 0.25, DARKWOOD);
}

// :50 a round-arched barred window
inline void archWindow(MeshBuilder& out, double sz, double u, double y, double w, double h, double d) {
  const double pz = sz * (d + 0.02);
  B(out, u, y, pz, w, 0.06, h, DARK);
  const int n = 6;
  std::vector<P3> pts{{u, y + h, pz}};
  for (int i = 0; i <= n; i++) { const double a = M_PI * i / n; pts.push_back({u + jsCos(a) * w / 2, y + h + jsSin(a) * w / 2, pz}); }
  for (const double off : {-0.03, 0.03}) {
    std::vector<P3> q;
    for (const auto& p : pts) q.push_back({p[0], p[1], p[2] + off});
    fan(out, q, DARK, 0, P3{0, 0, sz * jsSign(off)});
  }
  for (int k = -2; k <= 2; k++) B(out, u + k * w / 5.5, y + 0.03, pz + sz * 0.025, 0.03, 0.04, h + w * 0.42, WOOD);
  for (const double a : {-w / 2 - 0.04, w / 2 + 0.04}) B(out, u + a, y - 0.05, pz, 0.08, 0.1, h + 0.05, WOOD);
  B(out, u, y - 0.08, pz, w + 0.16, 0.1, 0.08, WOOD);
}

// :63 the koran rail
inline void rail(MeshBuilder& out, double y, double hx, double hz, double h) {
  for (const double x : {-hx, -hx / 2, 0.0, hx / 2, hx}) for (const double z : {-hz, hz}) { B(out, x, y, z, 0.11, 0.11, h, WOOD); B(out, x, y + h, z, 0.17, 0.17, 0.06, WOOD); }
  for (const double x : {-hx, hx}) { B(out, x, y, 0, 0.11, 0.11, h, WOOD); B(out, x, y + h, 0, 0.17, 0.17, 0.06, WOOD); }
  const double ss[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& s : ss) {
    const double sx = s[0], sz = s[1];
    const double cx = sx * hx, cz = sz * hz;
    const double lx = sx != 0 ? 0.08 : 2 * hx, lz = sz != 0 ? 0.08 : 2 * hz;
    B(out, cx, y + h - 0.1, cz, lx, lz, 0.09, WOOD);
    B(out, cx, y + h * 0.5, cz, lx * 0.95, lz * 0.95, 0.06, WOOD);
    B(out, cx, y + 0.03, cz, lx * 0.95, lz * 0.95, 0.05, WOOD);
    const double len = sx != 0 ? 2 * hz : 2 * hx;
    const int m = (int)jsRound(len / 0.2);
    for (int j = 1; j < m; j++) {
      const double t = -len / 2 + len * j / m;
      B(out, sx != 0 ? cx : t, y + 0.08, sz != 0 ? cz : t, 0.04, 0.04, h * 0.5 - 0.1, WOOD);
    }
  }
}

// :84 a flanking wall from x0 to x1 on the z = 0 line
inline void wall(MeshBuilder& out, double x0, double x1) {
  const double cx = (x0 + x1) / 2, len = std::fabs(x1 - x0);
  B(out, cx, 0, 0, len, 0.5, 0.35, GRANITE, surfaceTag("granite"));
  B(out, cx, 0.35, 0, len, 0.26, 1.25, PLASTER, surfaceTag("stucco"));
  B(out, cx, 1.6, 0, len, 0.2, 0.08, WOOD);
  B(out, cx, 2.3, 0, len, 0.2, 0.08, WOOD);
  for (const double sz : {-1.0, 1.0}) {
    B(out, cx, 1.95, sz * 0.09, len, 0.03, 0.04, WOOD);
    for (double x = jsMin(x0, x1) + 0.08; x < jsMax(x0, x1); x += 0.16) B(out, x, 1.68, sz * 0.1, 0.035, 0.03, 0.62, DARKWOOD);
  }
  const double posts = jsMax(1, jsRound(len / 2.2));
  for (int i = 0; i <= (int)posts; i++) B(out, jsMin(x0, x1) + len * i / posts, 0.5, 0, 0.16, 0.32, 1.95, WOOD);
  const double y = 2.42, hw = 0.42, rise = 0.28;
  const double a = jsMin(x0, x1) - 0.1, b = jsMax(x0, x1) + 0.1;
  Q(out, {P3{a, y, hw}, P3{b, y, hw}, P3{b, y + rise, 0}, P3{a, y + rise, 0}}, TILE, surfaceTag("tile"), P3{0, rise, hw});
  Q(out, {P3{a, y, -hw}, P3{a, y + rise, 0}, P3{b, y + rise, 0}, P3{b, y, -hw}}, TILE, surfaceTag("tile"), P3{0, rise, -hw});
  B(out, cx, y - 0.1, 0, len + 0.2, 2 * hw, 0.1, DARKWOOD);
  B(out, cx, y + rise - 0.04, 0, len + 0.2, 0.14, 0.1, SLATE);
}

// :104
inline void teaGardenMainGate(MeshBuilder& out, const Fit&) {
  const size_t start = out.positions.size();
  const double tile = surfaceTag("tile"), granite = surfaceTag("granite");
  const double PX = 1.95, SZ = 1.5, LINTEL = 4.6;
  for (const double x : {-PX, PX}) {
    for (const double z : {-SZ, 0.0, SZ}) {
      const bool main = z == 0;
      B(out, x, 0, z, main ? 0.8 : 0.6, main ? 0.8 : 0.6, 0.4, GRANITE, granite);
      prism(out, x, z, 0.4, 0.62, main ? 0.23 : 0.18, 8, DARK, 0);
      prism(out, x, z, 0.62, LINTEL, main ? 0.21 : 0.165, 8, WOOD, 0);
    }
    for (const double yTie : {1.25, 3.5}) B(out, x, yTie, 0, 0.18, 2 * SZ + 0.34, 0.18, WOOD);
    B(out, x, LINTEL - 0.5, 0, 0.3, 2 * SZ + 0.9, 0.5, WOOD);
    const double dx = x - jsSign(x) * 0.26;
    B(out, dx, 0.45, SZ * 0.55, 0.08, 1.65, 3.4, WOOD);
    for (int k = 0; k < 3; k++) B(out, dx + jsSign(x) * 0.045, 0.6 + k * 1.05, SZ * 0.55, 0.03, 1.5, 0.08, DARKWOOD);
    B(out, dx + jsSign(x) * 0.045, 0.6, SZ * 0.55, 0.03, 0.08, 3.2, DARKWOOD);
  }
  B(out, 0, LINTEL, 0, 2 * PX + 2.4, 0.5, 0.55, WOOD);
  for (const double x : {-PX, PX}) for (const double z : {-SZ, 0.0, SZ}) bracket(out, x, LINTEL + 0.55, z, 0.42);
  const double BK = LINTEL + 0.55 + 0.35, DECK = BK + 0.75;
  B(out, 0, BK, 0, 2 * PX + 2.0, 2 * SZ + 0.6, 0.16, WOOD);
  for (const double sz : {-1.0, 1.0}) for (int i = 0; i < 11; i++) {
    const double x = -PX - 0.8 + (2 * PX + 1.6) * i / 10;
    B(out, x, BK + 0.16, sz * (SZ + 0.6), 0.14, 1.2, 0.16, DARKWOOD);
    B(out, x, BK + 0.16, sz * (SZ + 1.15), 0.18, 0.14, 0.2, SLATE);
  }
  for (const double sx : {-1.0, 1.0}) for (int i = 0; i < 5; i++) {
    const double z = -SZ - 0.1 + (2 * SZ + 0.2) * i / 4;
    B(out, sx * (PX + 1.0), BK + 0.16, z, 1.2, 0.14, 0.16, DARKWOOD);
    B(out, sx * (PX + 1.55), BK + 0.16, z, 0.14, 0.18, 0.2, SLATE);
  }
  const double DX = PX + 1.75, DZ = SZ + 1.25;
  B(out, 0, DECK - 0.22, 0, 2 * DX, 2 * DZ, 0.22, WOOD, surfaceTag("planks"));
  B(out, 0, DECK - 0.3, 0, 2 * DX + 0.05, 2 * DZ + 0.05, 0.1, DARKWOOD);
  rail(out, DECK, DX - 0.12, DZ - 0.12, 0.85);
  const double UX = PX + 0.9, UZ = SZ + 0.3, U0 = DECK, UH = 1.9;
  B(out, 0, U0, 0, 2 * UX, 2 * UZ, UH, PLASTER, surfaceTag("stucco"));
  B(out, 0, U0, 0, 2 * UX + 0.1, 2 * UZ + 0.1, 0.16, WOOD);
  B(out, 0, U0 + UH - 0.2, 0, 2 * UX + 0.12, 2 * UZ + 0.12, 0.2, WOOD);
  for (const double x : {-UX, UX}) for (const double z : {-UZ, UZ}) { B(out, x, U0, z, 0.24, 0.24, UH, WOOD); bracket(out, x, U0 + UH, z, 0.34); }
  for (const double x : {-UX, UX}) { B(out, x, U0, 0, 0.2, 0.2, UH, WOOD); bracket(out, x, U0 + UH, 0, 0.3); }
  for (const double sz : {-1.0, 1.0}) {
    for (const double u : {-1.5, 1.5}) B(out, u, U0, sz * (UZ + 0.03), 0.18, 0.1, UH, WOOD);
    for (const double u : {-0.9, 0.0, 0.9}) archWindow(out, sz, u, U0 + 0.45, 0.6, 0.75, UZ);
    B(out, 0, U0 + 0.35, sz * (UZ + 0.03), 2.6, 0.08, 0.1, WOOD);
    B(out, 0, U0 + UH - 0.25, sz * (UZ + 0.1), 0.75, 0.1, 1.15, GILT);
    B(out, 0, U0 + UH - 0.15, sz * (UZ + 0.16), 0.55, 0.02, 0.95, SLATE);
  }
  // :161 the eave
  const double EB = U0 + UH + 0.34;
  B(out, 0, EB, 0, 2 * UX + 1.0, 2 * UZ + 1.0, 0.2, WOOD);
  const double HX = 5.4, HZ = 3.6;
  const double lift = 0.5;
  const double tiers[2][3] = {{EB + 0.2, 0.12, 0.1}, {EB + 0.44, 0.45, 0.09}};
  const double cs[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (const auto& tr : tiers) {
    const double yt = tr[0], inset = tr[1], depth = tr[2];
    for (int i = 0; i <= 14; i++) {
      const double x = -UX + 2 * UX * i / 14;
      for (const double sz : {-1.0, 1.0}) { const double ln = HZ - inset - UZ * 0.9; B(out, x, yt, sz * (UZ * 0.9 + ln / 2), depth, ln, depth, DARKWOOD); }
    }
    for (int i = 0; i <= 8; i++) {
      const double z = -UZ + 2 * UZ * i / 8;
      for (const double sx : {-1.0, 1.0}) { const double ln = HX - inset - UX * 0.9; B(out, sx * (UX * 0.9 + ln / 2), yt, z, ln, depth, depth, DARKWOOD); }
    }
    for (const auto& c : cs) for (int j = 1; j < 4; j++) {
      const double cx = c[0], cz = c[1];
      const double a = jsAtan2(cz * HZ, cx * HX) + (j - 2) * 0.2, ln = jsHypot({HX - UX, HZ - UZ}) * 1.05;
      const double ax = cx * UX * 0.92, az = cz * UZ * 0.92, yy = yt + depth / 2;
      strut(out, {ax, yy, az}, {ax + jsCos(a) * ln, yy, az + jsSin(a) * ln}, depth, depth, DARKWOOD, 0, false);
    }
  }
  const double YF = EB + 0.58;
  const int NX = 16, NZ = 10;
  const auto lo = ring(HX - 0.04, HZ - 0.04, YF, lift, NX, NZ), hi = ring(HX - 0.04, HZ - 0.04, YF + 0.24, lift, NX, NZ);
  const auto li = ring(HX - 0.14, HZ - 0.14, YF, lift, NX, NZ), hi2 = ring(HX - 0.14, HZ - 0.14, YF + 0.24, lift, NX, NZ);
  loft(out, lo, hi, DARKWOOD); loft(out, hi2, li, DARKWOOD); loft(out, hi, hi2, DARKWOOD); loft(out, li, lo, DARKWOOD);
  for (const double sz : {-1.0, 1.0}) for (int i = 0; i <= 20; i++) {
    const double t = -HX + 0.3 + (2 * HX - 0.6) * i / 20;
    B(out, t, YF + 0.26 + lift * curl(std::fabs(t / HX)), sz * (HZ + 0.02), 0.11, 0.06, 0.11, SLATE);
  }
  for (const double sx : {-1.0, 1.0}) for (int i = 0; i <= 12; i++) {
    const double t = -HZ + 0.3 + (2 * HZ - 0.6) * i / 12;
    B(out, sx * (HX + 0.02), YF + 0.26 + lift * curl(std::fabs(t / HZ)), t, 0.06, 0.11, 0.11, SLATE);
  }
  for (const auto& c : cs) {
    const double cx = c[0], cz = c[1];
    const double a = jsAtan2(cz * (HZ - UZ), cx * (HX - UX)), ln = jsHypot({HX - UX, HZ - UZ}) * 1.1;
    strut(out, {cx * UX, YF + 0.32, cz * UZ}, {cx * UX + jsCos(a) * ln, YF + 0.32 + lift * 1.1, cz * UZ + jsSin(a) * ln}, 0.18, 0.18, DARKWOOD);
  }
  // :207 the roof
  const double YR = YF + 0.24, RISE = 0.95;
  const auto eave = ring(HX, HZ, YR, lift, NX, NZ);
  const double MX = HX * 0.62, MZ = HZ * 0.6, YM = YR + RISE;
  const auto mid = ring(MX, MZ, YM, 0.05, NX, NZ);
  loft(out, eave, mid, TILE, tile);
  const auto under = ring(HX, HZ, YR - 0.14, lift, NX, NZ);
  loft(out, under, eave, TILE, tile);
  fan(out, under, TILE, tile, P3{0, -1, 0});
  const double GX = MX * 0.78, GZ = MZ * 0.85, YG = YM + 0.45, RIDGE = YG + 1.15;
  const auto gable = ring(GX, GZ, YG, 0, NX, NZ);
  loft(out, mid, gable, TILE, tile);
  std::vector<P3> ridge;
  for (const auto& p : ring(GX, 0, RIDGE, 0, NX, NZ)) ridge.push_back({p[0], RIDGE, 0});
  loft(out, gable, ridge, TILE, tile);
  for (const double sx : {-1.0, 1.0}) {
    const P3 face[3] = {{sx * GX, YG, -GZ}, {sx * GX, RIDGE, 0}, {sx * GX, YG, GZ}};
    Q(out, {face[0], face[1], face[2], face[2]}, PLASTER, surfaceTag("stucco"));
    for (const double s : {-1.0, 1.0}) strut(out, {sx * (GX + 0.05), YG - 0.05, s * (GZ + 0.12)}, {sx * (GX + 0.05), RIDGE + 0.12, 0}, 0.1, 0.22, DARKWOOD);
    B(out, sx * (GX + 0.08), YG + 0.15, 0, 0.06, 0.3, 0.5, DARKWOOD);
    for (const double z : {-GZ * 0.5, GZ * 0.5}) B(out, sx * (GX + 0.02), YG + 0.1, z, 0.08, 0.5, 0.8, WOOD);
  }
  B(out, 0, RIDGE - 0.1, 0, 2 * GX + 0.3, 0.3, 0.2, SLATE);
  for (const double sx : {-1.0, 1.0}) { B(out, sx * (GX + 0.1), RIDGE, 0, 0.35, 0.36, 0.55, SLATE); B(out, sx * (GX + 0.1), RIDGE + 0.55, 0, 0.2, 0.44, 0.18, SLATE); }
  for (const auto& c : cs) B(out, c[0] * MX, YM - 0.05, c[1] * MZ, 0.25, 0.25, 0.3, SLATE);
  for (const double sx : {-1.0, 1.0}) wall(out, sx * (PX + 0.35), sx * 9.0);
  // :237 the terrace
  const double TH = 1.3;
  for (size_t i = start + 1; i < out.positions.size(); i += 3) out.positions[i] += TH;
  B(out, 0, 0, 0, 19.2, 6.6, TH, GRANITE, granite);
  const int steps = 6;
  const double s = TH / steps;
  for (int i = 0; i < steps; i++) B(out, 0, TH - (i + 1) * s, -3.3 - (i + 1) * 0.17, 9.0, (i + 1) * 0.34, s, GRANITE, granite);
  const double K = HEIGHT / (RIDGE + 0.73);
  for (size_t i = start; i < out.positions.size(); i++) out.positions[i] *= K;
}

}  // namespace lmt23_tea_main_gate_ts
}  // namespace geo
