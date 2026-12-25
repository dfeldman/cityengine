// landmarks/paris/eiffel-tower-full.ts — the Eiffel Tower up close. Line-by-line; `// eiffel-tower-full.ts:N`.
#pragma once
#include "kit.hpp"
#include "../lm_level.hpp"
#include "../tune.hpp"

namespace geo {
namespace eiffel {
// :31 The outer half-width of the tower at height y, from its profile.
inline double half(double y) {
  static const double PROFILE[9][2] = {{0, 62.5}, {30, 48}, {57.6, 36}, {85, 27}, {115.7, 20}, {180, 13}, {240, 10}, {276, 8.5}, {300, 5}};
  for (int i = 1; i < 9; i++) {
    const double y0 = PROFILE[i - 1][0], w0 = PROFILE[i - 1][1];
    const double y1 = PROFILE[i][0], w1 = PROFILE[i][1];
    if (y <= y1) return w0 + ((w1 - w0) * (y - y0)) / (y1 - y0);
  }
  return PROFILE[8][1];
}
// :43 a leg's width at y: 25 m at the foot, narrowing; above the second floor the four are one shaft
inline double legW(double y) { return y < 115.7 ? 25 - (y / 115.7) * 13 : 12 * (1 - (y - 115.7) / 200); }
// (port) Seen from afar the lattice is redrawn, not simplified: the engine's simplifier takes whole bars away, and from 900 m the cap hung in the sky by itself. The same bars at
// every level (all of it is some 25,000 triangles), only no thinner than a pixel can show: half-widths in m. Levels: lm_level.hpp, 1 from some 150 m, 2 from 450 m; the skyline's copy is level 3.
TUNE(double, EIFFEL_BAR_1, 0.16); TUNE(double, EIFFEL_BAR_2, 0.34); TUNE(double, EIFFEL_BAR_3, 0.6);
inline double bar(double r) { const int l = LM_LEVEL; return std::max(r, l == 0 ? 0.0 : l == 1 ? (double)EIFFEL_BAR_1 : l == 2 ? (double)EIFFEL_BAR_2 : (double)EIFFEL_BAR_3); }
}  // namespace eiffel

// :45
inline void eiffelTowerFull(MeshBuilder& out) {
  using eiffel::half;
  using eiffel::legW;
  const auto beam = [](MeshBuilder& o, const V3& a, const V3& b, double r, const Rgb& c) { geo::beam(o, a, b, eiffel::bar(r), c); };
  if (!LM_LEVEL) LM_LEVELS = 3;
  const Rgb iron{0.34, 0.27, 0.205}, deck{0.27, 0.215, 0.165};
  using P = V3;
  auto legCorners = [&](double y, double sx, double sz) -> std::array<P, 4> {
    const double o = half(y);
    const double i = std::max(0.0, o - legW(y));
    return {{{sx * o, y, sz * o}, {sx * i, y, sz * o}, {sx * i, y, sz * i}, {sx * o, y, sz * i}}};
  };
  auto r0 = [](double y) { return std::max(0.35, 0.9 - y / 400); };
  std::vector<double> levels;
  for (double y = 0; y < 115.7; y += 5.8) levels.push_back(y);
  levels.push_back(115.7);
  for (double sx : {-1.0, 1.0}) {                                                          // :57
    for (double sz : {-1.0, 1.0}) {
      for (size_t k = 1; k < levels.size(); k++) {
        const auto a = legCorners(levels[k - 1], sx, sz);
        const auto b = legCorners(levels[k], sx, sz);
        for (int c = 0; c < 4; c++) beam(out, a[c], b[c], r0(levels[k]), iron);
        for (int c = 0; c < 4; c++) {
          const int n = (c + 1) % 4;
          beam(out, a[c], b[n], r0(levels[k]) * 0.26, iron);
          beam(out, a[n], b[c], r0(levels[k]) * 0.26, iron);
          beam(out, b[c], b[n], r0(levels[k]) * 0.34, iron);
        }
      }
    }
  }
  auto shaft = [&](double y) -> std::array<P, 4> {                                         // :75
    const double o = half(y);
    return {{{o, y, o}, {-o, y, o}, {-o, y, -o}, {o, y, -o}}};
  };
  std::vector<double> upper;
  for (double y = 115.7; y < 276; y += 8) upper.push_back(y);
  upper.push_back(276);
  for (size_t k = 1; k < upper.size(); k++) {
    const auto a = shaft(upper[k - 1]);
    const auto b = shaft(upper[k]);
    for (int c = 0; c < 4; c++) {
      const int n = (c + 1) % 4;
      beam(out, a[c], b[c], 0.5, iron);
      beam(out, a[c], b[n], 0.13, iron);
      beam(out, a[n], b[c], 0.13, iron);
      beam(out, b[c], b[n], 0.2, iron);
    }
  }
  for (int f = 0; f < 4; f++) {                                                            // :91
    auto face = [&](double u, double y, double dz) -> P {
      const double o = half(y) - dz;
      const double across = u * std::max(0.0, half(y) - legW(y));
      return f == 0 ? P{across, y, -o} : f == 1 ? P{o, y, across} : f == 2 ? P{-across, y, o} : P{-o, y, -across};
    };
    const int n = 14;
    auto rib = [&](double lift, double depth, int i) -> P {
      const double u = -1 + (2.0 * i) / n;
      return face(u, 16 + lift + (40 - lift) * std::sqrt(std::max(0.0, 1 - u * u)), depth);
    };
    for (int i = 0; i < n; i++) {
      beam(out, rib(0, 1, i), rib(0, 1, i + 1), 0.6, iron);
      beam(out, rib(3, 4, i), rib(3, 4, i + 1), 0.6, iron);
      beam(out, rib(0, 1, i), rib(3, 4, i), 0.16, iron);
      beam(out, rib(0, 1, i), rib(3, 4, i + 1), 0.11, iron);
    }
  }
  auto floor = [&](double y, double w, double hb, double hole, int bays) {                 // :112
    auto R = [&](double u, double yy, int f) -> P {
      const double a = u * w;
      return f == 0 ? P{a, yy, -w} : f == 1 ? P{w, yy, a} : f == 2 ? P{-a, yy, w} : P{-w, yy, -a};
    };
    for (int f = 0; f < 4; f++) {
      const double chords[3][2] = {{y, 0.45}, {y + hb * 0.62, 0.3}, {y + hb, 0.4}};
      for (const auto& yr : chords) beam(out, R(-1, yr[0], f), R(1, yr[0], f), yr[1], deck);
      for (int i = 0; i < bays; i++) {
        const double u0 = -1 + (2.0 * i) / bays, u1 = -1 + (2.0 * (i + 1)) / bays, um = (u0 + u1) / 2;
        beam(out, R(u0, y, f), R(u0, y + hb, f), 0.18, iron);
        beam(out, R(u0, y + hb * 0.25, f), R((u0 + um) / 2, y + hb * 0.55, f), 0.11, iron);
        beam(out, R((u0 + um) / 2, y + hb * 0.55, f), R((um + u1) / 2, y + hb * 0.55, f), 0.11, iron);
        beam(out, R((um + u1) / 2, y + hb * 0.55, f), R(u1, y + hb * 0.25, f), 0.11, iron);
        beam(out, R(u0, y + hb, f), R(u0, y + hb + 1.3, f), 0.05, iron);
      }
      beam(out, R(-1, y + hb + 1.3, f), R(1, y + hb + 1.3, f), 0.07, iron);
    }
    const double dy = y + hb * 0.62;
    box(out, 0, dy, -(w + hole) / 2, w, 0.3, (w - hole) / 2, deck, FIXED);
    box(out, 0, dy, (w + hole) / 2, w, 0.3, (w - hole) / 2, deck, FIXED);
    box(out, -(w + hole) / 2, dy, 0, (w - hole) / 2, 0.3, hole, deck, FIXED);
    box(out, (w + hole) / 2, dy, 0, (w - hole) / 2, 0.3, hole, deck, FIXED);
  };
  const double w1 = half(57.6) * 1.06;                                                     // :137
  floor(57.6, w1, 7, w1 * 0.55, 14);
  for (double s : {-1.0, 1.0}) {
    box(out, 0, 57.6 + 7 + 2.2, s * w1 * 0.76, w1 * 0.72, 2.2, 3.6, {0.19, 0.2, 0.21}, FIXED);
    box(out, 0, 57.6 + 7 + 4.6, s * w1 * 0.76, w1 * 0.74, 0.25, 3.9, deck, FIXED);
  }
  const double w2 = half(115.7) * 1.1;
  floor(115.7, w2, 3.4, w2 * 0.55, 8);
  box(out, 0, 115.7 + 3.4 + 2, 0, w2 * 0.72, 2, w2 * 0.72, {0.2, 0.2, 0.21}, FIXED);
  box(out, 0, 115.7 + 3.4 + 4.2, 0, w2 * 0.8, 0.25, w2 * 0.8, deck, FIXED);
  const double w3 = half(276) * 1.15;
  box(out, 0, 276 + 2, 0, w3, 2, w3, deck, FIXED);
  prism(out, 0, 0, 280, 292, w3 * 0.8, 8, iron, FIXED, w3 * 0.55);
  prism(out, 0, 0, 292, 300, w3 * 0.55, 8, iron, FIXED, 1.4);
  prism(out, 0, 0, 300, 330, 0.9, 6, {0.78, 0.76, 0.72}, FIXED, 0.25);
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      const double c = half(0) - 12.5;
      box(out, sx * c, 1.5, sz * c, 13.5, 1.5, 13.5, {0.62, 0.58, 0.52}, FIXED);
    }
  }
}

}  // namespace geo
