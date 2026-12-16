// landmarks/sf/sutro-tower.ts — Sutro Tower (near level): sutroTower + sutroTowerNear. Line-by-line; `// sutro-tower.ts:N`.
#pragma once
#include "golden_gate.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sutro {
constexpr Rgb RED{0.6, 0.27, 0.22}, WHITE{0.86, 0.85, 0.82}, GREY{0.55, 0.56, 0.57};  // :27-29

// :40 beam() chopped into consecutive shorter struts so no single quad's long edge exceeds maxLen; interior caps skipped.
inline void beamChopped(MeshBuilder& out, const V3& a, const V3& b, double w, double h, const Rgb& c, double maxLen) {
  const double len = jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]});
  const double n = std::max(1.0, std::ceil(len / maxLen));
  auto at = [&](double t) -> V3 { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; };
  for (int i = 0; i < n; i++) gg::beam(out, at(i / n), at((i + 1) / n), w, h, c, i == 0 || i == n - 1);
}

// :48 the three legs' centre line, radius from the axis at height y (the waist at 150 m)
inline double legR(double y) {
  if (y <= 150) return 19 - (19 - 11) * (y / 150);
  return 11 + (y - 150) * 0.05;
}
constexpr double CROSSARM = 200, TOP_LEG = 212, MAST_TOP = 298;

inline double legAngle(int k) { return ((double)k / 3) * M_PI * 2 + M_PI; }
inline V3 at(int k, double y) { const double r = legR(y); return {jsSin(legAngle(k)) * r, y, jsCos(legAngle(k)) * r}; }
inline V3 at(int k, double y, double r) { return {jsSin(legAngle(k)) * r, y, jsCos(legAngle(k)) * r}; }
}  // namespace sutro

