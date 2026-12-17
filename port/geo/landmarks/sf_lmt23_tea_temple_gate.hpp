// lmT23: sf/tea-garden-temple-gate.ts (teaGardenTempleGate). Line-by-line; `// tea-garden-temple-gate.ts:N`. Names in geo::lmt23_tea_temple_gate_ts.
#pragma once
#include "sf_lmt23_tea_kit.hpp"

namespace geo {
namespace lmt23_tea_temple_gate_ts {
using namespace lmt23_tea_kit_ts;

constexpr double HEIGHT = 9.6;  // :27
inline const Rgb RED{0.72, 0.16, 0.08}, CREAM{0.93, 0.90, 0.80}, WHITE{0.94, 0.94, 0.92}, GILT{0.85, 0.62, 0.22}, TEAL{0.10, 0.42, 0.38};  // :28
inline const Rgb ROOF{0.33, 0.38, 0.42}, SLATE{0.30, 0.33, 0.36}, DARK{0.12, 0.09, 0.08}, GRANITE{0.60, 0.60, 0.58};

// :40 the balcony rail
inline void rail(MeshBuilder& out, double y, double hx, double hz, double h) {
  for (const double x : {-hx, -hx / 3, hx / 3, hx}) for (const double z : {-hz, hz}) { B(out, x, y, z, 0.1, 0.1, h, RED); B(out, x, y + h, z, 0.15, 0.15, 0.05, RED); }
  for (const double x : {-hx, hx}) { B(out, x, y, 0, 0.1, 0.1, h, RED); B(out, x, y + h, 0, 0.15, 0.15, 0.05, RED); }
  const double ss[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& s : ss) {
    const double sx = s[0], sz = s[1];
    const double cx = sx * hx, cz = sz * hz;
    const double lx = sx != 0 ? 0.07 : 2 * hx, lz = sz != 0 ? 0.07 : 2 * hz;
    B(out, cx, y + h - 0.1, cz, lx, lz, 0.08, RED);
    B(out, cx, y + h - 0.16, cz, lx * 0.99, lz * 0.99, 0.025, WHITE);
    B(out, cx, y + h * 0.55, cz, lx * 0.9, lz * 0.9, 0.045, RED);
    B(out, cx, y + h * 0.3, cz, lx * 0.9, lz * 0.9, 0.045, RED);
  }
}

// :55 a cusped-arch lattice window
inline void latticeWindow(MeshBuilder& out, double sz, double u, double y, double w, double h, double d) {
  const double pz = sz * (d + 0.02);
  B(out, u, y, pz, w, 0.06, h, WHITE);
  const double prof[7][2] = {{-w / 2, h}, {w / 2, h}, {w / 2, h + 0.14}, {w * 0.2, h + 0.24}, {0, h + 0.42}, {-w * 0.2, h + 0.24}, {-w / 2, h + 0.14}};
  for (const double off : {-0.035, 0.035}) {
    std::vector<P3> pts;
    for (const auto& pr : prof) pts.push_back({u + pr[0], y + pr[1], pz + off});
    fan(out, pts, WHITE, 0, P3{0, 0, sz * jsSign(off)});
  }
  for (const double a : {-w / 2, w / 2}) B(out, u + a, y, pz, 0.06, 0.09, h + 0.14, RED);
  B(out, u, y - 0.03, pz, w + 0.06, 0.09, 0.06, RED);
  for (int k = -3; k <= 3; k++) B(out, u + k * w / 7.5, y + 0.04, pz + sz * 0.02, 0.025, 0.05, h - 0.08, DARK);
  for (int k = 1; k < 4; k++) B(out, u, y + h * k / 4, pz + sz * 0.02, w - 0.04, 0.05, 0.025, DARK);
}

// :70 a teal louvred panel in a red frame
inline void louvre(MeshBuilder& out, double sz, double u, double y, double w, double h, double d) {
  const double pz = sz * (d + 0.02);
  B(out, u, y, pz, w, 0.05, h, TEAL);
  for (int k = 0; k < 7; k++) B(out, u, y + 0.06 + k * (h - 0.12) / 7, pz + sz * 0.02, w - 0.04, 0.04, 0.03, Rgb{0.06, 0.3, 0.27});
  for (const double a : {-w / 2, w / 2}) B(out, u + a, y, pz, 0.06, 0.08, h, RED);
  B(out, u, y + h - 0.03, pz, w + 0.06, 0.08, 0.06, RED);
}

// :79 a gilt-and-cream bracket capital
inline void capital(MeshBuilder& out, double x, double y, double z, double s) {
  B(out, x, y, z, s, s, s * 0.45, GILT);
  B(out, x, y + s * 0.45, z, s * 1.5, s * 0.6, s * 0.3, CREAM);
  B(out, x, y + s * 0.45, z, s * 0.6, s * 1.5, s * 0.3, CREAM);
  B(out, x, y + s * 0.75, z, s * 1.9, s * 0.5, s * 0.25, GILT);
  B(out, x, y + s * 0.75, z, s * 0.5, s * 1.9, s * 0.25, GILT);
}

// :88 a gilt cloud ornament
inline void cloud(MeshBuilder& out, double sz, double u, double y, double s, double d, const Rgb& c = GILT) {
  const double pz = sz * (d + 0.03);
  B(out, u, y, pz, s, 0.04, s * 0.4, c);
  B(out, u, y + s * 0.4, pz, s * 0.55, 0.04, s * 0.25, c);
}

// :94
inline void teaGardenTempleGate(MeshBuilder& out, const Fit&) {
  const size_t start = out.positions.size();
  const double tile = surfaceTag("tile"), granite = surfaceTag("granite");
  const double PX = 2.1;
  const double SZ = 1.35;
  const double LINTEL = 4.2;
  for (const double x : {-PX, PX}) {
    for (const double z : {-SZ, 0.0, SZ}) {
      const bool main = z == 0;
      B(out, x, 0, z, main ? 0.7 : 0.55, main ? 0.7 : 0.55, 0.45, GRANITE, granite);
      prism(out, x, z, 0.45, 0.78, main ? 0.2 : 0.16, 8, DARK, 0);
      prism(out, x, z, 0.78, LINTEL, main ? 0.19 : 0.145, 8, RED, 0);
    }
    for (const double yTie : {1.05, 3.25}) B(out, x, yTie, 0, 0.16, 2 * SZ + 0.3, 0.16, RED);
    B(out, x, 3.25, 0, 0.14, 2 * SZ + 0.6, 0.12, RED);
  }
  B(out, 0, LINTEL, 0, 2 * PX + 1.6, 0.42, 0.5, RED);
  for (const double x : {-PX - 0.8, PX + 0.8}) B(out, x, LINTEL + 0.02, 0, 0.3, 0.46, 0.46, GILT);
  for (const double x : {-PX, PX}) B(out, x, LINTEL, 0, 0.32, 2 * SZ + 1.0, 0.5, RED);
  for (const double x : {-PX, PX}) for (const double z : {-SZ, 0.0, SZ}) capital(out, x, LINTEL + 0.5, z, 0.44);
  const double F0 = LINTEL + 0.5, FH = 0.9;
  B(out, 0, F0, 0, 2 * PX + 1.0, 2 * SZ + 0.3, FH, CREAM, surfaceTag("stucco"));
  B(out, 0, F0, 0, 2 * PX + 1.1, 2 * SZ + 0.4, 0.14, RED);
  B(out, 0, F0 + FH - 0.14, 0, 2 * PX + 1.1, 2 * SZ + 0.4, 0.14, RED);
  for (const double x : {-PX, PX}) B(out, x, F0, 0, 0.3, 2 * SZ + 0.45, FH, RED);
  for (const double sz : {-1.0, 1.0}) { cloud(out, sz, 0, F0 + 0.25, 0.9, SZ + 0.15, RED); cloud(out, sz, 0, F0 + 0.3, 0.55, SZ + 0.18, GILT); }
  const double BK = F0 + FH, DECK = BK + 0.5;
  B(out, 0, BK, 0, 2 * PX + 1.4, 2 * SZ + 0.7, 0.16, RED);
  for (const double sz : {-1.0, 1.0}) for (int i = 0; i < 9; i++) {
    const double x = -PX - 0.4 + (2 * PX + 0.8) * i / 8;
    B(out, x, BK + 0.16, sz * (SZ + 0.55), 0.14, 0.9, 0.16, RED);
    B(out, x, BK + 0.16, sz * (SZ + 0.95), 0.16, 0.12, 0.18, SLATE);
  }
  for (const double sx : {-1.0, 1.0}) for (int i = 0; i < 5; i++) {
    const double z = -SZ - 0.2 + (2 * SZ + 0.4) * i / 4;
    B(out, sx * (PX + 0.75), BK + 0.16, z, 0.9, 0.14, 0.16, RED);
    B(out, sx * (PX + 1.15), BK + 0.16, z, 0.12, 0.16, 0.18, SLATE);
  }
  const double DX = PX + 1.3, DZ = SZ + 1.05;
  B(out, 0, DECK - 0.14, 0, 2 * DX, 2 * DZ, 0.2, RED);
  B(out, 0, DECK - 0.07, 0, 2 * DX + 0.02, 2 * DZ + 0.02, 0.04, WHITE);
  rail(out, DECK + 0.06, DX - 0.1, DZ - 0.1, 0.8);
  const double UX = PX + 0.35, UZ = SZ + 0.1, U0 = DECK + 0.06, UH = 1.55;
  B(out, 0, U0, 0, 2 * UX, 2 * UZ, UH, CREAM, surfaceTag("stucco"));
  B(out, 0, U0, 0, 2 * UX + 0.1, 2 * UZ + 0.1, 0.14, RED);
  B(out, 0, U0 + UH - 0.16, 0, 2 * UX + 0.1, 2 * UZ + 0.1, 0.16, RED);
  for (const double x : {-UX, UX}) for (const double z : {-UZ, UZ}) { B(out, x, U0, z, 0.22, 0.22, UH, RED); capital(out, x, U0 + UH, z, 0.36); }
  for (const double x : {-UX, UX}) { B(out, x, U0, 0, 0.18, 0.18, UH, RED); capital(out, x, U0 + UH, 0, 0.3); }
  for (const double sz : {-1.0, 1.0}) {
    latticeWindow(out, sz, 0, U0 + 0.3, 0.9, 0.9, UZ);
    for (const double u : {-1.35, 1.35}) { louvre(out, sz, u, U0 + 0.3, 0.7, 0.95, UZ); B(out, u, U0, sz * (UZ + 0.02), 0.95, 0.08, 0.3, RED); }
    for (const double u : {-0.75, 0.75}) B(out, u, U0, sz * (UZ + 0.03), 0.14, 0.1, UH, RED);
    B(out, 0, U0 + UH - 0.5, sz * (UZ + 0.03), 0.6, 0.04, 0.3, GILT);
  }
  // :151 the eave
  const double EB = U0 + UH + 0.36;
  B(out, 0, EB, 0, 2 * UX + 0.9, 2 * UZ + 0.9, 0.2, RED);
  const double HX = 5.0, HZ = 3.3;
  const double lift = 0.5, bump = 0.55;
  const double tiers[2][3] = {{EB + 0.2, 0.12, 0.09}, {EB + 0.42, 0.42, 0.08}};
  const double cs[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (const auto& tr : tiers) {
    const double yt = tr[0], inset = tr[1], depth = tr[2];
    for (int i = 0; i <= 12; i++) {
      const double x = -UX + 2 * UX * i / 12;
      for (const double sz : {-1.0, 1.0}) { const double ln = HZ - inset - UZ * 0.9; B(out, x, yt, sz * (UZ * 0.9 + ln / 2), depth, ln, depth, RED); }
    }
    for (int i = 0; i <= 8; i++) {
      const double z = -UZ + 2 * UZ * i / 8;
      for (const double sx : {-1.0, 1.0}) { const double ln = HX - inset - UX * 0.9; B(out, sx * (UX * 0.9 + ln / 2), yt, z, ln, depth, depth, RED); }
    }
    for (const auto& c : cs) for (int j = 1; j < 4; j++) {
      const double cx = c[0], cz = c[1];
      const double a = jsAtan2(cz * HZ, cx * HX) + (j - 2) * 0.2, ln = jsHypot({HX - UX, HZ - UZ}) * 1.05;
      const double ax = cx * UX * 0.92, az = cz * UZ * 0.92, yy = yt + depth / 2;
      strut(out, {ax, yy, az}, {ax + jsCos(a) * ln, yy, az + jsSin(a) * ln}, depth, depth, RED, 0, false);
    }
  }
  const double YF = EB + 0.56;
  const int NX = 16, NZ = 8;
  const auto lo = ring(HX - 0.04, HZ - 0.04, YF, lift, NX, NZ, bump), hi = ring(HX - 0.04, HZ - 0.04, YF + 0.22, lift, NX, NZ, bump);
  const auto li = ring(HX - 0.12, HZ - 0.12, YF, lift, NX, NZ, bump), hi2 = ring(HX - 0.12, HZ - 0.12, YF + 0.22, lift, NX, NZ, bump);
  loft(out, lo, hi, RED); loft(out, hi2, li, RED); loft(out, hi, hi2, RED); loft(out, li, lo, RED);
  for (const double sz : {-1.0, 1.0}) for (int i = 0; i <= 18; i++) {
    const double t = -HX + 0.3 + (2 * HX - 0.6) * i / 18, u = t / HX;
    B(out, t, YF + 0.07 + lift * curl(std::fabs(u)) + bump * wave(u, 0.4), sz * (HZ + 0.01), 0.07, 0.07, 0.07, WHITE);
  }
  for (const double sx : {-1.0, 1.0}) for (int i = 0; i <= 9; i++) {
    const double t = -HZ + 0.3 + (2 * HZ - 0.6) * i / 9;
    B(out, sx * (HX + 0.01), YF + 0.07 + lift * curl(std::fabs(t / HZ)), t, 0.07, 0.07, 0.07, WHITE);
  }
  for (const auto& c : cs) {
    const double cx = c[0], cz = c[1];
    const double a = jsAtan2(cz * (HZ - UZ), cx * (HX - UX)), ln = jsHypot({HX - UX, HZ - UZ}) * 1.1;
    strut(out, {cx * UX, YF + 0.3, cz * UZ}, {cx * UX + jsCos(a) * ln, YF + 0.3 + lift * 1.1, cz * UZ + jsSin(a) * ln}, 0.16, 0.16, RED);
    B(out, cx * (HX - 0.35), YF - 0.3, cz * (HZ - 0.35), 0.02, 0.02, 0.3, DARK);
    prism(out, cx * (HX - 0.35), cz * (HZ - 0.35), YF - 0.48, YF - 0.3, 0.11, 6, DARK, 0, 0.05);
  }
  for (const double sz : {-1.0, 1.0}) cloud(out, sz, 0, YF + 0.24, 0.7, HZ - 0.3);
  // :190 the roof
  const double YR = YF + 0.22, RISE = 0.85;
  const auto eave = ring(HX, HZ, YR, lift, NX, NZ, bump);
  const double MX = HX * 0.62, MZ = HZ * 0.6, YM = YR + RISE;
  const auto mid = ring(MX, MZ, YM, 0.05, NX, NZ, bump * 0.25, 0.3);
  loft(out, eave, mid, ROOF, tile);
  const auto under = ring(HX, HZ, YR - 0.14, lift, NX, NZ, bump);
  loft(out, under, eave, ROOF, tile);
  fan(out, under, ROOF, tile, P3{0, -1, 0});
  const double GX = MX * 0.8, GZ = MZ * 0.85, YG = YM + 0.4, RIDGE = YG + 1.05;
  const auto gable = ring(GX, GZ, YG, 0, NX, NZ);
  loft(out, mid, gable, ROOF, tile);
  std::vector<P3> ridge;
  for (const auto& p : ring(GX, 0, RIDGE, 0, NX, NZ)) ridge.push_back({p[0], RIDGE, 0});
  loft(out, gable, ridge, ROOF, tile);
  for (const double sx : {-1.0, 1.0}) {
    const double gz = GZ;
    const P3 face[3] = {{sx * GX, YG, -gz}, {sx * GX, RIDGE, 0}, {sx * GX, YG, gz}};
    Q(out, {face[0], face[1], face[2], face[2]}, CREAM, surfaceTag("stucco"));
    for (const double s : {-1.0, 1.0}) strut(out, {sx * (GX + 0.04), YG - 0.05, s * (gz + 0.1)}, {sx * (GX + 0.04), RIDGE + 0.1, 0}, 0.08, 0.2, SLATE);
    for (const double z : {-gz * 0.45, gz * 0.45}) prism(out, sx * (GX + 0.06), z, YG + 0.25, YG + 0.3, 0.14, 8, GILT, 0);
    B(out, sx * (GX + 0.06), YG + 0.45, 0, 0.04, 0.5, 0.2, GILT);
  }
  B(out, 0, RIDGE - 0.08, 0, 2 * GX + 0.2, 0.26, 0.16, SLATE);
  for (const double sx : {-1.0, 1.0}) { B(out, sx * (GX + 0.05), RIDGE, 0, 0.3, 0.3, 0.45, GILT); B(out, sx * (GX + 0.05), RIDGE + 0.45, 0, 0.18, 0.4, 0.2, GILT); }
  B(out, 0, RIDGE + 0.08, 0, 0.5, 0.3, 0.3, SLATE);
  const double K = HEIGHT / (RIDGE + 0.65);
  for (size_t i = start; i < out.positions.size(); i++) out.positions[i] *= K;
}

}  // namespace lmt23_tea_temple_gate_ts
}  // namespace geo
