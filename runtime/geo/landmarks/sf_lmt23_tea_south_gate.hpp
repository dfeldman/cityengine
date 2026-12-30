// lmT23: sf/tea-garden-south-gate.ts (teaGardenSouthGate). Line-by-line; `// tea-garden-south-gate.ts:N`. Names in geo::lmt23_tea_south_gate_ts.
#pragma once
#include <functional>
#include "sf_lmt23_tea_kit.hpp"

namespace geo {
namespace lmt23_tea_south_gate_ts {
using namespace lmt23_tea_kit_ts;

constexpr double HEIGHT = 7.0;  // :23
inline const Rgb DARKWOOD{0.30, 0.22, 0.16}, SILVER{0.63, 0.63, 0.59}, PLASTER{0.92, 0.90, 0.84}, THATCH{0.27, 0.19, 0.12};  // :24
inline const Rgb CAP{0.46, 0.48, 0.47}, WHITE{0.93, 0.92, 0.88}, GRANITE{0.62, 0.62, 0.60};
constexpr double PX = 1.75, SZ = 1.1, DOOR = 3.0, LINTEL = 3.55, WALL = 8.0, RIDGE_BUILT = 7.44;  // :32

// :44 a door leaf
inline void leaf(MeshBuilder& out, double x0, double x1, double y) {
  const double cx = (x0 + x1) / 2, w = std::fabs(x1 - x0), lo = jsMin(x0, x1);
  B(out, cx, y, 0, w, 0.06, DOOR, SILVER);
  for (const double yy : {y + 0.02, y + 0.95, y + DOOR - 0.14}) B(out, cx, yy, 0, w, 0.1, 0.12, SILVER);
  for (const double sx : {lo + 0.05, lo + w - 0.05}) B(out, sx, y, 0, 0.1, 0.1, DOOR, SILVER);
  for (double x = lo + 0.16; x < lo + w - 0.1; x += 0.12) for (const double sz : {-1.0, 1.0}) B(out, x, y + 1.1, sz * 0.03, 0.015, 0.012, DOOR - 1.3, DARKWOOD);
  const double py = y + 0.14, ph = 0.78, hw = (w - 0.2) / 2;
  B(out, cx, py + ph / 2 - 0.03, 0, w - 0.2, 0.08, 0.06, SILVER);
  B(out, cx, py, 0, 0.06, 0.08, ph, SILVER);
  for (const double sz : {-1.0, 1.0}) for (const double k : {-1.0, 1.0}) {
    const double mx = cx + k * hw / 2;
    strut(out, {mx - hw / 2, py, sz * 0.045}, {mx + hw / 2, py + ph, sz * 0.045}, 0.03, 0.03, SILVER);
    strut(out, {mx - hw / 2, py + ph, sz * 0.045}, {mx + hw / 2, py, sz * 0.045}, 0.03, 0.03, SILVER);
  }
}

// :64 a carved openwork transom panel
inline void transom(MeshBuilder& out, double u, double y, double w, double h) {
  B(out, u, y, 0, w, 0.05, h, DARKWOOD);
  B(out, u, y, 0, w, 0.11, 0.05, SILVER); B(out, u, y + h - 0.05, 0, w, 0.11, 0.05, SILVER);
  for (const double sx : {-1.0, 1.0}) B(out, u + sx * (w / 2 - 0.03), y, 0, 0.06, 0.11, h, SILVER);
  const int n = 10;
  const double r = h * 0.38, cy = y + h / 2;
  for (const double sz : {-1.0, 1.0}) for (int i = 0; i < n; i++) {
    const double a0 = 2 * M_PI * i / n, a1 = 2 * M_PI * (i + 1) / n;
    strut(out, {u + jsCos(a0) * r, cy + jsSin(a0) * r, sz * 0.045}, {u + jsCos(a1) * r, cy + jsSin(a1) * r, sz * 0.045}, 0.03, 0.03, SILVER);
    if (i % 2 == 0) strut(out, {u + jsCos(a0) * r, cy + jsSin(a0) * r, sz * 0.045}, {u + jsCos(a0) * (w / 2 - 0.05) * 0.95, cy + jsSin(a0) * (h / 2 - 0.05) * 0.9, sz * 0.045}, 0.025, 0.025, SILVER);
  }
}

// :77 a thatched coping
inline void coping(MeshBuilder& out, double x0, double x1, double y, double hw, double rise) {
  const double a = jsMin(x0, x1), b = jsMax(x0, x1), t = 0;
  for (const double sz : {-1.0, 1.0}) {
    Q(out, {P3{a, y, sz * hw}, P3{b, y, sz * hw}, P3{b, y + rise, 0}, P3{a, y + rise, 0}}, THATCH, t, P3{0, hw, sz * rise});
    Q(out, {P3{a, y - 0.22, sz * (hw - 0.08)}, P3{b, y - 0.22, sz * (hw - 0.08)}, P3{b, y, sz * hw}, P3{a, y, sz * hw}}, THATCH, t, P3{0, -0.3, sz});
  }
  for (const double sx : {a, b}) Q(out, {P3{sx, y - 0.22, -hw + 0.08}, P3{sx, y - 0.22, hw - 0.08}, P3{sx, y, hw}, P3{sx, y, -hw}}, THATCH, t, P3{sx == a ? -1.0 : 1.0, 0, 0});
  for (const double sx : {a, b}) Q(out, {P3{sx, y, -hw}, P3{sx, y, hw}, P3{sx, y + rise, 0}, P3{sx, y + rise, 0}}, THATCH, t, P3{sx == a ? -1.0 : 1.0, 0, 0});
  B(out, (a + b) / 2, y + rise - 0.06, 0, b - a + 0.06, 0.16, 0.12, CAP);
}

// :90 a flanking wall, stepping with the ground
inline void wall(MeshBuilder& out, double sx, const std::function<double(double)>& ground) {
  const double x0 = sx * (PX + 0.3), x1 = sx * WALL, len = std::fabs(x1 - x0);
  const int n = (int)jsMax(1, jsRound(len / 2.3));
  for (int i = 0; i < n; i++) {
    const double a = x0 + (x1 - x0) * i / n, b = x0 + (x1 - x0) * (i + 1) / n, cx = (a + b) / 2, w = std::fabs(b - a);
    const double g = ground(cx);
    B(out, cx, -0.6, 0, w, 0.5, g + 0.9, GRANITE, surfaceTag("granite"));
    B(out, cx, g + 0.3, 0, w, 0.3, 2.05, PLASTER, surfaceTag("stucco"));
    for (const double sz : {-1.0, 1.0}) {
      B(out, cx, g + 0.3, sz * 0.14, w, 0.04, 0.78, DARKWOOD);
      for (double x = jsMin(a, b) + 0.1; x < jsMax(a, b) - 0.05; x += 0.14) B(out, x, g + 0.34, sz * 0.18, 0.04, 0.04, 0.7, SILVER);
      B(out, cx, g + 0.28, sz * 0.18, w, 0.06, 0.06, DARKWOOD);
      B(out, cx, g + 1.06, sz * 0.18, w, 0.06, 0.1, DARKWOOD);
      B(out, cx, g + 2.25, sz * 0.17, w, 0.06, 0.1, DARKWOOD);
    }
    if (i == n - 1) { for (const double x : {a, b}) B(out, x, g + 0.3, 0, 0.18, 0.4, 2.1, DARKWOOD); }
    else B(out, a, g + 0.3, 0, 0.18, 0.4, 2.1, DARKWOOD);
    coping(out, a - 0.05 * sx, b + 0.05 * sx, g + 2.4, 0.5, 0.42);
  }
}

// :112
inline void teaGardenSouthGate(MeshBuilder& out, const Fit& fit) {
  const size_t start = out.positions.size();
  const double K = HEIGHT / RIDGE_BUILT;
  const std::function<double(double)> ground = [&](double x) -> double { return (fit.groundAt ? fit.groundAt(x * K, 0) : 0.0) / K; };
  const double g0 = jsMax(jsMax(ground(-1.2), ground(1.2)), ground(0));
  const size_t gs = out.positions.size();
  for (const double x : {-PX, PX}) {
    B(out, x, -0.6, 0, 0.55, 0.55, 0.85, GRANITE, surfaceTag("granite"));
    B(out, x, 0.2, 0, 0.32, 0.32, LINTEL + 0.4, DARKWOOD);
    B(out, x, -0.6, SZ, 0.45, 0.45, 0.8, GRANITE, surfaceTag("granite"));
    B(out, x, 0.15, SZ, 0.24, 0.24, LINTEL + 0.1, DARKWOOD);
    B(out, x, LINTEL + 0.05, SZ / 2, 0.2, SZ + 0.5, 0.24, DARKWOOD);
    B(out, x, 2.3, SZ / 2, 0.14, SZ - 0.1, 0.14, DARKWOOD);
    B(out, x, LINTEL + 0.5, SZ / 2, 0.26, 2 * SZ + 1.6, 0.24, DARKWOOD);
  }
  B(out, 0, -0.05, 0, 2 * PX, 0.3, 0.12, GRANITE, surfaceTag("granite"));
  leaf(out, -PX + 0.16, -0.03, 0.08); leaf(out, 0.03, PX - 0.16, 0.08);
  B(out, 0, 0.08, 0, 0.08, 0.1, DOOR, DARKWOOD);
  B(out, 0, DOOR + 0.1, 0, 2 * PX - 0.3, 0.14, 0.12, DARKWOOD);
  const double tw = (2 * PX - 0.3) / 3;
  for (const double u : {-tw, 0.0, tw}) transom(out, u, DOOR + 0.22, tw - 0.04, LINTEL - DOOR - 0.24);
  B(out, 0, LINTEL, 0, 2 * PX + 1.0, 0.3, 0.32, DARKWOOD);
  B(out, 0, LINTEL + 0.5, 0, 2 * PX + 1.2, 0.3, 0.24, DARKWOOD);
  const double EB = LINTEL + 0.74;
  B(out, 0, EB - 0.05, 0, 2 * PX + 1.4, 2 * SZ + 1.6, 0.14, DARKWOOD);
  for (const double sz : {-1.0, 1.0}) for (int i = 0; i < 9; i++) {
    const double x = -PX - 0.3 + (2 * PX + 0.6) * i / 8;
    B(out, x, LINTEL + 0.3, sz * (SZ + 0.3), 0.14, 0.7, 0.2, DARKWOOD);
    B(out, x, LINTEL + 0.3, sz * (SZ + 0.3), 0.12, 0.9, 0.09, DARKWOOD);
  }
  // :148 the eave
  const double HX = 5.0, HZ = 3.1, lift = 0.55;
  const double IX = PX + 0.5, IZ = SZ + 0.5;
  const double tiers[2][2] = {{EB + 0.09, 0.55}, {EB + 0.3, 0.2}};
  const double cs[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (const auto& tr : tiers) {
    const double yt = tr[0], inset = tr[1];
    for (int i = 0; i <= 11; i++) {
      const double x = -IX + 2 * IX * i / 11;
      for (const double sz : {-1.0, 1.0}) {
        const double ln = HZ - inset - IZ * 0.9, ez = sz * (IZ * 0.9 + ln);
        B(out, x, yt, sz * (IZ * 0.9 + ln / 2), 0.09, ln, 0.09, DARKWOOD);
        B(out, x, yt - 0.01, ez, 0.12, 0.04, 0.12, WHITE);
      }
    }
    for (int i = 0; i <= 6; i++) {
      const double z = -IZ + 2 * IZ * i / 6;
      for (const double sx : {-1.0, 1.0}) {
        const double ln = HX - inset - IX * 0.9, ex = sx * (IX * 0.9 + ln);
        B(out, sx * (IX * 0.9 + ln / 2), yt, z, ln, 0.09, 0.09, DARKWOOD);
        B(out, ex, yt - 0.01, z, 0.04, 0.12, 0.12, WHITE);
      }
    }
    for (const auto& c : cs) for (int j = 1; j < 3; j++) {
      const double cx = c[0], cz = c[1];
      const double a = jsAtan2(cz * HZ, cx * HX) + (j - 1.5) * 0.3, ln = jsHypot({HX - IX, HZ - IZ}) * 1.0 - inset;
      const double ax = cx * IX * 0.9, az = cz * IZ * 0.9, yy = yt + 0.045;
      strut(out, {ax, yy, az}, {ax + jsCos(a) * ln, yy + lift * 0.7, az + jsSin(a) * ln}, 0.09, 0.09, DARKWOOD, 0, false);
    }
  }
  const double YF = EB + 0.42;
  const int NX = 14, NZ = 8;
  const double tile = 0;
  const auto f0 = ring(HX - 0.12, HZ - 0.12, YF - 0.05, lift, NX, NZ), f1 = ring(HX + 0.02, HZ + 0.02, YF + 0.16, lift, NX, NZ);
  const auto f2 = ring(HX, HZ, YF + 0.38, lift, NX, NZ), fi = ring(HX - 0.25, HZ - 0.25, YF - 0.05, lift, NX, NZ);
  loft(out, f0, f1, THATCH, tile); loft(out, f1, f2, THATCH, tile); loft(out, fi, f0, THATCH, tile);
  for (const auto& c : cs) {
    const double cx = c[0], cz = c[1];
    const double a = jsAtan2(cz * (HZ - IZ), cx * (HX - IX)), ln = jsHypot({HX - IX, HZ - IZ}) * 1.08;
    strut(out, {cx * IX, EB + 0.3, cz * IZ}, {cx * IX + jsCos(a) * ln, EB + 0.3 + lift * 1.1, cz * IZ + jsSin(a) * ln}, 0.16, 0.16, DARKWOOD);
  }
  // :182 the roof
  const double YR = YF + 0.38, RISE = 1.35;
  const auto eave = ring(HX, HZ, YR, lift, NX, NZ);
  const double MX = HX * 0.6, MZ = HZ * 0.55, YM = YR + RISE;
  const auto mid = ring(MX, MZ, YM, 0.04, NX, NZ);
  loft(out, eave, mid, THATCH, tile);
  const double GX = HX * 0.36, RIDGE = YM + 1.0;
  std::vector<P3> top;
  for (const auto& p : ring(GX, 0.12, RIDGE, 0, NX, NZ)) top.push_back({p[0], RIDGE + (std::fabs(p[0]) > GX * 0.98 ? 0 : 0), p[2]});
  loft(out, mid, top, THATCH, tile);
  fan(out, top, THATCH, tile, P3{0, 1, 0});
  const auto under = ring(HX - 0.25, HZ - 0.25, YF - 0.05, lift, NX, NZ);
  fan(out, under, DARKWOOD, 0, P3{0, -1, 0});
  B(out, 0, RIDGE - 0.02, 0, 2 * GX + 0.5, 0.42, 0.22, CAP);
  for (const double sx : {-1.0, 1.0}) B(out, sx * (GX + 0.25), RIDGE - 0.12, 0, 0.3, 0.5, 0.36, CAP);
  for (size_t i = gs + 1; i < out.positions.size(); i += 3) out.positions[i] += g0;
  for (const double sx : {-1.0, 1.0}) wall(out, sx, ground);
  for (size_t i = start; i < out.positions.size(); i++) out.positions[i] *= K;
}

}  // namespace lmt23_tea_south_gate_ts
}  // namespace geo