// :56
inline void sutroTower(MeshBuilder& out, const Fit* = nullptr) {
  using namespace sutro;
  const int bands = 7;
  const double LEG_MAX = 5;
  for (int k = 0; k < 3; k++) {
    for (int b = 0; b < bands; b++) {
      const double y0 = (TOP_LEG * b) / bands;
      const double y1 = (TOP_LEG * (b + 1)) / bands;
      const Rgb& c = b % 2 == 0 ? RED : WHITE;
      const double w = 3.4 - b * 0.12;
      beamChopped(out, at(k, y0), at(k, y1), w, w, c, LEG_MAX);
      const double dd[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
      for (const auto& d : dd) {
        auto o = [&](const V3& p) -> V3 { return {p[0] + d[0] * w * 0.55, p[1], p[2] + d[1] * w * 0.55}; };
        beamChopped(out, o(at(k, y0)), o(at(k, y1)), 0.35, 0.35, c, LEG_MAX);
      }
    }
  }
  auto frame = [&](double y, double depth, const Rgb& c, double reach = 0) {              // :87
    for (int k = 0; k < 3; k++) {
      const V3 a = at(k, y, legR(y) + reach);
      const V3 b = at((k + 1) % 3, y, legR(y) + reach);
      beamChopped(out, a, b, 1.6, depth, c, LEG_MAX);
      const int n = 6;
      for (int i = 0; i < n; i++) {
        auto p = [&](double t, double dy) -> V3 { return {a[0] + (b[0] - a[0]) * t, y + dy, a[2] + (b[2] - a[2]) * t}; };
        gg::beam(out, p((double)i / n, 0), p((double)(i + 1) / n, i % 2 ? depth * 2.2 : -depth * 2.2), 0.4, 0.4, c);
      }
    }
  };
  frame(22, 1.8, RED);
  frame(78, 1.4, RED);
  frame(132, 1.4, RED);
  frame(158, 2.2, WHITE);
  frame(CROSSARM, 2.6, RED, 21);
  frame(CROSSARM - 5, 1.2, RED, 21);
  for (int k = 0; k < 3; k++) {
    gg::beam(out, at(k, CROSSARM), at(k, CROSSARM, legR(CROSSARM) + 21), 2.4, 2.8, RED);
    gg::beam(out, {0, CROSSARM, 0}, at(k, CROSSARM), 1.6, 2, RED);
  }
  for (int k = 0; k < 3; k++) {                                                            // :106
    const int segs = 8;
    for (int i = 0; i < segs; i++) {
      const double y0 = TOP_LEG + ((MAST_TOP - TOP_LEG) * i) / segs;
      const double y1 = TOP_LEG + ((MAST_TOP - TOP_LEG) * (i + 1)) / segs;
      const double r0 = legR(TOP_LEG) + (y0 - TOP_LEG) * 0.17;
      const double r1 = legR(TOP_LEG) + (y1 - TOP_LEG) * 0.17;
      gg::beam(out, at(k, y0, r0), at(k, y1, r1), 1.8 - i * 0.15, 1.8 - i * 0.15, i % 2 ? WHITE : RED);
    }
    for (double y : {248.0, 262.0, 276.0}) {
      const V3 p = at(k, y, legR(TOP_LEG) + (y - TOP_LEG) * 0.17);
      box(out, p[0], y, p[2], 1.2, 3, 1.2, GREY, 0);
    }
    const V3 head = at(k, MAST_TOP - 4, legR(TOP_LEG) + (MAST_TOP - 4 - TOP_LEG) * 0.17);
    for (int j : {k, (k + 1) % 3, (k + 2) % 3}) gg::beam(out, head, at(j, CROSSARM + 2, legR(CROSSARM) + 21), 0.12, 0.12, GREY);
  }
  box(out, 0, 5, 0, 16, 5, 12, {0.78, 0.76, 0.72}, 0);                                     // :124
  for (int k = 0; k < 3; k++) {
    const V3 p = at(k, 0);
    box(out, p[0], 1.5, p[2], 4, 1.5, 4, {0.7, 0.7, 0.68}, 0);
  }
}

// :137
inline void sutroTowerNear(MeshBuilder& out, const Fit* fit = nullptr) {
  using namespace sutro;
  sutroTower(out, fit);
  const int bands = 7;
  for (int k = 0; k < 3; k++) {
    for (int b = 0; b < bands; b++) {
      const double y0 = (TOP_LEG * b) / bands;
      const double y1 = (TOP_LEG * (b + 1)) / bands;
      const Rgb& c = b % 2 == 0 ? RED : WHITE;
      const double w = 3.4 - b * 0.12;
      const double n = std::max(2.0, jsRound((y1 - y0) / 6));
      for (int i = 0; i < n; i++) {
        const double ya = y0 + ((y1 - y0) * i) / n;
        const double yb = y0 + ((y1 - y0) * (i + 1)) / n;
        const V3 A = at(k, ya), B = at(k, yb);
        const double dd[4][4] = {{1, 1, 1, -1}, {1, -1, -1, -1}, {-1, -1, -1, 1}, {-1, 1, 1, 1}};
        for (const auto& q : dd) {
          const double dx = q[0], dz = q[1], ex = q[2], ez = q[3];
          auto o = [&](const V3& p, double sx, double sz) -> V3 { return {p[0] + sx * w * 0.58, p[1], p[2] + sz * w * 0.58}; };
          gg::beam(out, o(A, dx, dz), o(B, ex, ez), 0.16, 0.16, c, false);
          gg::beam(out, o(A, ex, ez), o(B, dx, dz), 0.16, 0.16, c, false);
        }
      }
    }
  }
  for (int k = 0; k < 3; k++) {                                                            // :166
    const V3 a = at(k, CROSSARM + 1.5, legR(CROSSARM) + 21);
    const V3 b = at((k + 1) % 3, CROSSARM + 1.5, legR(CROSSARM) + 21);
    beamChopped(out, a, b, 2.4, 0.12, GREY, 5);
  }
}

}  // namespace geo
